import os
path = os.path.join(os.environ.get('RUNDIR', 'build/run'), 'perfil.txt')
m = {}
for l in open(path):
    p = l.split()
    if p and p[0] == 'MARK': m[int(p[1])] = int(p[2])
names = ['mat_euler', 'mat_mul', 'clear 128x128 (8 KB)', 'clear 40x40 px', 'blit 128x128 (8 KB)', 'blit 40x40 px', 'prepare (Cobra)',
         'xform Cobra (27 vertices)', 'linea ~95 px diagonal', 'linea 95 px horizontal', 'triangulo 20x20', 'triangulo ~100 filas',
         'cuadrilatero 30x30', 'mat_vec', 'begin+end (vacio)', 'cadena rot*+mul (= euler)']
for i, n in enumerate(names):
    c = (m[11 + 2*i] - m[10 + 2*i]) // 16
    print('%-28s %8d ciclos  %7.2f ms' % (n, c, c / 7500.0))
