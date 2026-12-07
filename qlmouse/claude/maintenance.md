# qlmouse — mantenimiento y verificación

## Orden de trabajo
1. Cambiar la lógica en C (`src/qlmouse.c`, `src/qlmouse_ptr.c`). Si afecta a una rutina de interrupción, cambiar también `src/qlmouse_hw.s` **y** `src/qlmouse_hwpc.c` (misma lógica).
2. `make test` (PC; debe dar 0 fallos). Opcional: compilar con `-fsanitize=address,undefined`.
3. `make ql-check` (compila con `qcc` y `as68`) y `make example`.
4. `make qltest` (sQLux; ~2 min). Si no hay sQLux con el parche `SQLUX_MOUSE`, **dilo**: no está verificado el ensamblador.

## Añadir un tipo de ratón
- Constante en `qlmouse.h` (antes de `QMO_NDEV`, que se sube), nombre en `dev_names`, `qmo_present`, `qmo_detect` (solo si se puede detectar sin escribir), `qmo_init` (arranque), `hw_poll` (lectura), `qmo_shutdown` (parada).
- Si necesita interrupción externa: nueva rutina en `qlmouse_hw.s` (`qe_*`) y su versión C en `qlmouse_hwpc.c`; `qmo_hw_ext_on(kind)` elige la rutina.
- Pruebas: simulador en `tests/qmo_test.c` (función de lectura) + un caso en `qltest/check.sh` si el sQLux lo emula.
- Sentido de los ejes: `hw_cx` + = derecha, `hw_cy` + = abajo; botones `QMO_B_*`; llamar a `hw_set_buttons(mascara)` en cada lectura (cuenta los flancos).

## Cambiar el puntero
- Formato de pantalla en `doc/internals.md`. El oráculo de `tests/qmo_test.c` (`pset`, `oracle`) es independiente del código de producción: no derivarlo de él.
- Máximo 16×16 (el buffer de guardado es `QMO_CUR_MAX × 10` bytes: 5 palabras como mucho por fila en Modo 8).

## Herramientas de prueba en el QL (`qltest/`)
`run.sh DEV "guion"` (`SQLUX_MOUSE` = `"ms:dx,dy,botones;..."`, ms desde el arranque de sQLux), `KEYSEQ="seg d|u codigo;..."` para teclas, `SRC=` otro programa, `SHOT=seg` volcado de pantalla (`SQLUX_DUMP`, convertir con `../QL_SCUMM/tools/ql2png.py volcado.bin salida.png modo escala`), `IRQ=0|1|2`. El programa de prueba anota `MLOG ...` en `win1_mlog` y se lee con `strings` sobre el `.win`. Ojo: el marcador final no debe aparecer literal en el ejecutable (se imprime con `%s`).

## Pendiente / ideas
- Verificar en QL real (QIMSI, QIMI, Thor, mICE) y con Minerva F3 en el emulador.
- Dibujo del puntero desde la interrupción (con cerrojo), para QL_SCUMM.
- Ratón del Pointer Environment (`IOP.RPTR`), Q68 (`m_q68.c` de QL_Mac).
- Punteros mayores y de más colores; estiramiento automático para Modo 4.
