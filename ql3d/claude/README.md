# ql3d — guía para IAs

Motor 3D de polígonos planos para Sinclair QL (68008 @ 7,5 MHz, modo 8, 256×256, 8 colores). API en C89 (XTC68/`qcc`: `int`/`long` 32 bits, sin `//`, sin `long long`, sin float, prototipos ANSI) y motor completo en ensamblador `as68`.

| Quieres… | Lee |
|---|---|
| Usar el motor en un juego | [usage.md](usage.md), [api.md](api.md) |
| Crear/convertir modelos | [model-format.md](model-format.md) |
| Modificar el motor, medir, depurar | [maintenance.md](maintenance.md) |
| Más detalle (medidas, técnicas, tests) | `doc/informe.md` |

## Mapa de ficheros

- `include/ql3d.h` (+ `ql3d_api.h`): tipos, límites, formato de modelo, estructuras de estado. `ql3d_sys.h`: capa opcional de doble buffer.
- `src/ql3d.c`: **referencia en C** (fuente de verdad semántica). `src/ql3d_data.c`, `src/ql3d_tables.c` (generado): obligatorios con cualquiera de los motores.
- `asm/ql3d_asm.s`: motor en ensamblador, **GENERADO** desde `asm/src/*.s` con `make asm`: no editar.
- `examples/minimal.c`, `examples/demo_fov.c`; `tools/qlmodel.py` (modelos); `tests/` (PC); `qltest/` (QL emulado).

## Estado (sé honesto con ello)

- Verificado: ensamblador = C bit a bit en emulador (15 grupos aleatorios, 0 diferencias); tests de PC; `examples/demo_fov` y `minimal` compilan con XTC68 y `demo_fov` se ejecutó en sQLux.
- Doble buffer con Minerva+F3: el usuario dijo que funciona; **plataforma sin precisar**.
- **No verificado**: QL real, QPC2/uQLx, FPS reales. Todas las cifras son ciclos de emulador.
