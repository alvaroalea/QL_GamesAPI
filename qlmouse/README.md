# qlmouse — ratón para juegos de Sinclair QL

Librería en C89 (xtc68/`qcc`, también compila en PC con `gcc`) y ensamblador 68000 para manejar el ratón en **Modo 8 (256×256)** y **Modo 4 (512×256)**: lectura del hardware, posición absoluta, 3 botones + rueda + doble clic, y puntero con guardado/restauración de fondo compatible con el **doble buffer de Minerva (F3)**.

La idea es llamar **una vez** al inicializador con el ratón que se quiere (o `QMO_AUTO`) y que el resto del programa no sepa qué ratón hay:

| Ratón | Constante | Cómo se lee | Botones |
|---|---|---|---|
| QIMSI (PS/2 en el puerto de ROM) | `QMO_QIMSI` | tarea de 50 Hz o bucle | izq., der., central, rueda |
| QIMI (también QLiont / core Next QL) | `QMO_QIMI` | interrupción externa (cuenta pasos) | izq., der. (central opcional) |
| mICE (Eidersoft) | `QMO_MICE` | sondeo en ráfagas (no hay interrupción) | izq., der. (central opcional) |
| Thor (PIA 6821) | `QMO_THOR` | interrupción externa (cuenta pasos) | izq., der., central |
| Cursores + espacio (joystick CTL1) | `QMO_CURSORS` | `KEYROW` por IPC, bucle | espacio, ENTER, (\\) |
| StarMouse / F1–F5 (joystick CTL2) | `QMO_STARMOUSE` | `KEYROW` por IPC, bucle | F5, ENTER |

> **Estado:** 2108 comprobaciones en PC (`make test`) y las rutinas de ensamblador ejecutadas en sQLux para QIMSI, QIMI, Thor, mICE y teclado (`make qltest`). **Nada verificado todavía en un QL real con esta librería** (el driver de QIMSI en el que se basa sí lo estuvo en QL_Mac). Detalle honesto en [doc/devices.md](doc/devices.md) y [claude/README.md](claude/README.md).

## Estructura

```
include/qlmouse.h       API pública (lo único que hay que incluir)
src/qlmouse.c           entrada: drivers de ratón, teclado, posición, botones, rueda, doble clic
src/qlmouse_ptr.c       puntero: dibujo Modo 4/8, guardado de fondo, punteros propios, superficies/doble buffer
src/qlmouse_hw.s        ensamblador (as68): tarea de 50 Hz, interrupción externa QIMI/Thor, KEYROW, Minerva
src/qlmouse_hwpc.c      sustituto de qlmouse_hw.s en PC (hardware simulado, para las pruebas)
src/qlmouse_int.h       interno
examples/               qmo_minimal.c · qmo_irq.c (interrupción + doble buffer) · qmo_demo.c (botones, hover, rueda, doble clic) · qmo_mode4.c (puntero ensanchado para Modo 4)
tests/qmo_test.c        pruebas de PC (hardware simulado, oráculo de pantalla pixel a pixel)
qltest/                 pruebas en sQLux (t_hw.c, t_scr.c, run.sh, check.sh)
doc/                    documentación para personas
claude/                 documentación para IAs
```

## Usarla en otro proyecto

1. Copia (o apunta tu Makefile a) `include/qlmouse.h`, `src/qlmouse.c`, `src/qlmouse_ptr.c`, `src/qlmouse_int.h` y `src/qlmouse_hw.s`.
2. Compila con `-DPLAT_QL` y `-Iinclude -Isrc` (qcc: rutas relativas cortas):

```
qcc -DPLAT_QL -Iinclude -Isrc mijuego.c src/qlmouse.c src/qlmouse_ptr.c src/qlmouse_hw.s -o mijuego
```

3. Código mínimo:

```c
#include "qlmouse.h"

qmo_init(QMO_AUTO, QMO_MODE8);        /* QIMSI, mICE, QIMI o, si no hay, cursores */
qmo_surfaces_auto((void *)0x20000L);  /* 1 pantalla, o 2 con Minerva + F3 */
for (;;) {                            /* una vez por fotograma */
    qmo_poll();                       /* lee el hardware y actualiza el estado */
    if (qmo_pressed() & QMO_B_LEFT) disparar(qmo_x(), qmo_y());
    qmo_hide(0);  /* ...dibujar el fotograma en la pantalla 0... */  qmo_show(0);
}
qmo_shutdown();                       /* SIEMPRE antes de salir */
```

Para leer a 50 Hz sin depender del bucle: `qmo_irq_on()` (ver [doc/getting-started.md](doc/getting-started.md)).

## Documentación

- Personas: [`doc/README.md`](doc/README.md) — guía de inicio, referencia del API, hardware de cada ratón, funcionamiento interno, integración en QL_XCom / QL_SCUMM / QL_SpaceCrusade.
- IAs: [`claude/README.md`](claude/README.md) — resumen operativo, contratos, trampas y cómo verificar cambios.

## Comandos

    make test        # pruebas de PC (gcc C89 estricto, hardware simulado)
    make ql-check    # solo comprueba que compila con xtc68 (qcc) y as68
    make example     # compila los ejemplos para el QL
    make qltest      # ejecuta el ensamblador en sQLux (necesita el sQLux con SQLUX_MOUSE, ver qltest/run.sh)

## Qué no hace

- Ratón del **Pointer Environment** (`IOP.RPTR`) y **Q68**: no incluidos (el driver `m_q68.c` de QL_Mac es portable si hace falta).
- Dibujar el puntero **dentro de una interrupción**: no; la interrupción solo lee el hardware (el dibujo se hace desde el bucle principal, ver [doc/internals.md](doc/internals.md)).
- Punteros mayores de 16×16 o de más de 2 colores por puntero (tinta/papel).
