# Referencia de la API (`include/psg.h`)

Tipos: `psg_u8`, `psg_s8`, `psg_u16`, `psg_u32` (`long` en c68; `unsigned int` en PC de 64 bits). C89 estricto; `int` = 32 bits en c68.

## Descriptor de placa

```c
typedef struct psg_desc {
    int              id;     /* PSG_ID_* */
    psg_u32          clock;  /* Hz del PSG */
    psg_writer_t     write;  /* void (*)(const psg_desc_t *d, int reg, int val): escribe UN registro (0..13) */
    volatile psg_u8 *base;   /* dirección de E/S (QSound: PIA) */
} psg_desc_t;
```

`enum { PSG_ID_NONE, PSG_ID_QLION, PSG_ID_PISTORM, PSG_ID_QSOUND, PSG_ID_QIMSI, PSG_ID_USER }`.
Relojes por defecto: `PSG_CLOCK_QSOUND` 750000, `PSG_CLOCK_QIMSI` 2000000, `PSG_CLOCK_QLION` 2500000 (PiStorm usa el de QSound).

| Función | Descripción |
|---|---|
| `const psg_desc_t *psg_search(void)` | Detecta la placa solo con lecturas, en orden QLiont/Next, PiStorm, QSound, QIMSI. `NULL` si no hay PSG o si no está compilado con `-DPLAT_QL`. Descriptor estático. |
| `psg_u32 psg_board_clock(int id)` | Reloj por defecto de la placa (0 si no es placa). |
| `void psg_desc_make(psg_desc_t *d, int id, psg_u32 clock, volatile psg_u8 *base)` | Descriptor a mano. `clock = 0`: el de la placa. `base = NULL`: la dirección fija de la placa (QSound exige la del PIA = bloque + `$2000`). Para un writer propio (PC, pruebas): `id = PSG_ID_USER` y `d->write = f`. |

## Control

| Función | Descripción |
|---|---|
| `int psg_init(const psg_desc_t *d)` | Calcula tabla de periodos y de ruido para `d->clock`, deja el chip en silencio. 0 = ok. Llamar antes que cualquier otra. |
| `int psg_play(const unsigned char *song, int loop)` | Empieza una canción `PSG1`. 0 = ok; −1 si la cabecera es inválida, el `RES` difiere del compilado, o usa ruido/envolvente no compilados. `loop = 0`: un `JMP` acaba el canal; `1`: se respeta. |
| `void psg_stop(void)` | Para la música y silencia el chip (no corta el efecto). |
| `void psg_pause(int mode)` | `PSG_HOLD` (congela) o `PSG_MUTE` (silencia el chip mientras dura la pausa). |
| `void psg_resume(void)` | Sale de la pausa. |
| `void psg_tick(void)` | Un tick de música (50/60 Hz). |
| `void psg_fade(int speed)` | Baja un paso de volumen cada `speed` ticks hasta callar y parar la música. `0` cancela. En modo envolvente el fade solo puede callar el canal. |
| `int psg_mark(void)` | Último `MARK n` ejecutado (0..255) o −1. |
| `int psg_playing(void)` | 1 si hay música en marcha (también en pausa). |

## Efectos

| Función | Descripción |
|---|---|
| `int psg_sfx(const unsigned char *sfx, int loop)` | Toca el flujo A de la canción `PSG1` `sfx` en el canal C hasta que acabe. 0 = ok. |
| `void psg_sfx_stop(void)` | Corta el efecto. |
| `int psg_sfx_playing(void)` | 1 si suena un efecto. |

La música no debe usar el canal C. Música y efecto pueden ser ficheros distintos (cada flujo guarda su canción).

## Gancho de interrupción (opcional: `include/psg_irq.h` + `src/psg_irq.s`)

Solo QL con QDOS; se ensambla con `as68` y se enlaza aparte.

| Función | Descripción |
|---|---|
| `void psg_irq_on(void (*fn)(void))` | Enlaza `fn` en la lista de interrupciones sincronizadas (`MT.LPOLL`): se llama 50 veces por segundo en modo supervisor, con pila propia de 2 KB y todos los registros guardados. Si ya hay gancho, solo cambia `fn`. Normalmente `psg_irq_on(psg_tick)`. |
| `void psg_irq_off(void)` | Lo quita (`MT.RPOLL`); no hace nada si no hay. **Hay que llamarla antes de salir.** |

`fn` no puede llamar al sistema operativo ni a la biblioteca de C. Un solo gancho por programa. Si el programa ya tiene su propio gancho de 50 Hz, llama a `psg_tick()` desde él y no uses este.

## Utilidades para pruebas

`const psg_u16 *psg_period_table(void)` (`PSG_TABLE_LEN` = 96·`PSG_RES` palabras), `unsigned psg_noise_period(int n)` (n = 0..31).

## Constantes del formato

Ver [song-format.md](song-format.md): `PSG_OP_*`, `PSG_DUR(n)`, `PSG_INS(n)`, `PSG_E_*`, `PSG_X_*`, `PSG_F_*`.

## Volumen y notas

- Volumen del canal = `macro − (15 − VOLMAX) − fade`, saturado a 0 (resta saturada; sin multiplicar).
- Notas 0..95; nota 0 = do de 32,70 Hz, nota 45 = la 440 Hz. A 2,5 MHz las notas 0–2 se recortan a periodo 4095.
