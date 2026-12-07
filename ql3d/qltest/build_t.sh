#!/bin/bash
# build_t.sh - compila t_asm.c con la referencia (-DQL3D_REF) + el ensamblador y lo ejecuta en el sQLux
R=$(cd "$(dirname "$0")" && pwd); cd $R; S=../src; mkdir -p build/t; cp ../examples/ships.h ../tests/models/models.h .
python3 ../tools/gen_asm.py > /dev/null || exit 1
rm -f build/t/*.o
as68 ../asm/ql3d_asm.s -o build/t/ql3d_asm.o || exit 1
for f in ql3d.c; do qcc -DPLAT_QL -DQPROF -DQL3D_REF -I. -I../include -c $S/$f -o build/t/ql3d_ref.o 2>&1 | grep -i -E 'error|warn'; done
for f in ql3d_data ql3d_tables; do qcc -DPLAT_QL -DQPROF -I. -I../include -c $S/$f.c -o build/t/$f.o 2>&1 | grep -i -E 'error|warn'; done
qcc -DPLAT_QL -DQPROF $TRACE $EXTRA -I. -I../include -c ${1:-t_asm}.c -o build/t/t_asm.o 2>&1 | grep -i -E 'error|warn'
(cd build/t && qcc -o ../${1:-t_asm} t_asm.o ql3d_ref.o ql3d_data.o ql3d_tables.o ql3d_asm.o) || exit 1
./run_ql.sh build/${1:-t_asm} ${T:-900} && python3 t_report.py
