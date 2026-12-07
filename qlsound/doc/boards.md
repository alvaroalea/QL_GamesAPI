# Placas, relojes y detección

El player nunca toca el hardware: rellena un *shadow* de registros y un *writer* (función `write(desc, reg, val)`) vuelca solo los que cambian. Escribir un registro cuesta de 1 acceso (QIMSI) a 8 (QLiont en modo legacy).

| Placa | Reloj | Detección (solo lecturas) | Escritura |
|---|---|---|---|
| QLiont / core Next | 2,5 MHz | identidad en `$80001E/$80001F`: `$4C30` QLiont, `$4E31..33` Next (leída por bytes) | mapeado en memoria: registro en `$80002A`, dato en `$800028` (2 accesos). Con `-DPSG_QLION_LEGACY`, el writer de 8 accesos del documento |
| PiStorm | 0,75 MHz | larga en `$1C0C8` = "QLPS" (`$514C5053`) | 2 `move.b` en `$1C140` |
| QSound | 0,75 MHz | `SV.AYJMP` ≠ 0 + barrido (`QL_XCom/docs/qsound_detection.md`); cada bloque candidato (16 KB) debe empezar por la cabecera de ROM de expansión `$4AFB0001` y llevar "QSound" entre los bytes 8 y 44; `SV.RAMT` en `$74` | 6 `move.b` en el PIA (`$C2000`) |
| QIMSI Gold | 2 MHz | byte en `$1C000` = 2 en 8 lecturas (solo sin vector QSound) | 1 `move.b`: registro n en `$1C440 + 4·n` |

Orden de sondeo: QLiont/Next, PiStorm, QSound, QIMSI.

- Las variables del sistema se buscan con `MT.INF` (base distinta de `$28000` con Minerva+F3). `-DPSG_SYSVARS_FN=f` permite aportar tu función.
- La confirmación exige **cabecera `$4AFB0001` y cadena "QSound"** (ROM v1.32 y v1.94 las tienen), no solo la cadena.
- La detección se hace en modo usuario (el QL no tiene MMU).
- **El reloj no se puede medir por software.** Sale de la placa o del usuario: `psg_desc_make(&d, PSG_ID_QSOUND, 2000000UL, pia)` para una QSound a 2 MHz. `psg_init` recalcula periodos y ruido para ese reloj.
- Forzar una placa sin detectar («Deteccion=Siempre») = `psg_desc_make` a mano.

**Estado:** los writers están probados en PC contra memoria simulada; ni la detección ni los accesos están verificados en hardware real (el mapa de la QLiont de QL_Mac tampoco). Decide el writer de la QLiont (2 accesos o legacy de 8) al probar en máquina.
