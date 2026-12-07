# Ejemplo demo_fov para el QL (XTC68: qcc + as68 en el PATH).
#   make ql            : build/demo_fov con el motor en ENSAMBLADOR (asm/ql3d_asm.s, verificado contra la referencia en qltest/)
#   make ql ASM=0      : con la referencia en C (mas lenta; util para comparar)
#   make win           : build/demo_fov.win (QXL.WIN con demo_fov y un boot que lo lanza)
#   make run           : lo arranca en sQLux desde la imagen (SQLUX=ruta al ejecutable, ROMS=directorio de ROMs)
#   make host          : prueba en PC con teclas simuladas
#   make minimal       : build/minimal (examples/minimal.c, buffer unico + copia, sin capa de sistema)
QCC    ?= qcc
QLINC  ?= $(HOME)/.local/share/qdos/include
ROOT    = ..
BUILD   = build
ASM    ?= 1
SRC     = demo_fov.c $(ROOT)/src/ql3d_data.c $(ROOT)/src/ql3d_tables.c $(ROOT)/src/ql3d_sys.c $(ROOT)/asm/ql3d_sys.s ql_sys.asm
ifeq ($(ASM),1)
SRC    += $(ROOT)/asm/ql3d_asm.s
else
SRC    += $(ROOT)/src/ql3d.c
endif
ASMDEF  =
SQLUX  ?= $(HOME)/src/sQLux/build/sqlux
ROMS   ?= $(HOME)/src/sQLux/roms

# ships.h: naves de la demo convertidas al formato ql3d (no incluido en el repositorio)
ships.h: $(ROOT)/tools/datos2ql3d.py $(ROOT)/reference/demo/models_decoded.txt
	python3 $(ROOT)/tools/datos2ql3d.py

ql: $(BUILD)/demo_fov
$(BUILD)/demo_fov: $(SRC) $(ROOT)/include/ql3d.h $(ROOT)/include/ql3d_api.h $(ROOT)/include/ql3d_sys.h font8x8.h ships.h
	mkdir -p $(BUILD)
	$(QCC) -O $(ASMDEF) -I$(ROOT)/include -I$(ROOT)/tests/models -I. -I$(QLINC) -o $@ $(SRC)

minimal: $(BUILD)/minimal
$(BUILD)/minimal: minimal.c $(ROOT)/src/ql3d_data.c $(ROOT)/src/ql3d_tables.c $(ROOT)/asm/ql3d_asm.s $(ROOT)/include/ql3d.h $(ROOT)/include/ql3d_api.h
	mkdir -p $(BUILD)
	$(QCC) -O -I$(ROOT)/include -I$(ROOT)/tests/models -I$(QLINC) -o $@ minimal.c $(ROOT)/src/ql3d_data.c $(ROOT)/src/ql3d_tables.c $(ROOT)/asm/ql3d_asm.s

# Imagen QXL.WIN (1 MB, etiqueta DEMO) con el ejecutable y un BOOT en SuperBASIC que lo lanza.
# qxltool (wr) conserva la cabecera de ejecutable con su dataspace. Otro qxltool: make win QXLTOOL=/ruta/qxltool
QXLTOOL ?= qxltool
WIN      = $(BUILD)/demo_fov.win
$(BUILD)/boot:
	mkdir -p $(BUILD)
	printf '10 REMark ql3d demo_fov\n20 EXEC_W win1_demo_fov\n' > $@
$(WIN): $(BUILD)/demo_fov $(BUILD)/boot
	rm -f $@
	$(QXLTOOL) -w $@ 1 DEMO < /dev/null
	printf 'wr $(BUILD)/demo_fov demo_fov\nwr $(BUILD)/boot boot\nls\n' | $(QXLTOOL) -w $@
win: $(WIN)

# sQLux con la imagen como win1_ y arranque por el BOOT de la imagen
run: $(WIN)
	$(SQLUX) --romdir $(ROMS) --sysrom Minerva_1.98a1.bin --device WIN1,$(abspath $(WIN)),qdos-fs --boot_device win1
# Prueba en PC (sin QDOS): teclas simuladas, vuelca fotogramas a /tmp/f*.ppm
host: host_shim.c demo_fov.c
	gcc -std=gnu89 -DQL3D_HOST -I$(ROOT)/include -I$(ROOT)/tests/models -I. -O1 -o $(BUILD)/demo_fov_host \
	  demo_fov.c host_shim.c $(ROOT)/src/ql3d.c $(ROOT)/src/ql3d_data.c $(ROOT)/src/ql3d_tables.c $(ROOT)/src/ql3d_sys.c
	$(BUILD)/demo_fov_host
clean:
	rm -rf $(BUILD)
.PHONY: ql minimal win run host clean
