# qltext — texto para juegos de Sinclair QL

Librería en C89 (xtc68/`qcc`; la referencia en C también compila con `gcc` en PC) con el núcleo en ensamblador `as68` para imprimir texto en **Mode 8 (256×256, 8 colores)** y **Mode 4 (512×256, 4 colores)**. Nace del análisis del texto de cuatro juegos del autor (QL_Elite, QL_XCom, QL_SCUMM, QL_FS) y reúne lo que hacía cada uno, para poder sustituir sus rutinas o escribir programas nuevos:

| Característica | De dónde viene |
|---|---|
| Fondo opaco (limpia), transparente y **XOR** | Elite (`txt_color`), XCom (tinta), FS (`gfx_line_xor`) |
| Cualquier posición en píxeles, recorte exacto | XCom (`sm_text`/`lg_text`), SCUMM (`put_text`) |
| Fuentes fijas y **proporcionales**, con plano de contorno | los cuatro |
| Alineación izquierda / centro / derecha | XCom (`menu_text_c`), SCUMM (`center`) |
| **Justificado** (en píxeles o en celdas enteras como Elite) y ajuste de líneas (`qt_para`) | Elite (`dt_mt14`), XCom (`wrap_text`) |
| Cambio de color dentro del texto (códigos de control) | SCUMM |
| Sombra y contorno | SCUMM (`put_text`: sombra negra), MI1 (fuente grande) |
| Modo cursor (columna/fila, `\n`, `\r`, `\b`, ajuste o recorte) | Elite (`txt_at`, `txt_nowrap`) |
| Ruta rápida de celdas alineadas de 8×8 | Elite (`ql_puts`) |
| Mayúsculas plegadas (`a`→`A`) | FS (`font5x7`) |

## Estructura

```
include/qltext.h         API pública + interfaz con el ensamblador (única cabecera a incluir)
include/qltext_fonts.h   (generada) las fuentes como bloques QLF1: qtf_elite8, qtf_xcom_s, ...
src/qltext.c             REFERENCIA EN C (manda sobre el ensamblador)
src/fonts/qtf_*.c        (generadas) una fuente por fichero: se compila solo la que se usa
asm/qltext_asm.s         (generado por tools/gen_asm.py) maquetación, composición/volcado y celdas en ensamblador
fonts/*.qlf              las mismas fuentes como ficheros binarios (para cargarlas de disco)
tools/                   extract_fonts.py (fuentes de los juegos -> QLF1), gen_asm.py, qlf.py
tests/qt_test.c          pruebas en PC contra un oráculo pixel a pixel
qltest/                  el ensamblador contra la referencia en el sQLux (t_asm.c, build_t.sh)
examples/                showcase.h (todas las funciones), showcase_host.c (PPM en PC), showcase_ql.c (en el QL)
doc/  claude/            documentación para personas / para IAs
```

## Uso

```c
#include "qltext.h"
#include "qltext_fonts.h"

qt_font f; qt_ctx c;
qt_font_init(&f, qtf_xcom_s);              /* fuente 6x9 de XCom */
qt_open(&c, (void *)0x20000, QT_MODE8);    /* pantalla del QL */
qt_set_font(&c, &f);
qt_set_colors(&c, QT_WHITE, QT_BLACK);     /* papel opaco: limpia el fondo */
qt_puts(&c, 10, 20, "Hola, QL");
qt_set_colors(&c, QT_YELLOW, QT_TRANSPARENT);
qt_para(&c, 8, 40, 120, "Texto que se ajusta al ancho dado.", QT_JUSTIFY);
qt_set_xor(&c, 1); qt_puts(&c, 50, 50, "XOR"); qt_puts(&c, 50, 50, "XOR");   /* dos veces = borrado */
```

Compilar: `qcc -DPLAT_QL -DQT_ASM -Iinclude juego.c src/qltext.c src/fonts/qtf_xcom_s.c asm/qltext_asm.o` (con `as68 asm/qltext_asm.s -o asm/qltext_asm.o`). Sin `-DQT_ASM` se usa solo la referencia en C (más lenta, mismo resultado). Para PC: `gcc -Iinclude ... src/qltext.c` (sin `-DPLAT_QL`).

## Comandos

    make test        # referencia en C en PC contra el oráculo (≈20 000 comprobaciones)
    make ql-check    # compila y enlaza todo con xtc68 (C + ensamblador)
    make qltest      # ensamblador = C bit a bit en el sQLux
    make fonts       # regenera fuentes desde los proyectos de los juegos
    make asm         # regenera asm/qltext_asm.s
    make specimen    # build/m8.png y build/m4.png con la página de muestra

## Documentación

- Personas: [`doc/README.md`](doc/README.md) → [api](doc/api.md), [fuentes](doc/fonts.md), [formato QLF1](doc/font-format.md), [funcionamiento interno](doc/internals.md), [migrar los juegos](doc/porting.md).
- IAs: [`claude/README.md`](claude/README.md).

## Estado

Véase `claude/README.md`, sección «Estado», para lo verificado y lo pendiente.
