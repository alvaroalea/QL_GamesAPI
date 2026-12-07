# Cómo funciona qltext

## Composición por líneas
Cada llamada de dibujo se reduce a tres pasos (cada uno con versión C y ensamblador):

1. **Maquetación** (`qt_layout`): recorre el tramo de texto y escribe una lista de `(registro del glifo, x)` relativa a un origen alineado a 32 píxeles. Aplica el avance, el `xoff` y el ensanche de espacios del justificado. Los glifos ausentes se sustituyen por el glifo por omisión; los que no tienen tinta no entran en la lista.
2. **Composición** (por cada fila del glifo): las filas de todos los glifos se desplazan y se combinan con OR en un buffer de bits en RAM (1 bit por píxel, longs de 32 píxeles) y se recortan con una máscara de recorte. Los glifos que se solapan cuentan una vez (también en XOR).
3. **Volcado**: cada palabra de pantalla se escribe **una sola vez** por fila. Transparente y XOR leen la palabra (`w ^ ((w ^ P) & M)` / `w ^ (P & M)`); el **opaco no lee la pantalla** salvo en las palabras de los extremos de la caja (`q = Q ^ ((P ^ Q) & M)`, con `M` = máscara de tinta y `B` = caja ∪ tinta). La memoria de pantalla del QL es lenta (contención de vídeo), así que no leerla ni escribirla dos veces es lo que más rinde.

Mode 8: una palabra = 4 píxeles; la máscara de un nibble de tinta se toma de una tabla de 16 palabras (`maskw`). Mode 4: una palabra = 8 píxeles; la máscara de un byte `b` es `b | b<<8`. Colores: Mode 8 `P = (G?$AA00)|(R?$00AA)|(B?$0055)`; Mode 4 `P = (G?$FF00)|(R?$00FF)`.

## Ruta rápida de celdas (`qt_cells8` / `qt_cells4`)
Si la fuente es `FIXED8` (avance 8, ancho ≤ 8), la x es múltiplo de 8, no hay justificado ni recorte parcial, el tramo se escribe sin buffer: una palabra larga por fila de glifo (Mode 8: `pp ^ (fm[b] & dd)` con una tabla de 256 máscaras) o una palabra (Mode 4). Es lo que hacía `ql_puts` de Elite. Se usa sola; `QT_F_NOFAST` la desactiva; `qt_fast_hits` cuenta los usos.

## Decoraciones
Sombra, contorno y plano de contorno son **pasadas extra** de la misma rutina (en el color `edge`, transparentes) antes de la tinta; con papel opaco primero se rellena la caja que cubre todo. No hay código especial en el ensamblador para ellas.

## Interfaz con el ensamblador (solo QL: punteros y long de 4 bytes)
`qt_layout_a(blob, s, n, x, js, out)`, `qt_rows8_a(job)`, `qt_rows4_a(job)`, `qt_cells8_a(cjob)`, `qt_cells4_a(cjob)`. Estructuras `qt_glyph`, `qt_js`, `qt_job`, `qt_cjob` con desplazamientos fijos (comentados en `qltext.h`); el grupo `estructuras` de `qltest/t_asm.c` comprueba que coinciden con el compilador. Todas conservan `d2-d7/a2-a6`. `asm/qltext_asm.s` está **generado** por `tools/gen_asm.py`: no editarlo.

Límites y trampas:
- Buffers estáticos: no reentrante. Máximo `QT_MAXRUN` (96) glifos por composición (las cadenas largas se trocean solas) y 16 longs de buffer (512 px).
- Las filas se leen como longs (`move.l`) aunque la fuente sea de 16 bits: de ahí el relleno de 4 bytes al final de cada fuente y las direcciones pares de los registros.
- Los desplazamientos de glifo van en 16 bits (`x` en `short`): textos a más de ±32000 px del origen no son válidos.
- c68: `qcc` trunca rutas largas en los ficheros temporales (compilar con rutas relativas cortas) y puede salir con 0 aunque falle (el script de pruebas comprueba que exista el ejecutable); no incluir `<stddef.h>` (usa `offsetof` propio).

## Rendimiento
Véase `claude/README.md` (medidas en ciclos del emulador cuando se hayan tomado). El diseño no multiplica ni divide en los bucles calientes (c68 llama a la biblioteca para `*` y `/` de enteros).
