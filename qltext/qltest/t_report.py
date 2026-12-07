#!/usr/bin/env python3
"""Informe de t_asm.c: lee las marcas del sQLux. Uso: t_report.py [perfil.txt]  (sale con 1 si hay fallos o no termino)"""
import sys
import os
path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.environ.get('RUNDIR', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'build/run')), 'perfil.txt')
names = {0: 'estructuras', 1: 'layout', 2: 'operaciones (C=asm)', 3: 'celdas'}
v = []
for l in open(path):
    p = l.split()
    if p and p[0] == 'MARK': v.append(int(p[1]))
if 250 not in v: print('no hay resultados'); sys.exit(1)
v = v[v.index(250) + 1:]
bad = 0; i = 0; done = 255 in v
while i + 8 < len(v) and v[i] != 255:
    t = v[i]; f = ((v[i+1] * 16 + v[i+2]) * 16 + v[i+3]) * 16 + v[i+4]; ff = ((v[i+5] * 16 + v[i+6]) * 16 + v[i+7]) * 16 + v[i+8]
    print('%-22s %s' % (names.get(t, 'test %d' % t), 'OK' if f == 0 else 'FALLOS: %d (primer caso %d)' % (f, ff - 1)))
    bad += f; i += 9
if not done: print('NO TERMINO (cuelgue o error)'); bad += 1
sys.exit(1 if bad else 0)
