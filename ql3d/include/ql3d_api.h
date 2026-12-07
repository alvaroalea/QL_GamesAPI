/* ql3d_api.h - prototipos de la API. SIN guarda de inclusion (ver ql3d_ref.h): se incluye desde ql3d.h y,
 * en las pruebas, otra vez tras ql3d_ref.h para declarar las versiones de referencia en C (sufijo _c). */

/* ---------------------------- inicializacion ---------------------------- */
/* Define la ventana 3D (x0 y w multiplos de 4; w<=256, h<=256) y los dos buffers de pantalla.
 * screen0/screen1: base de pantallas de 32 KB (ej. 0x20000 y 0x28000). screen1 puede ser NULL (un solo buffer). */
void ql3d_init(u8 *screen0, u8 *screen1, i16 x0, i16 y0, i16 w, i16 h);
/* Proyeccion: focal en pixeles (>=16, <=500) y aspecto x/y *256 (192 = pixeles de modo 8, 256 = cuadrado). */
void ql3d_set_projection(i16 focal, i16 aspect256);
/* Plano cercano (>= QL3D_ZNEAR_MIN). Objetos que lo cruzan se descartan enteros. */
void ql3d_set_znear(i16 znear);
/* Tabla de patrones: indice 0..63 = (word par, word impar) de 4 pixeles. */
void ql3d_pat_default(void);                      /* 0..7 solidos, 8..35 tramados 50% de pares (a<b) */
void ql3d_pat_set(i16 idx, u16 even, u16 odd);
u16  ql3d_pixels(i16 c0, i16 c1, i16 c2, i16 c3); /* word de modo 8 con 4 colores 0..7 (G=4,R=2,B=1) */

/* ---------------------------- frame ---------------------------- */
/* Rectangulo sucio: cada frame recuerda las filas Y las columnas (palabras de 4 px) que ha tocado; begin solo borra
 * ese rectangulo y blit_to solo copia el de este frame mas el del anterior. Con un objeto pequeno en una ventana
 * grande el borrado y la copia cuestan lo que mide el objeto, no la ventana. */
void ql3d_begin(u16 bg);          /* elige el buffer de dibujo, limpia SOLO el rectangulo sucio, alt ^= 1 */
u8  *ql3d_end(void);              /* devuelve la base (pantalla completa) del buffer recien dibujado */
void ql3d_blit_to(u8 *dst_screen);/* copia la ventana del buffer dibujado a otra pantalla (modo sin page flip) */

/* ---------------------------- matrices ---------------------------- */
void ql3d_mat_identity(i16 *m);
void ql3d_mat_rotx(i16 *m, u8 a);
void ql3d_mat_roty(i16 *m, u8 a);
void ql3d_mat_rotz(i16 *m, u8 a);
void ql3d_mat_mul(i16 *r, const i16 *a, const i16 *b);       /* r = a*b (r puede ser a o b) */
void ql3d_mat_euler(i16 *m, u8 pitch, u8 yaw, u8 roll);      /* m = Rz(roll) * Rx(pitch) * Ry(yaw) */
void ql3d_mat_transpose(i16 *r, const i16 *a);
void ql3d_mat_vec(const i16 *m, const i16 *v3, i16 *out3);   /* out = m*v (v en unidades enteras) */

/* ---------------------------- dibujo de objetos ---------------------------- */
/* Dibuja un modelo con orientacion rot (matriz objeto->vista) y posicion (px,py,pz) en espacio de vista.
 * Devuelve numero de caras dibujadas (poligonos, lineas y puntos), 0 si solo se pinto un punto (objeto sub-pixel)
 * o no se dibujo nada, -1 si se descarto (fuera de campo / plano cercano). */
i32 ql3d_draw(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz);

/* Variantes: ql3d_prepare() rellena ql3d_o (-1 descartado, 0 punto pintado, 1 listo); permite montar pipelines propios
 * (ql3d_xform + ql3d_faces / ql3d_wire). ql3d_draw_wire dibuja solo aristas (sin relleno). */
i32 ql3d_prepare(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz);
i32 ql3d_draw_wire(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz, i16 colour);

/* Lista de escena con orden de pintor (de lejos a cerca por z del centro). */
void ql3d_scene_reset(void);
i16  ql3d_scene_add(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz);  /* indice o -1 si llena */
i32  ql3d_scene_draw(void);                                                    /* nº de objetos dibujados */

/* ---------------------------- primitivas 2D ---------------------------- */
void ql3d_plot(i16 x, i16 y, i16 colour);
void ql3d_line(i16 x0, i16 y0, i16 x1, i16 y1, i16 colour);     /* con recorte; color solido 0..7 */
void ql3d_wire(const u8 *model, i16 colour);                    /* aristas (caras frontales) del ultimo ql3d_xform */

/* ---------------------------- nucleos (los usa ql3d_draw; utiles para montar pipelines y para pruebas) ---------------------------- */
/* Cada funcion de esta API existe en dos versiones con el mismo comportamiento bit a bit: la de ensamblador
 * (asm/ql3d_asm.s, nombre normal) y la de referencia en C (src/ql3d.c compilado con -DQL3D_REF: sufijo _c). */
i32  ql3d_poly(i32 n, const i16 *pts, u32 pat_even, u32 pat_odd, i32 twosided);       /* rellena 1 poligono convexo (n >= 3) */
i32  ql3d_tri(const i16 *p0, const i16 *p1, const i16 *p2, u32 pat_even, u32 pat_odd, i32 twosided);   /* triangulo: puntos (x,y) */
void ql3d_xform(const u8 *model);                 /* transforma+proyecta todos los vertices a ql3d_proj[] */
i32  ql3d_faces(const u8 *model);                 /* recorre las caras y las dibuja; devuelve cuantas dibujo */
void ql3d_clear(i32 y0, i32 y1, i32 wl, i32 wr, u32 pat);   /* borra filas y0..y1 y palabras wl..wr de la ventana con pat */
void ql3d_blit(u8 *dst, i32 y0, i32 y1, i32 wl, i32 wr);    /* copia ese rectangulo de la ventana (base) a dst (base de la ventana destino) */
