#!/usr/bin/env python3
"""pt3conv.py -- conversor de PT3 al formato binario de api_sound (formato en psg.h, seccion 7 del documento).

    pt3conv.py cancion.pt3 salida.bin [--res 4] [--verify] [--clock 750000] [--quiet]

Estrategia (seccion 10 del documento, "conversion estructural validada por simulacion"):
  1. El reproductor de PT3 (tools/pt3play.py, identico a pt3.c de QL_Mac) da los registros del AY cuadro a cuadro: una pasada de intro
     hasta la posicion de bucle y una pasada del bucle ya en regimen (asi el bucle vuelve a empezar con el estado correcto).
  2. Cada canal se parte en segmentos: una nota, un silencio, o un cambio de fila que no cambia la nota (volumen, ornamento...). Todo lo
     que pasa dentro de un segmento (ornamento, tono de la muestra, deslizamientos, vibrato, volumen, ruido, envolvente) se expresa en la
     macro de un instrumento: una entrada por cuadro, con el tono como desplazamiento en 1/RES de semitono respecto a la nota de la tabla
     del modulo (los periodos absolutos de PT3 no existen en el formato: el detune propio de cada tabla desaparece).
  3. Las macros se deduplican (una macro corta que es prefijo de otra larga la reutiliza), se les busca el bucle de sustain (cola periodica)
     y, si pasan de 64, se funden las mas parecidas con aviso. La velocidad (speed) ya esta resuelta: un cuadro = un tick.
  4. --verify compila el player en C y compara su traza de registros con la de PT3 cuadro a cuadro (error en centesimas y volumen).
Sin subpatrones (CALL/RET): los flujos son lineales; la deduplicacion se queda en las macros. Informe de perdidas por stderr."""
import argparse
import math
import os
import subprocess
import sys
import tempfile
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pt3play  # noqa: E402

PSG_F_NOISE, PSG_F_ENV = 1, 4
SILENT = (0, 0, 0, 0, 0, 0, 0, 0, 0)       # vol, tono, ruido, env, pitch, valor ruido, desplazamiento env, disparo R13, forma
MAX_INS = 64
MAX_MACRO_BYTES = 255
ZX = pt3play.ZX_CLOCK


class Loss:
    def __init__(self):
        self.c = Counter()
        self.notes = []

    def add(self, key, n=1):
        self.c[key] += n


# ---------------------------------------------------------------- 1. linea de tiempo
def timeline(mod, max_frames=200000):
    """Cuadros de la intro + una pasada del bucle en regimen. Devuelve dict con regs, notas, eventos, loop (indice) y pt3."""
    p = pt3play.Pt3(mod)
    frames = []                  # (regs, notas, ev[3], loops tras el cuadro)
    wrap = []                    # cuadros en que se dio la vuelta
    while len(wrap) < 2 and len(frames) < max_frames:
        before = p.loops
        regs, notes = p.step()
        if p.loops != before:
            wrap.append(len(frames))
        frames.append((regs, notes, [c.ev for c in p.ch]))
        if p.bad:
            raise pt3play.Pt3Error("modulo danado (lectura fuera de rango)")
    if len(wrap) < 2:
        raise pt3play.Pt3Error("la cancion no vuelve a empezar en %d cuadros" % max_frames)
    loop_frame = p.pos_frame.get((0, p.loop_pos), 0)
    f_end, f_end2 = wrap
    sel = frames[:loop_frame] + frames[f_end:f_end2]
    return {
        "regs": [f[0] for f in sel], "notes": [f[1] for f in sel], "ev": [f[2] for f in sel],
        "loop": loop_frame, "p": p, "intro": loop_frame, "body": f_end2 - f_end, "pass1": f_end,
    }


# ---------------------------------------------------------------- 2. entradas de macro
def make_entry(regs, ch, note, nt, res, shape, loss, fire_frame, en):
    amp = regs[8 + ch]
    env = 1 if amp & 16 else 0
    vol = amp & 15
    if not vol and not env:
        return SILENT, 0
    mix = regs[7]
    tone = 0 if (mix >> ch) & 1 else 1
    noise = 0 if (mix >> (3 + ch)) & 1 else 1
    off = 0
    t_reg = max(1, (regs[2 * ch] | (regs[2 * ch + 1] << 8)) & 0xFFF)
    if tone or env:
        off = round(res * 12 * math.log2(nt[note] / t_reg)) + en[note]
    nval = 0
    if noise:
        nval = min(31, int(round((regs[6] & 31) * 2000000 / ZX)))
    k = fire = shp = 0
    if env:
        e = regs[11] | (regs[12] << 8)
        if e < 1:
            e = 1
        r = math.log2(t_reg / e)
        k = max(0, min(7, int(round(r))))
        if abs(r - k) > 0.15:
            loss.add("envolvente: periodo no es T>>k (error > 15%)")
        fire = 1 if (regs[13] != 0xFF and fire_frame) else 0
        shp = shape & 15
    return (vol, tone, noise, env, off, nval, k, fire, shp), off


def segment_entries(tl, ch, a, b, res, loss, shapes):
    p = tl["p"]
    nt = p.nt
    en = tl["en"]
    base = tl["notes"][a][ch]
    raw = []
    for t in range(a, b):
        e, _ = make_entry(tl["regs"][t], ch, tl["notes"][t][ch], nt, res, shapes[t], loss, True, en)
        raw.append(e)
    # el desplazamiento de make_entry es respecto a la nota de ese cuadro; se pasa a la nota base del segmento
    ents = []
    for i, t in enumerate(range(a, b)):
        e = raw[i]
        if e is SILENT or e == SILENT:
            ents.append(SILENT)
            continue
        dn = tl["notes"][t][ch] - base
        ents.append(e[:4] + (e[4] + dn * res,) + e[5:])
    offs = [e[4] for e in ents if e != SILENT]
    if offs and (min(offs) < -128 or max(offs) > 127):             # fuera de s8: se cambia la nota base
        srt = sorted(offs)
        shift = int(round(srt[len(srt) // 2] / res))
        nb = max(0, min(95, base + shift))
        d = (nb - base) * res
        ents = [e if e == SILENT else e[:4] + (e[4] - d,) + e[5:] for e in ents]
        base = nb
    out = []
    for e in ents:
        if e != SILENT and not -128 <= e[4] <= 127:
            loss.add("pitch fuera de +-31 semitonos (recortado)")
            e = e[:4] + (max(-128, min(127, e[4])),) + e[5:]
        out.append(e)
    return base, out


# ---------------------------------------------------------------- 3. instrumentos
def find_loop(ents):
    """(ls, le) en entradas de la cola periodica mas corta (menos entradas), o None"""
    n = len(ents)
    best = None
    for per in range(1, n // 2 + 1):
        s = n - per
        while s > 0 and ents[s - 1] == ents[s - 1 + per]:
            s -= 1
        if s + per < n and (best is None or s + per < best[1]):
            best = (s, s + per)
    return best


def enc_entry(e):
    vol, tone, noise, env, off, nval, k, fire, shp = e
    x, extra = 0, []
    if off:
        x |= 1
        extra.append(off & 255)
    if noise:
        x |= 2
        extra.append(nval)
    if env:
        x |= 4
        extra.append(shp | (k << 4) | (0x80 if fire else 0))
    base = vol | (0x10 if env else 0) | (0x20 if tone else 0) | (0x40 if noise else 0) | (0x80 if x else 0)
    return [base] + ([x] + extra if x else [])


class Inst:
    def __init__(self, full):
        self.full = full
        self.uses = []              # entradas (tuplas) de los segmentos que la usan
        self.compress()

    def compress(self):
        full = self.full
        lp = find_loop(full)
        if lp:
            n = lp[1]
            ls, le = lp
        else:
            n = len(full)
            ls = le = 0
        data, offs = [], []
        trunc = False
        for e in full[:n]:
            b = enc_entry(e)
            if len(data) + len(b) > MAX_MACRO_BYTES:
                trunc = True
                break
            offs.append(len(data))
            data += b
        self.trunc = trunc
        self.n_ent = len(offs)
        if trunc:                                      # se repite la ultima entrada que cabe
            ls, le = self.n_ent - 1, self.n_ent
        self.ls, self.le = ls, le                      # en entradas
        self.data = data
        self.bls = offs[ls] if (le > ls) else 0
        self.ble = len(data) if (le > ls) else 0

    def expand(self, d):
        out = []
        for i in range(d):
            if i >= self.n_ent:
                if self.le > self.ls:
                    i = self.ls + (i - self.ls) % (self.le - self.ls)
                else:
                    out.append(SILENT)
                    continue
            elif self.le > self.ls and i >= self.le:
                i = self.ls + (i - self.ls) % (self.le - self.ls)
            out.append(self.full[i])
        return out

    def record(self):
        return bytes([len(self.data), self.bls, self.ble] + self.data)


def entry_cost(a, b, res):
    if a == b:
        return 0
    if a == SILENT or b == SILENT:
        return 8 + 2 * max(a[0], b[0])
    return abs(a[0] - b[0]) + abs(a[4] - b[4]) * 4 // res + 4 * ((a[1] != b[1]) + (a[2] != b[2]) + (a[3] != b[3])) + abs(a[5] - b[5])


def build_instruments(segs, res, loss):
    insts = []
    exact = {}
    order = sorted((s for s in segs if s["ents"] is not None), key=lambda s: -len(s["ents"]))
    for s in order:
        e = tuple(s["ents"])
        ins = exact.get(e)
        if ins is None:
            for cand in insts:
                if len(cand.full) >= len(e) and tuple(cand.full[:len(e)]) == e:
                    ins = cand
                    break
        if ins is None:
            ins = Inst(list(e))
            insts.append(ins)
        exact[e] = ins
        ins.uses.append(e)
        s["ins"] = ins
    if any(i.trunc for i in insts):
        loss.add("macros truncadas a %d bytes (se repite la ultima entrada)" % MAX_MACRO_BYTES, sum(1 for i in insts if i.trunc))
    # demasiadas: se funde la menos usada con la mas parecida
    while len(insts) > MAX_INS:
        victim = min(insts, key=lambda i: (len(i.uses), len(i.full)))
        best, bcost = None, None
        for o in insts:
            if o is victim:
                continue
            c = 0
            for u in victim.uses:
                ex = o.expand(len(u))
                c += sum(entry_cost(x, y, res) for x, y in zip(u, ex))
            if bcost is None or c < bcost:
                best, bcost = o, c
        insts.remove(victim)
        best.uses += victim.uses
        for s in order:
            if s["ins"] is victim:
                s["ins"] = best
        loss.add("instrumentos fundidos por pasar de %d" % MAX_INS)
        loss.add("  (coste de aproximacion acumulado de las fusiones, en unidades de volumen/cuarto de semitono)", bcost or 0)
    insts.sort(key=lambda i: -len(i.uses))
    for n, i in enumerate(insts):
        i.num = n
    return insts


# ---------------------------------------------------------------- 4. flujos
def put_dur(out, d):
    if 1 <= d <= 64:
        out.append(0x80 + d - 1)
    else:
        out += [0x6B, d >> 8, d & 255]


def encode_stream(segs, loop_t):
    out = []
    ins = dur = None
    loop_off = None
    for s in segs:
        if s["a"] == loop_t:
            loop_off = len(out)
            ins = dur = None
        d = s["b"] - s["a"]
        if s["ents"] is None:                        # silencio
            if dur != d:
                put_dur(out, d)
                dur = d
            out.append(0x60)
            continue
        if ins != s["ins"].num:
            out.append(0xC0 + s["ins"].num)
            ins = s["ins"].num
        if dur != d:
            put_dur(out, d)
            dur = d
        out.append(s["base"])
    return out, loop_off


def tuning(nt, res, bias):
    """(B, e_n): B = transposicion global en 1/RES de semitono que lleva la tabla de notas del modulo a su afinacion real (la tabla 0 de
    PT3 esta unos 150 centesimas por encima de la = 440); e_n = lo que le falta a cada nota para quedar en B + n*RES."""
    pa = [res * (45 + 12 * math.log2(ZX / (16.0 * nt[n]) / 440.0)) for n in range(96)]
    b = 0
    if bias:
        d = sorted(pa[n] - n * res for n in range(96))
        b = max(-128, min(127, int(round(d[48]))))
    return b, [int(round(pa[n])) - n * res - b if bias else 0 for n in range(96)]


def convert(mod, res, loss, bias=True):
    tl = timeline(mod)
    n = len(tl["regs"])
    p = tl["p"]
    tl["bias"], tl["en"] = tuning(p.nt, res, bias)
    # forma de envolvente vigente en cada cuadro
    shapes, cur = [], 0
    for r in tl["regs"]:
        if r[13] != 0xFF:
            cur = r[13]
        shapes.append(cur)
    chan_segs = []
    for ch in range(3):
        bounds = sorted({0, tl["loop"]} | {t for t in range(n) if tl["ev"][t][ch]})
        bounds = [t for t in bounds if t < n] + [n]
        segs = []
        for a, b in zip(bounds, bounds[1:]):
            base, ents = segment_entries(tl, ch, a, b, res, loss, shapes)
            if all(e == SILENT for e in ents):
                segs.append({"a": a, "b": b, "ents": None})
            else:
                segs.append({"a": a, "b": b, "ents": ents, "base": base})
        chan_segs.append(segs)
    allsegs = [s for cs in chan_segs for s in cs]
    insts = build_instruments(allsegs, res, loss)
    streams, loops = [], []
    for ch in range(3):
        st, lo = encode_stream(chan_segs[ch], tl["loop"])
        streams.append(st)
        loops.append(lo)
    # contenido
    flags = 0
    for i in insts:
        for e in i.full:
            if e[2]:
                flags |= PSG_F_NOISE
            if e[3]:
                flags |= PSG_F_ENV
    # disposicion: cabecera 16, tabla de instrumentos, registros, flujos
    table = 16
    pos = table + 2 * len(insts)
    ioff = []
    recs = b""
    for i in insts:
        ioff.append(pos + len(recs))
        recs += i.record()
    pos += len(recs)
    soff = []
    body = b""
    for ch in range(3):
        soff.append(pos + len(body))
        pre = [0x68, tl["bias"] & 255] if tl["bias"] else []
        st = pre + streams[ch]
        lo = loops[ch] + len(pre) if loops[ch] is not None else len(pre)
        st = st + [0x64, 0, 0]
        target = soff[ch] + lo
        st[-2], st[-1] = target >> 8, target & 255
        body += bytes(st)
    total = pos + len(body)
    if total > 65535:
        raise ValueError("la cancion pasa de 64 KB (%d)" % total)
    hdr = bytearray(b"PSG1" + bytes([1, res, flags, 50]))
    for v in soff + [table]:
        hdr += bytes([v >> 8, v & 255])
    tab = b"".join(bytes([o >> 8, o & 255]) for o in ioff)
    return bytes(hdr) + tab + recs + body, tl, insts, chan_segs


# ---------------------------------------------------------------- informe
def report(mod_name, tl, insts, chan_segs, size, mod_len, res, loss, out):
    p = tl["p"]
    n = len(tl["regs"])
    pr = lambda *a: print(*a, file=out)
    pr("%s: \"%s\" / \"%s\"" % (mod_name, p.text(0), p.text(1)))
    pr("  PT3 %d bytes (version %d, velocidad inicial %d) -> %d bytes; %d cuadros (intro %d + bucle %d, %.1f s a 50 Hz)" % (
        mod_len, p.version, tl["p"].delay, size, n, tl["intro"], tl["body"], n / 50.0))
    if tl["bias"]:
        pr("  afinacion de la tabla del modulo: TRANSP %+d pasos de 1/%d de semitono (%+.0f centesimas)" % (tl["bias"], res, tl["bias"] * 100.0 / res))
    pr("  instrumentos: %d (macro: %d-%d bytes); segmentos: %s" % (
        len(insts), min((len(i.data) for i in insts), default=0), max((len(i.data) for i in insts), default=0),
        "/".join(str(len(c)) for c in chan_segs)))
    pitches = [(s["base"] * res + e[4] + tl["bias"]) for cs in chan_segs for s in cs if s["ents"] for e in s["ents"] if e != SILENT and e[1]]
    if pitches:
        pr("  altura usada: %d..%d (nota %d..%d)" % (min(pitches), max(pitches), min(pitches) // res, max(pitches) // res))
        for clk in (750000, 2000000, 2500000):
            low = sum(1 for x in pitches if clk / (16 * 440.0 * 2 ** ((x / res - 45) / 12)) > 4095)
            high = sum(1 for x in pitches if clk / (16 * 440.0 * 2 ** ((x / res - 45) / 12)) < 1)
            if low or high:
                pr("  AVISO %.2f MHz: %d entradas con tono grave recortado (>4095), %d demasiado agudas" % (clk / 1e6, low, high))
    for k, v in sorted(loss.c.items()):
        pr("  perdida: %s (x%d)" % (k, v))


# ---------------------------------------------------------------- verificacion con el player en C
def verify(binfile, tl, res, clock, out):
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.dirname(here)
    exe = os.path.join(tempfile.mkdtemp(), "psg_test")
    cmd = ["cc", "-std=c89", "-w", "-O1", "-DPSG_RES=%d" % res, os.path.join(root, "tests", "psg_test.c"),
           os.path.join(root, "src", "psg_play.c"), os.path.join(root, "src", "psg_board.c"), "-I" + os.path.join(root, "include"), "-o", exe, "-lm"]
    subprocess.run(cmd, check=True)
    n, loop = len(tl["regs"]), tl["loop"]
    total = n + (n - loop)
    txt = subprocess.run([exe, binfile, str(total), str(clock), "1"], capture_output=True, text=True, check=True).stdout
    state = [0] * 14
    per_tick = [None] * total
    cur = -1
    for line in txt.splitlines():
        t, r, v = (int(x) for x in line.split())
        while cur < t:
            if cur >= 0:
                per_tick[cur] = list(state)
            cur += 1
        state[r] = v
    for t in range(max(cur, 0), total):
        per_tick[t] = list(state)
    ref = tl["regs"]
    stats = {"ticks": 0, "aud_mis": 0, "cents": [], "vol": [], "noise_mis": 0, "env_mis": 0}
    for t in range(total):
        pt = ref[t] if t < n else ref[loop + (t - n)]
        ou = per_tick[t]
        for ch in range(3):
            stats["ticks"] += 1
            pa, oa = pt[8 + ch], ou[8 + ch]
            p_aud = (pa & 15) > 0 or (pa & 16)
            o_aud = (oa & 15) > 0 or (oa & 16)
            if bool(p_aud) != bool(o_aud):
                stats["aud_mis"] += 1
                continue
            if not p_aud:
                continue
            if bool(pa & 16) != bool(oa & 16):
                stats["env_mis"] += 1
            elif not pa & 16:
                stats["vol"].append(abs((pa & 15) - (oa & 15)))
            p_tone = not (pt[7] >> ch) & 1
            o_tone = not (ou[7] >> ch) & 1
            p_noise = not (pt[7] >> (3 + ch)) & 1
            o_noise = not (ou[7] >> (3 + ch)) & 1
            if p_noise != o_noise:
                stats["noise_mis"] += 1
            if p_tone and o_tone:
                tp = max(1, (pt[2 * ch] | (pt[2 * ch + 1] << 8)) & 0xFFF)
                to = max(1, (ou[2 * ch] | (ou[2 * ch + 1] << 8)) & 0xFFF)
                stats["cents"].append(abs(1200 * math.log2((tp / pt3play.ZX_CLOCK) / (to / clock))))
    c, v = stats["cents"], stats["vol"]
    pr = lambda *a: print(*a, file=out)
    pr("  verificacion (player C a %.2f MHz, %d ticks, 2a pasada del bucle incluida):" % (clock / 1e6, total))
    pr("    canal-ticks %d; sonando en uno y no en el otro: %d (%.2f%%); tono/ruido distinto: %d; envolvente distinta: %d" % (
        stats["ticks"], stats["aud_mis"], 100.0 * stats["aud_mis"] / stats["ticks"], stats["noise_mis"], stats["env_mis"]))
    if c:
        c.sort()
        pr("    tono: error medio %.1f centesimas, mediana %.1f, p95 %.1f, max %.1f; dentro de 25 c: %.1f%%" % (
            sum(c) / len(c), c[len(c) // 2], c[int(len(c) * 0.95)], c[-1], 100.0 * sum(1 for x in c if x <= 25) / len(c)))
    if v:
        pr("    volumen: error medio %.2f, distinto en %.1f%% de los cuadros" % (sum(v) / len(v), 100.0 * sum(1 for x in v if x) / len(v)))
    return stats


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("pt3")
    ap.add_argument("out")
    ap.add_argument("--res", type=int, default=4, choices=(1, 2, 4, 8))
    ap.add_argument("--verify", action="store_true", help="compara el player en C con la traza de PT3")
    ap.add_argument("--clock", type=int, default=750000, help="reloj de la verificacion (Hz)")
    ap.add_argument("--no-bias", action="store_true", help="no reproducir la afinacion de la tabla del modulo (queda la = 440 en la nota 45)")
    ap.add_argument("--quiet", action="store_true")
    a = ap.parse_args()
    mod = open(a.pt3, "rb").read()
    loss = Loss()
    try:
        data, tl, insts, segs = convert(mod, a.res, loss, not a.no_bias)
    except (pt3play.Pt3Error, ValueError) as e:
        sys.exit("%s: %s" % (a.pt3, e))
    open(a.out, "wb").write(data)
    if not a.quiet:
        report(os.path.basename(a.pt3), tl, insts, segs, len(data), len(mod), a.res, loss, sys.stderr)
        if a.verify:
            verify(a.out, tl, a.res, a.clock, sys.stderr)


if __name__ == "__main__":
    main()
