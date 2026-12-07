# qlsound: libreria de musica PSG para el QL. Las pruebas de PC compilan el player con gcc (C89); `make ql-check` lo compila con qcc.
#   make test        pruebas del player en PC
#   make test-pt3    pruebas del conversor PT3 -> PSG1
#   make ql-check    comprueba que compila con xtc68 (qcc)
#   make example     compila examples/psg_ql.c y psg_minimal.c (con el gancho de interrupcion) para el QL (qcc, as68)
CC     ?= gcc
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -O1
INC    := -Iinclude
SRCS   := src/psg_play.c src/psg_board.c
BLD    := build

.PHONY: test test-pt3 ql-check example clean

test: $(BLD)/psg_test
	$(BLD)/psg_test

test-pt3:
	python3 tests/test_pt3conv.py
	@echo "(tools/check_pt3play.sh N f.pt3...: compara pt3play.py con el reproductor C de QL_Mac)"

$(BLD)/psg_test: tests/psg_test.c $(SRCS) include/psg.h | $(BLD)
	$(CC) $(CFLAGS) $(INC) tests/psg_test.c $(SRCS) -o $@ -lm

# solo comprueba que compila para el QL (xtc68); no se ejecuta
ql-check: | $(BLD)
	qcc -DPLAT_QL $(INC) -c src/psg_play.c -o $(BLD)/psg_play_o
	qcc -DPLAT_QL $(INC) -c src/psg_board.c -o $(BLD)/psg_board_o
	as68 src/psg_irq.s -o $(BLD)/psg_irq_o

# ejemplo para maquina real: detecta la placa y toca una escala
example: | $(BLD)
	qcc -DPLAT_QL $(INC) examples/psg_ql.c $(SRCS) -o $(BLD)/psg_ql
	qcc -DPLAT_QL -DPSG_USE_IRQ $(INC) examples/psg_minimal.c $(SRCS) src/psg_irq.s -o $(BLD)/psg_minimal

$(BLD):
	mkdir -p $@

clean:
	rm -rf $(BLD)
