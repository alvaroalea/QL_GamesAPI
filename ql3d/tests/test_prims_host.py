#!/usr/bin/env python3
"""Puntos y lineas como caras (n=1, n=2): se dibujan sin orientacion, el color es colour&7, las dependientes siguen a la cara anterior."""
import sys, os, ctypes as C
sys.path.insert(0,os.path.dirname(__file__)); sys.path.insert(0,os.path.join(os.path.dirname(__file__),'..','tools'))
from qlhost import *
import qlmodel
scr=Screen()
lib.ql3d_init(scr.b0,scr.b1,48,31,160,128); lib.ql3d_set_projection(110,192); lib.ql3d_set_znear(64)
def render(m, p=(0,0,0)):
    data=m.build(); buf=C.create_string_buffer(data,len(data))
    lib.ql3d_begin(0); n=lib.ql3d_draw(buf,mat_euler(*p),0,0,200); lib.ql3d_end()
    b=C.create_string_buffer(C.string_at(S.base-(31*128+24),32768),32768)
    img=pixel_colours(b,48,31,160,128)
    return n,img
def count(img,c): return sum(1 for r in img for v in r if v==c)
ok=True
# 1) una linea blanca (colour 7) y una roja (colour 10 -> 10&7 = 2): se ven con su color
m=qlmodel.Model(shift=0); a=m.vert(-40,0,0); b=m.vert(40,0,0); c=m.vert(0,-30,0); d=m.vert(0,30,0)
m.face([a,b],7); m.face([c,d],10)
n,img=render(m)
good = n==2 and count(img,7)>20 and count(img,2)>10
print("lineas con color solido (7 y 10&7=2):", "OK" if good else "FALLO", "caras=%d blancos=%d rojos=%d"%(n,count(img,7),count(img,2))); ok&=good
# 2) un punto verde
m=qlmodel.Model(shift=0); a=m.vert(0,0,0); m.face([a],4)
m.v.append((1,1,1)); b=1
n,img=render(m)
good = n==1 and count(img,4)==1
print("punto de color 4:", "OK" if good else "FALLO", "caras=%d verdes=%d"%(n,count(img,4))); ok&=good
# 3) linea dependiente de una cara oculta: no se dibuja; de una cara visible: si
def tri_with_dep(flip):
    m=qlmodel.Model(shift=0)
    v=[m.vert(-30,-30,0),m.vert(30,-30,0),m.vert(0,30,0),m.vert(-40,40,0),m.vert(40,40,0)]
    m.face([v[0],v[1],v[2]] if not flip else [v[2],v[1],v[0]],3)
    m.face([v[3],v[4]],7,dependent=True)
    return m
n_vis,img_vis=render(tri_with_dep(True)); n_hid,img_hid=render(tri_with_dep(False))     # (con este sentido la cara es la visible)
good = count(img_vis,7)>10 and count(img_hid,7)==0
print("linea dependiente (visible/oculta):", "OK" if good else "FALLO", count(img_vis,7), count(img_hid,7)); ok&=good
# 4) las lineas no se descartan por orientacion: invertir el sentido no cambia nada
m1=qlmodel.Model(shift=0); a=m1.vert(-40,0,0); b=m1.vert(40,0,0); m1.face([a,b],7)
m2=qlmodel.Model(shift=0); a=m2.vert(-40,0,0); b=m2.vert(40,0,0); m2.face([b,a],7)
good = count(render(m1)[1],7)==count(render(m2)[1],7)>20
print("linea sin orientacion:", "OK" if good else "FALLO"); ok&=good
sys.exit(0 if ok else 1)
