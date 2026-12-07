/* t_hw.c -- prueba en sQLux (68008 real emulado) del ensamblador de qlmouse: interrupcion de 50 Hz, interrupcion externa QIMI/Thor, QIMSI,
 * mICE, KEYROW, MT.INF y puntero en la pantalla real. Se compila con run.sh (DEV=QMO_QIMSI|QMO_QIMI|QMO_THOR|QMO_MICE|QMO_CURSORS|QMO_STARMOUSE).
 * Anota un registro en win1_mlog cada vez que cambia algo y un resumen al final. */
#include <stdio.h>
#include "qlmouse.h"

#ifndef DEV
#define DEV QMO_AUTO
#endif
#ifndef TICKS
#define TICKS 3000
#endif
#ifndef IRQ
#define IRQ 1
#endif
#define MAXREC 160

static int rec[MAXREC][7];
static int nrec;

int main(void)
{
    qmo_state_t s;
    int d, n, lastx = -1, lasty = -1, lastb = -1, i, nsurf;
    long t0;
    FILE *f;

    nsurf = qmo_surfaces_auto((void *)0x20000L);
    d = qmo_init(DEV, QMO_MODE8);
    qmo_set_cursor(qmo_cursor_std(QMO_CUR_ARROW));
    if (IRQ == 1) qmo_irq_on();
    if (IRQ == 2) { qmo_clock_on(); if (DEV == QMO_MICE) qmo_mice_calibrate(); }
    t0 = qmo_time();
    n = 0;
    while (qmo_time() - t0 < TICKS) {
        int ch;
        qmo_poll();
        qmo_get(&s);
        ch = (s.x != lastx || s.y != lasty || s.buttons != lastb || s.pressed || s.released || s.dclick || s.wheel);
        if (ch && nrec < MAXREC) {
            rec[nrec][0] = s.x; rec[nrec][1] = s.y; rec[nrec][2] = s.buttons; rec[nrec][3] = s.pressed;
            rec[nrec][4] = s.dclick; rec[nrec][5] = s.wheel; rec[nrec][6] = (int)(qmo_time() - t0);
            nrec++;
        }
        lastx = s.x; lasty = s.y; lastb = s.buttons;
        qmo_show(0);                            /* puntero en la pantalla real */
        n++;
    }
    qmo_hide(0);
    qmo_irq_off();
    f = fopen("win1_mlog", "w");
    if (f) {
        fprintf(f, "MLOG dev=%d(%s) nsurf=%d loops=%d irq=%d\n", d, qmo_name(d), nsurf, n, IRQ);
        fprintf(f, "MLOG presentes: qimsi=%d qimi=%d mice=%d detect=%d\n", qmo_present(QMO_QIMSI), qmo_present(QMO_QIMI), qmo_present(QMO_MICE), qmo_detect());
        for (i = 0; i < nrec; i++)
            fprintf(f, "MLOG x=%d y=%d b=%d pr=%d dc=%d wh=%d t=%d\n", rec[i][0], rec[i][1], rec[i][2], rec[i][3], rec[i][4], rec[i][5], rec[i][6]);
        fprintf(f, "MLOG %s\n", "fin");
        fclose(f);
    }
    qmo_shutdown();
    return 0;
}
