# qltext — guía para IAs

Librería de texto para Sinclair QL (68008). C89 estricto (xtc68/`qcc`: `int`/`long` de 32 bits, sin `//`, sin `long long`, sin float). Detalle de la API en `doc/api.md`, formato de fuente en `doc/font-format.md`, funcionamiento en `doc/internals.md`.

| Quieres… | Lee / haz |
|---|---|
| Usarla en un juego | `README.md` (uso), `doc/api.md`, `doc/porting.md` |
| Añadir una fuente | `doc/font-format.md`, `tools/qlf.py`, `tools/extract_fonts.py` |
| Cambiar el dibujo | primero `src/qltext.c` (**la referencia C manda**), luego `tools/gen_asm.py` y `make asm` |

## Mapa
`include/qltext.h` (única cabecera) · `src/qltext.c` (referencia) · `asm/qltext_asm.s` (**GENERADO** por `tools/gen_asm.py`, no editar) · `src/fonts/*.c` + `include/qltext_fonts.h` + `fonts/*.qlf` (**GENERADOS** por `tools/extract_fonts.py`) · `tests/qt_test.c` · `qltest/` · `examples/`.

## Reglas
- Cambiar primero la referencia C, después el generador de ensamblador, después probar. Estructuras con desplazamientos fijos (`qt_glyph`, `qt_js`, `qt_job`, `qt_cjob`): si se tocan, cambiar `gen_asm.py` y el grupo `estructuras` de `qltest/t_asm.c`.
- Las rutinas de ensamblador conservan `d2-d7/a2-a6`.
- qcc: usar rutas relativas cortas; puede salir con 0 aunque falle; sin `<stddef.h>`.
- No inventar verificación: di siempre qué se ha ejecutado.

## Estado (sé honesto con ello)
- **Verificado en PC** (`make test`): la referencia en C contra un oráculo pixel a pixel independiente (≈20 000 comprobaciones: 12 fuentes, Mode 4 y 8, recortes, x/y fuera de pantalla, opaco/transparente/XOR, cadenas largas), la ruta de celdas contra la ruta general, justificado, alineación, párrafos, sombra, códigos de control y modo cursor. Página de muestra revisada a ojo en los dos modos (`make specimen`).
- **Compila** con xtc68: `make ql-check` (C + `as68`) y el programa de pruebas de `qltest/` enlaza.
- **Verificado en el emulador (sQLux) con 20 casos por prueba**: desplazamientos de estructuras, `qt_layout_a` = `qt_layout_c` y `qt_cells8/4_a` = `qt_cells8/4_c`.
- **NO verificado**: `qt_rows8_a` / `qt_rows4_a` (composición y volcado en ensamblador) y por tanto las operaciones completas con ensamblador (`qt_puts`, etc. con `qt_use_asm = 1`). La prueba (`qltest`, grupo «operaciones») no llegó a terminar y se dejó sin resolver: **no sé si falla o solo es lenta** (cada caso copia y compara 32 KB y c68 es lento). Hasta comprobarla, usar `qt_use_asm = 0` (referencia en C, verificada) o ejecutar `ITERS=4 make qltest`. No se ha probado en QL real ni QPC2/uQLx; no hay medidas de rendimiento.
- No hecho: glifos pre-desplazados de QL_FS (`glyph_make`), relleno (`qt_fill`) en ensamblador, `qt_width`/ajuste de párrafo en ensamblador, `examples/showcase_ql.c` sin probar en el QL.
