#!/bin/bash
# prof_demo.sh - perfil por funcion del ejemplo demo_fov (motor en ensamblador) en el sQLux: 240 fotogramas tras 60 de calentamiento
R=$(cd "$(dirname "$0")" && pwd); cd $R; D=$R/build/profd; rm -rf $D; mkdir -p $D
python3 ../tools/gen_asm.py --profile > /dev/null || exit 1
cp ../include/*.h qprof.h ../tests/models/models.h ../examples/ships.h ../examples/font8x8.h ../examples/ql_sys.asm $D/
sed -e 's/^static //' ../examples/demo_fov.c | sed -e 's/^#define SCREEN .*/#define SCREEN ((u8 *)0x20000L)/' > $D/demo_fov.c
cp ../src/ql3d_data.c ../src/ql3d_tables.c $D/
as68 ../asm/ql3d_asm_prof.s -o $D/ql3d_asm.o || exit 1
cd $D
for f in ql3d_data ql3d_tables demo_fov; do qcc -DPLAT_QL -DDEMO_PROF -DQPROF -I. -I$HOME/.local/share/qdos/include -c $f.c -o $f.o 2>&1 | grep -i error; done
qcc -DPLAT_QL -ms -o demo_fov demo_fov.o ql3d_data.o ql3d_tables.o ql3d_asm.o ql_sys.asm || exit 1
cd $R
RUNDIR=$D/run ./run_ql.sh $D/demo_fov 120
python3 qprof_report.py $D/run/perfil.txt $D/demo_fov.MAP ${TOP:-22}
