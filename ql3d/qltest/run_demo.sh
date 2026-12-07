#!/bin/bash
# run_demo.sh tokens...  - ejecuta examples/build/demo_fov.win en el sQLux parcheado de QL_XCom a 7,5 MHz (velocidad real) con teclas y capturas
#   tokens (de QL_XCom/tools/ql_test.sh): f1 f2 f3 left right up down esc = pulsacion ; Sxx = captura ; .N = esperar N s ; Hk:N = tecla k N segundos
# Salida: qltest/build/demo/xx.png
R=$(cd "$(dirname "$0")" && pwd); X=${QL_XCOM:-$HOME/src/QL_XCom}
OUT=$R/build/demo; mkdir -p $OUT
cat > $OUT/demo.ini <<INI
SYSROM = MIN198.rom
ROMDIR = $HOME/src/sQLux/build/roms
RAMTOP = 768
SPEED = 1.0
SOUND = 0
DEVICE = WIN1,$R/../examples/build/demo_fov.win,qdos-native
BOOT_DEVICE = win1
SKIP_BOOT = 1
CPU_HOG = 1
INI
cd $X && INI=$OUT/demo.ini OUT=$(realpath --relative-to=$X $OUT) BOOT_WAIT=${BOOT_WAIT:-12} HEADLESS=1 tools/ql_test.sh "$@"
