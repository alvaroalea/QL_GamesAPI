#!/usr/bin/env python3
"""extract_fonts.py -- extrae las fuentes de QL_Elite, QL_XCom, QL_SCUMM y QL_FS y las convierte a QLF1.

Genera: fonts/<nombre>.qlf, src/fonts/qtf_<nombre>.c (+ include/qltext_fonts.h) y fonts/specimen.png.
Uso: python3 tools/extract_fonts.py [directorio_con_los_proyectos]   (por omision ..)
Las fuentes son datos ya extraidos por esos proyectos: no se necesita nada de /usr/share/fonts.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(__file__))
import qlf
from qlf import Glyph

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "..", "..")
SRC = os.path.abspath(SRC)


def hexlist(text):
    return [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]+)", text)]


def rows8(v, rb=2):
    return v << (8 * rb - 8)


def font_elite8():
    t = open(os.path.join(SRC, "QL_Elite/src/font.h")).read()
    g = {}
    for i, m in enumerate(re.finditer(r"\{((?:0x[0-9A-Fa-f]{2},?){8})\}", t)):
        r = hexlist(m.group(1))
        g[32 + i] = Glyph(8, [rows8(v) for v in r], 8)
    assert len(g) == 96
    return qlf.build(g, 8, 2, 32, 96, 7, 8, qlf.F_FIXED8, ord("?"))


def font_fs5x7():
    t = open(os.path.join(SRC, "QL_FS/src/tables.c")).read()
    body = t[t.index("font5x7[64*7]"):]
    body = body[:body.index("};")]
    vals = hexlist(re.sub(r"/\*.*?\*/", "", body))
    assert len(vals) == 64 * 7
    g = {}
    for i in range(64):
        g[32 + i] = Glyph(6, [rows8((v & 31) << 3) for v in vals[7 * i:7 * i + 7]], 5)
    return qlf.build(g, 7, 2, 32, 64, 7, 8, qlf.F_FOLDUP, ord("?"))


def xcom_arrays():
    t = open(os.path.join(SRC, "QL_XCom/src/xc_font.c")).read()
    t = re.sub(r"/\*.*?\*/", "", t)
    def arr(name):
        m = re.search(name + r"\[[^\]]*\](?:\[[^\]]*\])?\s*=\s*\{(.*?)\};", t, re.S)
        return [int(x, 0) for x in re.findall(r"-?0x[0-9A-Fa-f]+|-?\d+", m.group(1))]
    return arr("font_sm"), arr("font_lg_adv"), arr("font_lg_xoff"), arr("font_lg_w"), arr("font_lg_rows")


def font_xcom():
    sm, adv, xoff, w, rows = xcom_arrays()
    assert len(sm) == 95 * 9 and len(rows) == 95 * 11
    gs, gl = {}, {}
    for i in range(95):
        gs[32 + i] = Glyph(6, [rows8(v) for v in sm[9 * i:9 * i + 9]], 6)
        sx = xoff[i] - (256 if xoff[i] > 127 else 0)
        gl[32 + i] = Glyph(adv[i], rows[11 * i:11 * i + 11], w[i], sx)
    return (qlf.build(gs, 9, 2, 32, 95, 7, 9, 0, ord("?")),
            qlf.build(gl, 11, 2, 32, 95, 9, 12, qlf.F_PROP, ord("?")))


def scumm(name, nrows, mode4=False):
    d = open(os.path.join(SRC, "QL_SCUMM/fonts", name), "rb").read()
    rec = 32 if mode4 else 16
    g = {}
    for c in range(256):
        r = d[c * rec:(c + 1) * rec]
        adv = r[0]
        if mode4:
            rows = [(r[1 + 2 * y] << 8) | r[2 + 2 * y] for y in range(nrows)]
            adv, w = adv * 2, 16
        else:
            rows = [rows8(r[1 + y]) for y in range(nrows)]
            w = 8
        if adv == 0 and not any(rows):
            continue
        g[c] = Glyph(adv, rows, min(w, adv) if adv else w)
    return g


def ascent_of(g, h):
    r = g[ord("A")].rows
    last = max(i for i, v in enumerate(r) if v)
    return last + 1


def font_scumm():
    out = {}
    for tag, fn, nr, fixed in (("v2", "font_v2", 8, True), ("v3", "font_v3", 9, False), ("v5", "font_v5", 9, False)):
        for m4 in (False, True):
            g = scumm(fn + ("_4c.bin" if m4 else ".bin"), nr, m4)
            fl = (0 if fixed else qlf.F_PROP) | (qlf.F_MODE4 if m4 else 0)
            out["scumm_%s%s" % (tag, "_4c" if m4 else "")] = qlf.build(g, nr, 2, 0, 256, ascent_of(g, nr), nr + 1, fl, 0)
    return out


def font_scumm_big():
    out = {}
    for m4 in (False, True):
        d = open(os.path.join(SRC, "QL_SCUMM/fonts", "font_v5big_4c.bin" if m4 else "font_v5big.bin"), "rb").read()
        rec = 176 if m4 else 96
        rb = 4 if m4 else 2
        fill, outl = {}, {}
        for c in range(32, 256):
            r = d[c * rec:(c + 1) * rec]
            adv, h = r[0], r[1]
            if h == 0:
                continue
            if m4:
                adv *= 2
                fr = [int.from_bytes(r[4 + 8 * y:8 + 8 * y], "big") for y in range(20)]
                orr = [int.from_bytes(r[8 + 8 * y:12 + 8 * y], "big") for y in range(20)]
            else:
                fr = [int.from_bytes(r[4 + 4 * y:6 + 4 * y], "big") for y in range(20)]
                orr = [int.from_bytes(r[6 + 4 * y:8 + 4 * y], "big") for y in range(20)]
            w = 32 if m4 else 16
            fill[c] = Glyph(adv, fr, w)
            outl[c] = Glyph(adv, orr, w)
        under = qlf.build(outl, 20, rb, 0, 256, 16, 20, qlf.F_MODE4 if m4 else 0, 0)
        out["scumm_big%s" % ("_4c" if m4 else "")] = qlf.build(
            fill, 20, rb, 0, 256, 16, 20, qlf.F_PROP | (qlf.F_MODE4 if m4 else 0), 0, under)
    return out


def main():
    fonts = {}
    fonts["elite8"] = font_elite8()
    fonts["fs5x7"] = font_fs5x7()
    fonts["xcom_s"], fonts["xcom_l"] = font_xcom()
    fonts.update(font_scumm())
    fonts.update(font_scumm_big())
    os.makedirs(os.path.join(ROOT, "fonts"), exist_ok=True)
    os.makedirs(os.path.join(ROOT, "src/fonts"), exist_ok=True)
    hdr = ["/* AUTOGENERADO por tools/extract_fonts.py -- no editar. Bloques QLF1 (ver doc/font-format.md). */",
           "#ifndef QLTEXT_FONTS_H", "#define QLTEXT_FONTS_H", ""]
    for n, b in sorted(fonts.items()):
        open(os.path.join(ROOT, "fonts", n + ".qlf"), "wb").write(b)
        lines = ["/* AUTOGENERADO por tools/extract_fonts.py -- fuente %s (%d bytes) */" % (n, len(b)),
                 '#include "qltext_fonts.h"', "const unsigned char qtf_%s[%d] = {" % (n, len(b))]
        for i in range(0, len(b), 24):
            lines.append("  " + ",".join(str(x) for x in b[i:i + 24]) + ",")
        lines.append("};")
        open(os.path.join(ROOT, "src/fonts/qtf_%s.c" % n), "w").write("\n".join(lines) + "\n")
        hdr.append("extern const unsigned char qtf_%s[%d];" % (n, len(b)))
        print("%-16s %6d bytes" % (n, len(b)))
    hdr += ["", "#endif", ""]
    open(os.path.join(ROOT, "include/qltext_fonts.h"), "w").write("\n".join(hdr))


main()
