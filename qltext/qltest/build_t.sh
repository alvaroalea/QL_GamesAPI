#!/bin/bash
# build_t.sh - compila qltest/t_asm.c (C + ensamblador) con xtc68 y lo ejecuta en el sQLux; imprime el informe
#   ITERS=n numero de casos por prueba (300)   T=segundos maximos (600)
R=$(cd "$(dirname "$0")" && pwd); cd $R; P=..; mkdir -p build/t
python3 $P/tools/gen_asm.py > $P/asm/qltext_asm.s || exit 1
rm -f build/t/*.o
as68 $P/asm/qltext_asm.s -o build/t/qltext_asm.o || exit 1
F="-DPLAT_QL -DQPROF -DQT_ASM -I. -I$P/include"
qcc $F -c $P/src/qltext.c -o build/t/qltext.o 2>&1 | grep -i -E 'error|warn'
for f in $P/src/fonts/*.c; do qcc $F -c $f -o build/t/$(basename $f .c).o 2>&1 | grep -i -E 'error|warn'; done
qcc $F -DITERS=${ITERS:-300} -c t_asm.c -o build/t/t_asm.o 2>&1 | grep -i -E 'error|warn'
rm -f build/t_asm
(cd build/t && qcc -o ../t_asm t_asm.o qltext.o qltext_asm.o qtf_*.o)
[ -f build/t_asm ] || { echo "no se genero build/t_asm (errores de compilacion o enlace)"; exit 1; }
./run_ql.sh build/t_asm ${T:-600} && python3 t_report.py
