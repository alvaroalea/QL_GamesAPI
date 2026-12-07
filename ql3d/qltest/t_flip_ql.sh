#!/bin/bash
# t_flip_ql.sh - ejecuta t_flip.c y guarda las dos paginas vistas (build/flip/pag*.png)
R=$(cd "$(dirname "$0")" && pwd); cd $R; mkdir -p build/s build/flip; cp ../examples/ships.h ../tests/models/models.h .
as68 t_flip_sys.s -o build/s/fs.o && as68 ../examples/ql_sys.asm -o build/s/qs.o 2>/dev/null
for f in ql3d_data ql3d_tables; do qcc -DPLAT_QL -DQPROF -I. -I../include -c ../src/$f.c -o build/s/$f.o; done
as68 ../asm/ql3d_asm.s -o build/s/ql3d_asm.o && qcc -DPLAT_QL -DQPROF -DDUMPPAGE=${DUMPPAGE:-0} -I. -I../include -c t_flip.c -o build/s/tf.o 2>&1 | grep -i -E 'error|warn'
(cd build/s && qcc -o ../t_flip tf.o fs.o qs.o ql3d_data.o ql3d_tables.o ql3d_asm.o) || exit 1
RUNDIR=$R/build/flip DUMP=$R/build/flip/dump.bin ./run_ql.sh build/t_flip 60; grep MARK build/flip/perfil.txt | tr '\n' ' '
