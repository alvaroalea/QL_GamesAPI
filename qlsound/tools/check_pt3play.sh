#!/bin/sh
# Compara tools/pt3play.py con el reproductor en C de QL_Mac (pc/test_pt3.c): traza identica en cada .pt3 dado.
# uso: tools/check_pt3play.sh [QL_Mac] cuadros fichero.pt3...
MAC=${MAC:-../QL_Mac}; N=$1; shift
T=$(mktemp -d)
cc -std=c89 -w -g -I$MAC/src/sdk -I$MAC/src/qamp -o $T/test_pt3 $MAC/pc/test_pt3.c $MAC/src/qamp/pt3.c $MAC/src/qamp/pt3_tab.c || exit 1
D=$(dirname "$0")
for f in "$@"; do
  $T/test_pt3 "$f" $N > $T/c.txt
  python3 -I -c "
import sys; sys.path.insert(0,'$D'); import pt3play
mod=open(sys.argv[1],'rb').read()
for i,r in enumerate(pt3play.trace(mod,int(sys.argv[2]))):
    print('%d:'%i+''.join(' %02X'%x for x in r[:13])+(' --' if r[13]==0xFF else ' %02X'%r[13]))
" "$f" $N > $T/p.txt
  if cmp -s $T/c.txt $T/p.txt; then echo "ok   $f"; else echo "DIFF $f"; diff $T/c.txt $T/p.txt | head -4; fi
done
rm -rf $T
