#!/bin/bash
# build_sys.sh prog  - compila un programa de prueba con asm/ql3d_sys.s y lo ejecuta (SPEED, KEYS=f3 mantiene F3 desde el arranque)
R=$(cd "$(dirname "$0")" && pwd); cd $R; P=${1:-dbg_sys}; mkdir -p build/s
as68 ../asm/ql3d_sys.s -o build/s/sys.o || exit 1
qcc -DPLAT_QL -DQPROF -I. -I../include -c $P.c -o build/s/p.o 2>&1 | grep -i -E 'error|warn'
(cd build/s && qcc -o ../${P} p.o sys.o $R/../examples/build/qs.o) || exit 1
./run_ql.sh build/$P ${T:-60}; grep MARK ${RUNDIR:-build/run}/perfil.txt
