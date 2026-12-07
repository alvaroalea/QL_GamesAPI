#!/usr/bin/env python3
"""Informe de bench.c: ciclos y ms por fotograma de cada modelo. Uso: bench_report.py [perfil.txt] [nombres...]"""
import sys, re
sys.path.insert(0, '../examples')
import os
path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.environ.get('RUNDIR', '../qltest/build/run'), 'perfil.txt')
FR = 16
names = ['PIRAMIDE', 'CUBO', 'OCTAEDRO', 'NAVE SIMPLE', 'PRISMA 8']
txt = open('../examples/ships.h').read()
names += re.findall(r'\{ ship_\w+, "([^"]+)" \}', txt)
marks = {}
for l in open(path):
    p = l.split()
    if p and p[0] == 'MARK': marks[int(p[1])] = int(p[2])
tot = 0
for i, n in enumerate(names):
    a, b = marks.get(10 + 2 * i), marks.get(11 + 2 * i)
    if a is None or b is None: continue
    c = (b - a) // FR; tot += c
    print('%-24s %9d ciclos/fot  %6.1f ms' % (n, c, c / 7500.0))
print('%-24s %9d ciclos/fot  %6.1f ms  (media de %d modelos)' % ('TOTAL medio', tot // len(names), tot / len(names) / 7500.0, len(names)))
