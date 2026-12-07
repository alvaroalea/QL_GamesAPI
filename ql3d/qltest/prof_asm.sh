#!/bin/bash
# prof_asm.sh programa.c  - perfil por rutina del motor en ENSAMBLADOR en el sQLux parcheado (ciclos del 68008 por rutina)
R=$(cd "$(dirname "$0")" && pwd); cd $R
P=${1:-prof_one.c}; N=$(basename ${P%.c}); D=$R/build/profa; rm -rf $D; mkdir -p $D
python3 ../tools/gen_asm.py --profile > /dev/null || exit 1
cp ../include/*.h qprof.h models.h ships.h $P $D/
cp ../src/ql3d_data.c ../src/ql3d_tables.c $D/
as68 ../asm/ql3d_asm_prof.s -o $D/ql3d_asm.o || exit 1
cd $D
for f in ql3d_data ql3d_tables $N; do qcc -DPLAT_QL -DQPROF -I. -c $f.c -o $f.o 2>&1 | grep -i error; done
qcc -DPLAT_QL -ms -o $N $N.o ql3d_data.o ql3d_tables.o ql3d_asm.o || exit 1
cd $R
RUNDIR=$D/run ./run_ql.sh $D/$N 120
python3 qprof_report.py $D/run/perfil.txt $D/$N.MAP ${TOP:-14}
