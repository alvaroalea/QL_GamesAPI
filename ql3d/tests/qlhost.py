"""Acceso por ctypes a la referencia C compilada para PC (libql3d_host.so)"""
import ctypes as C, struct, math
lib=C.CDLL('/tmp/libql3d_host.so')
i16=C.c_short; i32=C.c_int
class State(C.Structure):
    _fields_=[('base',C.c_void_p),('width',i16),('height',i16),('cx',i16),('cy',i16),('dmin',i16),('dmax',i16),('alt',i16),
              ('dwl',i16),('dwr',i16),('cur',i16),('nbuf',i16),('x0',i16),('y0',i16),('fx',i16),('fy',i16),('fs',i16),('znear',i16),
              ('started',i16),('scr',C.c_void_p*2),('dirty',i16*8),('last',i16*4),('bgpat',C.c_uint)]
class Obj(C.Structure):
    _fields_=[('m',i16*9),('tx',i32),('ty',i32),('tz',i16),('shx',i16),('shz',i16)]
S=State.in_dll(lib,'ql3d_s'); O=Obj.in_dll(lib,'ql3d_o')
lib.ql3d_draw.restype=i32; lib.ql3d_prepare.restype=i32; lib.ql3d_faces.restype=i32
lib.ql3d_end.restype=C.c_void_p
class Screen:
    def __init__(self):
        self.b0=C.create_string_buffer(32768); self.b1=C.create_string_buffer(32768)
def mat_euler(p,y,r):
    m=(i16*9)(); lib.ql3d_mat_euler(m,p,y,r); return m
def words(buf):   # 16384 words nativos
    return (C.c_ushort*16384).from_address(C.addressof(buf))
def pixel_colours(buf,x0,y0,w,h):
    wd=words(buf); out=[]
    for y in range(h):
        row=[]
        for x in range(w):
            v=wd[(y0+y)*64+(x0+x)//4]; p=(x0+x)&3
            g=(v>>(15-2*p))&1; r=(v>>(7-2*p))&1; b=(v>>(6-2*p))&1
            row.append(g*4+r*2+b)
        out.append(row)
    return out
