# API de qltext

Todo está en `include/qltext.h`. Prefijo `qt_`. C89, `int` de 32 bits. No es reentrante (buffers y tablas estáticos).

## Colores
Siempre **códigos de color del QL de 3 bits**: G=4, R=2, B=1 (`QT_BLACK 0, QT_BLUE 1, QT_RED 2, QT_MAGENTA 3, QT_GREEN 4, QT_CYAN 5, QT_YELLOW 6, QT_WHITE 7`). En Mode 4 solo existen verde y rojo: el bit del azul se ignora (azul = negro, amarillo = blanco, cian = verde, magenta = rojo). `QT_TRANSPARENT` (−1) como papel o borde = «ninguno».

## Contexto
```c
int  qt_open(qt_ctx *c, void *scr, int mode);   /* QT_MODE8 (256x256) o QT_MODE4 (512x256), 128 bytes por línea */
int  qt_open_ex(qt_ctx *c, void *scr, int stride, int mode, int w, int h);  /* superficie propia (buffer fuera de pantalla): scr par, w múltiplo de 32 */
void qt_set_clip(qt_ctx *c, x0, y0, x1, y1);    /* [x0,x1) x [y0,y1); todo lo que se dibuja se recorta, píxel a píxel */
void qt_set_font(qt_ctx *c, const qt_font *f);
void qt_set_colors(qt_ctx *c, ink, paper);      /* paper >= 0: OPACO (pinta el fondo); QT_TRANSPARENT: solo la tinta */
void qt_set_xor(qt_ctx *c, int on);             /* XOR con la pantalla (ignora el papel): dibujar dos veces borra */
void qt_set_edge(qt_ctx *c, int edge);          /* color de sombra, contorno y plano de contorno (por omisión negro) */
void qt_set_flags(qt_ctx *c, int flags);        /* QT_F_* */
void qt_set_shadow(qt_ctx *c, dx, dy);          /* desplazamiento de la sombra (1,1) */
void qt_set_linegap(qt_ctx *c, int gap);        /* píxeles extra entre líneas */
```
`qt_font_init(&f, blob)` enlaza una fuente QLF1 (sin copiar). `y` es siempre la línea superior del glifo; `font->ascent` es la distancia a la línea base.

### Banderas (`qt_set_flags`)
| Bandera | Efecto |
|---|---|
| `QT_F_CTRL` | interpreta los códigos de control en la cadena (abajo) |
| `QT_F_NOWRAP` | modo cursor: lo que no cabe se pierde en vez de pasar a la línea siguiente |
| `QT_F_CELLS` | justificado en celdas enteras (múltiplos del ancho del espacio), como Elite |
| `QT_F_JLAST` | justificar también la última línea de un párrafo |
| `QT_F_SHADOW` | sombra: el texto en el color `edge` desplazado `(sdx,sdy)` por debajo de la tinta |
| `QT_F_OUTLINE` | contorno de 1 píxel en el color `edge` (8 pasadas) |
| `QT_F_NOFAST` | desactiva la ruta rápida de celdas (pruebas) |

Las fuentes con plano de contorno (`scumm_big`) lo dibujan solas con el color `edge` si `edge` no es transparente. Con XOR no hay sombra ni contorno.

## Medidas
`qt_width(c, s)`, `qt_width_n(c, s, n)` (ancho en píxeles; con `QT_F_CTRL` se saltan los códigos), `qt_line_height(c)` (= `font->line + linegap`).

## Líneas sueltas
```c
int qt_puts(qt_ctx *c, int x, int y, const char *s);          /* devuelve la x final */
int qt_puts_n(qt_ctx *c, x, y, s, n);
int qt_putsa(qt_ctx *c, x, y, s, align);                      /* QT_LEFT / QT_CENTER / QT_RIGHT respecto a x */
int qt_just(qt_ctx *c, x, y, w, s);                           /* una línea estirada hasta w píxeles (reparte el sobrante entre los espacios) */
```
`\n` en la cadena baja una línea y vuelve a la x inicial. Si no cabe, `qt_just` deja la línea sin estirar.

## Párrafos
```c
int qt_para(qt_ctx *c, x, y, w, s, align);   /* ajusta al ancho w; align: QT_LEFT/CENTER/RIGHT/JUSTIFY; devuelve la y siguiente */
int qt_para_lines(const qt_ctx *c, w, s);    /* cuántas líneas ocuparía (sin dibujar) */
```
Corta en espacios (o dentro de una palabra más larga que la línea); `\n` fuerza salto. En `QT_JUSTIFY` la última línea de cada párrafo (y las que acaban en `\n`) no se estiran salvo `QT_F_JLAST`. Los espacios al principio de una línea cortada se descartan.

## Códigos de control (con `QT_F_CTRL`)
| Código | Significado |
|---|---|
| `QT_CC_INK "n"` | tinta = `n` (`'0'..'7'`) |
| `QT_CC_PAPER "n"` | papel = `n`; `'8'` = transparente |
| `QT_CC_INVERT` | intercambia tinta y papel |
| `QT_CC_XOR "X"` / `"N"` | XOR / normal |

Ejemplo: `"Color " QT_CC_INK "2" "rojo " QT_CC_INK "4" "verde"`. En las funciones posicionales (`qt_puts`...) los cambios valen solo para esa llamada; en `qt_print` se conservan en el contexto.

## Modo cursor (como `txt_*` de Elite)
```c
void qt_at(qt_ctx *c, int x, int y);       /* cursor en píxeles */
void qt_cell_at(qt_ctx *c, col, row);      /* en celdas de (avance del espacio) x (altura de línea) */
void qt_set_home(qt_ctx *c, int x);        /* x a la que vuelven \n, \r y el ajuste (por omisión el borde izquierdo del recorte) */
int  qt_cols(c), qt_rows(c);
void qt_putc(qt_ctx *c, int ch);
void qt_print(qt_ctx *c, const char *s);   /* \n, \r, \b; ajusta o recorta (QT_F_NOWRAP) */
```
## Primitivas
`qt_fill(c, x, y, w, h, color)` (recortado), `qt_clear(c)` (rellena el recorte con el papel o negro), `qt_getpixel(c, x, y)` (código 0..7; en Mode 4 solo 0, 2, 4, 7; −1 fuera).

## Elegir implementación
`qt_use_asm` = 0 (por omisión) usa la referencia en C; 1 (con `-DQT_ASM`) el ensamblador. Deben dar el mismo resultado bit a bit, pero `qt_rows8_a`/`qt_rows4_a` aún no están verificados en el emulador (ver `claude/README.md`).
