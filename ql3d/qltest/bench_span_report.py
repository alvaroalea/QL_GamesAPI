import sys, os
ws = [1, 2, 4, 6, 8, 12, 16, 24, 32, 48, 64, 100]
path = os.path.join(os.environ.get('RUNDIR', 'build/run'), 'perfil.txt')
m = {}
for l in open(path):
    p = l.split()
    if p and p[0] == 'MARK': m[int(p[1])] = int(p[2])
print('ancho(px)  ciclos/fila')
for k, w in enumerate(ws):
    a = m[11 + 2*k] - m[10 + 2*k]; b = m[41 + 2*k] - m[40 + 2*k]
    print('%8d  %8.0f' % (w, (b - a) / (4.0 * 32)))
