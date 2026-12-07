# Referencia del API (`include/qlmouse.h`)

Prefijo `qmo_` (funciones), `QMO_` (constantes). C89; en el QL `int` y `long` son de 32 bits. Posiciones en píxeles de pantalla (x: 0..255 en Modo 8, 0..511 en Modo 4; y: 0..255), origen arriba a la izquierda.

## Constantes

| Grupo | Valores |
|---|---|
| Modos | `QMO_MODE4` (4), `QMO_MODE8` (8) |
| Tipos | `QMO_AUTO` (−1), `QMO_NONE` (0), `QMO_QIMSI`, `QMO_QIMI`, `QMO_MICE`, `QMO_THOR`, `QMO_CURSORS`, `QMO_STARMOUSE`; `QMO_NDEV` = 7 |
| Botones | `QMO_B_LEFT` 1, `QMO_B_RIGHT` 2, `QMO_B_MIDDLE` 4 |
| Opciones | `QMO_O_QIMI_MIDDLE`, `QMO_O_MICE_MIDDLE`, `QMO_O_MICE_INVBTN`, `QMO_O_MICE_INVX`, `QMO_O_MICE_INVY`, `QMO_O_QLION_ENABLE`, `QMO_O_KB_MIDDLE`, `QMO_O_AUTO_THOR` |
| Punteros | `QMO_CUR_MAX` 16; `QMO_CUR_ARROW, HAND, CROSS, WAIT, TEXT, TARGET`; `QMO_CUR_COUNT` |
| Superficies | `QMO_MAXSURF` 2 |

## Inicialización

| Función | Qué hace |
|---|---|
| `void qmo_set_options(qmo_u32 opts)` | Opciones `QMO_O_*` (OR). **Antes** de `qmo_init`. |
| `int qmo_present(int dev)` | 1 si el hardware de `dev` parece estar. Solo lecturas, salvo `QMO_THOR` (escribe en el PIA). Teclado: siempre 1. |
| `int qmo_detect(void)` | Primer ratón de hardware presente (QIMSI, mICE, QIMI; Thor solo con `QMO_O_AUTO_THOR`); `QMO_NONE` si ninguno. |
| `int qmo_init(int dev, int mode)` | Inicia `dev` (`QMO_AUTO` = detectar o cursores) en `mode`. Devuelve el tipo activo o −1. Si ya había uno, lo para antes. Resetea posición (centro), límites (pantalla), velocidad no (se conserva), flancos y tiempo. Con tipo explícito no prueba el hardware. Registra `atexit(qmo_shutdown)`. |
| `void qmo_shutdown(void)` | Quita tarea de 50 Hz e interrupciones externas, borra el puntero de todas las superficies. Se puede llamar siempre (varias veces). |
| `int qmo_device(void)` | Tipo activo (`QMO_NONE` si no iniciado). |
| `const char *qmo_name(int dev)` | `"QIMSI"`, `"QIMI"`, `"mICE"`, `"Thor"`, `"Cursores"`, `"StarMouse"`, `"ninguno"`, `"?"`. |

## Lectura del hardware

| Función | Qué hace |
|---|---|
| `void qmo_poll(void)` | Bucle principal, una vez por fotograma: lee el hardware (salvo si `qmo_irq_on` lo hace) y llama a `qmo_update`. |
| `void qmo_update(void)` | Convierte lo acumulado en posición/flancos/rueda/doble clic; lee el teclado en los modos de teclado. Solo bucle principal. |
| `int qmo_irq_on(void)` | Tarea de 50 Hz que lee QIMSI y mICE y cuenta el tiempo. 0 = ok; −1 si no hay ratón iniciado. |
| `int qmo_clock_on(void)` | Solo el reloj de 50 Hz (tiempo del doble clic, `qmo_mice_calibrate`). |
| `void qmo_irq_off(void)` | Quita la tarea (de cualquiera de las dos). |
| `void qmo_tick(void)` | Avanza 1 tick el reloj propio; pasa a ser «el» reloj (los `qmo_poll` dejan de contar). |
| `long qmo_time(void)` | Ticks transcurridos desde `qmo_init`. |

## Estado

| Función | Qué hace |
|---|---|
| `int qmo_x(void)`, `int qmo_y(void)` | Posición del punto activo. |
| `int qmo_buttons(void)` | Botones pulsados ahora. |
| `int qmo_pressed(void)`, `qmo_released()`, `qmo_dclick()` | Máscaras de flancos desde la última llamada de **la misma función** (se ponen a 0). |
| `int qmo_wheel(void)` | Muescas de rueda desde la última llamada; **+ = arriba** (alejándose del usuario). |
| `void qmo_get(qmo_state_t *s)` | Todo junto; consume movimiento, flancos y rueda. |
| `void qmo_set_pos(int x, int y)` | Posicionado absoluto (recortado a los límites). |
| `void qmo_set_bounds(int x0, int y0, int x1, int y1)` | Rango del punto activo (inclusive). Por omisión toda la pantalla. |
| `void qmo_set_speed(int num, int den)` | Píxeles = cuentas × num / den (num, den > 0), con resto acumulado. Por omisión 1/1. |
| `void qmo_set_dclick(int ticks, int dist)` | Máximo de ticks y de píxeles (por eje) entre dos pulsaciones de un doble clic. 30 y 4. |
| `void qmo_kbd_config(int step0, int accel, int stepmax)` | Teclado: píxeles por tick al empezar (1), ticks por +1 de velocidad (6; 0 = sin aceleración), máximo (6). |
| `void qmo_mice_tune(long quiet, long maxn)` | mICE: lecturas seguidas sin cambio que terminan una ráfaga (300) y tope de lecturas por ráfaga (6000). |
| `int qmo_mice_calibrate(void)` | mICE: fija esos dos valores según las lecturas por tick (≈4 ms y 20 ms). Necesita reloj (`qmo_clock_on`/`qmo_irq_on`/`qmo_tick`). 0 = ok, −1 = sin reloj. |

`qmo_state_t`: `x, y` posición · `dx, dy` movimiento desde el `qmo_get` anterior · `buttons` · `pressed, released, dclick` flancos · `wheel` · `px, py` posición de la última pulsación.

## Punteros

`qmo_cursor_t`: `w, h` (1..16) · `hx, hy` punto activo · `ink, paper` (colores QL 0..7) · `mask[16]` (bit 15 = columna 0; 1 = se dibuja) · `inkbits[16]` (1 = `ink`, 0 = `paper`, solo donde `mask` = 1).

| Función | Qué hace |
|---|---|
| `int qmo_cursor_make(qmo_cursor_t *c, const char *const *rows, int h, int hx, int hy, int ink, int paper)` | Crea un puntero desde ASCII: `W w #` = tinta, `X x o` = papel, otro = transparente. 0 o −1 (alto/ancho fuera de 1..16). |
| `const qmo_cursor_t *qmo_cursor_std(int id)` | Puntero predefinido (se construye la primera vez); NULL si `id` no vale. |
| `void qmo_set_cursor(const qmo_cursor_t *c)` | Puntero activo (NULL = flecha). **No se copia**: debe seguir existiendo. Borra el dibujado. |
| `const qmo_cursor_t *qmo_get_cursor(void)` | El activo. |

## Superficies, dibujo y borrado

| Función | Qué hace |
|---|---|
| `void qmo_surface(int s, void *base)` | Fija la dirección de la superficie `s` (0..1); NULL = no existe. Por omisión la 0 = `$20000` en el QL. |
| `int qmo_surfaces_auto(void *screen)` | Superficie 0 = `screen`; si hay dos páginas de Minerva (variables del sistema en `$30000` o más, arranque con F3) la 1 = `screen + 32 KB`. Devuelve 1 o 2 (en PC siempre 1 salvo simulación). |
| `void *qmo_surface_base(int s)` | Dirección de la superficie. |
| `void qmo_page_show(int s)` | Con dos páginas, muestra la `s` (bit 7 de `$18063`, copia en `SV_MCSTA`). Sin dos páginas no hace nada. |
| `void qmo_show(int s)` | Dibuja el puntero en `s` en la posición actual guardando el fondo; si ya estaba dibujado en otra posición o con otro puntero, lo mueve. No hace nada si `qmo_set_visible(0)`. |
| `void qmo_hide(int s)` | Restaura el fondo guardado de `s`. |
| `void qmo_hide_all(void)` | Lo anterior en todas. |
| `void qmo_forget(int s)` | Olvida el dibujado en `s` **sin restaurar** (el programa repintó toda la superficie). |
| `int qmo_shown(int s)` | 1 si está dibujado en `s`. |
| `int qmo_hit(int s, int x, int y, int w, int h)` | 1 si el puntero dibujado en `s` solapa el rectángulo. |
| `int qmo_guard(int s, int x, int y, int w, int h)` | Si solapa, lo borra y devuelve 1 (hay que llamar a `qmo_show(s)` tras dibujar). |
| `void qmo_set_visible(int on)` / `int qmo_get_visible(void)` | Visibilidad global del puntero. |

Recorte: el puntero puede estar parcialmente fuera de la pantalla (x o y negativos, o más allá del borde); solo se toca la parte visible.

## Simulador (solo PC, sin `PLAT_QL`)

`qmo_sim_read`, `qmo_sim_write` (E/S de un byte), `qmo_sim_keyrow`, `qmo_sim_dual`, `qmo_sim_page`, `qmo_sim_qimi_irq()`, `qmo_sim_thor_irq()`, `qmo_sim_tick_irq()`, `qmo_sim_ext_installed()`, `qmo_sim_poll_installed()`: ver `tests/qmo_test.c`.

## Notas de contrato

- No es reentrante: estado estático, un solo ratón a la vez.
- `qmo_poll`/`qmo_update`/dibujo: solo desde el bucle principal. La tarea de 50 Hz solo ejecuta código de lectura del hardware (sin llamadas al sistema ni a la libc).
- Los flancos y la rueda se acumulan entre llamadas: llámalos al menos una vez por fotograma si los usas.
