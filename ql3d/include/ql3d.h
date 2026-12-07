/*
 * ql3d.h - Motor 3D generico para Sinclair QL (68008 @ 7.5 MHz), modo 8 (256x256, 8 colores)
 *
 * C89 estricto, compatible con c68/XTC68 (qcc). Sin float, sin long long, sin //.
 * Documentacion completa: doc/ (empezar por doc/README.md y doc/api.md)
 *
 * Convenciones numericas:
 *   - i16 = short (16 bit), i32 = long (32 bit en c68). NUNCA se usa 'int' en estructuras
 *     compartidas con ensamblador.
 *   - Angulos: u8 (0..255 = 360 grados). Matrices 3x3: i16[9], fila-mayor, formato 2.14 (16384 = 1.0).
 *   - Espacio de vista: x derecha, y arriba, z hacia dentro de la pantalla. Unidades arbitrarias (i16).
 *   - Caras: vertices en sentido ANTIHORARIO visto desde fuera del objeto (mano derecha).
 */
#ifndef QL3D_H
#define QL3D_H

#ifdef QL3D_HOST                 /* pruebas en PC de 64 bit: mismos anchos que en el QL */
typedef signed char i8;
typedef short i16;
typedef int i32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#else
typedef char i8;
typedef short i16;
typedef long i32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
#endif

/* ---------------------------- limites duros ---------------------------- */
#define QL3D_ROW_BYTES   128     /* bytes por fila de pantalla en modo 8 (256 px * 4 bit) */
#define QL3D_MAX_W       256     /* ancho maximo de la ventana 3D en pixeles (multiplo de 4) */
#define QL3D_MAX_H       256     /* alto maximo */
#define QL3D_MAX_VERTS   128     /* vertices por modelo */
#define QL3D_MAX_POLY    15      /* puntos por cara */
#define QL3D_MAX_OBJECTS 32      /* objetos en la lista de escena */
#define QL3D_NPATTERNS   64      /* entradas de la tabla de colores/patrones */
#define QL3D_ZNEAR_MIN   16      /* z minima admisible para el plano cercano */
#define QL3D_ZMAX        32000   /* z maxima (pz + radio) */
#define QL3D_CLAMP       16384   /* las coordenadas proyectadas se saturan a [-16384, 16383] */

/* ---------------------------- formato de modelo ----------------------------
 * Un modelo es un bloque de bytes (big-endian), apuntado por 'const u8 *':
 *   +0  u8   nverts            1..128
 *   +1  u8   shift             0..7  (escala 2^shift unidades de vista por unidad de modelo)
 *   +2  u16  radius            radio de la esfera envolvente, en unidades de vista
 *   +4  u8   dotcolour         indice de patron usado si el objeto es sub-pixel
 *   +5  u8   reserved (0)
 *   +6  nverts * (i8 x, i8 y, i8 z)
 *   luego caras, terminadas por un byte 0:
 *       u8  flags_n   bits 0-3 = n (1..15 puntos), bit4 QL3D_F_2SIDED, bit5 QL3D_F_DEPENDENT, bit6 QL3D_F_ALT
 *       u8  colour    indice de patron 0..63
 *       [u8 colour2]  solo si QL3D_F_ALT: color usado en los frames con ql3d_alt != 0
 *       u8  idx[n]    indices de vertice (0-based)
 *   Tipos de cara segun n:
 *       n = 1   punto: un pixel del color (colour & 7); sin orientacion
 *       n = 2   linea: del vertice idx[0] al idx[1], color solido (colour & 7); sin orientacion (siempre se dibuja)
 *       n >= 3  poligono convexo relleno con el patron 'colour'; orientado (se descarta si da la espalda, salvo QL3D_F_2SIDED).
 *               n = 3 usa un camino propio (triangulo) que da exactamente los mismos pixeles que el poligono general.
 *   Los puntos y las lineas tambien pueden ser dependientes (QL3D_F_DEPENDENT): se dibujan solo si la ultima cara
 *   rellena no dependiente se dibujo (antenas, canones, marcas).
 */
#define QL3D_F_2SIDED    0x10
#define QL3D_F_DEPENDENT 0x20
#define QL3D_F_ALT       0x40
#define QL3D_HDR         6

/* ---------------------------- estado global ----------------------------
 * Estas estructuras las lee/escribe el ensamblador: NO cambiar orden ni tipos
 * (offsets documentados en doc/internals.md y en asm/ql3d_asm.s).
 */
typedef struct ql3d_state {
    u8  *base;      /*  0: direccion del pixel (0,0) de la ventana en el buffer activo */
    i16  width;     /*  4: ancho de ventana (px, multiplo de 4, <=256) */
    i16  height;    /*  6: alto de ventana (<=256) */
    i16  cx;        /*  8: centro de proyeccion x (relativo a la ventana) */
    i16  cy;        /* 10: centro de proyeccion y */
    i16  dmin;      /* 12: primera fila tocada en este frame (rectangulo sucio) */
    i16  dmax;      /* 14: ultima fila tocada */
    i16  alt;       /* 16: 0/1 alterna cada frame (color alterno / dither temporal) */
    i16  dwl;       /* 18: primera palabra (columna/4) tocada en este frame */
    i16  dwr;       /* 20: ultima palabra tocada */
    /* ---- privado (lo usa la implementacion; no tocar) ---- */
    i16  cur;       /* 22: buffer en el que se dibuja */
    i16  nbuf;      /* 24: 1 = un solo buffer, 2 = doble buffer */
    i16  x0;        /* 26: origen de la ventana en la pantalla (px) */
    i16  y0;        /* 28 */
    i16  fx;        /* 30: focal x (px) */
    i16  fy;        /* 32: focal y */
    i16  fs;        /* 34: floor(log2(max(fx,fy))) */
    i16  znear;     /* 36 */
    i16  started;   /* 38 */
    u8  *scr[2];    /* 40: pantallas */
    i16  dirty[2][4];/* 48: por buffer: rmin, rmax, wl, wr del ultimo frame dibujado en el */
    i16  last[4];   /* 64: rectangulo que tenia ese buffer antes (para ql3d_blit_to) */
    u32  bgpat;     /* 72: patron de fondo (palabra duplicada) */
} ql3d_state;       /* 76 bytes */

typedef struct ql3d_obj {
    i16  m[9];      /*  0: matriz de proyeccion (filas X*Fx/2^fs, -Y*Fy/2^fs, Z), 2.14 */
    i32  tx;        /* 18: sesgo del dividendo X = px*Fx */
    i32  ty;        /* 22: sesgo del dividendo Y = -py*Fy */
    i16  tz;        /* 26: pz */
    i16  shx;       /* 28: 14 - shift - fs  (desplazamiento a la derecha de X e Y) */
    i16  shz;       /* 30: 14 - shift       (desplazamiento a la derecha de Z) */
} ql3d_obj;         /* 32 bytes */

extern ql3d_state ql3d_s;
extern ql3d_obj   ql3d_o;
extern i16        ql3d_proj[QL3D_MAX_VERTS * 4];   /* x,y,z,(pad) proyectados por vertice (8 bytes) */
extern i16        ql3d_pts[QL3D_MAX_POLY * 2];     /* buffer de puntos de la cara en curso (x,y) */
extern u32        ql3d_pat[QL3D_NPATTERNS * 2];    /* por color: long par, long impar (word duplicado) */
typedef struct ql3d_sobj {              /* objeto de la lista de escena (16 bytes) */
    const u8 *model;                    /*  0 */
    const i16 *rot;                     /*  4 */
    i16 x, y, z;                        /*  8,10,12 */
    i16 pad;                            /* 14 */
} ql3d_sobj;
extern ql3d_sobj  ql3d_scene[QL3D_MAX_OBJECTS];
extern u8         ql3d_order[QL3D_MAX_OBJECTS];    /* indices en orden de pintor */
extern i16        ql3d_nscene;
extern const i16  ql3d_sintab[320];
extern const u16  ql3d_recip[256];

/* Las funciones estan declaradas en ql3d_api.h (sin guarda de inclusion para poder declarar tambien las versiones *_c). */
#include "ql3d_api.h"

#endif
