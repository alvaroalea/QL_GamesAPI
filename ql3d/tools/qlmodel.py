#!/usr/bin/env python3
"""qlmodel.py - constructor/conversor de modelos para ql3d (formato en include/ql3d.h).

Uso como libreria:
    from qlmodel import Model
    m = Model(shift=0)
    m.vert(x,y,z) ...            # enteros -128..127 (ids 0-based)
    m.face([i0,i1,i2], colour=3, two_sided=False, dependent=False, alt=None)   # CCW visto desde fuera
    data = m.build()             # bytes
    open('x.bin','wb').write(data); print(m.to_c('mi_modelo'))
Uso como CLI:
    qlmodel.py demo-primitives OUTDIR        # genera cubo, piramide, octaedro, prisma, ... (.bin y .h)
"""
import struct, sys, math, os

class Model:
    def __init__(self, shift=0, dotcolour=7):
        self.v=[]; self.f=[]; self.shift=shift; self.dot=dotcolour
    def vert(self,x,y,z):
        for c in (x,y,z):
            if not -128<=c<=127: raise ValueError("coordenada fuera de i8: %r"%((x,y,z),))
        self.v.append((x,y,z)); return len(self.v)-1
    def face(self, idx, colour, two_sided=False, dependent=False, alt=None):
        idx=list(idx)
        if not 1<=len(idx)<=15: raise ValueError("cara con %d puntos"%len(idx))
        if len(self.v) and max(idx)>=128: raise ValueError("indice > 127")
        if not 0<=colour<64: raise ValueError("color 0..63")
        self.f.append((list(idx),colour,two_sided,dependent,alt))
    def check_outward(self):
        """Para modelos convexos: todas las normales (v1 x v2 de los 3 primeros puntos) deben apuntar fuera del centroide.
        Devuelve lista de caras mal orientadas."""
        n=len(self.v); c=[sum(v[i] for v in self.v)/n for i in range(3)]
        bad=[]
        for k,(idx,col,two,dep,alt) in enumerate(self.f):
            if len(idx)<3: continue                      # puntos y lineas no tienen orientacion
            p=[self.v[i] for i in idx[:3]]
            a=[p[1][i]-p[0][i] for i in range(3)]; b=[p[2][i]-p[0][i] for i in range(3)]
            nrm=(a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
            fc=[sum(self.v[i][j] for i in idx)/len(idx) for j in range(3)]
            if sum(nrm[j]*(fc[j]-c[j]) for j in range(3))<=0: bad.append(k)
        return bad
    def radius(self):
        r=max(math.sqrt(x*x+y*y+z*z) for x,y,z in self.v)*(1<<self.shift)
        return int(math.ceil(r))+2          # margen por redondeos
    def build(self):
        if not 1<=len(self.v)<=128: raise ValueError("1..128 vertices")
        if not 0<=self.shift<=7: raise ValueError("shift 0..7")
        for f in self.f:
            if max(f[0])>=len(self.v): raise ValueError("indice de vertice inexistente")
        dot=self.f[0][1]&7 if self.f else self.dot
        b=bytearray()
        b+=struct.pack('>BBHBB',len(self.v),self.shift,self.radius(),dot,0)
        for x,y,z in self.v: b+=struct.pack('>bbb',x,y,z)
        for idx,col,two,dep,alt in self.f:
            fl=len(idx)|(0x10 if two else 0)|(0x20 if dep else 0)|(0x40 if alt is not None else 0)
            b.append(fl); b.append(col)
            if alt is not None: b.append(alt)
            b+=bytes(idx)
        b.append(0)
        return bytes(b)
    def to_c(self,name):
        d=self.build()
        s="const unsigned char %s[%d] = {\n"%(name,len(d))
        for i in range(0,len(d),16): s+="  "+",".join("%d"%x for x in d[i:i+16])+",\n"
        return s+"};\n"

# ------------------------------------------------------------ primitivas de ejemplo
def cube(a=20,colours=(1,2,3,4,5,6)):
    m=Model()
    v=[m.vert(x,y,z) for x in(-a,a) for y in(-a,a) for z in(-a,a)]
    P=lambda x,y,z: v[((x>0)<<2)|((y>0)<<1)|(z>0)]
    # caras CCW vistas desde fuera (sistema derecho, y arriba)
    m.face([P(1,-1,1),P(1,1,1),P(1,1,-1),P(1,-1,-1)][::-1],colours[0])     # +x
    m.face([P(-1,-1,-1),P(-1,1,-1),P(-1,1,1),P(-1,-1,1)][::-1],colours[1]) # -x
    m.face([P(-1,1,1),P(-1,1,-1),P(1,1,-1),P(1,1,1)][::-1],colours[2])     # +y
    m.face([P(-1,-1,-1),P(-1,-1,1),P(1,-1,1),P(1,-1,-1)][::-1],colours[3]) # -y
    m.face([P(-1,-1,1),P(-1,1,1),P(1,1,1),P(1,-1,1)][::-1],colours[4])     # +z
    m.face([P(1,-1,-1),P(1,1,-1),P(-1,1,-1),P(-1,-1,-1)][::-1],colours[5]) # -z
    return m

def pyramid(a=24,h=30):
    m=Model()
    p0=m.vert(-a,-h//2,-a); p1=m.vert(a,-h//2,-a); p2=m.vert(a,-h//2,a); p3=m.vert(-a,-h//2,a); t=m.vert(0,h,0)
    m.face([p0,p1,p2,p3],9)   # base (normal hacia -y)
    m.face([p3,p2,t],10); m.face([p2,p1,t],11); m.face([p1,p0,t],12); m.face([p0,p3,t],13)
    return m

def octa(a=30):
    m=Model()
    px=m.vert(a,0,0); nx=m.vert(-a,0,0); py=m.vert(0,a,0); ny=m.vert(0,-a,0); pz=m.vert(0,0,a); nz=m.vert(0,0,-a)
    cols=iter([1,2,3,4,5,6,7,9])
    for sx,X in((1,px),(-1,nx)):
        for sy,Y in((1,py),(-1,ny)):
            for sz,Z in((1,pz),(-1,nz)):
                tri=[X,Y,Z]
                # orientacion CCW desde fuera: signo del producto triple
                if sx*sy*sz<0: tri=[X,Z,Y]
                m.face(tri,next(cols))
    return m

def prism(n=8,r=28,h=20,shift=0):
    m=Model(shift)
    top=[m.vert(int(round(r*math.cos(2*math.pi*i/n))),h,int(round(r*math.sin(2*math.pi*i/n)))) for i in range(n)]
    bot=[m.vert(int(round(r*math.cos(2*math.pi*i/n))),-h,int(round(r*math.sin(2*math.pi*i/n)))) for i in range(n)]
    m.face(top[::-1],14); m.face(bot,15)
    for i in range(n):
        j=(i+1)%n
        m.face([bot[j],bot[i],top[i],top[j]],1+i%7)
    return m

def ship():
    """Nave de ejemplo (~Cobra): cuerpo convexo + cabina como cara dependiente."""
    m=Model()
    nose=m.vert(0,0,60); l=m.vert(-50,0,-30); r=m.vert(50,0,-30); t=m.vert(0,16,-24); b=m.vert(0,-10,-24); tail=m.vert(0,0,-40)
    m.face([nose,t,l],2); m.face([nose,r,t],3); m.face([nose,l,b],4); m.face([nose,b,r],5)
    m.face([tail,l,t],10); m.face([tail,t,r],11); m.face([tail,b,l],12); m.face([tail,r,b],13)
    return m

PRIMS={'cube':cube,'pyramid':pyramid,'octa':octa,'prism':prism,'ship':ship}

if __name__=='__main__':
    if len(sys.argv)>=3 and sys.argv[1]=='demo-primitives':
        out=sys.argv[2]; os.makedirs(out,exist_ok=True)
        hdr=["/* Modelos de ejemplo generados por tools/qlmodel.py */"]
        for k,f in PRIMS.items():
            m=f()
            bad=m.check_outward()
            if bad: print("AVISO %s: caras con normal hacia dentro: %s"%(k,bad))
            open(os.path.join(out,k+'.bin'),'wb').write(m.build()); hdr.append(m.to_c('model_'+k))
        open(os.path.join(out,'models.h'),'w').write("\n".join(hdr))
        print("generados:",", ".join(PRIMS))
    else: print(__doc__)
