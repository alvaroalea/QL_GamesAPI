# Hardware de cada ratón

Los drivers vienen de `../QL_Mac/src/drivers/m_*.c` (documentados en `QL_Mac/docs/DRIVERS.md`, con las fuentes: manual de la QIMSI, notas de Dave Westbury para la QIMI, esquemas del Thor, ROM del mICE y las emulaciones de sQLux). Aquí se resume lo necesario para usarlos y qué se ha comprobado.

| Ratón | Registros | Lectura | Detección (`qmo_present`) | Botones |
|---|---|---|---|---|
| **QIMSI** | `$FEDF` estado (bit 0 = hay byte, bit 4 = ratón con rueda), `$FEDD` byte, `$FEDE` leerlo = recibido | 50 Hz o bucle: vacía el registro (hasta 48 bytes por lectura) y decodifica paquetes PS/2 de 3 o 4 bytes | `$FEDF` con bits 5–7 a 0 **y** bit 4 a 1 | cabecera bits 0–2: izq., der., central |
| **QIMI** | `$1BF9C` botones (0 = pulsado), `$1BFBC` movimiento, `$1BFBE` ack | interrupción externa (MT.LXINT): cuenta 1 paso por eje | palabra de identidad en `$80001E`: `$4C30` (QLiont) o `$4E31–33` (core Next QL). **Una QIMI suelta no se detecta**: pídela con `QMO_QIMI` | bit 5 izq., bit 4 der.; bit 6 central solo con `QMO_O_QIMI_MIDDLE` |
| **mICE** | puerto de ROM, bytes `$FFFE/$FFFF`: D0–D2 botones, D4/D7 fases X, D5/D6 fases Y | sondeo continuo en ráfagas, cuadratura con inercia | cabecera de ROM `4A FB 00 01` en `$C000` y cadena `ICE` entre los bytes 10 y 40 | D0 izq., D1 der.; D2 central solo con `QMO_O_MICE_MIDDLE`; `QMO_O_MICE_INVBTN` los invierte |
| **Thor** | PIA 6821 en `$FE040` (datos A) / `$FE044` (control A) | interrupción externa (CA1 = paso X, CA2 = paso Y) | escribe `$55` y `$AA` en el registro de dirección y los lee de vuelta (**escribe**: no se hace en `QMO_AUTO` salvo `QMO_O_AUTO_THOR`) | PA3 izq., PA4 der., PA5 central |
| **Cursores** | `KEYROW` fila 1 | bucle, ≤ 1 vez por tick | siempre | ESPACIO izq., ENTER der.; `\` central con `QMO_O_KB_MIDDLE` |
| **StarMouse (F1–F5)** | `KEYROW` filas 0 y 1 | bucle, ≤ 1 vez por tick | siempre | F5 izq., ENTER der. |

Teclado: movimiento con los cursores (o F1 izq., F2 abajo, F3 der., F4 arriba), aceleración por tiempo (`qmo_kbd_config`). El StarMouse es un ratón real que se conecta al puerto del joystick 2 y genera pulsaciones F1–F5 (según la descripción de ZEsarUX; no se ha podido contrastar con el aparato); para la librería es lo mismo que F1–F5 en el teclado.

## Rueda

Solo el QIMSI con rueda (paquete de 4 bytes; se usan los 4 bits bajos del 4.º byte con signo, que valen igual para los ratones que mandan 8 bits en ±1..7). `qmo_wheel()` da **+ = arriba**: el PS/2 manda Z positivo hacia el usuario y la librería lo invierte.

## Estado de verificación

| | PC (simulado) | sQLux | QL real |
|---|---|---|---|
| QIMSI (paquetes, resincronización, rueda, 3 botones, clic rápido) | sí | movimiento y botones exactos | **no** con esta librería (el driver de QL_Mac sí) |
| QIMI (interrupción externa) | sí | movimiento y botones exactos | no |
| Thor | sí | movimiento y botones exactos | no |
| mICE | sí | detección; movimiento ≈85–100 % con `qmo_clock_on` + `qmo_mice_calibrate` en el bucle (peor con `qmo_irq_on`) | no |
| Cursores / StarMouse (KEYROW) | sí | sí (aceleración, botones) | no |
| Botón central: QIMSI | sí | sí (botones 5 = izq.+central) | no |
| Botón central de QIMI, mICE; rueda | simulados | no probados (la rueda no se puede generar con `SQLUX_MOUSE`) | no |
| Doble buffer Minerva (F3) | sí (variables del sistema simuladas) | **no** conseguido (no se logró arrancar Minerva con F3 en la prueba); `qmo_hw_page` es copia literal de `ql3d_hw_page`, que sí se probó | no |

Sin confirmar en hardware real, heredado de QL_Mac: sentido de las fases y de los botones del mICE (`QMO_O_MICE_INV*`), Thor, QIMI. La interrupción externa de QIMI y Thor **comparte** la lista MT.LXINT: no cargues a la vez otro driver de ratón.

## Falsos positivos de la autodetección

`$FEDF` pertenece a la zona de la ROM del puerto de ROM: si hay otra ROM (Toolkit II…) un byte con bits 5–7 a 0 y bit 4 a 1 daría un QIMSI falso (≈ 1 de cada 16 valores). Por eso se recomienda dejar elegir al usuario.
