/*
 * psg_play.c -- player de musica en C (api_sound, secciones 5-9). Version 1 de las tres previstas (C, C+ensamblador, ensamblador).
 *
 * El player solo escribe en el shadow (sh[0..13]); solo psg_flush() y el writer tocan el chip, y solo los registros que cambian.
 * psg_tick() no llama al sistema operativo ni a la libreria de C, no multiplica ni divide.
 */
#include "psg.h"

#define NCH   3
#define DEPTH 4

typedef struct {
    const psg_u8 *sg;                       /* cancion a la que pertenece (instrumentos y saltos); la del efecto es otra */
    const psg_u8 *sp;                       /* siguiente byte del flujo */
    const psg_u8 *md;                       /* datos de la macro del instrumento actual */
    const psg_u8 *st_p[DEPTH];              /* pila: CALL guarda el retorno, LOOP el inicio del cuerpo */
    psg_u8  st_n[DEPTH];                    /* 0 = CALL; n > 0 = repeticiones que quedan de un LOOP */
    psg_u16 ticks;                          /* ticks que quedan de la nota actual; 0 = leer el flujo */
    psg_u16 dur;                            /* duracion actual */
    psg_u8  sd;                             /* profundidad de la pila */
    psg_u8  ins, volmax;
    psg_s8  transp;
    psg_u8  note;                           /* nota base (sin transposicion) */
    psg_u8  moff, dlen, ls, le;             /* macro: posicion, longitud y bucle de sustain */
    psg_u8  held;                           /* nota viva */
    psg_u8  on;                             /* macro en curso */
    psg_u8  done;                           /* el flujo llego a STOP */
    psg_u8  loop;                           /* un JMP del flujo se respeta (si no, es el final) */
} Chan;

static Chan ch[NCH];
static Chan fx;                             /* efecto: un flujo mas, que suena en el canal C del chip */
static psg_u8 fx_on;
static const psg_desc_t *dev;
static psg_u16 ptab[PSG_TABLE_LEN];         /* palabras: direccion par */
static psg_u8  ntab[32];
static psg_u8  sh[14];                      /* shadow R0..R13 */
static psg_u8  chip[14];                    /* lo que tiene el chip */
static psg_u16 dirty;                       /* bit r = escribir R(r) aunque no cambie */
static psg_u8  r13_fire;                    /* disparar R13 en este tick */
static psg_u8  env_active;                  /* algun canal esta en modo envolvente */
static volatile psg_u8 lock;
static psg_u8  paused, running;
static int     mark = -1;
static psg_u8  fade_speed, fade_cnt, fade_att;

/* 2^(-k/96) en Q15 */
static const psg_u16 inv96[96] = {
    32768, 32532, 32298, 32066, 31835, 31606, 31379, 31153,
    30929, 30706, 30485, 30266, 30048, 29832, 29618, 29405,
    29193, 28983, 28774, 28567, 28362, 28158, 27955, 27754,
    27554, 27356, 27159, 26964, 26770, 26577, 26386, 26196,
    26008, 25821, 25635, 25451, 25268, 25086, 24905, 24726,
    24548, 24372, 24196, 24022, 23849, 23678, 23507, 23338,
    23170, 23004, 22838, 22674, 22511, 22349, 22188, 22028,
    21870, 21713, 21556, 21401, 21247, 21095, 20943, 20792,
    20643, 20494, 20347, 20200, 20055, 19911, 19767, 19625,
    19484, 19344, 19205, 19066, 18929, 18793, 18658, 18524,
    18390, 18258, 18127, 17996, 17867, 17738, 17611, 17484,
    17358, 17233, 17109, 16986, 16864, 16743, 16622, 16503
};

const psg_u16 *psg_period_table(void) { return ptab; }
unsigned psg_noise_period(int n) { return ntab[n & 31]; }

/* ---- acceso al chip ---- */
static void psg_flush(void)
{
    int r;

    for (r = 0; r < 13; r++) {
        if (sh[r] != chip[r] || (dirty & (1U << r))) {
            dev->write(dev, r, sh[r]);
            chip[r] = sh[r];
        }
    }
    if (r13_fire || (dirty & (1U << 13))) {     /* R13 reinicia la envolvente: solo al disparar (o al reanudar con envolvente) */
        dev->write(dev, 13, sh[13]);
        chip[13] = sh[13];
    }
    dirty = 0;
    r13_fire = 0;
}

static void psg_quiet(void)                     /* shadow en silencio y a escribirlo todo */
{
    int r;

    for (r = 0; r < 14; r++) sh[r] = 0;
    sh[7] = 0x3F;
    dirty = 0x1FFF;
    r13_fire = 0;
    env_active = 0;
}

/* ---- init: tablas segun el reloj (solo enteros; en init el coste no importa) ----
 * periodo(p) = round(clock / (16 f)), f = 440 * 2^((nota - 45)/12), p = nota*RES. Se parte del periodo de la nota 0 en punto fijo
 * Q4 (f0 = 32,703 Hz) y se multiplica por 2^(-k/(12 RES)) (tabla Q15) y se desplaza por la octava. Coincide con el oraculo +-1. */
int psg_init(const psg_desc_t *d)
{
    psg_u32 c16, p0, v;
    int p, oct, k, steps = 12 * PSG_RES, sh_;

    if (!d || !d->write || d->clock < 100000UL || d->clock > 4200000UL) return -1;
    lock++;
    dev = d;
    c16 = d->clock >> 4;
    p0 = (c16 * 16000UL + 16351UL) / 32703UL;           /* periodo de la nota 0 por 16 */
    for (p = 0; p < PSG_TABLE_LEN; p++) {
        oct = p / steps;
        k = (p % steps) * (96 / steps);
        sh_ = 19 + oct;
        v = (p0 * (psg_u32)inv96[k] + (1UL << (sh_ - 1))) >> sh_;
        ptab[p] = (psg_u16)(v < 1 ? 1 : v > 4095 ? 4095 : v);
    }
    for (p = 0; p < 32; p++) {                          /* ruido: valores pensados para 2 MHz, escalados al reloj */
        v = ((psg_u32)p * (d->clock / 1000UL) + 1000UL) / 2000UL;
        ntab[p] = (psg_u8)(p == 0 ? 0 : v < 1 ? 1 : v > 31 ? 31 : v);
    }
    running = 0;
    paused = 0;
    fade_speed = fade_att = fade_cnt = 0;
    for (p = 0; p < 14; p++) chip[p] = 0;
    psg_quiet();
    psg_flush();
    lock--;
    return 0;
}

/* ---- lectura de flujos ---- */
static psg_u16 rd16(const psg_u8 *p) { return (psg_u16)(((psg_u16)p[0] << 8) | p[1]); }

static void note_on(Chan *c, int n)
{
    const psg_u8 *ins;

    c->note = (psg_u8)n;
    c->held = 1;
    c->on = 1;
    c->moff = 0;
    ins = c->sg + rd16(c->sg + rd16(c->sg + 14) + (c->ins << 1));
    c->dlen = ins[0]; c->ls = ins[1]; c->le = ins[2];
    c->md = ins + 3;
}

static void note_off(Chan *c)
{
    c->held = 0;
    if (c->le > c->ls && c->moff < c->le) c->moff = c->le;
}

/* lee opcodes hasta consumir una nota, un silencio, un mantener o el final */
static void fetch(Chan *c)
{
    int op, n;

    for (;;) {
        op = *c->sp++;
        if (op < PSG_OP_REST) { note_on(c, op); c->ticks = c->dur; return; }
        if (op >= 0xC0) { c->ins = (psg_u8)(op - 0xC0); continue; }
        if (op >= 0x80) { c->dur = (psg_u16)(op - 0x80 + 1); continue; }
        switch (op) {
        case PSG_OP_REST: note_off(c); c->ticks = c->dur; return;
        case PSG_OP_HOLD: c->ticks = c->dur; return;
        case PSG_OP_CALL:
            n = rd16(c->sp); c->sp += 2;
            if (c->sd < DEPTH) { c->st_p[c->sd] = c->sp; c->st_n[c->sd++] = 0; }
            c->sp = c->sg + n;
            break;
        case PSG_OP_RET:
            if (c->sd && c->st_n[c->sd - 1] == 0) c->sp = c->st_p[--c->sd];
            break;
        case PSG_OP_JMP:
            n = rd16(c->sp);
            if (!c->loop) { c->done = 1; note_off(c); c->ticks = 0; return; }       /* SUPUESTO: loop = 0, el salto es el final */
            c->sp = c->sg + n;
            break;
        case PSG_OP_LOOP:
            n = *c->sp++;
            if (c->sd < DEPTH) { c->st_p[c->sd] = c->sp; c->st_n[c->sd++] = (psg_u8)(n ? n : 1); }
            break;
        case PSG_OP_ENDLOOP:
            if (c->sd && c->st_n[c->sd - 1]) {
                if (--c->st_n[c->sd - 1]) c->sp = c->st_p[c->sd - 1]; else c->sd--;
            }
            break;
        case PSG_OP_STOP: c->done = 1; note_off(c); c->sp--; c->ticks = 0; return;
        case PSG_OP_TRANSP: c->transp = (psg_s8)*c->sp++; break;
        case PSG_OP_VOLMAX: c->volmax = (psg_u8)(*c->sp++ & 15); break;
        case PSG_OP_MARK: mark = *c->sp++; break;
        case PSG_OP_DUR16: c->dur = rd16(c->sp); c->sp += 2; break;
        default: break;                                                      /* reservados: sin argumentos */
        }
    }
}

/* silencia la musica (canales A y B); el chip entero solo si no hay un efecto sonando en el canal C */
static void quiet_music(void)
{
    if (fx_on) {
        sh[8] = sh[9] = 0;
        sh[7] |= 0x1B;
        dirty |= 0x380;
    } else psg_quiet();
}

static void chan_init(Chan *c, const psg_u8 *s, int stream, int loop)
{
    c->sg = s;
    c->sp = s + rd16(s + 8 + 2 * stream);
    c->md = s;
    c->sd = 0;
    c->ticks = 0;
    c->dur = 1;
    c->ins = 0;
    c->volmax = 15;
    c->transp = 0;
    c->note = 0;
    c->moff = c->dlen = c->ls = c->le = 0;
    c->held = c->on = c->done = 0;
    c->loop = (psg_u8)(loop != 0);
}

/* ---- tick ---- */
void psg_tick(void)
{
    static psg_u8 env_shift;
    int k, n, pitch, per, vol, nvol[NCH], mix, att, e, x, alive;
    int env_owner = -1, env_per = 0, env_shape = 0, env_fire = 0;
    Chan *c;
    const psg_u8 *m;

    if (lock || paused || (!running && !fx_on)) return;
    mix = 0x3F;
    for (n = NCH; n >= 0; n--) {                        /* efecto (n = 3, canal C), C, B, A: el ultimo en escribir el ruido y la envolvente es A */
        k = n == NCH ? NCH - 1 : n;
        c = n == NCH ? &fx : &ch[n];
        vol = 0;
        nvol[k] = 0;
        per = -1;
        if (n == NCH ? !fx_on : (!running || (k == NCH - 1 && fx_on))) {      /* sin efecto; sin musica; o el efecto ocupa el canal C */
            if (n < NCH && !running && !(k == NCH - 1 && fx_on)) sh[8 + k] = 0;
            continue;
        }
        if (!c->done && c->ticks == 0) fetch(c);
        if (c->on) {
            if (c->moff >= c->dlen) c->on = 0;
            else {
                m = c->md + c->moff;
                e = *m++;
                x = (e & PSG_E_EXT) ? *m++ : 0;
                pitch = (int)c->note * PSG_RES + c->transp;           /* TRANSP en pasos de 1/RES */
                if (x & PSG_X_PITCH) pitch += (psg_s8)*m++;
                if (pitch < 0) pitch = 0; else if (pitch > PSG_TABLE_LEN - 1) pitch = PSG_TABLE_LEN - 1;
                per = ptab[pitch];
                if (x & PSG_X_NOISE) {
#if PSG_OPT_NOISE
                    sh[6] = ntab[*m++ & 31];
#else
                    m++;
#endif
                }
                if (e & PSG_E_NOISE) mix &= ~(8 << k);
                if (e & PSG_E_TONE) mix &= ~(1 << k);
                att = (15 - c->volmax) + fade_att;      /* SUPUESTO: resta saturada */
                vol = (e & 15) - att;
                if (vol < 0) vol = 0;
                if (x & PSG_X_ENV) {
                    int ev = *m++;

                    if (e & PSG_E_ENV) { env_shape = ev & 15; env_shift = (psg_u8)((ev >> 4) & 7); env_fire = ev & 0x80; }
                }
                nvol[k] = vol;
#if PSG_OPT_ENV
                if ((e & PSG_E_ENV) && att < 15) {      /* modo envolvente: el volumen lo manda el generador (bit 4) */
                    env_owner = k;
                    env_per = per >> env_shift;
                    vol = 0x10;
                }
#endif
                c->moff = (psg_u8)(m - c->md);
                if (c->held && c->le > c->ls && c->moff >= c->le) c->moff = c->ls;
            }
        }
        sh[8 + k] = (psg_u8)vol;
        if (per >= 0) { sh[k << 1] = (psg_u8)(per & 255); sh[(k << 1) + 1] = (psg_u8)(per >> 8); }
        if (c->ticks) c->ticks--;
    }
    sh[7] = (psg_u8)mix;
#if PSG_OPT_ENV
    env_active = 0;
    if (env_owner >= 0) {                               /* un solo generador: los demas canales vuelven a su volumen normal */
        env_active = 1;
        if (env_per < 1) env_per = 1;
        sh[11] = (psg_u8)(env_per & 255);
        sh[12] = (psg_u8)(env_per >> 8);
        if (env_fire) { sh[13] = (psg_u8)env_shape; r13_fire = 1; }
        for (k = 0; k < NCH; k++)
            if (k != env_owner && sh[8 + k] == 0x10) sh[8 + k] = (psg_u8)nvol[k];
    }
#endif
    if (fx_on && fx.done && !fx.on) fx_on = 0;          /* el efecto ha acabado: el canal C queda libre */
    alive = 0;
    for (k = 0; k < NCH; k++) if (!ch[k].done || ch[k].on) alive = 1;
    if (!running) alive = 1;                            /* (sin musica: no hay nada que parar) */
    if (running && fade_speed && ++fade_cnt >= fade_speed) {
        fade_cnt = 0;
        if (fade_att < 15) fade_att++;
        if (fade_att >= 15) alive = 0;                  /* callo del todo: fin de la cancion */
    }
    if (!alive) {
        running = 0;
        quiet_music();
    }
    psg_flush();
}

/* ---- API principal ---- */
int psg_play(const unsigned char *s, int loop)
{
    int k, f;

    if (!dev || !s) return -1;
    if (s[0] != 'P' || s[1] != 'S' || s[2] != 'G' || s[3] != '1' || s[4] != 1 || s[5] != PSG_RES) return -1;
    f = s[6];
    if (((f & PSG_F_NOISE) && !PSG_OPT_NOISE) || ((f & PSG_F_ENV) && !PSG_OPT_ENV)) return -1;
    lock++;
    for (k = 0; k < NCH; k++) chan_init(&ch[k], s, k, loop);
    mark = -1;
    fade_speed = fade_att = fade_cnt = 0;
    paused = 0;
    running = 0;
    quiet_music();
    running = 1;
    lock--;
    return 0;
}

void psg_stop(void)
{
    lock++;
    running = 0;
    paused = 0;
    quiet_music();
    if (dev) psg_flush();
    lock--;
}

void psg_pause(int mode)
{
    lock++;
    if (running && !paused) {
        paused = 1;
        if (mode == PSG_MUTE) {                         /* silencio en el chip; el shadow queda intacto */
            dev->write(dev, 7, 0x3F);
            chip[7] = 0x3F;
        }
    }
    lock--;
}

void psg_resume(void)
{
    lock++;
    if (running && paused) {
        paused = 0;
        dirty = 0x1FFF;                                 /* reescribir todo el shadow en el siguiente tick */
        if (env_active) dirty |= 1U << 13;              /* R13 solo si la envolvente estaba activa (reescribirlo la reinicia) */
    }
    lock--;
}

void psg_fade(int speed)
{
    lock++;
    fade_speed = (psg_u8)(speed < 0 ? 0 : speed > 255 ? 255 : speed);
    fade_cnt = 0;
    if (!fade_speed) fade_att = 0;
    lock--;
}

int psg_mark(void) { return mark; }
int psg_playing(void) { return running; }

/* ---- efectos: el flujo A de una cancion PSG1 suena en el canal C del chip mientras dure (la musica no debe usar el C) ---- */
int psg_sfx(const unsigned char *s, int loop)
{
    int f;

    if (!dev || !s) return -1;
    if (s[0] != 'P' || s[1] != 'S' || s[2] != 'G' || s[3] != '1' || s[4] != 1 || s[5] != PSG_RES) return -1;
    f = s[6];
    if (((f & PSG_F_NOISE) && !PSG_OPT_NOISE) || ((f & PSG_F_ENV) && !PSG_OPT_ENV)) return -1;
    lock++;
    chan_init(&fx, s, 0, loop);
    fx_on = 1;
    lock--;
    return 0;
}

void psg_sfx_stop(void)
{
    lock++;
    if (fx_on) {
        fx_on = 0;
        sh[10] = 0;
        sh[7] |= 4 | 0x20;
        dirty |= 1U << 10;
        if (dev) psg_flush();
    }
    lock--;
}

int psg_sfx_playing(void) { return fx_on; }
