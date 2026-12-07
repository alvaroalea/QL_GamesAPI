/*
 * psg_ql.c -- prueba en el QL real (o emulador con PSG): detecta la placa, la imprime y toca una escala de do mayor con pausa y fade.
 * Compilar con qcc -DPLAT_QL (make ql-check). Sin probar en maquina: los tiempos usan clock() de C68 (CLOCKS_PER_SEC ticks por segundo).
 * psg_tick() deberia ir en la interrupcion de 50 Hz; aqui se llama desde el bucle principal para no depender de ensamblador.
 */
#include <stdio.h>
#include <time.h>
#include "psg.h"

static const unsigned char scale[] = {
    'P', 'S', 'G', '1', 1, PSG_RES, 0, 50,
    0, 22, 0, 33, 0, 34, 0, 16,                          /* flujos A, B y C; tabla de instrumentos en 16 */
    0, 18,                                               /* instrumento 0 */
    1, 0, 1, PSG_E_TONE | 15,                            /* organo: un dato de sustain */
    PSG_INS(0), PSG_DUR(10), 36, 38, 40, 41, 43, 45, 47, 48, PSG_OP_STOP,
    PSG_OP_STOP,
    PSG_OP_STOP
};

static void wait_ticks(int n)
{
    clock_t t0 = clock(), step = CLOCKS_PER_SEC / 50;
    long done = 0;

    while (done < n) {
        if (clock() - t0 >= (done + 1) * step) { psg_tick(); done++; }
    }
}

int main(void)
{
    static const char *names[] = { "ninguna", "QLion/Next", "PiStorm", "QSound", "QIMSI Gold", "usuario" };
    const psg_desc_t *d = psg_search();

    if (!d) { printf("no se detecta ningun PSG\n"); return 1; }
    printf("placa: %s, reloj %lu Hz\n", names[d->id], (unsigned long)d->clock);
    if (psg_init(d) || psg_play(scale, 0)) { printf("error al iniciar\n"); return 1; }
    wait_ticks(100);
    psg_pause(PSG_MUTE);  printf("pausa\n");  wait_ticks(50);
    psg_resume();         printf("sigue\n");  wait_ticks(60);
    psg_fade(3);          printf("fade\n");
    while (psg_playing()) wait_ticks(1);
    printf("fin\n");
    return 0;
}
