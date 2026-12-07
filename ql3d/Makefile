# ql3d - Makefile (PC con gcc para pruebas; XTC68/qcc para el QL)
#   make tables   : regenera src/ql3d_tables.c
#   make models   : regenera tests/models (modelos de ejemplo)
#   make asm      : regenera asm/ql3d_asm.s desde asm/src/*.s
#   make host     : compila la referencia C para PC (/tmp/libql3d_host.so) y pasa los tests de PC
#   make ql       : compila con qcc + as68 (objetos en build/) [requiere XTC68 en el PATH]
#   make qltest   : ejecuta en el sQLux de QL_XCom (68008 a 7,5 MHz) las pruebas asm-vs-C y las medidas (qltest/)
CC_HOST=gcc
QCC=qcc
AS68=as68

tables:
	python3 tools/gen_tables.py
models:
	python3 tools/qlmodel.py demo-primitives tests/models
asm:
	python3 tools/gen_asm.py
host: tables models
	$(CC_HOST) -std=gnu89 -DQL3D_HOST -fPIC -shared -Iinclude -O1 src/ql3d.c src/ql3d_data.c src/ql3d_tables.c -o /tmp/libql3d_host.so
	python3 tests/test_faces_host.py
	python3 tests/test_dirty_host.py
	python3 tests/test_prims_host.py
ql: asm
	mkdir -p build
	$(QCC) -c -O -Iinclude src/ql3d_data.c -o build/ql3d_data.o
	$(QCC) -c -O -Iinclude src/ql3d_tables.c -o build/ql3d_tables.o
	$(AS68) asm/ql3d_asm.s -o build/ql3d_asm.o
	$(QCC) -c -O -Iinclude src/ql3d_sys.c -o build/ql3d_sys_c.o
	$(AS68) asm/ql3d_sys.s -o build/ql3d_sys.o
	$(QCC) -c -O -Iinclude src/ql3d.c -o build/ql3d_c.o
	@echo "Opcional (doble buffer por hardware con Minerva+F3, include/ql3d_sys.h): enlazar ademas build/ql3d_sys_c.o build/ql3d_sys.o"
	@echo "Objetos en build/. Enlazar con el motor en ensamblador:  qcc -o juego juego.c build/ql3d_data.o build/ql3d_tables.o build/ql3d_asm.o"
	@echo "o con la referencia en C (mas lenta):                    qcc -o juego juego.c build/ql3d_data.o build/ql3d_tables.o build/ql3d_c.o"
qltest: asm
	cd qltest && ./build_t.sh
clean:
	rm -rf build
.PHONY: tables models asm host ql qltest clean
