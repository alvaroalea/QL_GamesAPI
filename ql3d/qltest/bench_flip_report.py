import os, re
FR = 16
txt = open('../examples/ships.h').read()
names = ['PIRAMIDE', 'CUBO', 'OCTAEDRO', 'NAVE SIMPLE', 'PRISMA 8'] + re.findall(r'\{ ship_\w+, "([^"]+)" \}', txt)
m = {}
for l in open(os.path.join(os.environ.get('RUNDIR', 'build/run'), 'perfil.txt')):
    p = l.split()
    if p and p[0] == 'MARK': m[int(p[1])] = int(p[2])
ta = tb = n = 0
print('%-24s %10s %10s %7s' % ('modelo', 'A buf+blit', 'B directo', 'B/A'))
for i, nm in enumerate(names):
    try: a = (m[11+4*i]-m[10+4*i]) // FR; b = (m[13+4*i]-m[12+4*i]) // FR
    except KeyError: continue
    ta += a; tb += b; n += 1
    print('%-24s %10d %10d %6.2f' % (nm, a, b, b / a))
print('%-24s %10d %10d %6.2f   (%d modelos)' % ('MEDIA', ta // n, tb // n, tb / ta, n))
