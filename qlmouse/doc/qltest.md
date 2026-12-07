# Pruebas en el QL emulado (`qltest/`): receta paso a paso

Las pruebas de PC (`make test`) no ejercitan el ensamblador (`src/qlmouse_hw.s`): solo `qltest/` lo hace, ejecutándolo en sQLux. Esta receta parte de cero.

## 1. Requisitos

| Herramienta | Para qué | Comprobar |
|---|---|---|
| xtc68 (`qcc`, `as68`) | compilar para el QL | `qcc -v` |
| `qxltool` | crear la imagen de disco `.win` con el programa | `qxltool` |
| sQLux **con el parche `SQLUX_MOUSE`** | emulador que mueve el ratón desde un guion | ver paso 2 |
| ROMs de sQLux (`MIN198.rom`, …) | arrancar Minerva | `ls ~/src/sQLux/build/roms` |
| Python 3 + Pillow | solo para convertir volcados a PNG | `python3 -c "import PIL"` |

## 2. Conseguir el sQLux parcheado

Opción rápida: ya hay copias compiladas en `~/src/QL_SCUMM/tmp/sQLux/build/sqlux` (la que usa `run.sh` por omisión) y `~/src/QL_XCom/tmp/sQLux/build/sqlux`. Para otra ruta: `SQLUX=/ruta/sqlux`.

Compilarlo desde cero (parche de QL_Mac sobre `~/src/sQLux`):

```
mkdir /tmp/sqlux && cd ~/src/sQLux && tar --exclude=./build -cf - . | tar -xf - -C /tmp/sqlux
cd /tmp/sqlux && patch -p1 < ~/src/QL_Mac/tools/sqlux_qmac.patch
mkdir build && cd build && cmake .. -DSUPPORT_SHADERS=OFF && make -j8 sqlux
SQLUX=/tmp/sqlux/build/sqlux       # y las ROMs: ROMS=~/src/sQLux/build/roms (por omisión)
```

`SQLUX_MOUSE="ms:dx,dy,botones;..."`: a esos milisegundos **desde el arranque de sQLux** mueve el ratón emulado `dx,dy` y fija los botones (bits: 1 izq., 2 der., 4 central; 0 = todos sueltos). El movimiento es relativo. El programa tarda ~1 s en arrancar, así que usa tiempos a partir de 12000 ms (el arranque con `SPEED = 1` ronda los 10 s).

## 3. Todo de una vez

```
make qltest        # = cd qltest && ./check.sh (~2 min)
```

Ejecuta `t_hw.c` con QIMSI, QIMI, Thor, mICE, cursores y StarMouse y comprueba la posición final, el botón y el doble clic. Salida esperada: seis líneas `ok   ...`. Para el mICE necesita `~/src/QL_Mac/tools/mice_noinit.py` (si no existe, la salta y lo dice). `check.sh` devuelve 1 si algo falla.

## 4. Una prueba suelta con `run.sh`

```
cd qltest
./run.sh QMO_QIMSI "12000:40,0,0;13000:0,30,1;13500:0,0,0;14000:-20,-10,0"
```

El primer argumento es el ratón (`QMO_QIMSI|QMO_QIMI|QMO_THOR|QMO_MICE|QMO_CURSORS|QMO_STARMOUSE|QMO_AUTO`; `run.sh` pone `MOUSE =` del `.ini` de sQLux en consecuencia). El segundo, el guion de `SQLUX_MOUSE`. Qué hace: compila `t_hw.c` con la librería, lo mete en `build/run_<DEV>/run.win` con un `boot` (`MODE 8` + `EXEC_W`), arranca sQLux y, cuando el programa termina, imprime las líneas `MLOG` que escribió en `win1_mlog`:

```
MLOG dev=1(QIMSI) nsurf=1 loops=27781 irq=1
MLOG x=168 y=128 b=0 pr=0 dc=0 wh=0 t=560        <- x, y, botones, pulsado, doble clic, rueda, tick
MLOG x=168 y=158 b=1 pr=1 dc=0 wh=0 t=610
```

Variables de entorno:

| Variable | Valor por omisión | Efecto |
|---|---|---|
| `SQLUX` | `~/src/QL_SCUMM/tmp/sQLux/build/sqlux` | emulador con el parche |
| `ROMS` | `~/src/sQLux/build/roms` | carpeta de ROMs |
| `SPEED` | `4.0` | velocidad del emulador (usa `1` para temporizaciones reales) |
| `SECS` | `90` | tiempo máximo de la ejecución |
| `TICKS` | `3000` | ticks de 50 Hz que corre `t_hw` (1500 ≈ 30 s emulados) |
| `IRQ` | `1` | `0` = solo `qmo_poll` (los ticks cuentan polls: sube `TICKS`, p. ej. 40000), `1` = `qmo_irq_on`, `2` = `qmo_clock_on` (+ calibración del mICE) |
| `KEYSEQ` | vacío | teclas: `"seg d\|u código;..."`, p. ej. `"14 d 0x34;19 u 0x34"` (derecha; espacio `0x36`; F3 `0x3c`; F5 `0x3d`) |
| `SRC` | `t_hw.c` | otro programa de prueba de `qltest/` (o `../examples/qmo_demo.c`) |
| `MODE` | `QMO_MODE8` | modo para `t_scr.c` |
| `SHOT` | vacío | segundo (reloj real) en que se vuelca la pantalla a `build/run_<DEV>/dump.bin` |
| `EXTRA_INI` | vacío | líneas extra para el `.ini` de sQLux |
| `HOLD_F3`, `HOLD_DELAY`, `SKIP_BOOT` | vacío, 0.3, 1 | intento de arrancar Minerva con F3 (**no funcionó**, ver abajo) |

## 5. Recetas concretas

**mICE** (necesita una copia de la ROM del mICE sin su rutina de arranque, para que no tome el control):

```
mkdir -p build/roms; for f in ~/src/sQLux/build/roms/*; do ln -sf "$f" build/roms/; done
python3 ~/src/QL_Mac/tools/mice_noinit.py ~/src/sQLux/build/roms/mICE_21.rom build/roms/mice_noinit.rom
EXTRA_INI="ROMPORT = mice_noinit.rom" ROMS=$PWD/build/roms TICKS=1500 IRQ=2 \
  ./run.sh QMO_MICE "12000:40,0,0;14000:0,30,1;16000:0,0,0"
```

(Con `IRQ=1` el mICE casi no se mueve: es lo esperado, ver `devices.md`.)

**Teclado** (cursores / StarMouse):

```
KEYSEQ="14 d 0x34;19 u 0x34;20 d 0x36;21 u 0x36" TICKS=1500 IRQ=2 ./run.sh QMO_CURSORS ""
KEYSEQ="14 d 0x3c;17 u 0x3c;18 d 0x3d;19 u 0x3d" TICKS=1200 IRQ=2 ./run.sh QMO_STARMOUSE ""
```

**Captura de pantalla** (puntero en pantalla real, Modo 8 o 4):

```
MODE=QMO_MODE4 SRC=t_scr.c SHOT=12 SECS=30 SPEED=1 ./run.sh QMO_CURSORS ""
python3 ~/src/QL_SCUMM/tools/ql2png.py build/run_QMO_CURSORS/dump.bin salida.png 4 2    # modo (4 u 8) y escala
```

Ejemplos con pantalla propia (`qmo_demo.c`, `qmo_mode4.c`) no escriben `MLOG` y no terminan solos: usa `SHOT` y `SECS`; sQLux se mata al acabar `SECS`. El PNG de Modo 4 sale con píxeles cuadrados, así que los dibujos parecen más anchos de lo que se verán en un QL (donde el píxel de Modo 4 es la mitad de ancho).

## 6. Escribir una prueba nueva

Copia `t_hw.c`: inicia el ratón, `qmo_irq_on()` o `qmo_clock_on()`, bucle con `qmo_poll(); qmo_get(&s);`, guarda registros en un array y escríbelos al final en `win1_mlog` con `fprintf`. **El marcador final debe imprimirse con `%s`** (`fprintf(f, "MLOG %s\n", "fin")`): `run.sh` espera a ver `MLOG fin` en el `.win` y, si el texto está literal en el ejecutable, cree que ya acabó.

## 7. Problemas conocidos

- **Minerva con F3 (dos páginas) no se ha conseguido en sQLux**: con `HOLD_F3=1` sigue `sysv=28000` (una página) y con `SKIP_BOOT=0` el arranque no continúa. El doble buffer solo está probado con las variables del sistema simuladas en PC. Si lo consigues (p. ej. con un `.ini` de sQLux con Minerva y la opción adecuada), `t_scr.c` ya está preparado: imprime `nsurf=2`.
- Una ejecución vacía (sin líneas `MLOG`) = el programa no terminó a tiempo: sube `SECS`, o baja `TICKS`, o usa `SPEED=4`.
- `Terminado`/`Exit code 144` al lanzar `pkill` sobre `run.ini`: mata también tu shell si lo lanzas desde él; usa `kill $PID` o `timeout`.
- Los tiempos de `SQLUX_MOUSE` son del emulador: con `SPEED=4` el programa va 4× más rápido pero el guion no; ajusta los ms o usa `SPEED=1`.
- En PC no hay nada de esto: `make test` usa hardware simulado (`tests/qmo_test.c`).
