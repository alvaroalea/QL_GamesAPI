# qltest - pruebas y medidas de ql3d en el QL emulado

Usan el sQLux parcheado de `~/src/QL_XCom/tmp/sQLux` (68008 a 7,5 MHz, ciclos exactos, sin ventana) y las ROM de `~/src/sQLux/build/roms`
(variables `SQLUX`, `QLROMS`). Los programas escriben resultados con `qprof.h` (marcas de tiempo en la ROM, sin efecto en un QL real).

    ./build_t.sh                       # t_asm.c: asm-vs-C, 15 grupos con datos aleatorios (unos 15-20 minutos)
    EXTRA=-DGROUPS=0x0700 ./build_t.sh # solo algunos grupos (mascara de bits, ver main de t_asm.c)
    ./build_b.sh asm|c [bench|bench_micro|bench_span]   # medidas; RUNDIR=ruta para ejecutar varias a la vez
    python3 bench_report.py / bench_micro_report.py / bench_span_report.py
    ./prof_asm.sh prof_one.c           # perfil por rutina del motor      ./prof_demo.sh   # perfil del ejemplo
    ./run_demo.sh S01 f1 .5 S02 f3 S03 # ejemplo con teclas y capturas (build/demo/*.png)

Con contención de vídeo (solo a velocidad real): `SPEED=1 T=400 ./build_b.sh asm bench_flip; python3 bench_flip_report.py` (EXTRA="-DWIN=192 -DPZK=12" cambia ventana y distancia).
Doble buffer: `./t_flip_ql.sh` (DUMPPAGE=0|1; sin QDOS). `./build_sys.sh dbg_sys` prueba `asm/ql3d_sys.s` con QDOS; `SKIP_BOOT=0 HOLD_KEY=0x3c` mantiene F3 al arrancar.
