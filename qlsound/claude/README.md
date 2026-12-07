# qlsound — guía para IAs

Librería de música/efectos PSG (AY-3-8910) para Sinclair QL (68000/68008). C89 estricto (xtc68/`qcc`: `int` = 4 bytes, `long` = 4, sin `//`, sin `long long`, sin float).

Lee según el caso:

| Quieres… | Lee |
|---|---|
| Usar la librería en un juego | [usage.md](usage.md) (receta + contratos) y [api.md](api.md) |
| Generar o editar canciones/efectos `PSG1` | [format.md](format.md) |
| Cambiar la librería o el conversor | [maintenance.md](maintenance.md) |
| Saber qué es seguro afirmar | sección «Estado» abajo |

## Mapa de ficheros

- `include/psg.h` — API pública y formato binario (**única cabecera**).
- `src/psg_play.c` — player; `src/psg_board.c` — detección y writers; `src/psg_irq.s` + `include/psg_irq.h` — gancho opcional a la interrupción de 50 Hz (as68).
- `tools/pt3conv.py` — PT3 → PSG1; `tools/pt3play.py` — referencia en Python.
- `examples/psg_minimal.c`, `examples/psg_ql.c` — ejemplos; `tests/` — pruebas (`make test`, `make test-pt3`).
- `doc/` — documentación humana; `doc/api_sound_spec.md` — spec de diseño original (etiquetas `[DECIDIDO]` = requisito, no cambiar sin consultar al autor; `[BORRADOR]` = ajustable si se documenta; `[PENDIENTE]` = no inventar, preguntar).

## Estado (sé honesto con ello)

- Verificado en PC: periodos contra el oráculo (±1), canción, envolvente, pausa, fade, loop, SFX, writers contra memoria simulada, conversor (`make test`, `make test-pt3`).
- Compila con `qcc` (`make ql-check`).
- **No verificado en hardware real**: detección de placas, writers, tiempos. QSound usa la detección de `QL_XCom/docs/qsound_detection.md`, no la regla del documento.
- `psg_irq.s` solo se ha comprobado que ensambla y enlaza (`make ql-check`, `make example`); **no se ha ejecutado** en QDOS (viene de QL_SCUMM, que sí lo usa).
- Pendiente (no implementado): versiones C+ensamblador y ensamblador, simulador Python propio del formato, conversor MIDI, SLIDE, prioridades de efectos.
