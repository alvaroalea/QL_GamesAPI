#!/usr/bin/env python3
"""Decodifica los volcados de dbg.h: grupos de nibbles entre separadores. Uso: dbg.py [perfil.txt]"""
import sys
p = sys.argv[1] if len(sys.argv) > 1 else '/home/alvaro/src/QL_QGL/ql3d/qltest/build/run/perfil.txt'
v = [int(l.split()[1]) for l in open(p) if l.startswith('MARK')]
cur = []; out = []
for x in v:
    if 240 <= x < 250 or x == 255:
        if cur: out.append((x, cur)); cur = []
        if x == 255: break
        out.append((x, None))
    else: cur.append(x)
line = []
for sep, vals in out:
    if vals is None: print(' '.join(line)); line = []; print('--- sep %d' % (sep - 240)); continue
    nums = [((vals[i]*16+vals[i+1])*16+vals[i+2])*16+vals[i+3] for i in range(0, len(vals) - 3, 4)]
    line += ['%04x' % n for n in nums]
if line: print(' '.join(line))
