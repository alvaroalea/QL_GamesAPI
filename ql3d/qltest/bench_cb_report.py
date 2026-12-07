import os
ws = [5, 10, 16, 24, 32, 33, 48, 64]
m = {}
for l in open(os.path.join(os.environ.get('RUNDIR', 'build/run'), 'perfil.txt')):
    p = l.split()
    if p and p[0] == 'MARK': m[int(p[1])] = int(p[2])
print('palabras  bytes/fila  blit/fila  c/byte   clear/fila  c/byte')
for k, w in enumerate(ws):
    b = (m[11+2*k]-m[10+2*k]) / 8.0 / 128; c = (m[51+2*k]-m[50+2*k]) / 8.0 / 128
    print('%6d %9d %11.0f %7.2f %11.0f %7.2f' % (w, 2*w, b, b/(2*w), c, c/(2*w)))
