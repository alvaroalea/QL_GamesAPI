"""pt3play.py -- reproductor de modulos PT3 (ProTracker 3 / Vortex Tracker II) en Python: traduccion de QL_Mac/src/qamp/pt3.c (que a su vez
traduce PTxPlay de S.V. Bulba). Da los 14 registros del AY cuadro a cuadro (reloj del Spectrum, 1,7734 MHz) y, para el conversor, lo que
ha hecho cada canal en cada cuadro (nota, eventos de fila). Es la referencia de la validacion por simulacion (seccion 10 del documento).
Se comprueba contra pt3.c con tools/check_pt3play.sh (traza identica)."""
import pt3_tables

EMPTY_ORN = 0xFFFF
ZX_CLOCK = 1773400


def s8(x):
    x &= 255
    return x - 256 if x & 128 else x


def s16(x):
    x &= 0xFFFF
    return x - 65536 if x & 0x8000 else x


class Chan:
    def __init__(self):
        self.ps_in_or = self.ps_in_sm = self.nnt_skp = self.note = self.sl_to_nt = 0
        self.env_en = self.flags = self.tn_sl_dl = 0
        self.nt_sk_cn = 1
        self.volume = 0xF0
        self.on_off_d = self.off_on_d = self.c_on_off = 0
        self.cr_am_sl = self.cr_ns_sl = self.cr_en_sl = 0
        self.t_sl_cnt = 0
        self.cr_tn_sl = self.tn_acc = self.t_sl_stp = self.tn_delt = 0
        self.orn = EMPTY_ORN
        self.sam = 0
        self.ptr = 0
        self.tone = 0
        self.ev = 0                 # eventos de la ultima fila decodificada: 1 nota, 2 silencio, 4 otra cosa


class Pt3Error(Exception):
    pass


class Pt3:
    def __init__(self, mod):
        self.m = mod
        self.len = len(mod)
        if self.len < 202:
            raise Pt3Error("demasiado corto para ser PT3")
        if not (mod.startswith(b"ProTracker 3.") or mod.startswith(b"Vortex Tracker II")):
            raise Pt3Error("no es un modulo PT3")
        v = mod[13] - 48
        if v < 0 or v > 9:
            v = 6
        self.version = v
        tn = ((mod[99] << 1) | (1 if v < 4 else 0)) & 7
        self.nt = pt3_tables.NT[tn]
        self.vt = pt3_tables.VT[1 if v >= 5 else 0]
        self.delay = mod[100]
        self.npos = mod[101]
        self.loop_pos = mod[102]
        if 201 + self.loop_pos >= self.len or self.rdw(103) >= self.len:
            raise Pt3Error("cabecera fuera de rango")
        self.dely_cnt = 1
        self.ch = [Chan(), Chan(), Chan()]
        for c in self.ch:
            c.volume = 0xF0
            c.orn = EMPTY_ORN
        self.ch[0].ptr = 0xFFFF
        self.pos = -1
        self.loops = 0
        self.bad = False
        self.frame = 0
        self.ns_base = self.add_to_ns = self.cur_e_del = self.env_del = 0
        self.add_to_en = 0
        self.env_base = self.cur_e_sld = self.e_sld_add = 0
        self.regs = [0] * 14
        self.regs[7] = 0x3F
        self.regs[13] = 0xFF
        self.pos_frame = {}         # posicion -> primer cuadro en que se cargo
        self.mixer = 0

    # ---- lectura comprobada ----
    def rd(self, off):
        if 0 <= off < self.len:
            return self.m[off]
        self.bad = True
        return 0

    def rdw(self, off):
        return self.rd(off) | (self.rd(off + 1) << 8)

    def nb(self, c):
        t = self.rd(c.ptr)
        c.ptr = (c.ptr + 1) & 0xFFFF
        return t

    # ---- decodificacion de la fila ----
    def setorn(self, c, n):
        c.ps_in_or = 0
        c.orn = self.rdw(169 + 2 * (n & 15))

    def setsam(self, c, n):
        c.sam = self.rdw(105 + 2 * (n & 31))

    def setenv(self, c, typ):
        c.env_en = 16
        self.regs[13] = typ & 255
        h = self.nb(c)
        l = self.nb(c)
        self.env_base = (h << 8) | l
        c.ps_in_or = 0
        self.cur_e_del = 0
        self.cur_e_sld = 0

    @staticmethod
    def set_stp(c, lo, hi):
        c.t_sl_stp = s16((hi << 8) | lo)
        c.c_on_off = 0

    def portm(self, c, prnote, prslide):
        d = self.nb(c)
        c.ptr = (c.ptr + 2) & 0xFFFF
        lo = self.nb(c)
        hi = self.nb(c)
        sl = c.cr_tn_sl
        c.flags &= ~4 & 255
        c.tn_sl_dl = d
        c.t_sl_cnt = d
        c.sl_to_nt = c.note
        c.tn_delt = s16(self.nt[c.note] - self.nt[prnote])
        c.note = prnote
        de = sl
        if self.version >= 6:
            de = prslide
            c.cr_tn_sl = prslide
        v = s16(de - c.tn_delt) if hi else s16(c.tn_delt - de)
        if v >= 0:
            self.set_stp(c, lo, hi)
        else:
            self.set_stp(c, (-lo) & 255, (~hi) & 255)

    def decode(self, c):
        prnote = c.note
        prslide = c.cr_tn_sl
        cmds = []
        guard = 0
        c.ev = 0
        while True:
            guard += 1
            if guard > 256:
                self.bad = True
                break
            b = self.nb(c)
            if b >= 0xF0:
                c.ev |= 4
                c.env_en = 0
                self.setorn(c, b - 0xF0)
                self.setsam(c, self.nb(c) >> 1)
                continue
            if b == 0xD0:
                break
            if b > 0xD0:
                c.ev |= 4
                self.setsam(c, b - 0xD0)
                continue
            if b == 0xC0 or 0x50 <= b < 0xB0:
                if b == 0xC0:
                    c.flags &= ~1 & 255
                    c.ev |= 2
                else:
                    c.note = b - 0x50
                    c.flags |= 1
                    c.ev |= 1
                c.ps_in_or = c.ps_in_sm = 0
                c.cr_am_sl = c.cr_ns_sl = c.cr_en_sl = 0
                c.t_sl_cnt = 0
                c.cr_tn_sl = 0
                c.tn_acc = 0
                c.c_on_off = 0
                c.on_off_d = 0
                break
            c.ev |= 4
            if b > 0xC0:
                c.volume = ((b - 0xC0) << 4) & 255
                continue
            if b == 0xB0:
                c.env_en = 0
                c.ps_in_or = 0
                continue
            if b == 0xB1:
                c.nnt_skp = self.nb(c)
                continue
            if b > 0xB1:
                self.setenv(c, b - 0xB1)
                continue
            if b >= 0x40:
                self.setorn(c, b - 0x40)
                continue
            if b >= 0x20:
                self.ns_base = b - 0x20
                continue
            if b >= 0x10:
                c.env_en = 0
                c.ps_in_or = 0
                if b > 0x10:
                    self.setenv(c, b - 0x10)
                self.setsam(c, self.nb(c) >> 1)
                continue
            if len(cmds) < 16:
                cmds.append(b)
        c.nt_sk_cn = c.nnt_skp
        for cmd in reversed(cmds):
            if cmd == 1:
                c.flags |= 4
                a = self.nb(c)
                c.tn_sl_dl = a
                if not a:
                    a = 1 if self.version >= 7 else 0
                c.t_sl_cnt = a
                lo = self.nb(c)
                hi = self.nb(c)
                self.set_stp(c, lo, hi)
            elif cmd == 2:
                self.portm(c, prnote, prslide)
            elif cmd == 3:
                c.ps_in_sm = self.nb(c)
            elif cmd == 4:
                c.ps_in_or = self.nb(c)
            elif cmd == 5:
                c.on_off_d = c.c_on_off = self.nb(c)
                c.off_on_d = self.nb(c)
                c.t_sl_cnt = 0
                c.cr_tn_sl = 0
            elif cmd == 8:
                self.env_del = self.cur_e_del = self.nb(c)
                self.e_sld_add = self.rdw(c.ptr)
                c.ptr = (c.ptr + 2) & 0xFFFF
            elif cmd == 9:
                self.delay = self.nb(c)

    # ---- tono y volumen de un canal ----
    def chregs(self, c):
        ampl = 0
        mix = 0
        if c.flags & 1:
            if c.orn == EMPTY_ORN:
                oloop, olen, ov = 0, 1, 0
            else:
                oloop = self.rd(c.orn)
                olen = self.rd(c.orn + 1)
                ov = s8(self.rd(c.orn + 2 + c.ps_in_or))
            a = c.ps_in_or + 1
            c.ps_in_or = a if a < olen else oloop
            n = (c.note + ov) & 255
            if n & 0x80:
                n = 0
            if n >= 96:
                n = 95
            sloop = self.rd(c.sam)
            slen = self.rd(c.sam + 1)
            line = c.sam + 2 + 4 * c.ps_in_sm
            a = c.ps_in_sm + 1
            c.ps_in_sm = a if a < slen else sloop
            cb = self.rd(line)
            bb = self.rd(line + 1)
            t = s16(self.rdw(line + 2) + c.tn_acc)
            if bb & 0x40:
                c.tn_acc = t
            c.tone = (self.nt[n] + t + c.cr_tn_sl) & 0xFFFF
            if c.t_sl_cnt:
                c.t_sl_cnt -= 1
                if c.t_sl_cnt == 0:
                    hi = (c.t_sl_stp & 0xFFFF) >> 8
                    c.t_sl_cnt = c.tn_sl_dl
                    nsl = s16(c.t_sl_stp + c.cr_tn_sl)
                    c.cr_tn_sl = nsl
                    if not (c.flags & 4):
                        v = s16(c.tn_delt - nsl) if hi else s16(nsl - c.tn_delt)
                        if v >= 0:
                            c.note = c.sl_to_nt
                            c.t_sl_cnt = 0
                            c.cr_tn_sl = 0
            if cb & 0x80:
                if cb & 0x40:
                    if c.cr_am_sl != 15:
                        c.cr_am_sl += 1
                elif c.cr_am_sl != -15:
                    c.cr_am_sl -= 1
            a = (bb & 15) + c.cr_am_sl
            a = max(0, min(15, a))
            ampl = self.vt[a | c.volume]
            if not (cb & 1):
                ampl |= c.env_en
            if bb & 0x80:
                es = (cb >> 1) & 31
                if es & 16:
                    es -= 32
                es += c.cr_en_sl
                if bb & 0x20:
                    c.cr_en_sl = s8(es)
                self.add_to_en = s8(self.add_to_en + es)
            else:
                ns = (((cb >> 1) & 0x7F) + (c.cr_ns_sl & 255)) & 255
                self.add_to_ns = ns
                if bb & 0x20:
                    c.cr_ns_sl = s8(ns)
            mix = (bb >> 1) & 0x48
        m = (self.mixer | mix) & 255
        self.mixer = ((m >> 1) | (m << 7)) & 255
        if c.c_on_off:
            c.c_on_off -= 1
            if c.c_on_off == 0:
                c.flags ^= 1
                c.c_on_off = c.on_off_d if (c.flags & 1) else c.off_on_d
        return ampl & 255

    def step(self):
        """Calcula un cuadro. Devuelve (regs[14], notas[3]); regs[13] = 0xFF si no se escribe la envolvente.
        self.ch[k].ev = eventos de fila de este cuadro (0 si no se decodifico fila)."""
        self.mixer = 0
        self.add_to_en = 0
        self.regs[13] = 0xFF
        for c in self.ch:
            c.ev = 0
        self.row = False
        self.dely_cnt -= 1
        if self.dely_cnt == 0:
            self.row = True
            c0 = self.ch[0]
            c0.nt_sk_cn -= 1
            if c0.nt_sk_cn == 0:
                if c0.ptr == 0xFFFF or self.rd(c0.ptr) == 0:
                    self.ns_base = 0
                    self.pos += 1
                    if self.rd(201 + self.pos) == 0xFF or self.pos >= 255:
                        self.pos = self.loop_pos
                        self.loops += 1
                    self.pos_frame.setdefault((self.loops, self.pos), self.frame)
                    pt = self.rdw(103) + 2 * self.rd(201 + self.pos)
                    for k in range(3):
                        self.ch[k].ptr = self.rdw(pt + 2 * k)
                self.decode(c0)
            for k in (1, 2):
                c = self.ch[k]
                c.nt_sk_cn -= 1
                if c.nt_sk_cn == 0:
                    self.decode(c)
            self.dely_cnt = self.delay
        notes = [c.note for c in self.ch]
        for i in range(3):
            a = self.chregs(self.ch[i])
            self.regs[2 * i] = self.ch[i].tone & 255
            self.regs[2 * i + 1] = (self.ch[i].tone >> 8) & 255
            self.regs[8 + i] = a
        self.regs[7] = self.mixer
        self.regs[6] = (self.ns_base + self.add_to_ns) & 255
        e = (self.env_base + s16(self.add_to_en) + self.cur_e_sld) & 0xFFFF
        self.regs[11] = e & 255
        self.regs[12] = e >> 8
        if self.cur_e_del:
            self.cur_e_del -= 1
            if self.cur_e_del == 0:
                self.cur_e_del = self.env_del
                self.cur_e_sld = (self.cur_e_sld + self.e_sld_add) & 0xFFFF
        self.frame += 1
        return list(self.regs), notes

    def text(self, which):
        o = 66 if which else 30
        return bytes(b if b >= 32 else 32 for b in self.m[o:o + 32]).decode("latin-1").rstrip()


def trace(mod, frames):
    """regs de los primeros `frames` cuadros, como las lineas de pc/test_pt3.c: [(regs[14])...]"""
    p = Pt3(mod)
    return [p.step()[0] for _ in range(frames)]
