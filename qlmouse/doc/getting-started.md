# Primeros pasos

## 1. Elegir y arrancar el ratón

```c
#include "qlmouse.h"
int dev = qmo_init(QMO_AUTO, QMO_MODE8);      /* o QMO_MODE4 */
```

`qmo_init(dev, modo)` devuelve el tipo que ha quedado activo (`QMO_QIMSI`, `QMO_QIMI`, `QMO_MICE`, `QMO_THOR`, `QMO_CURSORS`, `QMO_STARMOUSE`) o `-1` si el modo o el tipo no son válidos. Con `QMO_AUTO` prueba, en este orden, **QIMSI, mICE, QIMI (solo placas QLiont / core Next QL)** y, si no encuentra hardware, **cursores** (teclado). El Thor no se prueba en `QMO_AUTO` porque su prueba *escribe* en `$FE040-$FE044`; actívalo con `qmo_set_options(QMO_O_AUTO_THOR)` o pídelo explícitamente con `QMO_THOR`.

> **Recomendación:** que el usuario elija el ratón (fichero de configuración, variable SuperBASIC, menú) y usar `QMO_AUTO` solo como valor por defecto. La detección del QIMSI lee `$FEDF` del puerto de ROM y puede dar un falso positivo si otra ROM (Toolkit II…) ocupa esa zona (lo vio QL_SpaceCrusade). Con un tipo explícito **no se prueba nada**: se usa tal cual. `qmo_present(tipo)` permite preguntar antes y `qmo_name(tipo)` da el nombre para mostrarlo.

Un QIMSI **sin rueda** no se distingue de un bus a 0: no se autodetecta; pídelo con `QMO_QIMSI`.

Opciones (antes de `qmo_init`): `qmo_set_options(QMO_O_MICE_INVX | QMO_O_KB_MIDDLE | ...)`, ver [api.md](api.md).

## 2. El bucle del juego

```c
for (;;) {
    qmo_poll();                           /* lee el hardware y actualiza el estado */

    if (qmo_pressed() & QMO_B_LEFT)  clic_izquierdo(qmo_x(), qmo_y());
    if (qmo_dclick()  & QMO_B_LEFT)  doble_clic();
    if (qmo_buttons() & QMO_B_RIGHT) arrastrando();
    scroll += qmo_wheel();                /* + = rueda hacia arriba */
    ...
}
```

- `qmo_x()`, `qmo_y()`: posición del **punto activo** (hot spot) en píxeles de pantalla: x 0..255 (Modo 8) o 0..511 (Modo 4), y 0..255. Empieza en el centro.
- `qmo_buttons()`: botones pulsados **ahora**. `qmo_pressed()`, `qmo_released()`, `qmo_dclick()`: **flancos** desde la última llamada (se consumen); no se pierde un clic rápido aunque el bucle sea lento, porque la pulsación se cuenta en la capa de hardware. Máscaras: `QMO_B_LEFT`, `QMO_B_RIGHT`, `QMO_B_MIDDLE`.
- `qmo_get(&s)` devuelve todo de una vez (posición, movimiento, botones, flancos, rueda y posición de la última pulsación) y consume los flancos.
- Doble clic: dos pulsaciones del mismo botón con menos de `qmo_set_dclick(ticks, dist)` entre ellas (por omisión 30 ticks = 0,6 s y 4 píxeles). La segunda pulsación sale en `pressed` **y** en `dclick`; una tercera empieza una secuencia nueva.
- Posicionado absoluto: `qmo_set_pos(x, y)`. Límites: `qmo_set_bounds(x0, y0, x1, y1)`. Velocidad: `qmo_set_speed(num, den)` (píxeles = cuentas × num / den, con resto acumulado).

### Tiempo del doble clic

El doble clic se mide en ticks de 50 Hz. De dónde salen:

1. `qmo_irq_on()` o `qmo_clock_on()`: la tarea de 50 Hz cuenta el tiempo (lo mejor: exacto aunque el bucle sea lento).
2. `qmo_tick()` desde tu propio reloj/interrupción.
3. Si no haces ninguna de las dos, cada `qmo_poll()` cuenta 1 tick (vale si llamas una vez por fotograma a 50 Hz).

## 3. El puntero

El puntero se dibuja en **superficies**: una superficie es una pantalla de 32 KB (la real en `$20000`, la segunda página de Minerva en `$28000`, o un buffer de trabajo del mismo formato). El puntero guarda **su propio fondo por superficie**.

```c
qmo_surfaces_auto((void *)0x20000L);   /* superficie 0 = $20000; con Minerva+F3 la 1 = $28000. Devuelve cuántas hay */
qmo_set_cursor(qmo_cursor_std(QMO_CUR_HAND));   /* NULL = flecha */

qmo_hide(0);        /* restaura el fondo: ahora la pantalla está "limpia" */
/* ... el juego dibuja ... */
qmo_show(0);        /* guarda el fondo y dibuja el puntero en su posición actual */
```

- `qmo_show(s)` es idempotente y **mueve** el puntero si ya estaba dibujado en otro sitio (restaura el viejo y dibuja el nuevo): puedes llamarlo todas las veces que quieras.
- Si el juego **repinta toda la superficie** no hace falta `qmo_hide`: llama a `qmo_forget(s)` (olvida el puntero sin restaurar el fondo viejo) y luego `qmo_show(s)`.
- Si dibujas solo una parte: `if (qmo_guard(s, x, y, w, h)) rehacer = 1;` borra el puntero solo si se solapa con el rectángulo; después de dibujar, `if (rehacer) qmo_show(s)`. `qmo_hit` solo pregunta.
- `qmo_set_visible(0)` oculta el puntero (menús solo con teclado, escenas); `qmo_show` no hará nada hasta `qmo_set_visible(1)`.
- `qmo_set_cursor` borra el puntero dibujado: vuelve a llamar a `qmo_show`.

### Punteros propios

Dibujo ASCII (16×16 como mucho): `W` = tinta, `X` = papel (normalmente el contorno), otro carácter = transparente.

```c
static const char *const mira[5] = { "  X  ", "  W  ", "XWWWX", "  W  ", "  X  " };
static qmo_cursor_t c;
qmo_cursor_make(&c, mira, 5, 2, 2, 7 /*tinta blanca*/, 0 /*papel negro*/);   /* hot spot (2,2) */
qmo_set_cursor(&c);          /* c debe seguir existiendo mientras se use */
```

Colores QL de 3 bits (G=4, R=2, B=1; en Modo 4 solo G y R). También puedes rellenar `qmo_cursor_t` a mano (`mask` / `inkbits`, bit 15 = columna 0). Predefinidos: `QMO_CUR_ARROW, HAND, CROSS, WAIT, TEXT, TARGET`. En Modo 4 un píxel es la mitad de ancho: los predefinidos se ven más estrechos. Duplica las columnas con la función `widen()` de `examples/qmo_mode4.c` (solo cabe si el puntero mide 8 o menos de ancho; la flecha mide 7) o dibuja uno propio ya ancho.

## 4. Doble buffer (Minerva + F3)

Con Minerva arrancada con F3 hay dos páginas de pantalla (`$20000` y `$28000`): se dibuja en la oculta y se cambia de página con un bit. `qmo_surfaces_auto` devuelve 2 en ese caso y `qmo_page_show(n)` muestra la página n (o usa `ql3d_present()` si usas `ql3d`; son compatibles).

```c
int pages = qmo_surfaces_auto((void *)0x20000L), back = (pages == 2);
for (;;) {
    qmo_poll();
    /* repintado completo de la página de trabajo: */
    dibujar_todo(qmo_surface_base(back));
    qmo_forget(back);                  /* (o qmo_hide(back) antes de dibujar si no repintas todo) */
    qmo_show(back);                    /* puntero en la página de trabajo, con SU propio fondo */
    if (pages == 2) { qmo_page_show(back); back ^= 1; }
}
```

Con una sola página se dibuja directamente en `$20000` (parpadea más; o usa un buffer de trabajo propio como superficie 1 y cópialo: `qmo_surface(1, buffer)`).

## 5. Interrupciones

- **QIMI y Thor** cuentan los pasos con una **interrupción externa** (se engancha en `qmo_init` y se quita en `qmo_shutdown`): no se pierde movimiento aunque el bucle tarde.
- `qmo_irq_on()` engancha además una **tarea de 50 Hz** (MT.LPOLL) que lee QIMSI y mICE y cuenta el tiempo. Con ella, `qmo_poll()` solo actualiza el estado. Para el **mICE** es mala idea (necesita muestrear muy rápido): usa `qmo_clock_on()` (solo reloj), llama a `qmo_mice_calibrate()` y sondea con `qmo_poll()` en el bucle.
- El teclado (`QMO_CURSORS`, `QMO_STARMOUSE`) usa `KEYROW`, una llamada al sistema: solo se lee en `qmo_poll()`/`qmo_update()`, **como mucho una vez por tick**, y la velocidad del puntero no depende de los fotogramas por segundo.
- **Antes de salir**: `qmo_shutdown()` (también se registra con `atexit`, pero un `MT.FRJOB` no pasa por `atexit`). Si el programa desaparece con una tarea enlazada, el QL se cuelga.

## 6. Errores típicos

- Dibujar sobre el puntero sin `qmo_hide`/`qmo_guard`: al borrarlo se restaura un fondo viejo y queda un «fantasma».
- Olvidar `qmo_shutdown()`.
- Usar el mismo puntero (`qmo_cursor_t`) después de que su variable local haya muerto.
- Esperar movimiento sin llamar a `qmo_poll()`/`qmo_update()`: la posición solo cambia ahí.
- Cambiar de modo de pantalla sin volver a llamar a `qmo_init`.
- Usar QIMSI y el driver de ratón del Pointer Environment a la vez (leerían los mismos bytes).
