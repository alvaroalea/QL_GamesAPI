#!/usr/bin/env python3
"""Culling: las caras dibujadas deben coincidir con el calculo en coma flotante (tolerancia: caras casi de canto)."""
import sys, os, math, random, ctypes as C
sys.path.insert(0,os.path.dirname(__file__)); sys.path.insert(0,os.path.join(os.path.dirname(__file__),'..','tools'))
from qlhost import *
import qlmodel
scr=Screen()
lib.ql3d_init(scr.b0,scr.b1,48,31,160,128); lib.ql3d_set_projection(110,192); lib.ql3d_set_znear(64)
random.seed(1); wrong=0; total=0; worst=0.0
for name in ('cube','octa','pyramid','prism','ship'):
    m=qlmodel.PRIMS[name]()
    if len(m.f)>7: continue
    for i,f in enumerate(m.f): m.f[i]=(f[0],1+i,f[2],f[3],f[4])      # un color solido por cara
    data=m.build(); buf=C.create_string_buffer(data,len(data))
    for t in range(60):
        pitch,yaw,roll=[random.randrange(256) for _ in range(3)]
        px,py,pz=random.randrange(-30,30),random.randrange(-20,20),random.randrange(140,400)
        rot=mat_euler(pitch,yaw,roll)
        lib.ql3d_begin(0); lib.ql3d_draw(buf,rot,px,py,pz); lib.ql3d_end()
        b=C.create_string_buffer(C.string_at(S.base-(31*128+24),32768),32768)
        img=pixel_colours(b,48,31,160,128); seen=set(c for r in img for c in r)-{0}
        R=[[rot[3*i+j]/16384.0 for j in range(3)] for i in range(3)]
        for k,(idx,col,two,dep,alt) in enumerate(m.f):
            p=[m.v[i] for i in idx[:3]]
            a=[p[1][i]-p[0][i] for i in range(3)]; bb=[p[2][i]-p[0][i] for i in range(3)]
            nrm=(a[1]*bb[2]-a[2]*bb[1], a[2]*bb[0]-a[0]*bb[2], a[0]*bb[1]-a[1]*bb[0])
            fc=[sum(m.v[i][j] for i in idx)/len(idx) for j in range(3)]
            nv=[sum(R[i][j]*nrm[j] for j in range(3)) for i in range(3)]
            cv=[sum(R[i][j]*fc[j] for j in range(3))+[px,py,pz][i] for i in range(3)]
            d=sum(nv[i]*cv[i] for i in range(3))/(math.sqrt(sum(x*x for x in nv))*math.sqrt(sum(x*x for x in cv)))
            total+=1
            if col in seen and d>=0:      # dibujada aunque deberia estar oculta
                worst=max(worst,d)
                if d>0.1: wrong+=1
print("caras evaluadas:",total,"| errores de culling con coseno>0.1:",wrong,"| peor coseno:",round(worst,3))
sys.exit(1 if wrong else 0)
