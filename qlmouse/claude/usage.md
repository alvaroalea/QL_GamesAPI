# qlmouse — recetas de uso

## Receta mínima (bucle principal, una página)

```c
#include "qlmouse.h"
int dev = qmo_init(QMO_AUTO, QMO_MODE8);        /* QMO_MODE4 para 512x256; -1 si falla */
qmo_surfaces_auto((void *)0x20000L);
for (;;) {
    qmo_poll();                                  /* una vez por fotograma */
    if (qmo_pressed() & QMO_B_LEFT) ...          /* flancos: se consumen */
    qmo_hide(0);  dibujar(...);  qmo_show(0);    /* o qmo_forget(0) si se repinta TODA la pantalla */
}
qmo_shutdown();                                  /* siempre */
```

## Elegir el ratón
`qmo_init(tipo, modo)`: `QMO_QIMSI | QMO_QIMI | QMO_MICE | QMO_THOR | QMO_CURSORS | QMO_STARMOUSE | QMO_AUTO`. Con tipo explícito no se prueba nada. `QMO_AUTO`: QIMSI → mICE → QIMI (solo QLiont/Next) → cursores; el Thor solo con `qmo_set_options(QMO_O_AUTO_THOR)` antes (su prueba escribe en el PIA). Preferible: tipo elegido por el usuario; `qmo_present(t)` / `qmo_name(t)` para menús.

## Leer eventos (contrato)
- `qmo_x/y/buttons` no consumen. `qmo_pressed/released/dclick/wheel` **consumen** (cada función lleva su propia cuenta). `qmo_get(&s)` consume todo junto.
- Rueda: **+ = arriba**. Solo QIMSI con rueda.
- Doble clic: la 2.ª pulsación sale en `pressed` y en `dclick`. Tiempo en ticks de 50 Hz: tarea (`qmo_irq_on`/`qmo_clock_on`) > `qmo_tick()` > 1 por `qmo_poll`.
- `qmo_set_pos`, `qmo_set_bounds`, `qmo_set_speed(num, den)` para posicionado absoluto, límites y velocidad.

## Interrupciones
- QIMI/Thor: interrupción externa automática desde `qmo_init`.
- `qmo_irq_on()`: tarea 50 Hz que lee QIMSI y mICE; luego `qmo_update()` (o `qmo_poll()`) en el bucle. **Para mICE usar `qmo_clock_on()` + `qmo_mice_calibrate()` + `qmo_poll()`** (necesita muestrear rápido).
- Teclado: solo en `qmo_poll/update` (KEYROW es una llamada al sistema).
- `qmo_shutdown()` antes de salir: sin él una tarea enlazada queda apuntando a memoria liberada y el QL se cuelga. `MT.FRJOB` no ejecuta `atexit`.

## Puntero
- Superficie = bloque de 32 KB con formato de pantalla. `qmo_surface(i, base)` (i = 0..1) o `qmo_surfaces_auto(screen)` (con Minerva+F3: 2 páginas `$20000` y `$28000`).
- Con doble buffer: dibujar en la página oculta `back`, `qmo_forget(back)` (o `qmo_hide(back)` antes), `qmo_show(back)`, `qmo_page_show(back)` (o `ql3d_present()`), `back ^= 1`. Cada página guarda su propio fondo.
- `qmo_guard(s, x, y, w, h)` antes de dibujar un rectángulo cerca del puntero; si devuelve 1, `qmo_show(s)` después.
- Punteros propios: `qmo_cursor_make(&c, filas, h, hx, hy, tinta, papel)` (W = tinta, X = papel, resto transparente, ≤ 16×16). `qmo_set_cursor(&c)` no copia: `c` debe seguir vivo. Predefinidos: `qmo_cursor_std(QMO_CUR_ARROW|HAND|CROSS|WAIT|TEXT|TARGET)`.
- Modo 4 y 8: se elige en `qmo_init`; cambiar de modo exige otro `qmo_init`.

## Trampas
- Dibujar sobre el puntero sin hide/guard deja un «fantasma» al borrarlo.
- `qmo_set_cursor` borra el puntero: llamar a `qmo_show` otra vez.
- En PC (sin `-DPLAT_QL`) el hardware es simulado y `qmo_surfaces_auto` devuelve 1: las pruebas ponen `qmo_sim_*`.
- No cargar a la vez otro driver de ratón (Pointer Environment, QIMSI propio): leerían los mismos bytes o compartirían MT.LXINT.
