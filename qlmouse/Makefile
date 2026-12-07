# qlmouse: libreria de raton para el QL. Las pruebas de PC compilan la logica con gcc (C89) y hardware simulado.
#   make test        pruebas en PC
#   make ql-check    comprueba que compila con xtc68 (qcc) y as68
#   make example     compila los ejemplos del QL (examples/*.c)
#   make qltest      ejecuta en sQLux las pruebas del ensamblador (qltest/check.sh: QIMSI, QIMI, Thor, mICE, cursores, StarMouse)
CC     ?= gcc
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -O1
INC    := -Iinclude -Isrc
SRCS   := src/qlmouse.c src/qlmouse_ptr.c src/qlmouse_hwpc.c
BLD    := build

.PHONY: test ql-check example qltest clean

test: $(BLD)/qmo_test
	$(BLD)/qmo_test

$(BLD)/qmo_test: tests/qmo_test.c $(SRCS) include/qlmouse.h src/qlmouse_int.h | $(BLD)
	$(CC) $(CFLAGS) $(INC) tests/qmo_test.c $(SRCS) -o $@

ql-check: | $(BLD)
	qcc -DPLAT_QL $(INC) -c src/qlmouse.c -o $(BLD)/qlmouse_o
	qcc -DPLAT_QL $(INC) -c src/qlmouse_ptr.c -o $(BLD)/qlmouse_ptr_o
	as68 src/qlmouse_hw.s -o $(BLD)/qlmouse_hw_o

QLSRC := src/qlmouse.c src/qlmouse_ptr.c src/qlmouse_hw.s
example: | $(BLD)
	qcc -DPLAT_QL $(INC) examples/qmo_minimal.c $(QLSRC) -o $(BLD)/qmo_minimal
	qcc -DPLAT_QL $(INC) examples/qmo_irq.c $(QLSRC) -o $(BLD)/qmo_irq
	qcc -DPLAT_QL $(INC) examples/qmo_demo.c $(QLSRC) -o $(BLD)/qmo_demo
	qcc -DPLAT_QL $(INC) examples/qmo_mode4.c $(QLSRC) -o $(BLD)/qmo_mode4

$(BLD):
	mkdir -p $@

clean:
	rm -rf $(BLD)

qltest:
	cd qltest && ./check.sh
