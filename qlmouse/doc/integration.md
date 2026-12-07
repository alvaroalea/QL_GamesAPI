# Integración en QL_XCom, QL_SCUMM y QL_SpaceCrusade

La librería sustituye al código de ratón propio de cada proyecto (que viene de `QL_Mac` y `QL_Heroquest`). Este documento dice qué pieza de cada uno corresponde a qué función de `qlmouse`; **no se ha tocado ninguno de los tres proyectos**.

## Tabla de equivalencias

| Necesidad | QL_XCom (`xc_gfx.h`, `xc_asm.s`) | QL_SCUMM (`game3.c`, `ql_asm.s`) | QL_SpaceCrusade (`hal_ql.c`) | qlmouse |
|---|---|---|---|---|
| Elegir ratón | `MOUSE_NONE/QIMSI/QIMI`, `plat_mouse_set` | `mouse_kind`, `qimsi\|qimi\|none` | `HAL_MOUSE_*`, `hal_mouse_set`, variable `M$` | `qmo_init(tipo, modo)`; `qmo_shutdown()` |
| Leer | `mouse_poll(&dx,&dy)`, `qimsi_read`, `ql_qimi_take` | `irq_tick` (QIMSI/QIMI, 50 Hz) | `qimsi_read`, `ql_qimi_*` | `qmo_poll()` (o `qmo_irq_on()` + `qmo_update()`) |
| Posición | `ms_x, ms_y` | `ms_x, ms_y` | `cx, cy` | `qmo_x()`, `qmo_y()`, `qmo_set_pos` |
| Botones / clic | `EV_CLICK`, `EV_RCLICK`, doble clic en `place_mouse` | pulsación recogida en `irq_tick` | `mbtn` | `qmo_pressed()`, `qmo_buttons()`, `qmo_dclick()` |
| Puntero | `cur_show`, `cur_hide`, `cur_shape` | `ql_cur_*` (ensamblador) | — | `qmo_show/hide`, `qmo_cursor_make` |
| Ocultar al dibujar | `CUR_GUARD`, `cur_hit`, `plat_pointer_over` | `cur_want`, cerrojo | — | `qmo_guard`, `qmo_hit`, `qmo_forget` |
| Doble buffer / buffer de trabajo | `gfx_target`, `xc_scr` | `SCR1 = $28000` (F3/F4) | no (D16) | `qmo_surface(i, base)`, `qmo_surfaces_auto`, `qmo_page_show` |
| Modo 4 y 8 | solo Modo 8 | 4c y 8c | Modo 8 | `qmo_init(..., QMO_MODE4/8)` |
| Ratón sin hardware | — | cursores | teclado | `QMO_CURSORS` / `QMO_STARMOUSE` |
| Salida limpia | `atexit(qimi_off)`, `plat_exit` | al salir | `hal_shutdown` | `qmo_shutdown()` (también `atexit`; `MT.FRJOB` no lo ejecuta) |

## Pasos habituales

1. Añadir a su Makefile `qlmouse.c`, `qlmouse_ptr.c`, `qlmouse_hw.s` con `-DPLAT_QL -I../QL_GamesAPI/qlmouse/include -I../QL_GamesAPI/qlmouse/src`.
2. Sustituir `plat_mouse_set(m)` por `qmo_init(...)` (la tabla `MOUSE_*` → `QMO_*` es directa: `MOUSE_QIMSI` → `QMO_QIMSI`, `MOUSE_QIMI` → `QMO_QIMI`, `MOUSE_NONE` → `QMO_CURSORS`; `qmo_init(QMO_NONE, ...)` no vale).
3. Sustituir `mouse_poll` por `qmo_poll()` y leer `qmo_x()/qmo_y()/qmo_pressed()`. La conversión «1 cuenta = 1 punto» es la de `qmo_set_speed(1, 1)`.
4. Sustituir las rutinas de puntero. En XCom el puntero se dibuja **solo mientras se espera un evento** y se borra antes de devolverlo: `qmo_show(0)` al entrar en la espera y `qmo_hide(0)` al salir. Para el dibujo sobre la pantalla real (`plat_pointer_over`/`CUR_GUARD`) use `qmo_guard(0, x, y, w, h)` y, tras dibujar, `qmo_show(0)`.
5. Para el buffer fuera de pantalla de XCom (`gfx_target`): `qmo_surface(1, buffer)` es válido para cualquier bloque de 32 KB con el formato de pantalla; el puntero se dibuja y borra en la superficie que se le diga.
6. Quitar de cada proyecto el ensamblador de QIMI (`ql_qimi_*`, `qimi_rut`) y la rutina de 50 Hz de ratón.

## Lo que NO cubre todavía

- **Dibujar el puntero desde la interrupción** (QL_SCUMM lo hace con un cerrojo propio para que el puntero no vaya a tirones mientras la VM tarda): `qlmouse` solo actualiza la **posición** desde la interrupción; el dibujo hay que hacerlo desde el bucle principal. Si QL_SCUMM necesita el puntero fluido con fotogramas lentos, habría que mantener su cerrojo y llamar a `qmo_show/hide` desde su tarea de 50 Hz **dentro de su cerrojo** (`qmo_show` no usa libc ni el sistema, pero no es reentrante respecto al resto de `qmo_*`).
- La **detección automática** se ha dejado como valor por defecto, no como obligación: QL_SpaceCrusade (decisión D16) y QL_XCom eligen el ratón por configuración, y deben seguir haciéndolo.
- Los punteros de QL_XCom/SCUMM son de 7×10 y mayores que 16×16 (si los hay) no caben: ver `QMO_CUR_MAX`.
