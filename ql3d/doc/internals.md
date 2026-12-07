# Internals (para modificar el motor)

- **La referencia C (`src/ql3d.c`) manda**; el ensamblador (`asm/src/*.s`, `*.s.in`) debe dar los mismos píxeles bit a bit.
- `asm/ql3d_asm.s` es **generado**: `make asm` (`tools/gen_asm.py`); `65_span.s.in` es una plantilla expandida dos veces. `src/ql3d_tables.c` también (`tools/gen_tables.py`).
- Las rutinas públicas del ensamblador conservan `d2-d7/a2-a6`; el llamado puede destruir `d0-d1/a0-a1`. Argumentos por pila (con prototipo ANSI un `short` ocupa 2 bytes), retorno en `d0`.
- Estructuras compartidas con el ensamblador (`ql3d_state`, `ql3d_obj`, `ql3d_sobj`): desplazamientos fijos, ver `asm/src/00_head.s` y el grupo de pruebas `layout`.

## Verificar

| Comando | Qué |
|---|---|
| `make host` | tests de PC (culling vs coma flotante, rectángulo sucio, puntos/líneas); segundos |
| `make qltest` | **15 grupos asm-vs-C** en el QL emulado (sQLux de `QL_XCom`); >15 min, no lo mezcles con otras ejecuciones del emulador. `EXTRA=-DGROUPS=0x0300 ./build_t.sh` para un subconjunto |

## Trampas conocidas

- `as68` trunca en silencio: un inmediato de desplazamiento > 8 y desplazamientos > 8 bits con signo en indexados (`128(a1,d0.w)`); comprime `bra.w` a `bra.b` si el destino está cerca (usa `dc.w etiqueta-tabla` en tablas de saltos); no acepta `bra.s`; comentarios con `!`; símbolos C con prefijo `_`.
- `SV_MCSTA = $34` (no `$A1`).
- Contención de vídeo: sQLux solo la modela con `SPEED=1`.

Detalle completo: [informe.md](informe.md) §3, §9, §10, §12.
