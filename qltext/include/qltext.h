/*
 * qltext.h -- libreria de texto para Sinclair QL (68008, Mode 8 256x256 y Mode 4 512x256). C89 estricto (xtc68/qcc: int = long = 4 bytes).
 * Es la unica cabecera publica. Las fuentes (QLF1) estan en include/qltext_fonts.h (una por fichero src/fonts/qtf_*.c).
 *
 *   qt_font f; qt_ctx c;
 *   qt_font_init(&f, qtf_xcom_s);          fuente 6x9 (de QL_XCom)
 *   qt_open(&c, (void *)0x20000, QT_MODE8);
 *   qt_set_font(&c, &f);
 *   qt_set_colors(&c, QT_WHITE, QT_BLACK); papel = QT_BLACK: opaco (limpia el fondo); QT_TRANSPARENT: solo la tinta
 *   qt_puts(&c, 10, 20, "Hola");           x, y en pixeles (y = linea superior del glifo), sin alinear
 *   qt_set_xor(&c, 1);                     XOR: dibujar dos veces lo mismo lo borra
 *
 * Colores: siempre codigos de color del QL de 3 bits (G=4, R=2, B=1; QT_WHITE = 7). En Mode 4 solo hay verde (bit 2) y rojo (bit 1):
 * el azul se ignora (QT_BLUE = negro, QT_YELLOW = blanco, QT_CYAN = verde, QT_MAGENTA = rojo).
 *
 * Dos implementaciones con el mismo resultado bit a bit: la referencia en C (src/qltext.c, tambien en PC) y el ensamblador
 * (asm/qltext_asm.s, con -DQT_ASM y qt_use_asm = 1; por omision se usa la de C). No es reentrante (tablas y buffers estaticos).
 */
#ifndef QLTEXT_H
#define QLTEXT_H

#if defined(__LP64__)
typedef unsigned int   qt_u32;
#else
typedef unsigned long  qt_u32;
#endif
typedef unsigned char  qt_u8;
typedef unsigned short qt_u16;

#define QT_MODE4 4
#define QT_MODE8 8

enum { QT_BLACK = 0, QT_BLUE = 1, QT_RED = 2, QT_MAGENTA = 3, QT_GREEN = 4, QT_CYAN = 5, QT_YELLOW = 6, QT_WHITE = 7 };
#define QT_TRANSPARENT (-1)

/* alineacion de qt_putsa / qt_para */
enum { QT_LEFT = 0, QT_CENTER = 1, QT_RIGHT = 2, QT_JUSTIFY = 3 };

/* banderas del contexto (qt_set_flags) */
#define QT_F_CTRL    1      /* interpretar codigos de control dentro de la cadena (ver abajo) */
#define QT_F_NOWRAP  2      /* modo cursor: lo que no cabe en la linea se pierde en vez de pasar a la siguiente */
#define QT_F_CELLS   4      /* justificado en celdas enteras: los espacios se ensanchan en multiplos del ancho del espacio (Elite) */
#define QT_F_JLAST   8      /* justificar tambien la ultima linea de un parrafo */
#define QT_F_SHADOW  16     /* sombra: el texto en el color `edge` desplazado (sdx, sdy) bajo la tinta (SCUMM) */
#define QT_F_OUTLINE 32     /* contorno de 1 pixel en el color `edge` (se dibuja en 8 posiciones) */
#define QT_F_NOFAST  64     /* pruebas: no usar la ruta rapida de celdas alineadas */

/* codigos de control (con QT_F_CTRL): CC_INK/CC_PAPER van seguidos de un caracter '0'..'7' (CC_PAPER: '8' = transparente);
 * CC_INVERT intercambia tinta y papel; CC_XOR va seguido de 'X' (XOR) o 'N' (normal). \n, \r y \b se tratan siempre en modo cursor. */
#define QT_CC_INK    "\001"
#define QT_CC_PAPER  "\002"
#define QT_CC_INVERT "\003"
#define QT_CC_XOR    "\004"

#define QT_MAXRUN 96        /* glifos que se componen de una vez (las cadenas mas largas se trocean solas) */

/* ---- fuente ---- */
typedef struct qt_font {
    const qt_u8 *blob;      /* bloque QLF1 (ver doc/font-format.md) */
    const qt_u8 *ublob;     /* plano de contorno (otro QLF1) o NULL */
    int first, count;       /* primer codigo y numero de glifos */
    int height, ascent, line, rowbytes, flags, defglyph;
    qt_u32 rowmask;
} qt_font;

#define QT_FF_PROP   1      /* flags del bloque */
#define QT_FF_FOLDUP 2      /* a..z se dibujan como A..Z */
#define QT_FF_MODE4  4      /* disenada para Mode 4 (ya al doble de ancho) */
#define QT_FF_FIXED8 8      /* todos los glifos de avance 8 y ancho <= 8: admite la ruta rapida de celdas */

int  qt_font_init(qt_font *f, const qt_u8 *blob);      /* 0 ok, -1 bloque invalido */

/* ---- contexto ---- */
typedef struct qt_ctx {
    qt_u8 *scr;             /* direccion del pixel (0,0) */
    int stride;             /* bytes por linea (128) */
    int mode, w, h;         /* QT_MODE4/8 y tamano de la superficie en pixeles */
    int cx0, cy0, cx1, cy1; /* recorte: [cx0,cx1) x [cy0,cy1) */
    const qt_font *font;
    int ink, paper, edge;   /* paper/edge: QT_TRANSPARENT = ninguno */
    int xor_;               /* 1 = dibujar con XOR (ignora paper) */
    int flags;
    int sdx, sdy;           /* desplazamiento de la sombra (1,1) */
    int px, py;             /* cursor (modo cursor) */
    int home;               /* columna a la que vuelve \n */
    int linegap;            /* pixeles extra entre lineas */
    int clipped;            /* modo cursor con QT_F_NOWRAP: ya se llego al borde; se ignora el resto hasta el siguiente \n o qt_at */
} qt_ctx;

int  qt_open(qt_ctx *c, void *scr, int mode);          /* superficie completa (128 bytes por linea); 0 ok */
int  qt_open_ex(qt_ctx *c, void *scr, int stride, int mode, int w, int h);   /* superficie propia: scr alineado a par, w multiplo de 32 */
void qt_set_clip(qt_ctx *c, int x0, int y0, int x1, int y1);   /* se recorta a la superficie */
void qt_set_font(qt_ctx *c, const qt_font *f);
void qt_set_colors(qt_ctx *c, int ink, int paper);
void qt_set_edge(qt_ctx *c, int edge);                 /* color de sombra, contorno y plano de contorno de la fuente */
void qt_set_xor(qt_ctx *c, int on);
void qt_set_flags(qt_ctx *c, int flags);
void qt_set_shadow(qt_ctx *c, int dx, int dy);
void qt_set_linegap(qt_ctx *c, int gap);

/* ---- medidas ---- */
int  qt_width(const qt_ctx *c, const char *s);         /* ancho en pixeles de una linea (con QT_F_CTRL se saltan los codigos) */
int  qt_width_n(const qt_ctx *c, const char *s, int n);
int  qt_line_height(const qt_ctx *c);                  /* font->line + linegap */

/* ---- dibujo de lineas sueltas (posicion en pixeles) ---- */
int  qt_puts(qt_ctx *c, int x, int y, const char *s);  /* devuelve la x final de la ultima linea; \n con QT_F_CTRL baja una linea a la x inicial */
int  qt_puts_n(qt_ctx *c, int x, int y, const char *s, int n);
int  qt_putsa(qt_ctx *c, int x, int y, const char *s, int align);   /* QT_LEFT/CENTER/RIGHT respecto a x */
int  qt_just(qt_ctx *c, int x, int y, int w, const char *s);        /* una linea justificada al ancho w */

/* ---- parrafos ---- */
int  qt_para(qt_ctx *c, int x, int y, int w, const char *s, int align);   /* ajusta a ancho w y dibuja; devuelve la y siguiente */
int  qt_para_lines(const qt_ctx *c, int w, const char *s);               /* numero de lineas que ocuparia (sin dibujar) */

/* ---- modo cursor (consola de pixeles, como txt_* de Elite) ---- */
void qt_at(qt_ctx *c, int x, int y);                   /* posiciona el cursor (en pixeles) */
void qt_set_home(qt_ctx *c, int x);                    /* x a la que vuelven \n, \r y el ajuste de linea (por omision el borde izquierdo del recorte) */
void qt_cell_at(qt_ctx *c, int col, int row);          /* cursor en celdas del tamano (avance del espacio) x (line) */
int  qt_cols(const qt_ctx *c);
int  qt_rows(const qt_ctx *c);
void qt_putc(qt_ctx *c, int ch);
void qt_print(qt_ctx *c, const char *s);

/* ---- primitivas ---- */
void qt_fill(qt_ctx *c, int x, int y, int w, int h, int color);   /* rectangulo recortado */
void qt_clear(qt_ctx *c);                              /* rellena el recorte con el papel (o negro) */
int  qt_getpixel(const qt_ctx *c, int x, int y);       /* codigo de color 0..7 (Mode 4: 0, 2, 4, 7) */

/* ---- implementacion ---- */
extern int qt_use_asm;                                 /* 0 (por omision) = referencia en C; 1 = ensamblador (requiere -DQT_ASM; rows8/rows4 sin verificar) */
extern int qt_fast_hits;                               /* cuantas veces se uso la ruta rapida de celdas (para pruebas) */

/* ---- interfaz con el ensamblador (los desplazamientos son fijos: ver doc/internals.md; solo QL, long/punteros de 4 bytes) ---- */
typedef struct qt_glyph { const qt_u8 *rec; short x, pad; } qt_glyph;     /* 8 bytes; rec == NULL termina la lista */

typedef struct qt_js {      /* estado del justificado entre tramos de una linea */
    long extra, rem, nsp, acc, unit;
} qt_js;

typedef struct qt_job {     /* trabajo de qt_rows8/qt_rows4 */
    qt_u8 *dst;             /*  0 pixel B0 de la primera fila (B0 multiplo de 32) */
    long stride;            /*  4 */
    const qt_glyph *gl;     /*  8 */
    long r0, nrows;         /* 12 16 primera fila del glifo y numero de filas */
    long rowbytes;          /* 20 2 o 4 */
    long nl;                /* 24 longs de 32 pixeles del buffer */
    long l0, l1;            /* 28 32 rango de longs a escribir */
    const qt_u32 *clip;     /* 36 */
    const qt_u32 *box;      /* 40 NULL = sin fondo */
    long mode;              /* 44 0 transparente, 1 opaco (box), 2 XOR */
    long pw, qw;            /* 48 52 palabra de la tinta y del papel */
    qt_u32 *buf;            /* 56 nl + 1 longs de trabajo */
} qt_job;

typedef struct qt_cjob {    /* trabajo de qt_cells8/qt_cells4 */
    qt_u8 *dst;             /*  0 primera fila de la primera celda (x multiplo de 8) */
    long stride;            /*  4 */
    const qt_u8 *blob;      /*  8 fuente QLF1 FIXED8 */
    const qt_u8 *s;         /* 12 */
    long n;                 /* 16 */
    long nrows;             /* 20 */
    long mode;              /* 24 0 transparente, 1 opaco, 2 XOR */
    long pw, qw;            /* 28 32 palabras de color (Mode 8: 16 bits repetidos en el long; Mode 4: 16 bits) */
    const qt_u32 *fm;       /* 36 tabla de mascaras (256 longs; solo Mode 8) */
} qt_cjob;

long qt_layout_c(const qt_u8 *blob, const qt_u8 *s, long n, long x, qt_js *js, qt_glyph *out);
void qt_rows8_c(qt_job *j);
void qt_rows4_c(qt_job *j);
long qt_cells8_c(qt_cjob *j);
long qt_cells4_c(qt_cjob *j);
#ifdef QT_ASM
long qt_layout_a(const qt_u8 *blob, const qt_u8 *s, long n, long x, qt_js *js, qt_glyph *out);
void qt_rows8_a(qt_job *j);
void qt_rows4_a(qt_job *j);
long qt_cells8_a(qt_cjob *j);
long qt_cells4_a(qt_cjob *j);
#endif

#endif
