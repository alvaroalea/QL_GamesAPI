# Primeros pasos

## 1. Qué copiar a tu proyecto

- `include/ql3d.h` y `include/ql3d_api.h` (siempre juntas).
- `src/ql3d_data.c` y `src/ql3d_tables.c`.
- El motor: `asm/ql3d_asm.s` (normal) **o** `src/ql3d.c` (referencia en C, ≈5 veces más lenta).
- Opcional: `include/ql3d_sys.h`, `src/ql3d_sys.c`, `asm/ql3d_sys.s` (doble buffer por hardware, ver [double-buffer.md](double-buffer.md)).

Nunca enlaces `ql3d_asm.o` y `ql3d.c` a la vez (los dos definen la misma API; solo se mezclan en las pruebas, compilando la referencia con `-DQL3D_REF`).

## 2. Compilar

Con XTC68 (`qcc`, `as68` en el PATH):

    make ql
    qcc -o juego juego.c build/ql3d_data.o build/ql3d_tables.o build/ql3d_asm.o

Con la capa de sistema añade `build/ql3d_sys_c.o build/ql3d_sys.o`. Sin make: compila cada `.c` con `qcc -c -O -Iinclude` y `as68 asm/ql3d_asm.s -o …`.

Si cambias `asm/src/*.s`: `make asm` regenera `asm/ql3d_asm.s` (no lo edites a mano). Las tablas `src/ql3d_tables.c` se regeneran con `make tables`.

Para pruebas en PC: define `QL3D_HOST` (tipos de ancho QL en una máquina de 64 bits) y usa `src/ql3d.c` (ver `examples/host_shim.c` y `make -C examples host`).

## 3. El bucle básico

```c
#include "ql3d.h"
#include "models.h"                       /* const u8 model_ship[] ... generado con tools/qlmodel.py */

static u8  back[32768];                   /* buffer de trabajo */
static i16 rot[9];

ql3d_init(back, (u8 *)0, 48, 31, 160, 128);    /* ventana w×h en (x0,y0); x0 y w múltiplos de 4 */
ql3d_set_projection(110, 192);                 /* focal en píxeles, aspecto 192 = píxel de modo 8 */
ql3d_set_znear(64);

for (;;) {
    ql3d_begin(0);                             /* limpia el rectángulo sucio con el fondo 0 */
    ql3d_mat_euler(rot, pitch, yaw, roll);
    ql3d_draw(model_ship, rot, px, py, pz);    /* posición en espacio de vista */
    ql3d_end();
    ql3d_blit_to((u8 *)0x20000);               /* copia el rectángulo tocado a la pantalla de QDOS */
}
```

**Antes hay que poner el modo 8** (MT.DMODE: `trap #1`, `D0=$10`, `D1=8`, `D2=-1`, o `MODE 8` desde SuperBASIC): el motor no toca el modo.

## 4. Varios objetos (orden del pintor)

```c
ql3d_scene_reset();
ql3d_scene_add(model_rock, rot_a, -40, 10, 300);   /* hasta 32; rot NO se copia: debe seguir viva hasta scene_draw */
ql3d_scene_add(model_ship, rot_b,  20,  0, 180);
ql3d_begin(0); ql3d_scene_draw(); ql3d_end();
```

## 5. Cámara que gira

El motor solo transforma *objeto → vista*; la cámara es cosa tuya:

```c
/* R_cam = mundo→vista */
ql3d_mat_mul(rot_vista, R_cam, rot_mundo_objeto);      /* orientación del objeto en vista */
ql3d_mat_vec(R_cam, pos_relativa_a_camara, p_vista);   /* posición en vista (out distinto de v) */
ql3d_draw(model, rot_vista, p_vista[0], p_vista[1], p_vista[2]);
```

## 6. Dibujar algo más en pantalla

Con buffer único y `ql3d_blit_to` solo se copia el rectángulo tocado: lo que pintes tú aparte (texto, marcos) debe hacerse **después** de la copia, o ampliando el rectángulo (`ql3d_s.dmin/dmax/dwl/dwr`). Con doble buffer, en **todas** las páginas (`ql3d_auto_pages`). Ver `examples/demo_fov.c`.

## 7. Elegir ventana y focal

- Ancho/alto ≤ 256; ancho y `x0` múltiplos de 4.
- `focal` ≈ `w/2` da ≈ 90° de campo horizontal; `focal` ≥ 16.
- Ventanas grandes cuestan más (borrado y copia), pero con el rectángulo sucio solo se paga lo que mide el objeto. Detalles en [performance.md](performance.md).
