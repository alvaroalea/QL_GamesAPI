# Formato de modelo (para generar o convertir)

```
+0 u8 nverts(1..128)  +1 u8 shift(0..7)  +2 u16 radius(BE, unidades de vista)  +4 u8 dotcolour(0..7)  +5 u8 0
+6 nverts*(i8 x,i8 y,i8 z)
caras…  terminadas por un byte 0; cada cara: u8 flags_n, u8 colour, [u8 colour2 si ALT], u8 idx[n]
  flags_n: bits0-3 n(1..15) | 0x10 2SIDED | 0x20 DEPENDENT | 0x40 ALT
  colour: patrón 0..63 (n>=3); n=1 punto y n=2 línea usan colour&7 sólido
  n>=3: polígono convexo, vértices ANTIHORARIOS vistos desde fuera; se descarta si da la espalda salvo 2SIDED
```

- Escala: coordenada de vista = coordenada de modelo × 2^shift. Exige `shift + fs ≤ 14`, `fs = floor(log2(max(Fx,Fy)))`; si no, el objeto se descarta siempre.
- `radius` debe envolver el modelo (esfera centrada en el origen): lo calcula `Model.build()`.
- Dependientes: justo después de su cara padre; se dibujan solo si se dibujó la última cara rellena no dependiente.
- Generar con `tools/qlmodel.py` (`Model.vert`, `Model.face`, `build`, `to_c`, `check_outward`). **No escribas bytes a mano** salvo para depurar. Convertir otros modelos: ver `tools/datos2ql3d.py` (prueba 8 orientaciones de ejes y sentidos de giro y elige la que deja más caras hacia fuera).
- Tras generar: dibuja en PC (`make host`, `tests/test_host.c` vuelca PPM) y comprueba `check_outward()`.
