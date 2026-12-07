# Usar qlsound en un proyecto

## Receta

1. Añade al build: `src/psg_play.c`, `src/psg_board.c`, `-Iinclude`; para el QL `-DPLAT_QL` (sin él `psg_search()` devuelve `NULL`).
2. `#include "psg.h"` (nada más).
3. Secuencia:
```c
const psg_desc_t *d = psg_search();           /* NULL = sin PSG: el juego debe seguir sin sonido */
if (d && psg_init(d) == 0) psg_play(song, 1);
/* cada 1/50 s: */ psg_tick();
```
4. Datos de canción: bloque `PSG1` (ver format.md), de `psg_play(song, loop)`; para efectos `psg_sfx(sfx, loop)`.

## Contratos que no debes romper

- `PSG_RES` compilado == byte `RES` de la canción (si no, `psg_play` devuelve −1). Por defecto 4. Se cambia con `-DPSG_RES=n` al compilar **player y conversor** (`--res n`).
- `psg_init` antes de `psg_play`/`psg_sfx`; llamar de nuevo si cambia el reloj (descriptor distinto).
- `psg_tick()` es el único que avanza la música. Frecuencia = la de la canción (cabecera +7 es informativo; las canciones del conversor asumen 50 Hz).
- Gancho de 50 Hz listo: `#include "psg_irq.h"`, enlazar `src/psg_irq.s`, `psg_irq_on(psg_tick)` tras `psg_init`/`psg_play`, `psg_irq_off()` antes de salir (si no, QDOS llama a código inexistente). No lo uses si el programa ya tiene su propio gancho: llama a `psg_tick()` desde él. `fn` corre en supervisor con pila propia de 2 KB.
- `psg_tick` puede ir en una interrupción (no usa SO ni libc, sin multiplicaciones). El resto de la API **no es reentrante** con respecto a `psg_tick`: llámala con la interrupción inhibida o desde la propia interrupción.
- El efecto (`psg_sfx`) ocupa el **canal C**. La música no debe usar el canal C si se van a lanzar efectos (mientras suena el efecto el flujo C no avanza).
- `psg_stop`/`psg_play` no cortan el efecto; `psg_sfx_stop` sí.
- `psg_play(song, 0)`: `JMP` = fin del canal. La música se para sola cuando acaban sus tres canales (`psg_playing()` pasa a 0). `loop = 1` para música en bucle.
- Los flujos son bytes sin alineación; **no leas/escribas palabras en direcciones impares** al construir datos. Las canciones pueden estar en cualquier dirección.
- Volumen = `macro − (15 − VOLMAX) − fade` saturado a 0.
- Reloj: no se mide; viene de la placa (`psg_search`) o de `psg_desc_make(..., clock, ...)`.
- Writer propio (pruebas/otra plataforma): `psg_desc_make(&d, PSG_ID_USER, clock, NULL); d.write = mi_writer;` con firma `void f(const psg_desc_t *, int reg, int val)`.

## Errores típicos

- Olvidar `-DPLAT_QL` ⇒ no se detecta nada en el QL.
- Canción generada con otro `RES` ⇒ `psg_play` = −1.
- Canción con ruido/envolvente y player compilado con `PSG_OPT_NOISE=0`/`PSG_OPT_ENV=0` ⇒ −1.
- Llamar a `psg_tick` antes de `psg_init` ⇒ comportamiento indefinido.

Ejemplos: `examples/psg_minimal.c` (música + efecto + pausa + fade), `examples/psg_ql.c` (detección e impresión de la placa).
