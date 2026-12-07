#!/usr/bin/env python3
"""Un solo buffer + filas sucias: tras varios frames la imagen debe ser identica a dibujar desde cero."""
import sys, os, ctypes as C
sys.path.insert(0,os.path.dirname(__file__)); sys.path.insert(0,os.path.join(os.path.dirname(__file__),'..','tools'))
from qlhost import *
import qlmodel, random
def render(buf,seq,full):
    lib.ql3d_init(buf,None,48,31,160,128); lib.ql3d_set_projection(110,192); lib.ql3d_set_znear(64)
    for (p,y,r,px,py,pz) in seq:
        lib.ql3d_begin(0)
        lib.ql3d_draw(mdl,mat_euler(p,y,r),px,py,pz)
        lib.ql3d_end()
        if full: ctypes_memset(buf)   # no se usa: ver abajo
m=qlmodel.ship(); data=m.build(); mdl=C.create_string_buffer(data,len(data))
random.seed(7)
seq=[(random.randrange(256),random.randrange(256),random.randrange(256),random.randrange(-40,40),random.randrange(-30,30),random.randrange(150,400)) for _ in range(12)]
# A: secuencia completa en un buffer (filas sucias)
bufA=C.create_string_buffer(32768)
lib.ql3d_init(bufA,None,48,31,160,128); lib.ql3d_set_projection(110,192); lib.ql3d_set_znear(64)
for (p,y,r,px,py,pz) in seq:
    lib.ql3d_begin(0); lib.ql3d_draw(mdl,mat_euler(p,y,r),px,py,pz); lib.ql3d_end()
# B: solo el ultimo frame sobre buffer virgen
bufB=C.create_string_buffer(32768)
lib.ql3d_init(bufB,None,48,31,160,128); lib.ql3d_set_projection(110,192); lib.ql3d_set_znear(64)
p,y,r,px,py,pz=seq[-1]
lib.ql3d_begin(0); lib.ql3d_draw(mdl,mat_euler(p,y,r),px,py,pz); lib.ql3d_end()
ok = C.string_at(bufA,32768)==C.string_at(bufB,32768)
print("filas sucias (1 buffer):","OK" if ok else "FALLO")
sys.exit(0 if ok else 1)
