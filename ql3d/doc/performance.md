# Límites y rendimiento (68008 @ 7,5 MHz)

Cifras medidas en ciclos de un 68008 emulado (sQLux), **no en hardware real**; salvo indicación, sin contención de vídeo.

## Límites duros

| Concepto | Límite |
|---|---|
| Ventana | ancho y alto ≤ 256 px; ancho y `x0` múltiplos de 4 |
| Vértices por modelo / puntos por cara | 128 / 15 |
| Coordenadas de modelo | `i8` × 2^shift (shift 0..7) |
| Posición de objeto | `i16`; `z + radio ≤ 32000` |
| Plano cercano | ≥ 16; un objeto que lo cruza se descarta entero |
| Objetos en escena | 32 |
| Colores | 8 puros + hasta 64 patrones |
| Polígonos | solo convexos |

## Memoria

Motor en ensamblador ≈ 8 KB (la referencia en C ≈ 9,7 KB); tablas y datos ≈ 2,3 KB; vértices proyectados y buffers ≈ 1,1 KB; pantalla 32 KB (×2 con doble buffer); modelo típico 60–400 bytes. La memoria no limita: limita el **tiempo**.

## Costes (ms a 7,5 MHz)

| Operación | ms |
|---|---|
| `begin`+`end` con rectángulo vacío | 0,23 |
| borrado 128×128 / 40×40 | 6,5 / 1,0 |
| copia a pantalla 128×128 / 40×40 | 12,6 / 1,5 |
| `ql3d_mat_euler` / `mat_mul` | 0,65 / 0,79 |
| `ql3d_xform`, 27 vértices | 5,3 (1,45 por vértice) |
| triángulo 20×20 / 55×100 | 1,95 / 9,7 |
| línea de 95 px | 2,3 |

Relleno de filas ≈ 370 ciclos por fila más ≈ 6 por cada 4 px de ancho.

**Fotograma medio** (ventana 128×128, 31 modelos): **18,9 ms** en ensamblador (11,6–37,1 según modelo) frente a 104 ms de la referencia en C. Con contención de vídeo (`SPEED=1`): ≈ 183 000 ciclos con buffer+copia.

Consecuencias prácticas:
- A 128×128 caben unas 5–6 naves medianas a 10 fps, o una a ≈ 45 fps con todo el programa.
- El rectángulo sucio es la mayor ganancia con objetos pequeños en ventanas grandes.
- A pantalla completa (256×256) conviene limitar el área dibujada o mantener los objetos pequeños.
- En un QL sin ampliación todo (código, datos, buffer) está en RAM contendida: espera más lentitud.

Mide antes de optimizar: `qltest/build_b.sh asm bench|bench_micro|bench_span|bench_cb` y `qltest/prof_asm.sh`.
