#!/usr/bin/env python3
"""datos2ql3d.py - convierte los modelos decodificados de la demo (reference/demo/models_decoded.txt)
al formato de ql3d y genera un .h con los modelos y la tabla de patrones original.

Uso: datos2ql3d.py [models_decoded.txt] [harness/../demo_3d_engine.asm] [salida.h]

- Vertices 1-based -> 0-based; coordenadas originales (enteros pequenos) con shift 0.
- clase 40..79 = cara dependiente, >=80 = doble cara; color = clase mod 40 (ya decodificado en el txt).
- Las caras de 2 puntos (lineas: antenas, laseres, aristas de ala) se conservan: ql3d las dibuja como lineas de color solido
  (colour & 7), sin orientacion, y pueden ser dependientes de la cara anterior.
- Orientacion: cada modelo se prueba con las 8 combinaciones de signo de ejes (x,y,z) y los dos sentidos de giro;
  se queda la que deja mas caras apuntando fuera del centroide (el original usa otros ejes/sentido).
- Patrones: se vuelcan las 40 entradas de la tabla 'patterns' del motor original (2 words por color).
"""
import re, sys, os, itertools
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from qlmodel import Model

HERE = os.path.dirname(os.path.abspath(__file__))
REF = os.path.join(HERE, '..', 'reference', 'demo')
txt = sys.argv[1] if len(sys.argv) > 1 else os.path.join(REF, 'models_decoded.txt')
asm = sys.argv[2] if len(sys.argv) > 2 else os.path.join(REF, 'demo_3d_engine.asm')
out = sys.argv[3] if len(sys.argv) > 3 else os.path.join(HERE, '..', 'examples', 'ships.h')

def parse(path):
    models = []
    for blk in re.split(r'\n(?=\[\d\d\])', open(path, encoding='utf-8').read())[1:]:
        head = blk.split('\n')[0]
        name = re.match(r'\[(\d+)\] (.+?)\s+@', head).group(2)
        verts = [tuple(map(int, m)) for m in re.findall(r'\d+:\((-?\d+),(-?\d+),(-?\d+)\)', blk)]
        faces = []
        for m in re.finditer(r'f: clase=\s*(\d+)\((.)\) color=\s*(\d+) alt=(\S+) pts=\[([^\]]*)\]', blk):
            faces.append((int(m.group(1)), int(m.group(3)), None if m.group(4) == '-' else int(m.group(4)),
                          [int(x) - 1 for x in m.group(5).split(',')]))
        models.append((name, verts, faces))
    return models

def normal(v, idx):
    p = [v[i] for i in idx[:3]]
    a = [p[1][i] - p[0][i] for i in range(3)]
    b = [p[2][i] - p[0][i] for i in range(3)]
    return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0])

def outward_score(verts, faces):
    c = [sum(v[i] for v in verts) / len(verts) for i in range(3)]
    s = 0
    for cl, col, alt, idx in faces:
        if len(idx) < 3 or cl >= 80: continue
        n = normal(verts, idx)
        fc = [sum(verts[i][j] for i in idx) / len(idx) for j in range(3)]
        d = sum(n[j] * (fc[j] - c[j]) for j in range(3))
        s += (d > 0) - (d < 0)
    return s

def build(name, verts, faces):
    best = None
    for sg in itertools.product((1, -1), repeat=3):
        for rev in (False, True):
            v = [(x*sg[0], y*sg[1], z*sg[2]) for x, y, z in verts]
            flip = (sg[0]*sg[1]*sg[2] < 0) ^ rev        # un eje invertido (espejo) invierte tambien el giro
            f = [(cl, col, alt, idx[::-1] if flip else idx) for cl, col, alt, idx in faces]
            sc = outward_score(v, f)
            key = (sc, sg == (1, 1, 1), not rev)
            if best is None or key > best[0]: best = (key, v, f, sg, rev)
    (sc, _, _), v, f, sg, rev = best
    m = Model(shift=0)
    for x, y, z in v: m.vert(x, y, z)
    kept = 0
    for cl, col, alt, idx in f:
        dep = 40 <= cl < 80
        m.face(idx, col, two_sided=cl >= 80, dependent=dep, alt=alt)     # n = 2: linea (color col & 7), sin orientacion
        kept += 1
    return m, sc, sg, rev, kept

def cname(n):
    return 'ship_' + re.sub(r'[^a-z0-9]+', '_', n.lower()).strip('_')

def patterns(path):
    """Las 40 primeras entradas de 'patterns' (2 words cada una) del motor original."""
    words = []
    on = False
    for line in open(path, encoding='utf-8'):
        if line.startswith('patterns:'): on = True; continue
        if on:
            m = re.search(r'dc\.w\s+(.*)$', line)
            if m: words += [int(w.lstrip('$'), 16) for w in m.group(1).split()]
            if len(words) >= 80: break
    return [(words[2*i], words[2*i+1]) for i in range(40)]

def main():
    L = ['/* GENERADO por tools/datos2ql3d.py desde la demo (reference/demo). No editar. */', '']
    names = []
    for name, verts, faces in parse(txt):
        m, sc, sg, rev, kept = build(name, verts, faces)
        data = m.build()
        c = cname(name)
        L.append('/* %s: %d vertices, %d caras (%d en el original), orientacion x%+d y%+d z%+d%s, acierto %d */' %
                 (name, len(m.v), kept, len(faces), sg[0], sg[1], sg[2], ' (giro invertido)' if rev else '', sc))
        L.append(m.to_c(c))
        names.append((c, name, len(data)))
        print('%-26s v=%2d f=%2d/%2d bytes=%3d signos=%s rev=%s outward=%d' % (name, len(m.v), kept, len(faces), len(data), sg, rev, sc))
    L.append('typedef struct { const unsigned char *m; const char *name; } ship_entry;')
    L.append('#define NSHIPS %d' % len(names))
    L.append('static const ship_entry ships[NSHIPS] = {')
    for c, n, _ in names: L.append('    { %s, "%s" },' % (c, n))
    L.append('};')
    L.append('')
    L.append('/* Tabla de patrones del motor original: 40 colores, (palabra par, palabra impar) */')
    L.append('static const unsigned short ship_pat[40][2] = {')
    for e, o in patterns(asm): L.append('    { 0x%04x, 0x%04x },' % (e, o))
    L.append('};')
    open(out, 'w').write('\n'.join(L) + '\n')
    print('escrito', out)

main()
