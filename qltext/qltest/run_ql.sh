#!/bin/bash
# run_ql.sh ejecutable [segundos]  - ejecuta un programa QL en el sQLux parcheado de QL_XCom (68008 a 7,5 MHz, 640 KB, sin ventana)
# y devuelve lo que el programa escribe en la ROM con qprof.h:  MARK n (marca de tiempo en ciclos) / DUMP (perfil por PC).
# Termina cuando el programa emite la marca 255 (DONE) o pasa el tiempo. Salida: build/run/perfil.txt y build/run/sqlux.log
#   SPEED=0 (maxima velocidad del emulador; los ciclos contados no cambian)  SQLUX=ruta  QLROMS=ruta
R=$(cd "$(dirname "$0")" && pwd); EXE=$(readlink -f "$1"); T=${2:-120}
SQLUX=${SQLUX:-$HOME/src/QL_XCom/tmp/sQLux/build/sqlux}; QLROMS=${QLROMS:-$HOME/src/sQLux/build/roms}
D=${RUNDIR:-$R/build/run}; mkdir -p $D; rm -f $D/perfil.txt $D/run.win
N=$(basename "$EXE")
printf '100 REMark ql3d qltest\n110 EXEC_W win1_%s\n' "$N" > $D/boot
printf 'wr %s %s\nwr %s boot\nquit\n' "$EXE" "$N" "$D/boot" | qxltool -w $D/run.win 2 T > /dev/null 2>&1 || { echo "qxltool fallo"; exit 1; }
cat > $D/run.ini <<INI
SYSROM = MIN198.rom
ROMDIR = $QLROMS
RAMTOP = 768
SPEED = ${SPEED:-0}
SOUND = 0
DEVICE = WIN1,$D/run.win,qdos-native
BOOT_DEVICE = win1
SKIP_BOOT = ${SKIP_BOOT:-1}
CPU_HOG = 1
INI
export SQLUX_DUMP=${DUMP:-} SQLUX_KEYS=$D/keys.txt SQLUX_PROF=$D/perfil.txt SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
export SQLUX_PROF_LIB=${SQLUX_PROF_LIB:-}
[ -z "$SQLUX_PROF_LIB" ] && unset SQLUX_PROF_LIB
$SQLUX -f $D/run.ini -w 1x > $D/sqlux.log 2>&1 &
PID=$!
if [ -n "$HOLD_KEY" ]; then   # HOLD_KEY=0x3c (F3): tecla mantenida desde el arranque durante HOLD_SECS (para el menu de arranque de Minerva)
  export SQLUX_KEYS=$D/keys.txt
  sleep ${HOLD_DELAY:-0.3}; echo "d $HOLD_KEY" > $D/keys.txt; kill -USR2 $PID
  sleep ${HOLD_SECS:-3}; echo "u $HOLD_KEY" > $D/keys.txt; kill -USR2 $PID
fi
for ((i=0;i<T*5;i++)); do
  sleep 0.2
  grep -q '^MARK 255 ' $D/perfil.txt 2>/dev/null && break
  kill -0 $PID 2>/dev/null || break
done
if [ -n "$DUMP" ]; then export SQLUX_DUMP=$DUMP; kill -USR1 $PID; sleep 1; fi
kill $PID 2>/dev/null; wait $PID 2>/dev/null
grep -q '^MARK 255 ' $D/perfil.txt 2>/dev/null && echo "DONE" || echo "TIMEOUT/sin DONE"
