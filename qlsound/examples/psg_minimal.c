/*
 * psg_minimal.c -- uso minimo de qlsound: detectar placa, tocar musica, lanzar un efecto, pausa y fade.
 *
 * Compilar para el QL:   qcc -DPLAT_QL -I../include psg_minimal.c ../src/psg_play.c ../src/psg_board.c -o psg_minimal
 * Con -DPSG_USE_IRQ (y src/psg_irq.s en el enlace) psg_tick() va enganchado a la interrupcion de 50 Hz y el bucle de abajo solo espera.
 * (en PC psg_search() devuelve NULL: el programa avisa y sale; sirve para comprobar que compila.)
 *
 * El player no se apropia de la interrupcion: llama a psg_tick() 50 veces por segundo (aqui, desde el bucle principal;
 * en un juego real, desde una interrupcion MT.LPOLL o desde el bucle del fotograma).
 */
#include <stdio.h>
#include "psg.h"
#ifdef PSG_USE_IRQ
#include "psg_irq.h"      /* gancho opcional a la interrupcion de 50 Hz (src/psg_irq.s) */
#endif

/* Cancion minima PSG1: canal A toca una escala con el instrumento 0 (un organo de volumen 15); B y C solo hacen STOP. */
static const unsigned char music[] = {
    'P', 'S', 'G', '1', 1, PSG_RES, 0, 50,
    0, 22, 0, 33, 0, 34, 0, 16,         /* offsets de flujo A, B, C y de la tabla de instrumentos */
    0, 18,                               /* tabla de instrumentos: instrumento 0 en el offset 18 */
    1, 0, 1, PSG_E_TONE | 15,            /* instrumento 0: dlen=1, ls=0, le=1, un dato (tono, volumen 15) */
    PSG_INS(0), PSG_DUR(10), 36, 38, 40, 41, 43, 45, 47, 48, PSG_OP_STOP,   /* flujo A */
    PSG_OP_STOP,                         /* flujo B */
    PSG_OP_STOP                          /* flujo C */
};

/* Efecto: el flujo A de una cancion PSG1 suena en el canal C del chip (la musica no debe usar el canal C). */
static const unsigned char beep[] = {
    'P', 'S', 'G', '1', 1, PSG_RES, 0, 50,
    0, 22, 0, 28, 0, 29, 0, 16,
    0, 18,
    1, 0, 1, PSG_E_TONE | 15,
    PSG_INS(0), PSG_DUR(8), 69, PSG_DUR(8), 81, PSG_OP_STOP,
    PSG_OP_STOP,
    PSG_OP_STOP
};

#ifdef PSG_USE_IRQ
#include <time.h>
static void run_ticks(int n)                    /* espera n ticks; la interrupcion llama a psg_tick() */
{
    clock_t t0 = clock(), w = (clock_t)n * (CLOCKS_PER_SEC / 50);
    while (clock() - t0 < w) { }
}
#else
static void run_ticks(int n) { while (n-- > 0) psg_tick(); /* aqui deberia esperar 20 ms entre ticks */ }
#endif

int main(void)
{
    const psg_desc_t *d = psg_search();          /* detecta QLiont/Next, PiStorm, QSound o QIMSI */

    if (!d) { printf("no hay PSG\n"); return 1; }
    if (psg_init(d) != 0) return 1;              /* calcula tablas para el reloj de la placa */
    if (psg_play(music, 0) != 0) return 1;       /* loop = 0: el JMP del flujo acaba el canal */
#ifdef PSG_USE_IRQ
    psg_irq_on(psg_tick);                        /* a partir de aqui psg_tick() se llama solo */
#endif

    run_ticks(100);
    psg_sfx(beep, 0);                            /* efecto sobre el canal C */
    run_ticks(50);
    psg_pause(PSG_MUTE);  run_ticks(25);         /* pausa silenciando el chip */
    psg_resume();
    psg_fade(2);                                 /* baja un paso de volumen cada 2 ticks y para */
#ifdef PSG_USE_IRQ
    while (psg_playing()) { }
    psg_irq_off();                               /* siempre antes de salir */
#else
    while (psg_playing()) psg_tick();
#endif
    psg_stop();
    return 0;
}
