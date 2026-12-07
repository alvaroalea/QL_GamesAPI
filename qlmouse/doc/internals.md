# Funcionamiento interno

## Capas

```
 hardware ──► [capa hw: hw_poll()  ]  acumula: cuentas X/Y, contadores de pulsar/soltar por botón (+ instante), rueda, botones
 (QIMSI,        ▲ tarea 50 Hz (opcional, qmo_irq_on)   ▲ interrupción externa (QIMI/Thor: asm cuenta pasos)
  mICE, ...)    └── o desde qmo_poll()
                                    │
              [capa estado: qmo_update()]  solo bucle principal: escala/velocidad, límites, flancos, doble clic, rueda;
                                    │          lee el teclado (KEYROW) en los modos de teclado
                              qmo_x/y/buttons/pressed/...   ──►  [puntero: qlmouse_ptr.c]  qmo_show/hide en superficies
```

- **`hw_poll`** es la única función que escribe las variables acumuladas (`hw_cx`, `hw_cy`, `hw_pcnt/rcnt`, `hw_pt0/pt1`, `hw_wheel`, `hw_btn`). Una bandera `hw_busy` evita que entre a la vez desde el bucle y desde la tarea de 50 Hz.
- **`qmo_update`** nunca escribe en esas variables: calcula `cuenta − ya_entregada`. Un `long` se lee con una sola instrucción del 68000, que no se parte con una interrupción, así que **no hace falta cortar interrupciones**. Los flancos son contadores (pulsaciones y soltadas por botón), no banderas: un clic rápido (pulsar y soltar entre dos lecturas) no se pierde, y dos pulsaciones entre dos lecturas se ven como doble clic.
- Cada pulsación se **sella con el tick** en que la vio la capa hw (`hw_pt1`; la anterior en `hw_pt0`): el doble clic no depende de lo lento que sea el bucle principal.
- La interrupción de **QIMI/Thor** es ensamblador mínimo (`qimi_rut`, `thor_rut` en `qlmouse_hw.s`): suma ±1 a dos contadores y, la QIMI, da por atendido el paso leyendo `$1BFBE`. `qmo_hw_ext_take` los entrega y resta con `sub.l` a memoria.
- La **tarea de 50 Hz** (`qh_rut`, MT.LPOLL) guarda todos los registros, cambia a una pila propia de 2 KB y llama a una función C (`irq_tick`: cuenta el tiempo y, si `irq_hw`, `hw_poll(1)`). Dentro no hay llamadas al sistema ni a la libc.
- El dibujo del puntero **no** se hace en la interrupción: haría falta proteger todo el dibujo del juego contra reentrada (QL_SCUMM lo hace con un cerrojo propio; aquí se deja al programa).

## Detalles por ratón

- **QIMSI** (`qimsi_drain`): hasta 48 bytes por lectura. Sin sincronía (byte sin el bit 3 a 1 cuando se espera cabecera) se descarta. Un paquete a medias sin ningún byte nuevo en 3 lecturas consecutivas «a ritmo» (50 Hz o por fotograma) se descarta. Longitud del paquete (3 o 4) según el bit 4 del estado leído con la cabecera.
- **QIMI/Thor**: ver `doc/devices.md`. Thor: `thor_poll` lee el puerto A solo si no hay banderas pendientes (para no borrarlas sin contarlas); si las hay usa el último valor que dejó la interrupción.
- **mICE** (`ice_poll`): muestrea el puerto en ráfaga mientras hay movimiento (hasta `ice_quiet` lecturas sin cambio o `ice_max` en total); las fases siguen la secuencia Gray 00 01 11 10; si entre dos muestras la fase salta 2 posiciones se supone el sentido anterior (inercia). En la tarea de 50 Hz la ráfaga se limita a ¼ (no se debe bloquear la interrupción).
- **Teclado**: `KEYROW` = IPC (`MT.IPCOM`, comando 9, bloque `9,1,0,0,0,0,fila,2`). Filas: 0 → F4 b0, F1 b1, F2 b3, F3 b4, F5 b5; 1 → ENTER b0, izq. b1, arr. b2, ESC b3, der. b4, `\` b5, espacio b6, abajo b7. `kbd_poll` lee como mucho una vez por tick y avanza un paso de velocidad por cada tick transcurrido (máx. 4 de golpe).

## Formato de pantalla y dibujo del puntero

128 bytes por línea, la palabra (2 bytes: par + impar) son **4 píxeles en Modo 8** (verde en el bit `s+1` y flash en el `s` del byte par; rojo `s+1` y azul `s` del impar, `s = 2·(3−k)`) o **8 píxeles en Modo 4** (par = verde, impar = rojo; bit 7 = píxel de la izquierda).

`ptr_draw`: desplaza cada fila del puntero (hasta 16 bits) a la alineación de la pantalla (`x & 3` o `x & 7`) y la parte en palabras; guarda los bytes originales de las palabras que toca (hasta 5 por fila en Modo 8, 3 en Modo 4) y compone con máscaras por palabra (tabla `full8` en Modo 8). `ptr_restore` los vuelve a escribir tal cual: restaurar no necesita saber qué había. Recorta a la pantalla por palabras y por filas. Estado por superficie: dibujado, posición, puntero, rectángulo y bytes guardados (160 bytes): por eso con dos páginas el fondo de cada una es independiente.

## Reloj

`tm` (ticks): lo incrementa la tarea de 50 Hz si está enlazada; si no, `qmo_tick()` (reloj propio); si no, `qmo_update()` (1 por llamada).

## Pruebas

- `tests/qmo_test.c` (PC, `make test`): hardware simulado en `qlmouse_hwpc.c` + funciones del test (`qmo_sim_read/write/keyrow`): paquetes QIMSI, interrupciones QIMI/Thor con la **misma lógica** que el ensamblador, cuadratura del mICE, KEYROW, límites, velocidad, doble clic, tarea de 50 Hz simulada, y el puntero contra un **oráculo independiente** (pixel a pixel con el formato de pantalla) en Modo 4 y 8, con posiciones dentro y fuera de la pantalla y 6 punteros predefinidos + propios. También pasa con `-fsanitize=address,undefined`.
- `qltest/` (sQLux, `make qltest`; receta en `doc/qltest.md`): `t_hw.c` ejecuta el ensamblador real y anota los cambios de estado en `win1_mlog`; `run.sh` lo compila, lo mete en un `.win` y lo ejecuta (variables: `SQLUX`, `SPEED`, `SECS`, `TICKS`, `IRQ` 0/1/2, `KEYSEQ`, `HOLD_F3`, `SHOT`, `SRC`); `check.sh` lo repite para los seis ratones y comprueba posiciones/botones/doble clic. `t_scr.c` dibuja los punteros en la pantalla real para volcarla (`SHOT`). Necesita el sQLux con el parche `SQLUX_MOUSE` (`../QL_Mac/tools/sqlux_qmac.patch`; hay copias compiladas en `../QL_SCUMM/tmp/sQLux`).
