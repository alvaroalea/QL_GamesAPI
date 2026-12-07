# qltext: libreria de texto para el QL. Pruebas en PC con gcc; el QL con xtc68 (qcc, as68).
#   make test        pruebas de la referencia en C en PC (oraculo pixel a pixel)
#   make ql-check    comprueba que compila y enlaza con xtc68 (C + ensamblador)
#   make qltest      ensamblador contra C y oraculo en el sQLux (ver qltest/)
#   make fonts       regenera fonts/*.qlf y src/fonts/*.c desde los proyectos QL_Elite, QL_XCom, QL_SCUMM y QL_FS
#   make specimen    imagen de muestra de las fuentes (PC) en build/specimen_*.png
CC     ?= gcc
CFLAGS ?= -std=gnu89 -pedantic -Wall -Wextra -O1
INC    := -Iinclude
FONTS  := $(wildcard src/fonts/*.c)
BLD    := build

.PHONY: test ql-check qltest fonts specimen asm clean

test: $(BLD)/qt_test
	$(BLD)/qt_test

$(BLD)/qt_test: tests/qt_test.c src/qltext.c $(FONTS) include/qltext.h | $(BLD)
	$(CC) $(CFLAGS) $(INC) tests/qt_test.c src/qltext.c $(FONTS) -o $@

fonts:
	python3 tools/extract_fonts.py

$(BLD):
	mkdir -p $@

clean:
	rm -rf $(BLD)

asm:
	python3 tools/gen_asm.py > asm/qltext_asm.s

# solo comprueba que compila y enlaza para el QL (xtc68); rutas relativas cortas (qcc trunca las largas)
ql-check: asm | $(BLD)
	as68 asm/qltext_asm.s -o $(BLD)/qltext_asm.o
	qcc -DPLAT_QL -DQT_ASM $(INC) -c src/qltext.c -o $(BLD)/qltext_o
	@echo "ql-check: C y ensamblador compilados en build/"

qltest: asm
	cd qltest && ./build_t.sh

specimen: $(BLD)/showcase_host
	$(BLD)/showcase_host $(BLD)/m8.ppm 8
	$(BLD)/showcase_host $(BLD)/m4.ppm 4
	python3 -c "from PIL import Image; Image.open('$(BLD)/m8.ppm').resize((768,768),Image.NEAREST).save('$(BLD)/m8.png'); Image.open('$(BLD)/m4.ppm').resize((1024,512),Image.NEAREST).save('$(BLD)/m4.png')"

$(BLD)/showcase_host: examples/showcase_host.c examples/showcase.h src/qltext.c $(FONTS) | $(BLD)
	$(CC) -std=gnu89 -Wall -Iinclude -Iexamples examples/showcase_host.c src/qltext.c $(FONTS) -o $@
