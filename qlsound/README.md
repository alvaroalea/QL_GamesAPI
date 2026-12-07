# qlsound — música y efectos PSG (AY-3-8910) para juegos de Sinclair QL

Librería en C89 (xtc68/`qcc`, también compila en PC con `gcc`) que reproduce música de 3 canales y efectos sobre un PSG compatible con el AY-3-8910 añadido al QL (QLiont/Next, PiStorm, QSound, QIMSI Gold). Incluye un conversor de módulos PT3 al formato binario propio (`PSG1`).

Estado: el player pasa sus pruebas en PC (`make test`) y compila con `qcc`; la detección y los writers **no están probados en hardware real**.

## Estructura

```
include/psg.h      API pública + definición del formato binario  (lo único que hay que incluir)
src/psg_play.c     player (shadow de registros, flush con diff, macros, pila CALL/LOOP, pausa, fade, SFX)
src/psg_board.c    detección de placa (psg_search) y writers por placa
src/psg_irq.s      OPCIONAL (as68): gancho a la interrupción de 50 Hz (psg_irq_on/psg_irq_off); cabecera include/psg_irq.h
tools/             conversor PT3 -> PSG1 (pt3conv.py) y reproductor PT3 en Python (pt3play.py)
examples/          psg_minimal.c (uso mínimo), psg_ql.c (prueba en máquina: detecta, imprime placa, toca una escala)
tests/             psg_test.c (PC), test_pt3conv.py, data/demo.pt3
doc/               documentación para personas
claude/            documentación para IAs (resúmenes cortos y reglas de trabajo)
Makefile           make test | test-pt3 | ql-check | example | clean
```

## Usarla en otro proyecto

1. Copia `include/psg.h`, `src/psg_play.c` y `src/psg_board.c` (o apunta tu Makefile a esta carpeta con `-I.../include`).
2. Compila con `-DPLAT_QL` para el QL (sin él, `psg_search()` devuelve `NULL`: útil para pruebas en PC).
3. Código:

```c
#include "psg.h"

const psg_desc_t *d = psg_search();     /* NULL si no hay PSG */
if (d && psg_init(d) == 0)
    psg_play(song, 1);                  /* song: bloque PSG1 en memoria; 1 = en bucle */
/* 50 veces por segundo (interrupción o bucle del juego): */
psg_tick();
```

`psg_tick()` no llama al sistema operativo: puede ir en una interrupción (`MT.LPOLL`). El API **no** se apropia de ninguna interrupción, pero trae un gancho opcional (`src/psg_irq.s`, `include/psg_irq.h`):

```c
psg_irq_on(psg_tick);   /* psg_tick() se llama solo 50 veces por segundo */
...
psg_irq_off();          /* siempre antes de salir */
```

## Documentación

- Personas: [`doc/README.md`](doc/README.md) (guía de inicio, referencia de la API, formato de canción, placas y relojes, conversor PT3).
- IAs: [`claude/README.md`](claude/README.md) (resumen operativo, contratos, trampas y cómo verificar cambios).
- Especificación original del diseño (borrador con decisiones y pendientes): [`doc/api_sound_spec.md`](doc/api_sound_spec.md).

## Comandos

    make test        # player en PC (gcc, C89 estricto)
    make test-pt3    # conversor PT3 -> PSG1 con tests/data/demo.pt3
    make ql-check    # solo comprueba que compila con xtc68
    make example     # examples/psg_ql.c y psg_minimal.c (con el gancho de interrupción) para el QL
