#!/usr/bin/env python3
"""Genera src/ql3d_tables.c : tabla de senos 2.14 (256+64 entradas) y tabla de reciprocos para pendientes."""
import math
out=[]
out.append("/* GENERADO por tools/gen_tables.py - no editar a mano */")
out.append('#include "ql3d.h"')
out.append("")
out.append("/* sin(i*2pi/256) en 2.14; 320 entradas: las 64 ultimas repiten las primeras para cos(i)=tab[i+64] sin mascara */")
out.append("const i16 ql3d_sintab[320] = {")
vals=[int(round(math.sin(2*math.pi*(i%256)/256)*16384)) for i in range(320)]
vals=[max(-16384,min(16384,v)) for v in vals]
for i in range(0,320,10): out.append("  "+", ".join(str(v) for v in vals[i:i+10])+",")
out.append("};")
out.append("")
out.append("/* recip[dy] = round(65536/dy) para dy=3..255 (0 en 0..2); slope16.16 = dx * recip[dy] */")
out.append("const u16 ql3d_recip[256] = {")
rv=[0,0,0]+[int(round(65536.0/d)) for d in range(3,256)]
for i in range(0,256,10): out.append("  "+", ".join(str(v) for v in rv[i:i+10])+",")
out.append("};")
open('src/ql3d_tables.c','w').write("\n".join(out)+"\n")
print("ok")
