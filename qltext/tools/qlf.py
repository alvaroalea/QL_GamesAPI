"""qlf.py -- construye bloques de fuente QLF1 (ver doc/font-format.md).

Cabecera (16 bytes, big-endian): 'QLF1', flags, rowbytes, height, ascent, first, count(0=256), line, defglyph, u16 under, u16 0.
Luego u16 off[count] (desplazamiento desde el inicio del bloque, 0 = glifo ausente) y los registros:
  u8 avance, s8 xoff, u8 ancho, u8 0, filas[height] de rowbytes bytes (2 o 4; bit mas alto = columna izquierda).
"""
import struct

F_PROP, F_FOLDUP, F_MODE4, F_FIXED8 = 1, 2, 4, 8


class Glyph:
    def __init__(self, adv, rows, w=None, xoff=0):
        self.adv, self.rows, self.xoff = adv, rows, xoff   # rows: lista de ints con el bit izquierdo en el bit (8*rb-1)
        self.w = w if w is not None else adv


def build(glyphs, height, rowbytes, first, count, ascent, line, flags=0, defglyph=0, under=None):
    """glyphs: dict codigo -> Glyph (los que faltan quedan ausentes). under: bloque QLF1 ya construido (plano de contorno)."""
    assert rowbytes in (2, 4)
    cnt = count & 0xFF if count == 256 else count
    hdr_len = 16 + 2 * count
    body = bytearray()
    offs = [0] * count
    base = hdr_len
    for c in range(first, first + count):
        g = glyphs.get(c)
        if g is None:
            continue
        assert len(g.rows) == height, (c, len(g.rows), height)
        rec = bytes([g.adv & 255, g.xoff & 255, (g.w if any(g.rows) else 0) & 255, 0])
        for r in g.rows:
            rec += r.to_bytes(rowbytes, "big")
        offs[c - first] = base + len(body)
        body += rec
    blob = bytearray(hdr_len) + body
    if len(blob) & 1:
        blob += b"\0"
    under_off = 0
    if under is not None:
        under_off = len(blob)
        blob += under
        if len(blob) & 1:
            blob += b"\0"
    blob += b"\0" * 4                                    # el ensamblador lee filas de 32 bits: margen tras la ultima
    blob[0:16] = b"QLF1" + struct.pack(">BBBBBBBBHH", flags, rowbytes, height, ascent, first, cnt, line, defglyph, under_off, 0)
    for i, o in enumerate(offs):
        struct.pack_into(">H", blob, 16 + 2 * i, o)
    assert len(blob) < 65536
    return bytes(blob)


def is_fixed8(glyphs):
    return all(g.adv == 8 and g.xoff == 0 and g.w <= 8 for g in glyphs.values())
