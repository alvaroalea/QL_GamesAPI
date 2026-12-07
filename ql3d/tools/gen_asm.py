#!/usr/bin/env python3
"""Genera asm/ql3d_asm.s concatenando asm/src/*.s (en orden) y expandiendo los marcadores:
   @@PATDEF@@   tabla de patrones por defecto (128 longs): 0..7 solidos, 8..35 mezclas 50% de pares a<b
"""
import glob, os, re, sys
here = os.path.dirname(os.path.abspath(__file__))
root = os.path.join(here, '..')

def pixels(c0, c1, c2, c3):
    hi = lo = 0
    for p, c in enumerate((c0, c1, c2, c3)):
        if c & 4: hi |= 1 << (7 - 2 * p)
        if c & 2: lo |= 1 << (7 - 2 * p)
        if c & 1: lo |= 1 << (6 - 2 * p)
    return (hi << 8) | lo

def patdef():
    pat = [(0, 0)] * 64
    for a in range(8):
        w = pixels(a, a, a, a); pat[a] = (w, w)
    i = 8
    for a in range(7):
        for b in range(a + 1, 8):
            pat[i] = (pixels(a, b, a, b), pixels(b, a, b, a)); i += 1
    L = ['\t.align\t2', 'pat_def_tab:']
    for e, o in pat:
        L.append('\tdc.w\t$%04x,$%04x,$%04x,$%04x' % (e, e, o, o))
    return '\n'.join(L)

CLIPCODE = '''!   recorte horizontal: l>=W o r<0 -> fila fuera ; l<0 -> 0 ; r>=W -> W-1
	cmp.w	_ql3d_s+S_W,d5
	bge	%P%_adv
	tst.w	d6
	bmi	%P%_adv
	tst.w	d5
	bpl.b	%P%_c1
	moveq	#0,d5
%P%_c1:	move.w	_ql3d_s+S_W,d2
	cmp.w	d2,d6
	blt.b	%P%_c2
	move.w	d2,d6
	subq.w	#1,d6
%P%_c2:	movea.w	#1,a4'''

def xtab():
    L = []
    for x in range(256):
        o = (x >> 2) * 2
        L.append('\tdc.w\t$%04x,$%04x,$%04x,$%04x' % ((0xffff, 0x3f3f, 0x0f0f, 0x0303)[x & 3], o, (0xc0c0, 0xf0f0, 0xfcfc, 0xffff)[x & 3], o))
    return '\n'.join(L)

def expand(tmpl):
    """Plantillas .s.in: se expanden dos veces: sf (sin recorte) y sc (con recorte)."""
    out = []
    for pre, clip, desc in (('sf', '', 'sin recorte horizontal'), ('sc', CLIPCODE, 'con recorte horizontal')):
        out.append(tmpl.replace('@@CLIPCODE@@', clip).replace('%P%', pre).replace('%V%', desc))
    return '\n'.join(out)

parts = sorted(glob.glob(os.path.join(root, 'asm', 'src', '*.s')) + glob.glob(os.path.join(root, 'asm', 'src', '*.s.in')))
parts.sort(key=lambda p: os.path.basename(p))
out = []
for p in parts:
    t = open(p).read()
    out.append(expand(t) if p.endswith('.in') else t)
text = '\n'.join(out).replace('@@PATDEF@@', patdef()).replace('@@XTAB@@', xtab()).replace('@@UNROLL@@', '\n'.join(['\tmove.l\td4,(a1)+'] * 32))
if '--profile' in sys.argv:
    # perfil: exporta como globales las rutinas internas (etiquetas de columna 0 que no son locales de una rutina) para el mapa de enlace
    names = ['clear_core', 'blit_core', 'sincos', 'rc14', 'plot_core', 'span_sf', 'span_sc', 'slope_calc', 'slope_k', 'tri_core',
             'poly_core', 'edge_next', 'line_core', 'oc_a', 'oc_b', 'clamp14', 'prep_body']
    text = text.replace('\t.sect\t.text\n', '\t.sect\t.text\n' + ''.join('\t.globl\t%s\n' % n for n in names), 1)
    out = os.path.join(root, 'asm', 'ql3d_asm_prof.s')
else:
    out = os.path.join(root, 'asm', 'ql3d_asm.s')
open(out, 'w').write(text)
print('%s generado (%d partes, %d lineas)' % (os.path.relpath(out, root), len(parts), text.count('\n')))
