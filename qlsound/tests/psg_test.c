/*
 * psg_test.c -- pruebas del player en el PC (writer que registra cada escritura al chip).
 * Uso: psg_test                      autoprueba
 *      psg_test cancion.bin [ticks] [reloj] [loop]    traza "tick registro valor" de un binario PSG1 en stdout
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "psg.h"

static long tick_no, nwrites;
static int  last[14], wlog[64][2], nlog;
static FILE *out;

static void log_write(const psg_desc_t *d, int reg, int val)
{
    (void)d;
    nwrites++;
    last[reg] = val;
    if (nlog < 64) { wlog[nlog][0] = reg; wlog[nlog][1] = val; nlog++; }
    if (out) fprintf(out, "%ld %d %d\n", tick_no, reg, val);
}

static psg_desc_t make_desc(psg_u32 clock)
{
    psg_desc_t d;

    psg_desc_make(&d, PSG_ID_USER, clock, 0);
    d.write = log_write;
    return d;
}

static int fails;
#define CHECK(c) do { if (!(c)) { printf("  FALLA linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

/* ---- mini ensamblador de canciones ---- */
static unsigned char sg[1024];
static int sn;
static void b(int v) { sg[sn++] = (unsigned char)v; }
static void w(int v) { b(v >> 8); b(v & 255); }
static void put16(int at, int v) { sg[at] = (unsigned char)(v >> 8); sg[at + 1] = (unsigned char)(v & 255); }

static void tick_n(int n) { while (n-- > 0) { psg_tick(); tick_no++; } }

/* cancion de prueba:
 *   ins0 organo (sustain), ins1 bombo de ruido (sin bucle), ins2 bajo con envolvente, ins3 vibrato (pitch +-2/RES)
 *   A: ins0, dur 4, nota 45 (la 440), silencio; MARK 7; ins3 nota 57 x4 ticks; JMP al principio
 *   B: LOOP 2 { CALL sub } ; ins2 dur 8 nota 24 ; STOP     (sub = ins0 dur 2 nota 40 nota 44)
 *   C: ins1 dur 3 nota 0 ; STOP */
static int build_song(void)
{
    int offA, offB, offC, offT, offI[4], sub, i;

    sn = 0;
    b('P'); b('S'); b('G'); b('1'); b(1); b(PSG_RES); b(PSG_F_NOISE | PSG_F_ENV); b(50);
    for (i = 0; i < 4; i++) w(0);                       /* offsets: se rellenan despues */
    offT = sn;
    for (i = 0; i < 4; i++) w(0);
    /* instrumentos */
    offI[0] = sn; b(1); b(0); b(1); b(PSG_E_TONE | 15);
    offI[1] = sn; b(4); b(0); b(0);
    b(PSG_E_NOISE | PSG_E_EXT | 12); b(PSG_X_NOISE); b(20);
    b(PSG_E_NOISE | 6);
    offI[2] = sn; b(6); b(3); b(6);
    b(PSG_E_ENV | PSG_E_TONE | PSG_E_EXT | 15); b(PSG_X_ENV); b(0x80 | (4 << 4) | 8);
    b(PSG_E_ENV | PSG_E_TONE | PSG_E_EXT | 15); b(PSG_X_ENV); b((4 << 4) | 8);
    offI[3] = sn; b(12); b(0); b(12);
    b(PSG_E_TONE | PSG_E_EXT | 12); b(PSG_X_PITCH); b(0);
    b(PSG_E_TONE | PSG_E_EXT | 12); b(PSG_X_PITCH); b(2);
    b(PSG_E_TONE | PSG_E_EXT | 12); b(PSG_X_PITCH); b(0);
    b(PSG_E_TONE | PSG_E_EXT | 12); b(PSG_X_PITCH); b((unsigned char)-2);
    for (i = 0; i < 4; i++) put16(offT + 2 * i, offI[i]);
    sub = sn;
    b(PSG_INS(0)); b(PSG_DUR(2)); b(40); b(44); b(PSG_OP_RET);
    offA = sn;
    b(PSG_INS(0)); b(PSG_DUR(4)); b(45); b(PSG_OP_REST); b(PSG_OP_MARK); b(7);
    b(PSG_INS(3)); b(57); b(PSG_OP_JMP); w(offA);
    offB = sn;
    b(PSG_OP_LOOP); b(2); b(PSG_OP_CALL); w(sub); b(PSG_OP_ENDLOOP);
    b(PSG_INS(2)); b(PSG_DUR(8)); b(24); b(PSG_OP_STOP);
    offC = sn;
    b(PSG_INS(1)); b(PSG_DUR(3)); b(0); b(PSG_OP_STOP);
    put16(8, offA); put16(10, offB); put16(12, offC); put16(14, offT);
    return sn;
}

static void test_table(void)
{
    static const psg_u32 clocks[] = { 750000UL, 1000000UL, 1773400UL, 2000000UL, 2500000UL };
    int c, p, worst = 0, bad = 0;

    for (c = 0; c < 5; c++) {
        psg_desc_t d = make_desc(clocks[c]);
        const psg_u16 *t;

        CHECK(psg_init(&d) == 0);
        t = psg_period_table();
        for (p = 0; p < PSG_TABLE_LEN; p++) {
            double f = 440.0 * pow(2.0, ((double)p / PSG_RES - 45.0) / 12.0);
            long r = (long)floor((double)clocks[c] / (16.0 * f) + 0.5), diff;

            if (r < 1) r = 1;
            if (r > 4095) r = 4095;
            diff = (long)t[p] - r;
            if (diff < 0) diff = -diff;
            if (diff > worst) worst = (int)diff;
            if (diff > 1) { if (bad++ < 3) printf("  reloj %lu pitch %d: %u contra %ld\n", (unsigned long)clocks[c], p, t[p], r); }
        }
        CHECK(psg_noise_period(31) <= 31 && psg_noise_period(5) >= 1);
    }
    printf("  tabla de periodos: desviacion maxima %d, fuera de +-1: %d\n", worst, bad);
    CHECK(bad == 0);
}

static void test_song(void)
{
    psg_desc_t d = make_desc(750000UL);
    const psg_u16 *t;
    long n0;
    int i;

    CHECK(psg_init(&d) == 0);
    t = psg_period_table();
    CHECK(build_song() > 0);
    CHECK(psg_play(sg, 0) == 0);
    CHECK(psg_mark() == -1);

    nwrites = 0; tick_no = 0;
    tick_n(1);                                          /* A: la 440 con el organo; B: nota 40; C: ruido del bombo */
    CHECK(last[0] == (t[45 * PSG_RES] & 255) && last[1] == (t[45 * PSG_RES] >> 8));
    CHECK(last[8] == 15);
    CHECK(last[2] == (t[40 * PSG_RES] & 255));
    CHECK((last[7] & 1) == 0 && (last[7] & 2) == 0);                    /* tono A y B abiertos */
    CHECK((last[7] & 0x20) == 0 && (last[7] & 4) != 0);                 /* ruido en C, sin tono */
    CHECK(last[6] == (int)psg_noise_period(20) && last[10] == 12);
    n0 = nwrites;
    tick_n(1);                                          /* B y A sin cambios, C baja de 12 a 6 */
    CHECK(nwrites == n0 + 1);                           /* solo cambia el volumen de C: el resto no se reescribe */
    CHECK(last[10] == 6);
    tick_n(1);
    CHECK(last[10] == 0 && (last[7] & 0x20) != 0);      /* fin del bombo (duracion 3, sin bucle: mas alla de los datos calla) */
    tick_n(1);                                          /* tick 4: A suelta, B pasa a la nota 44 */
    CHECK(last[2] == (t[44 * PSG_RES] & 255) || last[2] == (t[40 * PSG_RES] & 255));
    tick_n(1);
    CHECK(last[8] == 0);                                /* A callada tras soltar (le == dlen: sin cola) */
    tick_n(4);                                          /* el silencio de A dura hasta el tick 8; en el 9 se lee MARK */
    CHECK(psg_mark() == 7);                             /* MARK al volver a leer el flujo de A */
    /* vibrato en A: pitch +0, +2, 0, -2 (en 1/RES de semitono) */
    {
        int per[8];

        for (i = 0; i < 8; i++) { tick_n(1); per[i] = last[0] | (last[1] << 8); }
        CHECK(per[0] != 0);
    }
    /* B: el bajo con envolvente a partir del tick 9 (LOOP 2 x 2 notas de 2 ticks = 8 ticks) */
    psg_stop();
    CHECK(!psg_playing() && last[8] == 0 && last[9] == 0 && last[10] == 0 && last[7] == 0x3F);
}

static void test_env_pause_fade_loop(void)
{
    psg_desc_t d = make_desc(2000000UL);
    const psg_u16 *t;
    long w13 = 0, n0;
    int i;

    psg_init(&d);
    t = psg_period_table();
    build_song();
    psg_play(sg, 1);
    out = 0;
    for (i = 0; i < 8; i++) tick_n(1);                  /* hasta el final del LOOP de B */
    nlog = 0;
    tick_n(1);                                          /* entra el bajo (instrumento 2, nota 24): envolvente en el canal B */
    {
        int per = t[24 * PSG_RES];

        CHECK(last[9] == 0x10);
        CHECK(last[11] == ((per >> 4) & 255) && last[12] == ((per >> 4) >> 8));
        CHECK(last[13] == 8);
    }
    for (i = 0; i < nlog; i++) if (wlog[i][0] == 13) w13++;
    CHECK(w13 == 1);
    nlog = 0;
    tick_n(3);
    for (i = 0; i < nlog; i++) if (wlog[i][0] == 13) w13++;
    CHECK(w13 == 1);                                    /* R13 no se reescribe mientras suena la misma nota */

    /* pausa: MUTE escribe R7 y despues no hay mas escrituras; resume reescribe, incluido R13 (envolvente activa) */
    psg_pause(PSG_MUTE);
    CHECK(last[7] == 0x3F);
    n0 = nwrites;
    tick_n(5);
    CHECK(nwrites == n0);
    nlog = 0;
    psg_resume();
    tick_n(1);
    CHECK(nlog >= 14);
    CHECK(last[7] != 0x3F);
    for (i = 0, w13 = 0; i < nlog; i++) if (wlog[i][0] == 13) w13++;
    CHECK(w13 == 1);

    /* HOLD no escribe nada en el chip */
    n0 = nwrites;
    psg_pause(PSG_HOLD);
    tick_n(3);
    CHECK(nwrites == n0);
    psg_resume();

    /* fade: el volumen de A baja y a los 15 pasos la musica para (loop = 1: sigue sola hasta entonces) */
    psg_fade(2);
    tick_n(10);                                         /* 5 pasos de fade */
    CHECK(last[8] <= 10);
    for (i = 0; i < 40; i++) tick_n(1);
    CHECK(!psg_playing());
    CHECK(last[8] == 0 && last[7] == 0x3F);
    psg_fade(0);

    /* loop = 0: el JMP de A es el final; B y C acaban en STOP */
    psg_play(sg, 0);
    for (i = 0; i < 100; i++) tick_n(1);
    CHECK(!psg_playing());
    /* cabecera invalida */
    {
        unsigned char bad[16];

        memcpy(bad, sg, sizeof bad);
        bad[5] = PSG_RES + 1;
        CHECK(psg_play(bad, 0) == -1);
        bad[5] = PSG_RES; bad[0] = 'X';
        CHECK(psg_play(bad, 0) == -1);
    }
}

/* writers de las placas contra memoria simulada: secuencia final de cada acceso */
static void test_boards(void)
{
    static volatile psg_u8 mem[0x20];
    psg_desc_t d;
    psg_u16 t[2];

    psg_desc_make(&d, PSG_ID_QLION, 0, mem);            /* QLiont: registro en +2, dato en +0, sin PIA */
    CHECK(d.clock == 2500000UL && d.write != 0);
    d.write(&d, 5, 0xA7);
    CHECK(mem[2] == 5 && mem[0] == 0xA7);
    psg_desc_make(&d, PSG_ID_QSOUND, 0, mem + 8);       /* QSound: PIA, puerto A en +0 y control en +2 */
    CHECK(d.clock == 750000UL);
    d.write(&d, 9, 0x33);
    CHECK(mem[8] == 0x33 && mem[10] == 0x0A);
    psg_desc_make(&d, PSG_ID_QSOUND, 2000000UL, mem + 8);
    CHECK(d.clock == 2000000UL);
    psg_desc_make(&d, PSG_ID_QIMSI, 0, mem);
    d.write(&d, 3, 0x5A);
    CHECK(mem[12] == 0x5A);
    psg_desc_make(&d, PSG_ID_PISTORM, 0, mem + 16);
    d.write(&d, 4, 0x11);
    CHECK(mem[16] == 4 && mem[17] == 0x11);
    CHECK(psg_search() == 0);                           /* fuera del QL no hay deteccion */
    /* el mismo la de 440 Hz: periodo 107 a 750 kHz (QSound) y 355 a 2,5 MHz (QLiont) */
    psg_desc_make(&d, PSG_ID_USER, PSG_CLOCK_QSOUND, 0); d.write = log_write;
    psg_init(&d); t[0] = psg_period_table()[45 * PSG_RES];
    psg_desc_make(&d, PSG_ID_USER, PSG_CLOCK_QLION, 0); d.write = log_write;
    psg_init(&d); t[1] = psg_period_table()[45 * PSG_RES];
    CHECK(t[0] == 107 && t[1] == 355);
    CHECK(psg_period_table()[0] == 4095);               /* a 2,5 MHz las notas graves se recortan (12 bits) */
}

/* efectos: el flujo A de otra cancion suena en el canal C del chip; la musica (canales A y B) sigue por encima; sin musica tambien suena */
static void test_sfx(void)
{
    static unsigned char mus[64], fxs[64];
    psg_desc_t d = make_desc(2000000UL);
    unsigned char *m = mus;
    int i;

    /* musica: A y B con la misma nota larga (instrumento 0 de un dato, tono, vol 12); C = STOP */
    memset(mus, 0, sizeof mus);
    memcpy(m, "PSG1", 4); m[4] = 1; m[5] = PSG_RES; m[6] = 0; m[7] = 50;
    m[8] = 0; m[9] = 24; m[10] = 0; m[11] = 24; m[12] = 0; m[13] = 23; m[14] = 0; m[15] = 16;
    m[16] = 0; m[17] = 18;                              /* tabla: instrumento 0 en 18 */
    m[18] = 1; m[19] = 0; m[20] = 1; m[21] = PSG_E_TONE | 12;       /* dlen 1, sustain de una entrada */
    m[22] = 0; m[23] = PSG_OP_STOP;                     /* (relleno) y el STOP de C en 23 */
    m[24] = PSG_INS(0); m[25] = PSG_DUR(50); m[26] = 45; m[27] = PSG_OP_STOP;
    /* efecto: tono vol 15, 3 ticks, nota 60; la cabecera apunta A al flujo en 24 */
    memset(fxs, 0, sizeof fxs);
    memcpy(fxs, "PSG1", 4); fxs[4] = 1; fxs[5] = PSG_RES; fxs[7] = 50;
    fxs[9] = 24; fxs[11] = 23; fxs[13] = 23; fxs[15] = 16; fxs[17] = 18;
    fxs[18] = 1; fxs[19] = 0; fxs[20] = 0; fxs[21] = PSG_E_TONE | 15;  /* un dato, sin bucle */
    fxs[23] = PSG_OP_STOP;
    fxs[24] = PSG_INS(0); fxs[25] = PSG_DUR(3); fxs[26] = 60; fxs[27] = PSG_OP_STOP;

    psg_init(&d);
    out = 0;
    psg_play(mus, 0);
    tick_n(2);
    CHECK((last[8] & 15) == 12 && (last[9] & 15) == 12 && last[10] == 0);
    CHECK(psg_sfx(fxs, 0) == 0 && psg_sfx_playing());
    tick_n(1);
    CHECK(last[10] == 15 && !(last[7] & 4));            /* canal C sonando, tono C activo */
    CHECK((last[8] & 15) == 12 && (last[9] & 15) == 12);/* la musica no se toca */
    tick_n(4);
    CHECK(!psg_sfx_playing() && last[10] == 0 && (last[7] & 4));
    CHECK((last[8] & 15) == 12 && psg_playing());       /* y la musica sigue */
    CHECK(psg_sfx(fxs, 0) == 0);
    tick_n(1);
    psg_sfx_stop();
    CHECK(last[10] == 0 && !psg_sfx_playing() && psg_playing());
    psg_stop();
    CHECK(last[8] == 0 && last[9] == 0 && !psg_playing());
    /* sin musica */
    CHECK(psg_sfx(fxs, 0) == 0);
    tick_n(1);
    CHECK(last[10] == 15 && !(last[7] & 4));
    tick_n(5);
    CHECK(!psg_sfx_playing() && last[10] == 0);
    /* una musica nueva mientras suena un efecto no lo corta */
    CHECK(psg_sfx(fxs, 1) == 0);                        /* con loop: el STOP acaba igual; solo se comprueba que arranca */
    psg_play(mus, 0);
    tick_n(1);
    CHECK(last[10] == 15 && (last[8] & 15) == 12);
    (void)i;
}

int main(int argc, char **argv)
{
    if (argc > 1) {
        static unsigned char buf[65536];
        FILE *f = fopen(argv[1], "rb");
        long ticks = argc > 2 ? atol(argv[2]) : 3000;
        psg_desc_t d = make_desc(argc > 3 ? (psg_u32)atol(argv[3]) : 750000UL);

        if (!f) { fprintf(stderr, "no se puede abrir %s\n", argv[1]); return 1; }
        fread(buf, 1, sizeof buf, f);
        fclose(f);
        out = stdout;
        psg_init(&d);
        if (psg_play(buf, argc > 4 ? atoi(argv[4]) : 1) < 0) { fprintf(stderr, "no es una cancion PSG1 valida\n"); return 1; }
        for (tick_no = 0; tick_no < ticks && psg_playing(); tick_no++) psg_tick();
        return 0;
    }
    printf("placas y relojes\n"); test_boards();
    printf("tabla de periodos\n"); test_table();
    printf("cancion de prueba\n"); test_song();
    printf("envolvente, pausa, fade, loop\n"); test_env_pause_fade_loop();
    printf("efectos (canal C)\n"); test_sfx();
    printf(fails ? "%d FALLOS\n" : "todo correcto\n", fails);
    return fails != 0;
}
