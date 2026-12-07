# qlmouse — guía para IAs

Librería de ratón para Sinclair QL (68008). C89 estricto (xtc68/`qcc`: `int`/`long` de 32 bits, sin `//`, sin `long long`, sin float) + ensamblador `as68`. Prefijo `qmo_` / `QMO_`. API completa en `include/qlmouse.h` (la única cabecera; comentarios útiles) y `doc/api.md`.

| Quieres… | Lee / haz |
|---|---|
| Usarla en un juego | [usage.md](usage.md) (recetas y contratos) |
| Ver todas las funciones | [api.md](api.md) (resumen) y `include/qlmouse.h` |
| Cambiar la librería | [maintenance.md](maintenance.md) |
| Integrarla en QL_XCom / QL_SCUMM / QL_SpaceCrusade | `doc/integration.md` |
| Saber qué es seguro afirmar | sección «Estado» abajo |

## Mapa
`include/qlmouse.h` (API) · `src/qlmouse.c` (drivers de ratón, teclado, estado) · `src/qlmouse_ptr.c` (puntero, superficies) · `src/qlmouse_hw.s` (**ensamblador escrito a mano**: tarea 50 Hz, interrupción externa QIMI/Thor, KEYROW, Minerva) · `src/qlmouse_hwpc.c` (**misma lógica que el ensamblador**, para PC) · `src/qlmouse_int.h` · `tests/qmo_test.c` · `qltest/` (sQLux) · `examples/`.

## Reglas
- Un ratón, una interfaz: el programa solo ve `qmo_*`. Nada de `#ifdef` por tipo de ratón en el código del juego.
- Si se cambia la lógica de las interrupciones externas, cambiar **a la vez** `qlmouse_hw.s` y `qlmouse_hwpc.c` (`qmo_sim_qimi_irq`, `qmo_sim_thor_irq`), y repetir `make test` **y** `make qltest`.
- Todo lo que escribe la interrupción (`hw_*` en `qlmouse.c`) lo escribe solo `hw_poll`; `qmo_update` solo lee. No añadir escrituras desde `qmo_update` a esas variables.
- Nada de libc ni de llamadas al sistema en el camino de `irq_tick`/`hw_poll` (se ejecutan en una interrupción con pila de 2 KB).
- Dibujar el puntero solo desde el bucle principal.
- C89: declaraciones al principio del bloque; qcc: rutas relativas cortas (`-Iinclude -Isrc`); puede salir con 0 aunque falle, comprobar que se genera el fichero.
- No inventar verificación: di siempre qué se ha ejecutado.

## Estado (sé honesto con ello)
- **Verificado en PC** (`make test`, 2108 comprobaciones, también con ASan/UBSan): paquetes QIMSI (resincronización, rueda, 3 botones, clic rápido), QIMI, Thor, cuadratura mICE, teclado (cursores y F1–F5), límites, velocidad, doble clic, tarea de 50 Hz simulada y el puntero contra un oráculo pixel a pixel en Modo 4 y 8 (incluye recorte y puntero propio).
- **Verificado en sQLux** (`make qltest`): el ensamblador real con QIMSI, QIMI y Thor (posición final y botones exactos, doble clic), mICE (detección; movimiento 85–100 % con `qmo_clock_on` + `qmo_mice_calibrate`), KEYROW (cursores y F1–F5), puntero dibujado en la pantalla real en los dos modos (revisado a ojo en un volcado).
- **No verificado**: nada en **QL real** con esta librería; **Minerva con F3** (dos páginas) no se consiguió arrancar en sQLux, solo se probó la lógica con variables del sistema simuladas (el cambio de página es copia literal del de `ql3d`, que sí se probó en sQLux); botón central de QIMI y mICE; rueda (el emulador no la genera); `QMO_O_QLION_ENABLE`; la autodetección puede dar un falso positivo de QIMSI con otra ROM en el puerto de ROM.
- No incluido: ratón del Pointer Environment, Q68, dibujo del puntero desde la interrupción, punteros mayores de 16×16.
