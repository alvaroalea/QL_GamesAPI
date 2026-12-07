#!/bin/bash
# run.sh DEV [SQLUX_MOUSE] - compila qltest/t_hw.c con xtc68, lo mete en un .win, lo ejecuta en el sQLux parcheado (MOUSE = QIMSI|QIMI|THOR|ICE)
# y muestra win1_mlog. Variables: SQLUX (sQLux con el parche SQLUX_MOUSE), SPEED (4.0), SECS (90), TICKS, IRQ, HOLD_F3=1 (arranca Minerva con F3).
#   ./run.sh QMO_QIMSI "12000:40,0,0;13000:0,30,1;14000:0,0,0"
R=$(cd "$(dirname "$0")" && pwd); cd $R; P=..
DEV=${1:-QMO_AUTO}; SCRIPT=$2
SQLUX=${SQLUX:-$HOME/src/QL_SCUMM/tmp/sQLux/build/sqlux}; ROMS=${ROMS:-$HOME/src/sQLux/build/roms}
case $DEV in QMO_QIMI) M=QIMI;; QMO_THOR) M=THOR;; QMO_MICE) M=ICE;; *) M=QIMSI;; esac
SRC=${SRC:-t_hw.c}
D=build/run_$DEV; mkdir -p $D; rm -f $D/run.win
qcc -DPLAT_QL -DDEV=$DEV -DTICKS=${TICKS:-3000} -DIRQ=${IRQ:-1} -DMODE=${MODE:-QMO_MODE8} -I$P/include -I$P/src $SRC $P/src/qlmouse.c $P/src/qlmouse_ptr.c $P/src/qlmouse_hw.s -o $D/t_hw 2>&1 | grep -iE "error|warn"
[ -f $D/t_hw ] || { echo "no se genero $D/t_hw"; exit 1; }
printf '100 MODE 8\n110 EXEC_W win1_t_hw\n' > $D/boot
printf 'wr %s t_hw\nwr %s boot\nquit\n' "$PWD/$D/t_hw" "$PWD/$D/boot" | qxltool -w $D/run.win 4 T > /dev/null 2>&1 || { echo "qxltool fallo"; exit 1; }
FASTLINE="FAST_STARTUP = 1"; [ -n "$HOLD_F3" ] && FASTLINE=""
cat > $D/run.ini <<INI
SYSROM = MIN198.rom
ROMDIR = $ROMS
RAMTOP = 768
SPEED = ${SPEED:-4.0}
SOUND = 0
DEVICE = WIN1,$PWD/$D/run.win,qdos-native
BOOT_DEVICE = win1
SKIP_BOOT = ${SKIP_BOOT:-1}
$FASTLINE
CPU_HOG = 1
MOUSE = $M
$EXTRA_INI
INI
export SQLUX_MOUSE="$SCRIPT" SQLUX_DUMP=$PWD/$D/dump.bin SQLUX_KEYS=$PWD/$D/keys.txt SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
touch $D/keys.txt
$SQLUX -f $D/run.ini -w 1x > $D/sqlux.log 2>&1 &
PID=$!
if [ -n "$HOLD_F3" ]; then sleep ${HOLD_DELAY:-0.3}; echo "d 0x3c" > $D/keys.txt; kill -USR2 $PID; sleep 3; echo "u 0x3c" > $D/keys.txt; kill -USR2 $PID; fi
# KEYSEQ="seg d|u codigo;..." teclas (codigos de sQLux: derecha 0x34, espacio 0x36, F5 0x3d...) a los seg segundos desde el arranque
( T0=$SECONDS; IFS=';' read -ra EV <<< "$KEYSEQ"; for e in "${EV[@]}"; do set -- $e; while [ $((SECONDS-T0)) -lt $1 ]; do sleep 0.1; done; echo "$2 $3" > $D/keys.txt; kill -USR2 $PID 2>/dev/null; done ) &
for ((i=0;i<${SECS:-90}*5;i++)); do
  sleep 0.2
  kill -0 $PID 2>/dev/null || break
  [ -n "$SHOT" ] && [ $i -eq $((SHOT*5)) ] && { rm -f $D/dump.bin; kill -USR1 $PID; }
  strings -n 4 $D/run.win | grep -aq "MLOG fin" && break
done
kill $PID 2>/dev/null; wait $PID 2>/dev/null
strings -n 4 $D/run.win | grep -a "^MLOG" | grep -v "%"
