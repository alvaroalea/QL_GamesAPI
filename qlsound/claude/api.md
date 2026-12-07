# API resumida (`include/psg.h`)

```c
/* placa */
const psg_desc_t *psg_search(void);                         /* NULL si no hay PSG / sin PLAT_QL */
psg_u32 psg_board_clock(int id);
void psg_desc_make(psg_desc_t *d, int id, psg_u32 clock, volatile psg_u8 *base);  /* clock 0 = de la placa; base NULL = fija */
/* ids: PSG_ID_NONE QLION PISTORM QSOUND QIMSI USER.  Relojes: QSOUND 750000, QIMSI 2000000, QLION 2500000 */

/* control */
int  psg_init(const psg_desc_t *d);              /* 0 ok */
int  psg_play(const unsigned char *song, int loop); /* 0 ok, -1 cabecera/RES/opciones no soportadas */
void psg_stop(void);
void psg_pause(int mode);                         /* PSG_HOLD | PSG_MUTE */
void psg_resume(void);
void psg_tick(void);                              /* 50/60 Hz */
void psg_fade(int speed);                         /* 1 paso de volumen cada `speed` ticks; 0 cancela */
int  psg_mark(void);                              /* ultimo MARK n o -1 */
int  psg_playing(void);

/* efectos: flujo A de una cancion PSG1, en el canal C */
int  psg_sfx(const unsigned char *sfx, int loop);
void psg_sfx_stop(void);
int  psg_sfx_playing(void);

/* gancho opcional a la interrupcion de 50 Hz (psg_irq.h + src/psg_irq.s; as68) */
void psg_irq_on(void (*fn)(void));                /* normalmente psg_irq_on(psg_tick); si ya hay gancho solo cambia fn */
void psg_irq_off(void);                           /* SIEMPRE antes de salir */

/* pruebas */
const psg_u16 *psg_period_table(void);            /* PSG_TABLE_LEN = 96*PSG_RES */
unsigned psg_noise_period(int n);                 /* n 0..31 */
```

Macros de configuración: `PSG_RES` (1,2,4,8; def. 4), `PSG_OPT_NOISE`, `PSG_OPT_ENV` (def. 1), `PLAT_QL`, `PSG_QLION_LEGACY`, `PSG_SYSVARS_FN`.
Notas 0..95 (`PSG_NOTES`): 0 = do 32,70 Hz, 45 = la 440 Hz.
