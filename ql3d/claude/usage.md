# Usar ql3d en un juego

## Ficheros mínimos
`include/ql3d.h`, `include/ql3d_api.h`, `src/ql3d_data.c`, `src/ql3d_tables.c` + **uno** de: `asm/ql3d_asm.s` (normal) o `src/ql3d.c` (referencia C, ≈5× más lenta). Opcional: `include/ql3d_sys.h`, `src/ql3d_sys.c`, `asm/ql3d_sys.s`.

`make ql` → `build/ql3d_data.o ql3d_tables.o ql3d_asm.o ql3d_c.o ql3d_sys_c.o ql3d_sys.o` (necesita `qcc` y `as68` en el PATH). Enlazado: `qcc -o juego juego.c build/ql3d_data.o build/ql3d_tables.o build/ql3d_asm.o`. Nunca enlaces `ql3d_asm.o` y `ql3d_c.o` juntos.

## Receta (buffer único + copia; no toca hardware)
```c
#include "ql3d.h"
static u8 back[32768]; static i16 rot[9];
ql3d_init(back, (u8 *)0, x0, y0, w, h);          /* x0,w múltiplos de 4; w,h <= 256 */
ql3d_set_projection(focal, 192);                 /* focal >= 16; 192 = píxel de modo 8 */
ql3d_set_znear(64);
/* por fotograma: */
ql3d_begin(0);
ql3d_mat_euler(rot, pitch, yaw, roll);
ql3d_draw(model, rot, px, py, pz);               /* o ql3d_scene_reset/add/draw */
ql3d_end();
ql3d_blit_to((u8 *)0x20000);
```
Modo 8 puesto antes por el programa (`MT.DMODE`: `trap #1`, `D0=$10`, `D1=8`, `D2=-1`); el motor no lo cambia.

## Con la capa de sistema (doble buffer automático)
`ql3d_auto_init(work, (u8*)0x20000, x0,y0,w,h)` en lugar de `ql3d_init`; por fotograma `ql3d_begin → draw → ql3d_end → ql3d_present`; al salir `ql3d_auto_shutdown()`. Lo que pintes aparte (texto, marcos) va en **todas** las páginas de `ql3d_auto_pages()`. Referencia: `examples/demo_fov.c`.

## Reglas
- El juego pasa todo a **espacio de vista** (x derecha, y arriba, z hacia dentro; cámara en el origen). Cámara que gira: `ql3d_mat_mul(rot_vista, R_cam, rot_obj)` y `ql3d_mat_vec(R_cam, pos_rel, p_vista)` (out ≠ in).
- Matrices `i16[9]` 2.14 fila-mayor; ángulos `u8` (256 = vuelta).
- `ql3d_scene_add` guarda el puntero `rot`, no lo copia: debe vivir hasta `ql3d_scene_draw`. Máx. 32 objetos.
- `ql3d_draw` devuelve −1 si descarta el objeto (cruza el plano cercano, fuera de campo o `shift + fs > 14`), 0 si pintó un punto o nada, >0 nº de caras.
- Con un buffer, lo que dibujes tú aparte hazlo tras `ql3d_blit_to` (o amplía `ql3d_s.dmin/dmax/dwl/dwr`).
- Coste: ≈ 19 ms por fotograma medio a 128×128; presupuesta antes (doc/performance.md). El relleno de filas domina.
- Sin recorte contra el plano cercano, sin cóncavos: parte los cóncavos en convexos o usa caras dependientes.

Ejemplos: `examples/minimal.c` (`make -C examples minimal`), `examples/demo_fov.c`.
