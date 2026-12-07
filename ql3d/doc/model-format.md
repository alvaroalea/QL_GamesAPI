# Formato de modelo

Bloque de bytes (big-endian) apuntado por `const u8 *`:

```
+0  u8   nverts      1..128
+1  u8   shift       0..7  (cada unidad de modelo = 2^shift unidades de vista)
+2  u16  radius      radio de la esfera envolvente, en unidades de vista
+4  u8   dotcolour   color sólido (0..7) si el objeto mide menos de 1 píxel
+5  u8   reservado (0)
+6  nverts × (i8 x, i8 y, i8 z)
    caras…, terminadas por un byte 0
```

Cada cara:

```
u8  flags_n    bits 0-3 = n (1..15); bit 4 QL3D_F_2SIDED; bit 5 QL3D_F_DEPENDENT; bit 6 QL3D_F_ALT
u8  colour     índice de patrón 0..63
[u8 colour2]   solo con QL3D_F_ALT (color de los frames con ql3d_s.alt != 0)
u8  idx[n]     índices de vértice (0-based)
```

| n | Tipo |
|---|---|
| 1 | **punto**: un píxel de color `colour & 7`, sin orientación |
| 2 | **línea** `idx[0]→idx[1]`, color sólido `colour & 7`, siempre se dibuja |
| ≥ 3 | **polígono convexo** relleno con el patrón `colour`; se descarta si da la espalda (salvo `2SIDED`). `n = 3` usa un camino propio con los mismos píxeles |

- **Caras dependientes** (`DEPENDENT`): detalles pegados a una cara (ventanas, cañones, marcas). Se dibujan solo si se dibujó la última cara rellena no dependiente; deben ir **justo después** de su cara padre. Valen también para puntos y líneas (antenas, cañones).
- **Color alterno** (`ALT`): parpadeo entre dos colores en frames alternos (dither temporal).
- Vértices de cada cara **antihorarios vistos desde fuera**.

## Escala

Los vértices son `i8` × `2^shift`. Una nave de ±100 que debe ocupar ±3000 unidades de vista: `shift = 5`. Restricción: `shift + fs ≤ 14` con `fs = floor(log2(max(Fx,Fy)))` (focal 80 → `fs = 6`; focal 256 → `fs = 8`, `shift ≤ 6`). Un modelo que no cumple se descarta siempre (`ql3d_draw` devuelve `-1`).

## Crear modelos: `tools/qlmodel.py`

```python
import sys; sys.path.insert(0, "tools")
from qlmodel import Model
m = Model(shift=0)
a = m.vert(-20, -20, -20); b = m.vert(20, -20, -20); ...      # enteros -128..127
m.face([a, b, c, d], colour=3)                                 # antihorario visto desde fuera
open("x.bin", "wb").write(m.build())                           # calcula el radio y valida límites
print(m.to_c("model_x"))                                       # array C
```

- `python3 tools/qlmodel.py demo-primitives OUTDIR` genera cubo, pirámide, octaedro, prisma y una nave (`.bin` + `models.h`); `make models` lo hace en `tests/models`.
- `Model.check_outward()` detecta caras mal orientadas en modelos convexos.
- `python3 tools/datos2ql3d.py` convierte las 26 naves de la demo (`reference/demo/models_decoded.txt`) a `examples/ships.h` con su tabla de 40 patrones.
