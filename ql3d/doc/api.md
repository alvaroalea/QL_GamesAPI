# Referencia de la API

Cabeceras: `include/ql3d.h` (incluye `ql3d_api.h`) y, opcionalmente, `include/ql3d_sys.h`. Toda la API existe en ensamblador y en C (sufijo `_c` con `-DQL3D_REF`) con **el mismo resultado bit a bit**.

**Contratos de entrada:** coordenadas de pantalla de `ql3d_poly`/`ql3d_tri` dentro de `[-16384, 16383]`; `n` de `ql3d_poly` entre 3 y 15; `ql3d_mat_vec` no admite `out3 == v3`; `focal ≥ 16`. Fuera de ellos, ensamblador y C pueden diferir.

## Inicialización

| Función | Descripción |
|---|---|
| `void ql3d_init(u8 *screen0, u8 *screen1, i16 x0, i16 y0, i16 w, i16 h)` | Ventana 3D en `(x0,y0)` de `w×h` px (`x0` y `w` múltiplos de 4, `w,h ≤ 256`). `screen0/1`: base de pantallas de 32 KB. `screen1 = NULL` → un solo buffer. Marca toda la ventana como sucia y reinicia patrones, proyección (`focal = w/2`, aspecto 192) y plano cercano (64). |
| `void ql3d_set_projection(i16 focal, i16 aspect256)` | Focal en píxeles (≥ 16, razonable ≤ 500); aspecto x/y ×256 (**192** = píxel de modo 8, 256 = cuadrado). |
| `void ql3d_set_znear(i16 z)` | Plano cercano (≥ `QL3D_ZNEAR_MIN` = 16; por defecto 64). |
| `void ql3d_pat_default(void)` | Restaura la tabla de patrones. |
| `void ql3d_pat_set(i16 idx, u16 even, u16 odd)` | Define el patrón `idx` (0..63) para filas pares/impares. |
| `u16 ql3d_pixels(i16 c0, i16 c1, i16 c2, i16 c3)` | Palabra de modo 8 con 4 colores 0..7. |

## Frame

| Función | Descripción |
|---|---|
| `void ql3d_begin(u16 bg)` | Elige el buffer de dibujo, borra **solo el rectángulo sucio** con la palabra `bg`, alterna `ql3d_s.alt`. |
| `u8 *ql3d_end(void)` | Cierra el frame; devuelve la base del buffer dibujado. |
| `void ql3d_blit_to(u8 *dst_screen)` | **Solo con un buffer**: copia a otra pantalla el rectángulo del frame actual ∪ anterior. |

## Matrices

`ql3d_mat_identity(m)`, `ql3d_mat_rotx|roty|rotz(m, a)`, `ql3d_mat_mul(r, a, b)` (`r` puede ser `a` o `b`), `ql3d_mat_euler(m, pitch, yaw, roll)`, `ql3d_mat_transpose(r, a)`, `ql3d_mat_vec(m, v3, out3)`.

## Dibujo de objetos

| Función | Descripción y retorno |
|---|---|
| `i32 ql3d_draw(model, rot, px, py, pz)` | Dibuja un modelo. Devuelve nº de caras dibujadas (polígonos, líneas y puntos); `0` si solo se pintó un punto o nada; `-1` si se descartó. |
| `i32 ql3d_draw_wire(model, rot, px, py, pz, colour)` | Solo aristas de caras frontales, líneas y puntos, de un color. |
| `i32 ql3d_prepare(model, rot, px, py, pz)` | Mitad de `ql3d_draw`: descarte + rellena `ql3d_o`. `-1` descartado, `0` punto pintado, `1` listo. Para pipelines propios (`ql3d_xform` + `ql3d_faces`/`ql3d_wire`). |
| `void ql3d_scene_reset(void)` | Vacía la lista de escena. |
| `i16 ql3d_scene_add(model, rot, px, py, pz)` | Añade un objeto: índice o `-1` si hay ya 32. `rot` **no se copia**. |
| `i32 ql3d_scene_draw(void)` | Dibuja de lejos a cerca (z del centro). Devuelve nº de objetos dibujados. |

Un objeto se **descarta** (`-1`) si `pz − radio < znear`, `pz + radio > 32000`, queda fuera del campo visual (esfera envolvente), o `14 − shift − fs < 0` (`fs = floor(log2(focal))`).

## Primitivas 2D

`ql3d_plot(x, y, colour)`, `ql3d_line(x0, y0, x1, y1, colour)` (con recorte, color sólido 0..7), `ql3d_wire(model, colour)` (tras `ql3d_xform`). Anotan su caja en el rectángulo sucio.

## Núcleos

| Función | Descripción |
|---|---|
| `void ql3d_xform(model)` | Transforma y proyecta todos los vértices a `ql3d_proj[]`. |
| `i32 ql3d_faces(model)` | Recorre y dibuja las caras; devuelve cuántas. |
| `i32 ql3d_poly(n, pts, pat_even, pat_odd, twosided)` | Rellena un polígono convexo (`n ≥ 3`). |
| `i32 ql3d_tri(p0, p1, p2, pat_even, pat_odd, twosided)` | Rellena un triángulo (mismos píxeles que `ql3d_poly` con `n = 3`). |
| `void ql3d_clear(y0, y1, wl, wr, pat)` | Borra filas y palabras de la ventana. |
| `void ql3d_blit(dst, y0, y1, wl, wr)` | Copia ese rectángulo de la ventana a `dst`. |

## Estado global (`ql3d.h`)

`ql3d_s` (estado: ventana, centro de proyección, rectángulo sucio `dmin/dmax/dwl/dwr`, `alt`…), `ql3d_o` (objeto en curso), `ql3d_proj[]`, `ql3d_pts[]`, `ql3d_pat[]`, `ql3d_scene[]`, `ql3d_order[]`, `ql3d_nscene`, `ql3d_sintab[]`, `ql3d_recip[]`. Las estructuras `ql3d_state/obj/sobj` las lee el ensamblador con desplazamientos fijos: **no cambies su orden ni tipos**. La parte marcada «privado» no se toca desde fuera.

## Capa de sistema opcional (`ql3d_sys.h`)

| Función | Descripción |
|---|---|
| `i16 ql3d_dual_screen(void)` | 1 si hay doble buffer por hardware. |
| `void ql3d_auto_init(u8 *work, u8 *screen, i16 x0, i16 y0, i16 w, i16 h)` | Sustituye a `ql3d_init`. |
| `void ql3d_present(void)` | Tras `ql3d_end`: cambia de página o copia el rectángulo sucio. |
| `i16 ql3d_auto_pages(u8 **pages)` | Nº de páginas (1 o 2) y direcciones. |
| `void ql3d_auto_shutdown(void)` | Vuelve a mostrar la página 0. |

Detalles: [double-buffer.md](double-buffer.md).

## Constantes

`QL3D_ROW_BYTES` 128, `QL3D_MAX_W/H` 256, `QL3D_MAX_VERTS` 128, `QL3D_MAX_POLY` 15, `QL3D_MAX_OBJECTS` 32, `QL3D_NPATTERNS` 64, `QL3D_ZNEAR_MIN` 16, `QL3D_ZMAX` 32000, `QL3D_CLAMP` 16384; flags de cara `QL3D_F_2SIDED` 0x10, `QL3D_F_DEPENDENT` 0x20, `QL3D_F_ALT` 0x40; `QL3D_HDR` 6.
