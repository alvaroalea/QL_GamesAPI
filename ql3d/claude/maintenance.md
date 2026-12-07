# Mantener y modificar ql3d

Resumen operativo (antes `CLAUDE.md` en la raíz); el detalle de medidas y técnicas está en `doc/informe.md`.

Motor 3D de polígonos planos para Sinclair QL (68008 @ 7,5 MHz, modo 8, 256×256). API en C89 (XTC68/`qcc`) y motor completo en ensamblador (`as68`). **Lee `doc/informe.md`** (estado real, API, formato de modelos, costes, trampas); esto es solo el resumen operativo.

## Para usarlo en un juego/aplicación
1. Modelos: `tools/qlmodel.py` (formato en informe §5; caras antihorarias vistas desde fuera). Ejemplo completo: `tools/datos2ql3d.py` y `examples/ships.h`.
2. Compilar objetos: `make ql` (necesita XTC68 en el PATH) → `build/ql3d_data.o ql3d_tables.o ql3d_asm.o` (+ `ql3d_sys_c.o ql3d_sys.o` si usas el doble buffer opcional).
3. Bucle: `ql3d_auto_init(work, (u8*)0x20000, x0,y0,w,h)` (tras poner el modo 8 con `MT.DMODE`), `ql3d_set_projection(focal,192)`, y por fotograma `ql3d_begin(0)` → `ql3d_draw(...)`/escena → `ql3d_end()` → `ql3d_present()`; al salir `ql3d_auto_shutdown()`. Sin la capa de sistema: `ql3d_init` + `ql3d_blit_to`. Todo lo que pintes aparte, en **todas** las páginas de `ql3d_auto_pages()`. Modelo de referencia: `examples/demo_fov.c`.
4. Presupuesto: ≈ 19 ms por fotograma medio a 128×128 (141 000 ciclos, sin contención), el relleno de filas es lo que más pesa; mira informe §8 antes de planificar cuántos objetos caben.

## Para modificar el motor
- **La referencia C (`src/ql3d.c`) manda**; el ensamblador (`asm/src/*.s`, `*.s.in`) debe dar los mismos píxeles bit a bit. Regenera con `python3 tools/gen_asm.py` (o `make asm`); **no edites `asm/ql3d_asm.s`**.
- Verificar: `make host` (PC, segundos) y `make qltest` (QL emulado, 15 grupos asm-vs-C, **más de 15 min, no lo mezcles con otras ejecuciones del emulador**; `EXTRA=-DGROUPS=0x0300 ./build_t.sh` para un subconjunto, bits en `t_asm.c` main).
- Medir antes de optimizar: `qltest/build_b.sh asm bench|bench_micro|bench_span|bench_cb` (segundos), `prof_asm.sh` (perfil por rutina). Las medidas con contención de vídeo necesitan `SPEED=1` (`bench_flip`).
- Rutinas públicas del ensamblador conservan `d2-d7/a2-a6`; estructuras con desplazamientos fijos compartidas con el ensamblador (`ql3d_state/obj/sobj`: ver `00_head.s` y el grupo `layout`).
- Trampas de `as68` (trunca en silencio desplazamientos grandes, comprime `bra.w`) y del sistema (`SV_MCSTA = $34`): informe §3 y §12.

## Entorno (rutas que usan los scripts)
sQLux parcheado `~/src/QL_XCom/tmp/sQLux` (`SQLUX`), ROMs `~/src/sQLux/build/roms` (`QLROMS`), `qxltool`, XTC68 en `~/.local/bin`. Los programas de prueba escriben marcas con `qltest/qprof.h` (sin efecto en un QL real).

## Estado y límites (sé honesto con ellos)
- Verificado: asm = C bit a bit en emulador; ejemplo ejecutado en sQLux (sin doble buffer).
- Doble buffer con Minerva+F3: el usuario lo probó y funciona (plataforma sin precisar; informe §9).
- **No verificado**: que se haya probado en QL real, QPC2/uQLx, y los FPS reales. Todas las cifras del informe son ciclos de emulador.
- Pendiente razonable: informe §11.

## Reglas de trabajo y trampas (de doc/informe.md §12)

**Objetivo del proyecto:** disponer de un motor 3D reutilizable para juegos de Sinclair QL (68008 @ 7,5 MHz, hasta 640 KB), con API en C89 (XTC68/qcc) y todo el motor en ensamblador (as68), y documentación suficiente para optimizar otros juegos 3D con él.

**Reglas de trabajo**

- **No inventes verificación.** Di siempre qué se ha ejecutado y qué no. Todo lo que dice «verificado» se comprueba con `make host` y `make qltest`.
- **La referencia C manda.** Cualquier cambio de algoritmo se hace primero en `src/ql3d.c`, después en `asm/src/*.s` (`python3 tools/gen_asm.py` regenera `asm/ql3d_asm.s`; **no edites el `.s` generado**) y se ejecuta `make qltest`.
- **Estructuras con desplazamientos fijos:** `ql3d_state`, `ql3d_obj` y `ql3d_sobj` los usa el ensamblador (constantes `S_*`, `O_*`, `SO_*` en `asm/src/00_head.s`). El grupo `layout` de `qltest/t_asm.c` comprueba que coinciden con el compilador; si se tocan, hay que cambiar ambos.
- C89 estricto para c68: declaraciones al principio del bloque, `/* */`, sin `long long`, sin `float`, prototipos ANSI (**no** mezclar K&R). `int` = 32 bits; usa `i16`/`i32` en estructuras compartidas con ensamblador. En la pila un `short`/`u8` ocupa 2 bytes.
- **Todas las rutinas públicas del ensamblador deben conservar `d2-d7/a2-a6`** (c68 no los guarda). Las rutinas internas («core») usan registros a su manera y lo indican en su cabecera.
- Para portar un juego existente: (1) pasar sus modelos al formato de §5 con `tools/qlmodel.py` (orientar caras antihorarias vistas desde fuera y validarlas con `check_outward()`; `tools/datos2ql3d.py` es un ejemplo completo); (2) cada frame, `ql3d_begin` → objetos (`ql3d_draw` o escena) → `ql3d_end`; (3) mover cámara y objetos en el propio juego con las funciones de matriz; (4) elegir `shift` por modelo según §7; (5) si hay objetos cóncavos, partirlos en convexos o usar caras dependientes/orden manual.
- Para optimizar: **medir primero** (`qltest/bench*.c`, `prof_asm.sh`). Hoy el relleno de filas y `xform` suman ≈ 60 % del tiempo del motor; el texto y la copia dominan en el ejemplo si se descuidan (en `demo_fov` se redibujan solo los caracteres que cambian y no se usa `sprintf`, que cuesta decenas de miles de ciclos).

**Trampas encontradas (todas con su prueba que las detecta)**

- `as68` trunca en silencio un desplazamiento inmediato > 8 (`asr.l #14,d0`: usar un registro) y un desplazamiento > 8 bits con signo en un indexado (`128(a1,d0.w)`: sumar la base antes).
- Los argumentos de un `movem` de entrada se desplazan con el número de registros guardados (un fallo de 4 bytes en `ql3d_mat_euler` y otro de 4 en `ql3d_draw_wire`).
- Una rutina pública que use `d2`/`d3` sin guardarlos corrompe los contadores del llamador (le pasó a `ql3d_plot`).
- El modo indexado del 68000 solo admite desplazamiento de **8 bits**: `512(a3,d5.w)` se trunca sin aviso (las tablas por x del relleno son de registros de 8 bytes con índice `x<<3` por eso).
- `bra.w` se comprime a `bra.b` si el destino está cerca: no sirve para tablas de saltos de tamaño fijo (usa `dc.w etiqueta-tabla` y `jmp 0(an,dn.w)`).
- `SV_MCSTA` (copia de `$18063` en las variables del sistema) es **`$34`**, no `$A1`; escribir el offset equivocado deja el modo en 4 colores y pisa otra variable. Medir lo que se supone del sistema (sQLux o desensamblado de la ROM en `~/src/sQLux/build/roms`) antes de escribir en él.
- Mantener `SPEED=0` en `run_ql.sh` (no hay contención) salvo en las medidas de vídeo; `bench_flip` necesita `SPEED=1`.
- Tras una instrucción que escribe en memoria (`eor.w d2,(a1)+`) los indicadores ya no son los de la anterior.

**Mapa de la lógica (dónde mirar)**

| Tema | Referencia C (`src/ql3d.c`) | Ensamblador (`asm/src/`) |
|---|---|---|
| Estado, init, frame | `ql3d_init`, `ql3d_begin`, `ql3d_end`, `ql3d_blit_to` | `20_frame.s` |
| Borrado y copia | `ql3d_clear`, `ql3d_blit` | `30_clearblit.s` (`clear_core`, `blit_core`) |
| Matrices | `ql3d_mat_*` | `40_mats.s` |
| Punto | `ql3d_plot` | `50_plot.s` |
| Transformación + proyección | `ql3d_xform` | `60_xform.s` |
| Motor de filas (plantilla) | `hline_c` | `65_span.s.in` (`span_sf` / `span_sc`) |
| Pendientes de aristas | `slope_of` | `66_slope.s` |
| Triángulo | `ql3d_tri` | `70_tri.s` (`tri_core`) |
| Polígono (n ≥ 4) | `ql3d_poly`, `edge_next` | `72_poly.s` (`poly_core`, `edge_next`) |
| Línea | `line_c` | `74_line.s` (`line_core`) |
| Caras | `ql3d_faces` | `80_faces.s` |
| Preparación y descarte, `draw` | `ql3d_prepare`, `ql3d_draw` | `85_prepare.s` |
| Escena | `ql3d_scene_*` | `88_scene.s` |
| Malla de alambre | `ql3d_wire` | `90_wire.s` |
| Doble buffer por hardware (opcional) | — (sin equivalente en C) | `asm/ql3d_sys.s` (`MT.INF`, cambio de página) y `src/ql3d_sys.c` |
