/*
 * qlmouse.h -- libreria de raton para Sinclair QL (68008). Modo 8 (256x256) y Modo 4 (512x256). C89 estricto (xtc68/qcc: int = long = 4 bytes).
 * Es la unica cabecera publica.
 *
 *   qmo_init(QMO_AUTO, QMO_MODE8);      elige el raton que haya (QIMSI, mICE, QIMI/QLiont, Thor) o, si no hay, cursores
 *   ...
 *   bucle del juego (una vez por fotograma):
 *       qmo_poll();                      lee el hardware y actualiza posicion, botones, rueda y doble clic
 *       if (qmo_pressed() & QMO_B_LEFT) ...
 *       qmo_hide(back);  dibujar el fotograma en la pantalla 'back';  qmo_show(back);   puntero con guardado de fondo
 *   al terminar: qmo_shutdown();         OBLIGATORIO si se uso QIMI/Thor o qmo_irq_on (quita las interrupciones)
 *
 * El resto del API es igual para todos los ratones: QMO_QIMSI, QMO_QIMI, QMO_MICE, QMO_THOR (hardware), QMO_CURSORS (cursores + espacio:
 * CTL1) y QMO_STARMOUSE (F1..F5: CTL2, el StarMouse genera esas teclas). Posicion siempre en pixeles de pantalla (x: 0..255 en Modo 8,
 * 0..511 en Modo 4; y: 0..255), origen arriba a la izquierda. Botones: izquierdo, derecho, central (+ rueda y doble clic).
 *
 * Puntero: se dibuja en "superficies" (paginas de pantalla, 32 KB cada una). Con Minerva arrancada con F3 hay dos ($20000 y $28000):
 * qmo_surfaces_auto() lo detecta y el puntero se guarda por separado en cada pagina, asi que el doble buffer funciona sin parpadeo.
 *
 * Interrupciones: qmo_irq_on() engancha una tarea de 50 Hz (y, para QIMI/Thor, la interrupcion externa que cuenta los pasos). No se
 * dibuja nada dentro de una interrupcion: solo se lee el hardware. El dibujo siempre se hace desde el bucle principal.
 *
 * Compilar para el QL con -DPLAT_QL (src/qlmouse.c, src/qlmouse_ptr.c y src/qlmouse_hw.s). Sin PLAT_QL (PC) el hardware es simulado
 * (ver "simulador" al final) y src/qlmouse_hwpc.c sustituye al ensamblador. No es reentrante (estado estatico).
 */
#ifndef QLMOUSE_H
#define QLMOUSE_H

typedef unsigned char  qmo_u8;
typedef unsigned short qmo_u16;
#if defined(__LP64__)
typedef unsigned int   qmo_u32;
#else
typedef unsigned long  qmo_u32;
#endif

#define QMO_MODE4 4
#define QMO_MODE8 8

/* ---- tipos de raton ---- */
enum {
    QMO_AUTO     = -1,  /* qmo_init: el primero que se detecte (QIMSI, mICE, QIMI en QLiont/Next, Thor) o QMO_CURSORS */
    QMO_NONE     = 0,
    QMO_QIMSI    = 1,   /* PS/2 en el puerto de ROM ($FEDD-$FEDF); 3 botones y rueda */
    QMO_QIMI     = 2,   /* QIMI ($1BF9C/$1BFBC/$1BFBE), tambien el de QLiont y core Next QL */
    QMO_MICE     = 3,   /* mICE de Eidersoft (puerto de ROM, $FFFE; se sondea) */
    QMO_THOR     = 4,   /* CST Thor (PIA 6821 en $FE040) */
    QMO_CURSORS  = 5,   /* teclado: cursores = mover, ESPACIO = izquierdo, ENTER = derecho, \ = central (joystick CTL1) */
    QMO_STARMOUSE = 6   /* teclado: F1 izq., F2 abajo, F3 der., F4 arriba, F5 = izquierdo, ENTER = derecho (CTL2 / StarMouse) */
};
#define QMO_NDEV 7      /* numero de valores validos de tipo (0..6) */

/* ---- botones (mascaras) ---- */
#define QMO_B_LEFT   1
#define QMO_B_RIGHT  2
#define QMO_B_MIDDLE 4

/* ---- opciones (qmo_set_options, ANTES de qmo_init) ---- */
#define QMO_O_QIMI_MIDDLE 0x01L  /* QIMI: leer el boton central ($1BF9C bit 6, 0 = pulsado). Sin confirmar en hardware real: por omision no se lee */
#define QMO_O_MICE_MIDDLE 0x02L  /* mICE: leer el boton central (bit 2 del puerto). Sin confirmar */
#define QMO_O_MICE_INVBTN 0x04L  /* mICE: botones invertidos (activos a 0) */
#define QMO_O_MICE_INVX   0x08L  /* mICE: invertir el eje X */
#define QMO_O_MICE_INVY   0x10L  /* mICE: invertir el eje Y */
#define QMO_O_QLION_ENABLE 0x20L /* QIMI en QLiont/Next: escribir 4 en $800060 (habilita el raton PS/2 de la placa) */
#define QMO_O_KB_MIDDLE   0x40L  /* teclado: la tecla \ es el boton central (si no, no hay central) */
#define QMO_O_AUTO_THOR   0x80L  /* QMO_AUTO / qmo_detect tambien prueban el Thor (la prueba ESCRIBE en $FE040-$FE044: por omision no se hace) */

/* ---- estado ---- */
typedef struct qmo_state {
    int x, y;            /* posicion del punto activo (hot spot), en pixeles de pantalla */
    int dx, dy;          /* movimiento en pixeles desde la lectura anterior de qmo_get */
    int buttons;         /* botones pulsados ahora (QMO_B_*) */
    int pressed;         /* botones pulsados (flanco) desde la lectura anterior */
    int released;        /* botones soltados (flanco) desde la lectura anterior */
    int dclick;          /* botones con doble clic desde la lectura anterior (su pulsacion tambien esta en 'pressed') */
    int wheel;           /* muescas de rueda desde la lectura anterior: + = hacia arriba (alejandose del usuario) */
    int px, py;          /* posicion de la ultima pulsacion */
} qmo_state_t;

/* ---- inicializacion ---- */
void        qmo_set_options(qmo_u32 opts);        /* QMO_O_*; antes de qmo_init */
int         qmo_present(int dev);                 /* 1 si el hardware de 'dev' parece estar (solo lecturas, salvo Thor: ver doc); teclado: 1 */
int         qmo_detect(void);                     /* primer raton de hardware presente, en el orden QIMSI, mICE, QIMI, Thor; QMO_NONE si ninguno */
int         qmo_init(int dev, int mode);          /* dev = QMO_AUTO o un tipo; mode = QMO_MODE4/QMO_MODE8. Devuelve el tipo activo, o -1 si no se pudo */
void        qmo_shutdown(void);                   /* quita interrupciones (QIMI/Thor/qmo_irq_on) y deja el puntero sin dibujar; se puede llamar siempre */
int         qmo_device(void);                     /* tipo activo (QMO_NONE si no se ha iniciado) */
const char *qmo_name(int dev);                    /* "QIMSI", "QIMI", "mICE", "Thor", "Cursores", "StarMouse", "ninguno" */

/* ---- lectura del hardware ---- */
void        qmo_poll(void);                       /* bucle principal: lee el hardware y actualiza el estado. Con qmo_irq_on solo actualiza */
void        qmo_update(void);                     /* solo actualiza el estado con lo que ya leyo el hardware/la interrupcion (y el teclado) */
int         qmo_irq_on(void);                     /* 0 = ok: tarea de 50 Hz que lee QIMSI y mICE (QIMI/Thor ya cuentan por su interrupcion externa) */
int         qmo_clock_on(void);                   /* solo el reloj de 50 Hz (tiempo del doble clic, qmo_mice_calibrate): el hardware se sigue leyendo en qmo_poll */
void        qmo_irq_off(void);                    /* quita la tarea de 50 Hz (de qmo_irq_on o de qmo_clock_on) */
void        qmo_tick(void);                       /* reloj propio: avanza 1 tick (50 Hz) el tiempo del doble clic; sin qmo_irq_on ni esta llamada, 1 por qmo_poll */
long        qmo_time(void);                       /* ticks transcurridos */

/* ---- posicion y botones ---- */
int         qmo_x(void);
int         qmo_y(void);
int         qmo_buttons(void);                    /* botones pulsados ahora (QMO_B_*) */
int         qmo_pressed(void);                    /* flancos de pulsacion desde la ultima llamada (y los pone a 0) */
int         qmo_released(void);                   /* idem, soltar */
int         qmo_dclick(void);                     /* idem, doble clic */
int         qmo_wheel(void);                      /* muescas de rueda desde la ultima llamada (+ = arriba) */
void        qmo_get(qmo_state_t *s);              /* todo lo anterior de una vez (consume flancos, rueda y movimiento) */
void        qmo_set_pos(int x, int y);            /* posicionado absoluto (se recorta a los limites) */
void        qmo_set_bounds(int x0, int y0, int x1, int y1);   /* el punto activo se mueve en [x0,x1] x [y0,y1] (inclusive); por omision toda la pantalla */
void        qmo_set_speed(int num, int den);      /* pixeles = cuentas * num / den (con resto acumulado); por omision 1/1; num > 0, den > 0 */
void        qmo_set_dclick(int ticks, int dist);  /* doble clic: maximo de ticks (50 Hz) y de pixeles (en cada eje) entre pulsaciones; 30 y 4 */
void        qmo_kbd_config(int step0, int accel, int stepmax);/* teclado: pixeles por lectura al empezar, lecturas por +1 de velocidad, maximo; 1, 6 y 6 */
void        qmo_mice_tune(long quiet, long maxn); /* mICE: lecturas seguidas sin cambio que terminan una rafaga y tope de lecturas por rafaga */
int         qmo_mice_calibrate(void);             /* mICE: mide las lecturas por tick (necesita reloj: qmo_irq_on o qmo_tick); 0 = ok, -1 = sin reloj */

/* ---- punteros ---- */
#define QMO_CUR_MAX 16                            /* ancho y alto maximos de un puntero */
typedef struct qmo_cursor {
    int w, h;                                     /* 1..QMO_CUR_MAX */
    int hx, hy;                                   /* punto activo dentro del dibujo */
    int ink, paper;                               /* colores QL de 3 bits (G=4, R=2, B=1); en Modo 4 solo G y R */
    qmo_u16 mask[QMO_CUR_MAX];                    /* fila r: bit 15 = columna 0; 1 = el pixel se dibuja */
    qmo_u16 inkbits[QMO_CUR_MAX];                 /* 1 = color 'ink', 0 = color 'paper' (solo donde mask = 1) */
} qmo_cursor_t;

enum { QMO_CUR_ARROW = 0, QMO_CUR_HAND, QMO_CUR_CROSS, QMO_CUR_WAIT, QMO_CUR_TEXT, QMO_CUR_TARGET, QMO_CUR_COUNT };

/* Crea un puntero desde dibujo ASCII: 'W' 'w' '#' = ink, 'X' 'x' 'o' = paper, cualquier otro caracter (espacio, '.') = transparente.
 * rows[r] tiene hasta QMO_CUR_MAX caracteres. Devuelve 0 o -1 (tamano fuera de rango). */
int                  qmo_cursor_make(qmo_cursor_t *c, const char *const *rows, int h, int hx, int hy, int ink, int paper);
const qmo_cursor_t  *qmo_cursor_std(int id);      /* puntero predefinido (QMO_CUR_*), NULL si id no vale */
void                 qmo_set_cursor(const qmo_cursor_t *c);   /* puntero activo (NULL = flecha). Si estaba dibujado, queda sin dibujar (vuelve a llamar a qmo_show) */
const qmo_cursor_t  *qmo_get_cursor(void);

/* ---- superficies, dibujo y borrado ---- */
#define QMO_MAXSURF 2
void   qmo_surface(int s, void *base);            /* direccion de la superficie s (0..QMO_MAXSURF-1); NULL = no existe. Por omision la 0 es $20000 en el QL */
int    qmo_surfaces_auto(void *screen);           /* superficie 0 = screen; si Minerva tiene dos paginas (F3) la 1 = screen + 32 KB. Devuelve cuantas hay (1 o 2). PC: 1 */
void  *qmo_surface_base(int s);
void   qmo_page_show(int s);                      /* QL con dos paginas: muestra la pagina s (bit 7 de $18063); sin dos paginas no hace nada. Alternativa a ql3d_present */
void   qmo_show(int s);                           /* dibuja el puntero en la superficie s en la posicion actual (guardando el fondo); si ya estaba dibujado en otro sitio, lo mueve */
void   qmo_hide(int s);                           /* borra el puntero de s: restaura el fondo guardado */
void   qmo_hide_all(void);
void   qmo_forget(int s);                         /* olvida el puntero dibujado en s SIN restaurar el fondo (el programa ya repinto toda la superficie) */
int    qmo_shown(int s);                          /* 1 si el puntero esta dibujado en s */
int    qmo_hit(int s, int x, int y, int w, int h);/* 1 si el puntero dibujado en s se solapa con el rectangulo (x, y, w, h) */
int    qmo_guard(int s, int x, int y, int w, int h);  /* si se solapa, lo borra y devuelve 1: el programa debe llamar a qmo_show(s) despues de dibujar */
void   qmo_set_visible(int on);                   /* 0 = el puntero no se dibuja (qmo_show lo borra y no pinta): menus solo con teclado, cinematicas... */
int    qmo_get_visible(void);

/* ---- simulador (solo PC, sin PLAT_QL): hardware simulado por funciones que pone el programa de pruebas ---- */
#ifndef PLAT_QL
extern qmo_u8 (*qmo_sim_read)(long addr);                 /* lectura de un byte de E/S */
extern void   (*qmo_sim_write)(long addr, qmo_u8 v);      /* escritura de un byte de E/S */
extern int    (*qmo_sim_keyrow)(int row);                 /* KEYROW: bits de la fila 0..7 */
extern int    qmo_sim_dual;                               /* 1 = simula Minerva con dos paginas */
extern int    qmo_sim_page;                               /* pagina visible simulada (la escribe qmo_page_show) */
void   qmo_sim_qimi_irq(void);                            /* una interrupcion externa de la QIMI (misma logica que la rutina del ensamblador) */
void   qmo_sim_thor_irq(void);                            /* idem, Thor */
void   qmo_sim_tick_irq(void);                            /* una interrupcion de 50 Hz (llama a la tarea de qmo_irq_on) */
int    qmo_sim_ext_installed(void);                       /* 1 si hay rutina de interrupcion externa enlazada */
int    qmo_sim_poll_installed(void);                       /* 1 si hay tarea de 50 Hz enlazada */
#endif

#endif
