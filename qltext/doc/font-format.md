# Formato de fuente QLF1

Bloque binario **big-endian** (el orden del QL), pensado para usarse directamente en memoria (`qt_font_init` solo enlaza) o cargado de un fichero `.qlf`.

```
 0   'Q' 'L' 'F' '1'
 4   u8  flags      1 = proporcional  2 = pliega a-z a A-Z  4 = diseñada para Mode 4 (ya al doble de ancho)
                    8 = FIXED8: todos los glifos de avance 8, xoff 0, ancho <= 8 (admite la ruta rápida de celdas)
 5   u8  rowbytes   2 (glifos de hasta 16 px) o 4 (hasta 32 px)
 6   u8  height     filas por glifo
 7   u8  ascent     filas por encima de la línea base
 8   u8  first      primer código
 9   u8  count      número de glifos (0 = 256)
10   u8  line       paso de línea recomendado
11   u8  defglyph   código que se dibuja si falta el glifo pedido (0 = ninguno)
12   u16 under      desplazamiento de un segundo bloque QLF1 con el plano de contorno (0 = no hay)
14   u16 0
16   u16 off[count] desplazamiento del registro de cada glifo desde el inicio del bloque (0 = ausente)
     registros: u8 avance, s8 xoff, u8 ancho (0 = sin tinta), u8 0, filas[height] de rowbytes bytes
```
Las filas tienen el píxel izquierdo en el bit más alto (de 16 o 32 bits). El glifo se dibuja en `x + xoff`; el cursor avanza `avance`. Los registros empiezan en dirección par (los lee el ensamblador con accesos de palabra/long). Tras el último registro hay 4 bytes de relleno (el ensamblador lee filas de 32 bits). El bloque mide menos de 64 KB.

`tools/qlf.py` construye bloques (`qlf.build(glyphs, height, rowbytes, first, count, ascent, line, flags, defglyph, under)`); `tools/extract_fonts.py` es un ejemplo completo. Para una fuente nueva: crear los `Glyph`, `build`, escribir el `.qlf` y el `.c` (`qtf_<nombre>`).
