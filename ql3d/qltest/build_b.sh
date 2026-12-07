#!/bin/bash
# build_b.sh asm|c [programa]  - compila bench.c (o el programa indicado) con el motor en ensamblador o en C y lo mide en el sQLux
R=$(cd "$(dirname "$0")" && pwd); cd $R; S=../src; mkdir -p build/b; cp ../examples/ships.h ../tests/models/models.h .
MODE=${1:-asm}; PROG=${2:-bench}
python3 ../tools/gen_asm.py > /dev/null || exit 1
rm -f build/b/*.o
qcc -DPLAT_QL -DQPROF -I. -I../include -c $S/ql3d_data.c -o build/b/d.o && qcc -DPLAT_QL -DQPROF -I. -I../include -c $S/ql3d_tables.c -o build/b/t.o || exit 1
if [ $MODE = asm ]; then as68 ../asm/ql3d_asm.s -o build/b/e.o || exit 1; else qcc -DPLAT_QL -DQPROF -I. -I../include -O -c $S/ql3d.c -o build/b/e.o || exit 1; fi
qcc -DPLAT_QL -DQPROF $EXTRA -I. -I../include -c $PROG.c -o build/b/p.o 2>&1 | grep -i -E 'error|warn'
(cd build/b && qcc -o ../${PROG}_$MODE p.o d.o t.o e.o) || exit 1
./run_ql.sh build/${PROG}_$MODE ${T:-200} && python3 bench_report.py
