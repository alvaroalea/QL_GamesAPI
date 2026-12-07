# Fuentes incluidas

Extraídas por `tools/extract_fonts.py` de los datos ya generados por los proyectos de origen (no hace falta tener las fuentes X11 instaladas). Cada una es un bloque QLF1 (`qtf_<nombre>`, también `fonts/<nombre>.qlf`).

| Nombre | Tamaño | Tipo | Origen | Cabida |
|---|---|---|---|---|
| `elite8` | 8×8, ASCII 32..127 | fija, avance 8 (FIXED8) | QL_Elite `src/font.h` (font8x8_basic, dominio público) | 2,1 KB |
| `xcom_s` | 6×9, ASCII 32..126 | fija, avance 6 | QL_XCom `xc_font.c` (X11 6x9) | 2,3 KB |
| `xcom_l` | alto 11, ASCII 32..126 | proporcional (avance 3..12, xoff) | QL_XCom `xc_font.c` (DejaVu Sans Bold sin antialias) | 2,7 KB |
| `fs5x7` | 5×7 en celda de 6, ASCII 32..95 | fija; pliega minúsculas | QL_FS `tables.c` | 1,3 KB |
| `scumm_v2` | 6×8, ISO-8859-1 | fija | QL_SCUMM `fonts/font_v2.bin` (X11 misc-fixed 5x8, dominio público) | 5,7 KB |
| `scumm_v3` | 8×9 | proporcional | idem (X11 6x9 recortado) | 4,7 KB |
| `scumm_v5` | 6×9 | proporcional | idem | 4,7 KB |
| `scumm_big` | alto 20, con **plano de contorno** | proporcional | MI1: Century Schoolbook Bold (X11 100dpi `ncenB10`) | 20,8 KB |
| `*_4c` | las cuatro SCUMM a doble ancho (diagonales suavizadas) | para Mode 4 | QL_SCUMM `font_*_4c.bin` | 4,7–38,7 KB |

- En Mode 4, el texto de las fuentes normales sale con el ancho de píxel de Mode 4 (la mitad de ancho que en Mode 8). Para el aspecto de SCUMM en Mode 4 usa las `*_4c`.
- `scumm_*` cubren ISO-8859-1 completo (ñ, acentos, ¿ ¡). Las de Elite, XCom y FS, solo ASCII.
- Licencias: las fuentes X11 misc-fixed y font8x8_basic son de dominio público; DejaVu Sans Bold tiene licencia libre; Century Schoolbook Bold bitmap es de las fuentes X11 100dpi (licencia permisiva de X11). Comprueba la licencia de cualquier fuente antes de redistribuir un juego.
