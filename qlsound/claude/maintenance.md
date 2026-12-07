# Mantener qlsound

## Verificación obligatoria tras cualquier cambio
```
make test          # player + writers en PC (gcc -std=c89 -pedantic -Wall -Wextra)
make test-pt3      # conversor: demo.pt3 -> bin -> player C (0,75 y 2,5 MHz)
make ql-check      # solo si hay xtc68 (qcc) instalado
```
Cualquier cambio que no pase `-std=c89 -pedantic` es un cambio roto (el compilador real es c68).

## Reglas
- `psg_play.c` sólo toca el shadow `sh[0..13]`; solo `psg_flush` y los writers tocan el chip, y solo lo que cambió (cada acceso al bus cuesta: hasta 8 por registro en algunas placas).
- `psg_tick` no debe llamar al SO ni a libc, ni multiplicar/dividir. La tabla de periodos se calcula en `psg_init` solo con enteros (nota 0 en Q4 × 2^(−k/96) en Q15); debe seguir coincidiendo con el oráculo ±1.
- Cambios de formato: documentar en `include/psg.h` **y** actualizar `tools/pt3conv.py`, `doc/song-format.md`, `claude/format.md`. Se ha cambiado antes: `TRANSP` va en 1/RES de semitono.
- Cambios de decisiones `[DECIDIDO]` de `doc/api_sound_spec.md`: consultar al autor.
- Detección de placas: solo lecturas, solo direcciones documentadas; no probado en hardware. La confirmación de la QSound exige `$4AFB0001` + "QSound" (`sig_qsound`); si la relajas, documenta por qué.
- `src/psg_irq.s`: sintaxis as68 (`bne.b`, no `.s`; `!` para comentarios; `.data4/.data2`; símbolos C con `_`). Conserva `d2-d7/a2-a6` (convenio c68) y salva todo en la rutina de interrupción.

## Oráculos
- PT3: `tools/pt3play.py` ≡ `QL_Mac/src/qamp/pt3.c` (`tools/check_pt3play.sh`, variable `MAC`).
- `pt3conv.py --verify` compila `tests/psg_test.c` + `src/*.c` y compara trazas.

## Pendiente
C+ensamblador y ensamblador puro; simulador Python propio del formato; conversor MIDI; SLIDE/vibrato; prioridades de efectos; modo absoluto de envolvente en el conversor.
