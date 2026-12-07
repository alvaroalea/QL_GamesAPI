#!/bin/bash
# check.sh - ejecuta qltest/t_hw.c en sQLux con QIMSI, QIMI, Thor, mICE y teclado (cursores y StarMouse) y comprueba la posicion final,
# los botones y el doble clic. Necesita el sQLux parcheado con SQLUX_MOUSE (SQLUX=...) y xtc68. Tarda unos 20 s por prueba.
R=$(cd "$(dirname "$0")" && pwd); cd $R
S="12000:40,0,0;13000:0,30,1;13500:0,0,0;14000:-20,-10,0;15000:0,0,1;15100:0,0,0;15300:0,0,1;15400:0,0,0"   # fin: (148,148), doble clic izquierdo
fail=0
chk() {  # nombre salida patron...
  local n=$1 out=$2; shift 2
  for p in "$@"; do echo "$out" | grep -q "$p" || { echo "FALLA $n: no aparece '$p'"; fail=1; return; }; done
  echo "ok   $n"
}
for d in QMO_QIMSI QMO_QIMI QMO_THOR; do
  out=$(TICKS=1100 ./run.sh $d "$S" 2>&1)
  chk $d "$out" "x=148 y=148" "x=168 y=158 b=1 pr=1" "dc=1"
done
mkdir -p build/roms; for f in $HOME/src/sQLux/build/roms/*; do ln -sf "$f" build/roms/; done
if python3 $HOME/src/QL_Mac/tools/mice_noinit.py $HOME/src/sQLux/build/roms/mICE_21.rom build/roms/mice_noinit.rom > /dev/null 2>&1; then
  out=$(EXTRA_INI="ROMPORT = mice_noinit.rom" ROMS=$PWD/build/roms TICKS=1100 IRQ=2 ./run.sh QMO_MICE "12000:40,0,0;14000:0,30,1;16000:0,0,0" 2>&1)
  chk mICE "$out" "mice=1 detect=3" "b=1 pr=1"       # el movimiento del mICE llega en un 85-100 %: no se comprueba exacto
else echo "salto mICE (no hay mice_noinit)"; fi
out=$(KEYSEQ="14 d 0x34;17 u 0x34;18 d 0x36;19 u 0x36" TICKS=1100 IRQ=2 ./run.sh QMO_CURSORS "" 2>&1)
chk Cursores "$out" "x=255 y=128 b=1 pr=1"
out=$(KEYSEQ="14 d 0x3c;17 u 0x3c;18 d 0x3d;19 u 0x3d" TICKS=1100 IRQ=2 ./run.sh QMO_STARMOUSE "" 2>&1)
chk StarMouse "$out" "x=255 y=128 b=1 pr=1"
exit $fail
