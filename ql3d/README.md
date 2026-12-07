# ql3d — motor 3D para Sinclair QL (68008 @ 7,5 MHz, modo 8)

Motor de **polígonos planos con eliminación de caras traseras** para objetos convexos de pocas caras (naves, rocas, edificios sencillos…), al estilo de *Elite*. API en C89 (XTC68/`qcc`) y **motor completo en ensamblador 68000 (`as68`)**, verificado bit a bit contra una referencia en C en un 68008 emulado. Dibuja en modo 8 (256×256, 8 colores) sobre una ventana configurable.

Estado: ≈ 5 veces más rápido que la referencia en C (≈ 19 ms por fotograma medio a 128×128). Probado en emulador (sQLux); **no en un QL real**.

## Estructura

```
include/     ql3d.h (tipos, límites, formato de modelo), ql3d_api.h (prototipos), ql3d_sys.h (capa opcional de doble buffer)
src/         ql3d_data.c, ql3d_tables.c (necesarios), ql3d_sys.c (opcional), ql3d.c (referencia en C)
asm/         ql3d_asm.s (motor en ensamblador, GENERADO), ql3d_sys.s (opcional), src/ (fuentes por partes)
examples/    minimal.c (uso mínimo), demo_fov.c (demo completa con 31 modelos, teclado y FPS)
tools/       qlmodel.py (constructor de modelos), datos2ql3d.py, gen_asm.py, gen_tables.py
tests/       tests en PC + modelos de ejemplo (tests/models)
qltest/      pruebas y medidas EN EL QL EMULADO (solo desarrollo del motor)
doc/         documentación para personas
claude/      documentación para IAs
```

## Usarlo en otro proyecto

Ficheros que necesitas:

| Fichero | Para qué |
|---|---|
| `include/ql3d.h`, `include/ql3d_api.h` | cabeceras |
| `src/ql3d_data.c`, `src/ql3d_tables.c` | datos y tablas |
| `asm/ql3d_asm.s` | motor en ensamblador (o `src/ql3d.c` = referencia en C, ≈5× más lenta) |
| `include/ql3d_sys.h`, `src/ql3d_sys.c`, `asm/ql3d_sys.s` | **opcional**: doble buffer por hardware (Minerva+F3) |

    make ql      # compila los objetos en build/ (requiere XTC68: qcc, as68)
    qcc -o juego juego.c build/ql3d_data.o build/ql3d_tables.o build/ql3d_asm.o

```c
#include "ql3d.h"
ql3d_init(back, (u8 *)0, 48, 31, 160, 128);     /* ventana 160x128; back = buffer de 32 KB */
ql3d_set_projection(110, 192);
for (;;) {
    ql3d_begin(0);
    ql3d_mat_euler(rot, 20, angle, 5);
    ql3d_draw(model_ship, rot, 0, 0, 220);
    ql3d_end();
    ql3d_blit_to((u8 *)0x20000);
}
```

Los modelos se construyen con `tools/qlmodel.py` (formato en [`doc/model-format.md`](doc/model-format.md)).

## Documentación

- Personas: [`doc/README.md`](doc/README.md) — guía de inicio, API, formato de modelos, rendimiento, doble buffer, compilación. Informe técnico completo: [`doc/informe.md`](doc/informe.md).
- IAs: [`claude/README.md`](claude/README.md).

## Comandos

    make host      # tests en PC (gcc + python3)
    make ql        # objetos para el QL (requiere XTC68)
    make asm       # regenera asm/ql3d_asm.s desde asm/src/*.s
    make qltest    # pruebas asm-vs-C en el QL emulado (sQLux de QL_XCom; >15 min)
    make -C examples ql | minimal | win | run | host
