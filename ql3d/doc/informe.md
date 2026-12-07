# ql3d — Motor 3D para Sinclair QL (68008 @ 7,5 MHz, modo 8)

Informe de estado, referencia de la API, guía de uso y límites. Está escrito para que se lo puedas dar tal cual a otra sesión de Claude y pueda continuar o aprovecharlo en otros juegos 3D.

---

## 0. Estado real (leer primero)

| Componente | Estado | Cómo se comprobó |
|---|---|---|
| Referencia en C (`src/ql3d.c`, `include/`) | **Completa y verificada** | Tests en PC (§10): culling contra coma flotante (660 caras, 0 errores), rectángulo sucio, puntos y líneas. Compila con el `qcc`/c68 real. |
| Motor en ensamblador (`asm/src/*.s` → `asm/ql3d_asm.s`) | **Completo: TODAS las rutinas de la API están en ensamblador, y dan los mismos píxeles que la referencia bit a bit** | `qltest/` ejecuta, en un 68008 emulado (sQLux parcheado de `QL_XCom`, 7,5 MHz), cada rutina en ensamblador y su referencia en C con datos aleatorios y compara resultado, píxeles y estado: **15 grupos, 0 diferencias** (§10). Cuando la comprobación encontró fallos, eran del ensamblador y están corregidos (§12 «trampas»). |
| Ejecución en QDOS | **Probada en emulador** (sQLux + Minerva): `examples/demo_fov` con teclado real (`KEYROW` por IPC), reloj de 50 Hz y pantalla de QDOS | Capturas del emulador (`qltest/run_demo.sh`). **No se ha probado en un QL real** ni en QPC2/uQLx. |
| Rendimiento | **Medido en ciclos de un 68008 emulado** (modelo de ciclos del 68008; la contención de la RAM de vídeo solo se modela a `SPEED=1`, y casi todas las medidas son a `SPEED=0`, sin contención; §8), no en hardware real | §8: el ensamblador es **≈5 veces más rápido que la referencia en C** (18,9 ms frente a 104 ms por fotograma de media, 31 modelos, ventana 128×128). |
| Doble buffer por hardware (Minerva + F3), opcional y automático | **Probado por el usuario con Minerva arrancada con F3 (funciona); además mecanismo probado en sQLux** | `qltest/t_flip_ql.sh` (bit 7 de `$18063` en sQLux), `-DQL3D_HOST_DUAL` (fotogramas idénticos al camino de copia), `SV_MCSTA = $34` (sQLux y desensamblado de Minerva). Detalle en §9. El usuario no ha dicho en qué máquina o emulador lo probó: no se sabe si fue un QL real. |
| Origen de las técnicas | Inspirado en la demo *Charvel Demo Disk #1* (`elite.mc`) | `ql3d` es un diseño **nuevo** que reutiliza sus ideas; no se ha usado el codigo de la misma, pero las 26 naves de la demo se conviertieron al formato de `ql3d` con `tools/datos2ql3d.py`. |

Regla de oro para quien continúe: **la referencia C es la fuente de verdad semántica; el ensamblador debe dar exactamente los mismos píxeles**, y `make qltest` lo comprueba.

---

## 1. Qué es

Un motor de **polígonos rellenos planos (flat shading) con eliminación de caras traseras**, pensado para objetos convexos de pocas caras (naves, rocas, edificios sencillos, estaciones…), al estilo de *Elite*. Dibuja en **modo 8 del QL** (256×256, 8 colores, 4 píxeles por palabra) sobre una **ventana configurable** (por defecto 160×128).

Características:

- API en C89 (compatible con c68/XTC68: sin `float`, sin `long long`, sin `//`, prototipos ANSI).
- Toda la API existe en dos versiones con el mismo comportamiento bit a bit: ensamblador 68000 (nombres normales) y referencia en C (sufijo `_c` al compilar `src/ql3d.c` con `-DQL3D_REF`).
- Matrices 3×3 en punto fijo 2.14; ángulos de 8 bits (256 = vuelta completa).
- Proyección en perspectiva con aspecto de píxel de modo 8 incorporado.
- Relleno de polígonos convexos con recorte automático, tramado (dither) 2×2 y 64 colores/patrones.
- Doble buffer con *page flip* o buffer único con copia, borrando y copiando **solo el rectángulo (filas y columnas) que se ensució**: el coste es el del objeto, no el de la ventana.
- Lista de escena con orden del pintor (de lejos a cerca).
- Primitivas 2D: punto, línea con recorte, malla de alambre; y **puntos y líneas como caras de un modelo** (antenas, láseres, aristas de ala), sin orientación.
- Camino propio para **triángulos** (el 58 % de las caras de las naves de ejemplo), con los mismos píxeles que el polígono general.

No incluye (a propósito, por coste): z-buffer, iluminación, texturas, recorte de polígonos contra el plano cercano, polígonos cóncavos, transparencia.

---

## 2. Árbol del proyecto

```
ql3d/
  include/ql3d.h          tipos, límites, formato de modelo, estructuras de estado
  include/ql3d_api.h      prototipos de toda la API (sin guarda: se incluye dos veces en las pruebas)
  include/ql3d_ref.h      renombra la API a *_c (versión de referencia);  ql3d_unref.h lo deshace
  src/ql3d.c              REFERENCIA EN C de toda la API (sin -DQL3D_REF: biblioteca en C pura)
  src/ql3d_data.c         datos globales (estado, matriz de objeto, vértices proyectados, patrones, escena)
  src/ql3d_tables.c       seno 2.14 y recíprocos (GENERADO por tools/gen_tables.py)
  asm/src/*.s, *.s.in     fuentes del ensamblador por partes (as68); 65_span.s.in es una plantilla expandida dos veces
  include/ql3d_sys.h, src/ql3d_sys.c, asm/ql3d_sys.s   OPCIONAL: doble buffer por hardware automatico (Minerva+F3), ver §9
  asm/ql3d_asm.s          ENSAMBLADOR completo (GENERADO por tools/gen_asm.py desde asm/src)
  tools/qlmodel.py        constructor de modelos (+ primitivas de ejemplo)
  tools/datos2ql3d.py   convierte las 26 naves de la demo original (+ su tabla de patrones) a ql3d
  tools/gen_tables.py     genera src/ql3d_tables.c
  tools/gen_asm.py        genera asm/ql3d_asm.s (y con --profile una variante con símbolos internos para perfilar)
  tests/                  tests en PC (ctypes) + modelos de ejemplo
  qltest/                 pruebas y medidas EN EL QL EMULADO: asm-vs-C, rendimiento, perfil, ejemplo con teclas (§10)
  examples/               demo_fov: ventana ajustable, 31 objetos, FPS y datos de rendimiento
  doc/informe.md         este documento
  Makefile
```

---

## 3. Compilación

### Pruebas en PC (referencia C)

```
make host      # regenera tablas y modelos, compila /tmp/libql3d_host.so y pasa los tests de PC
```

`QL3D_HOST` ajusta los tipos a un PC de 64 bits (`i32 = int`).

### Para el QL (XTC68)

```
make ql        # genera asm/ql3d_asm.s y compila build/ql3d_data.o, ql3d_tables.o, ql3d_asm.o (y ql3d_c.o, la referencia en C)
qcc -o juego juego.c build/ql3d_data.o build/ql3d_tables.o build/ql3d_asm.o       # motor en ensamblador (lo normal)
qcc -o juego juego.c build/ql3d_data.o build/ql3d_tables.o build/ql3d_c.o         # referencia en C (≈5 veces más lenta)
```

Con el **doble buffer por hardware opcional** (§9) hay que enlazar además `build/ql3d_sys_c.o` y `build/ql3d_sys.o` (los genera `make ql`) y usar `ql3d_auto_init`/`ql3d_present` de `include/ql3d_sys.h`.

Todo se compila y enlaza con las herramientas reales de XTC68 y se ejecuta en el emulador (§10). Ejemplo completo: `make -C examples ql` (ejecutable), `make -C examples win` (imagen QXL.WIN con un `boot` en SuperBASIC que lo lanza), `make -C examples run` (lo arranca en sQLux).

### Lo que se sabe del compilador y del ensamblador (comprobado)

- `int` y `long` son de **32 bits**; `short` de 16. Argumentos por pila, retorno en `d0` (los `i16`/`u16` en `d0.w`; el llamador los extiende). El llamado puede destruir `d0-d1/a0-a1`; los demás hay que preservarlos.
- **Con prototipos**, un `short`/`u8` ocupa **2 bytes** en la pila, en orden y sin relleno (`f(a, b, 1, 2, 3, 4)` con dos punteros y cuatro `short`: 4+4+2+2+2+2). **Con definiciones K&R** se promociona a 4. Por eso todo el código usa definiciones ANSI.
- `as68` exige desplazamiento explícito en indexados (`0(a1,d0.w)`), no acepta `bra.s` (usa `bra.b`), **comprime `bra.w` a `bra.b` si el destino está cerca** (una tabla de saltos de `bra.w` no tiene tamaño fijo: usa `dc.w etiqueta-tabla`), usa `dc.w`/`dc.l`, comentarios con `!` y símbolos C con prefijo `_`. Admite `equ` y expresiones.
- **`as68` NO avisa de operandos inválidos y los trunca en silencio**: un desplazamiento inmediato mayor que 8 (`asr.l #14,d0` ensambla como otra cosa) y un desplazamiento de más de 8 bits con signo en un indexado (`128(a1,d0.w)`). Los dos fallos se encontraron con las pruebas (§12).

---

## 4. Conceptos y convenciones

### Espacio de vista

x a la derecha, y hacia arriba, z hacia dentro de la pantalla. La cámara está en el origen mirando a +z. Unidades arbitrarias (`i16`). El **juego** es responsable de pasar los objetos a coordenadas de vista (restar la posición de la cámara y aplicar su rotación); el motor solo transforma *objeto → vista* con la matriz y posición que le des.

### Matrices

`i16 m[9]`, fila-mayor, formato **2.14** (16384 = 1,0). Aplica `v' = m · v`. Si necesitas una cámara que gira, compón con `ql3d_mat_mul` (objeto→mundo por mundo→cámara) y transforma la posición del objeto con `ql3d_mat_vec`.

### Ángulos

`u8`, 0..255 = 0..360°. `ql3d_mat_euler(m, pitch, yaw, roll)` construye `Rz(roll)·Rx(pitch)·Ry(yaw)`.

### Orientación de las caras

Los vértices de cada cara se listan en sentido **antihorario visto desde fuera** del objeto (mano derecha, y arriba). En pantalla (y hacia abajo) esas caras salen en sentido horario, y esas son las que se dibujan (producto vectorial de los tres primeros puntos > 0). `tools/qlmodel.py` incluye `check_outward()` para detectar caras mal orientadas en modelos convexos.

### Colores y patrones

El modo 8 del QL tiene 8 colores `G=4, R=2, B=1` (0 negro, 1 azul, 2 rojo, 3 magenta, 4 verde, 5 cian, 6 amarillo, 7 blanco). Una palabra de 16 bits contiene **4 píxeles**: el byte alto lleva los pares (G,F) y el bajo los pares (R,B) de cada píxel, el píxel 0 en los bits altos. La tabla de patrones (`ql3d_pat`, 64 entradas) guarda, por color, la palabra de las filas pares y la de las impares: así se obtienen **tramados 2×2** sin coste extra. Por defecto: 0..7 sólidos y 8..35 mezclas 50 % de cada par de colores `a<b`. El resto está a cero y es tuyo (`ql3d_pat_set`).

---

## 5. Formato de modelo

Bloque de bytes (big-endian), apuntado por `const u8 *`:

```
+0  u8   nverts       1..128
+1  u8   shift        0..7   (cada unidad de modelo = 2^shift unidades de vista)
+2  u16  radius       radio de la esfera envolvente, en unidades de vista
+4  u8   dotcolour    color sólido (0..7) si el objeto es menor que 1 píxel
+5  u8   reservado
+6  nverts × (i8 x, i8 y, i8 z)
    caras…, terminadas por un byte 0
```

Cada cara:

```
u8  flags_n    bits 0-3 = n (1..15 puntos)
               bit 4 = QL3D_F_2SIDED     (no se descarta por orientación)
               bit 5 = QL3D_F_DEPENDENT  (solo se dibuja si la última cara no dependiente se dibujó)
               bit 6 = QL3D_F_ALT        (sigue un segundo color para los frames con ql3d_s.alt != 0)
u8  colour     índice de patrón 0..63
[u8 colour2]   solo con QL3D_F_ALT
u8  idx[n]     índices de vértice (0..nverts-1)
```

- **Tipos de cara según n**: `n = 1` **punto** (un píxel del color `colour & 7`); `n = 2` **línea** del vértice `idx[0]` al `idx[1]`, color sólido `colour & 7`, **siempre se dibuja** (sin orientación); `n ≥ 3` polígono convexo relleno con el patrón `colour` y descartado si da la espalda (salvo `QL3D_F_2SIDED`). `n = 3` usa un camino propio (triángulo) que da exactamente los mismos píxeles que el general.
- **Caras dependientes**: sirven para detalles pegados a una cara (ventanas, cañones, marcas). Heredan la visibilidad de su cara padre **sin hacer ningún cálculo de orientación**: si la padre quedó oculta, el detalle ni se procesa. Deben ir justo después de la cara de la que dependen.
- **Color alterno**: da dither *temporal* (parpadeo entre dos colores en frames alternos).
- Los puntos y las líneas también pueden ser dependientes (antenas, cañones: se dibujan solo si se dibujó la última cara rellena no dependiente).

Herramienta: `tools/qlmodel.py`

```python
from qlmodel import Model
m = Model(shift=0)
a = m.vert(-20,-20,-20); ...                      # enteros -128..127
m.face([a,b,c,d], colour=3)                       # antihorario visto desde fuera
open('x.bin','wb').write(m.build()); print(m.to_c('model_x'))
```

`python3 tools/qlmodel.py demo-primitives OUTDIR` genera cubo, pirámide, octaedro, prisma y una nave de ejemplo (`.bin` y `models.h`). `Model.build()` calcula el radio envolvente y valida los límites.

`python3 tools/datos2ql3d.py` convierte las **26 naves de la demo** (extraidas a `reference/demo/models_decoded.txt`) a `examples/ships.h`, junto con los 40 patrones de color del motor original; conserva sus líneas. Prueba las 8 orientaciones de ejes y los dos sentidos de giro y se queda con la que deja más caras hacia fuera (todas salvo el misil salen sin cambios).

---

## 6. Referencia de la API (`include/ql3d.h`, `include/ql3d_api.h`)

Tipos: `i8 i16 i32 u8 u16 u32` (`i32 = long`; en PC, con `-DQL3D_HOST`, `int`). **Toda la API existe en ensamblador y en C con el mismo comportamiento bit a bit.**

**Contratos de entrada** (lo que las pruebas garantizan; fuera de ellos las dos versiones pueden diferir): coordenadas de pantalla de `ql3d_poly`/`ql3d_tri` dentro de `[-16384, 16383]` (el motor las satura a ese rango al proyectar; `ql3d_line` las satura él mismo); `n` de `ql3d_poly` entre 3 y 15; `ql3d_mat_vec` no admite `out3 == v3`; `focal ≥ 16`.

### Inicialización

| Función | Descripción |
|---|---|
| `void ql3d_init(u8 *screen0, u8 *screen1, i16 x0, i16 y0, i16 w, i16 h)` | Define la ventana 3D: origen `(x0,y0)` en píxeles de pantalla (`x0` múltiplo de 4), tamaño `w×h` (`w` múltiplo de 4, ≤ 256; `h` ≤ 256). `screen0/1` = base de pantallas de 32 KB. **`screen1 = NULL` → un solo buffer.** Marca toda la ventana como sucia, reinicia patrones, proyección (`focal = w/2`, aspecto 192) y plano cercano (64). |
| `void ql3d_set_projection(i16 focal, i16 aspect256)` | Longitud focal en píxeles (≥ 16, razonable ≤ 500) y relación x/y ×256 (**192 = píxel de modo 8**, 256 = cuadrado). Calcula `fs = floor(log2(max(Fx,Fy)))`. |
| `void ql3d_set_znear(i16 z)` | Plano cercano (mínimo `QL3D_ZNEAR_MIN = 16`; por defecto 64). |
| `void ql3d_pat_default(void)` | Restaura la tabla de patrones (0..7 sólidos, 8..35 mezclas 50 %). |
| `void ql3d_pat_set(i16 idx, u16 even, u16 odd)` | Define un patrón: palabra para filas pares e impares (4 píxeles). |
| `u16 ql3d_pixels(i16 c0,i16 c1,i16 c2,i16 c3)` | Construye la palabra de modo 8 con 4 colores 0..7. |

### Doble buffer automático y capa de sistema (opcional: `include/ql3d_sys.h`)

Solo para QL con QDOS. Elige entre doble buffer por hardware (Minerva arrancada con F3) y buffer de trabajo + copia. Ver §9 «Doble buffer por hardware».

| Función | Descripción |
|---|---|
| `i16 ql3d_dual_screen(void)` | 1 si las variables del sistema (MT.INF, A0) están en `$30000` o más: hay dos páginas de pantalla, `$20000` y `$28000`. |
| `void ql3d_auto_init(u8 *work, u8 *screen, i16 x0, i16 y0, i16 w, i16 h)` | Sustituye a `ql3d_init`. `work` = buffer de 32 KB (solo se usa sin doble buffer); `screen` = `$20000`. |
| `void ql3d_present(void)` | Tras `ql3d_end`: cambia de página o hace `ql3d_blit_to(screen)`. |
| `i16 ql3d_auto_pages(u8 **pages)` | Nº de páginas (1 o 2) y sus direcciones: lo que se pinte aparte (texto, marcos) va en **todas**. |
| `void ql3d_auto_shutdown(void)` | Con doble buffer, vuelve a mostrar la página 0 (llamar antes de salir). |

**El modo de pantalla (8 colores) lo pone el programa antes** (`MT.DMODE`, `trap #1` con `D0=$10`, `D1=8`, `D2=-1`); el cambio de página conserva los bits de modo y de pantalla en blanco que QDOS guarda en `SV_MCSTA` (`$34`).

### Frame (rectángulo sucio)

Cada frame recuerda las **filas y las columnas (palabras de 4 px)** que ha tocado. `ql3d_begin` solo borra ese rectángulo y `ql3d_blit_to` solo copia el de este frame más el del anterior.

| Función | Descripción |
|---|---|
| `void ql3d_begin(u16 bg)` | Elige el buffer de dibujo (alterna si hay dos), **borra solo el rectángulo sucio** con la palabra `bg`, invierte `ql3d_s.alt`. |
| `u8 *ql3d_end(void)` | Cierra el frame; devuelve la base del buffer dibujado (para el page flip). |
| `void ql3d_blit_to(u8 *dst_screen)` | Modo copia (**solo con un buffer**): copia a otra pantalla la unión de los rectángulos de este frame y del anterior. |

Tras `ql3d_end`, `ql3d_s.dmin/dmax` (filas) y `dwl/dwr` (palabras) dan el rectángulo tocado en este frame (relativo a la ventana). Si dibujas tú algo encima, amplía ese rectángulo o repíntalo después de la copia.

### Matrices

`ql3d_mat_identity(m)`, `ql3d_mat_rotx/roty/rotz(m, a)`, `ql3d_mat_mul(r, a, b)` (r puede coincidir con a o b), `ql3d_mat_euler(m, pitch, yaw, roll)`, `ql3d_mat_transpose(r, a)`, `ql3d_mat_vec(m, v3, out3)`.

`ql3d_mat_euler` da **exactamente** el resultado de encadenar `rotz`, `rotx`, `roty` y dos `mat_mul`, pero con 14 multiplicaciones en lugar de 54 (los términos con cero o con 16384 se simplifican exactamente): 4,9 k ciclos frente a 13,2 k de la cadena (medido).

### Dibujo

| Función | Descripción |
|---|---|
| `i32 ql3d_draw(model, rot, px, py, pz)` | Dibuja un modelo. **Devuelve** nº de caras dibujadas (polígonos, líneas y puntos); `0` si solo se pintó un punto (objeto < 1 píxel) o no se dibujó nada; `-1` si se descartó. |
| `i32 ql3d_draw_wire(model, rot, px, py, pz, colour)` | Igual, pero solo aristas de las caras frontales, líneas y puntos, de un color. |
| `i32 ql3d_prepare(model, rot, px, py, pz)` | Primera mitad de `ql3d_draw`: descarte + relleno de `ql3d_o`. Devuelve `-1`, `0` (punto pintado) o `1` (listo). Para montar tu propio *pipeline* (`ql3d_xform` + `ql3d_faces` o `ql3d_wire`). |
| `void ql3d_scene_reset(void)` | Vacía la lista de escena. |
| `i16 ql3d_scene_add(model, rot, px, py, pz)` | Añade un objeto (índice, o `-1` si hay ya 32). **La matriz `rot` no se copia**: debe seguir viva hasta `ql3d_scene_draw`. |
| `i32 ql3d_scene_draw(void)` | Dibuja la lista de lejos a cerca por la `z` del centro. Devuelve nº de objetos dibujados. |

Un objeto se **descarta (-1)** si: `pz − radio < znear`, `pz + radio > 32000`, queda fuera del campo visual (esfera envolvente proyectada), o `14 − shift − fs < 0`. Las divisiones de esa comprobación saturan como `divs.w`/`divu.w` (solo se comparan con tamaños de ventana, así que no cambian el descarte).

### Primitivas 2D

`ql3d_plot(x, y, colour)`, `ql3d_line(x0, y0, x1, y1, colour)` (Cohen-Sutherland + Bresenham, color sólido 0..7, coordenadas saturadas a ±16384), `ql3d_wire(model, colour)` (tras `ql3d_xform`). Anotan sus filas y columnas en el rectángulo sucio.

### Núcleos

| Función | Descripción |
|---|---|
| `void ql3d_xform(model)` | Transforma y proyecta todos los vértices a `ql3d_proj[]` (9 `muls.w` + 2 `divs.w` por vértice). |
| `i32 ql3d_faces(model)` | Recorre las caras: puntos, líneas, triángulos, polígonos; culling, dependientes, color alterno. Devuelve cuántas dibujó. |
| `i32 ql3d_poly(n, pts, pat_even, pat_odd, twosided)` | Rellena **un** polígono convexo (`n ≥ 3`). |
| `i32 ql3d_tri(p0, p1, p2, pat_even, pat_odd, twosided)` | Rellena un triángulo (punteros a pares `(x,y)`); mismos píxeles que `ql3d_poly` con `n = 3`. |
| `void ql3d_clear(y0, y1, wl, wr, pat)` | Borra las filas `y0..y1` y las palabras `wl..wr` de la ventana. |
| `void ql3d_blit(dst, y0, y1, wl, wr)` | Copia ese rectángulo de la ventana a `dst`. |

**Versión de referencia:** `src/ql3d.c` compilado con `-DQL3D_REF` define todo con sufijo `_c` (`ql3d_draw_c` …); las pruebas enlazan las dos versiones a la vez. Sin esa definición, `src/ql3d.c` es la biblioteca en C pura.

---

## 7. Cómo usarlo

### Ejemplo mínimo (buffer único + copia a la pantalla de QDOS)

Es la forma más sencilla porque no toca el hardware: se dibuja fuera de pantalla y se copia.

```c
#include "ql3d.h"
#include "models.h"                       /* const unsigned char model_ship[] ... (de qlmodel.py) */

static u8 back[32768];                    /* buffer de trabajo (o pídelo con malloc) */
static i16 rot[9];

int main(void)
{
    u8 angle;
    i32 n;

    ql3d_init(back, (u8 *)0, 48, 31, 160, 128);   /* ventana 160x128 en (48,31) */
    ql3d_set_projection(110, 192);
    ql3d_set_znear(64);

    for (angle = 0; ; angle += 2) {
        ql3d_begin(0);                              /* fondo negro */
        ql3d_mat_euler(rot, 20, angle, 5);
        n = ql3d_draw(model_ship, rot, 0, 0, 220);
        ql3d_end();
        ql3d_blit_to((u8 *)0x20000);                /* pantalla de QDOS */
        /* ... leer teclado, salir... */
    }
    return 0;
}
```

### Doble buffer (automático)

```c
#include "ql3d_sys.h"
ql3d_auto_init(back, (u8 *)0x20000, 48, 31, 160, 128);   /* hardware si hay dos páginas; si no, buffer + copia */
npg = ql3d_auto_pages(pg);                                /* pg[0], pg[1]: pinta ahí el texto y los marcos */
for (;;) {
    ql3d_begin(0);
    /* dibujar */
    ql3d_end();
    ql3d_present();                                       /* cambia de página o copia el rectángulo sucio */
}
ql3d_auto_shutdown();                                     /* antes de salir */
```

`examples/demo_fov.c` es el ejemplo completo (texto en las dos páginas, ventana de 256×256 que pisa el texto). A mano (sin la capa de sistema): `ql3d_init(SCREEN, SCREEN + 0x8000, …)` + `ql3d_end()` devuelve la base de la página dibujada, pero entonces el cambio de página (§9) es cosa tuya.

### Varios objetos con orden del pintor

```c
ql3d_scene_reset();
ql3d_scene_add(model_rock, rot_a, -40,  10, 300);
ql3d_scene_add(model_ship, rot_b,  20,   0, 180);
ql3d_begin(0);
ql3d_scene_draw();
ql3d_end();
```

### Cámara que gira (idea)

```c
/* R_cam = mundo->vista ; para cada objeto: */
ql3d_mat_mul(rot_vista, R_cam, rot_mundo_objeto);     /* orientación en vista */
ql3d_mat_vec(R_cam, pos_relativa_a_camara, p_vista);  /* posición en vista */
ql3d_draw(model, rot_vista, p_vista[0], p_vista[1], p_vista[2]);
```

### Cómo elegir la escala de un modelo

Los vértices son `i8` (−128..127) y se multiplican por `2^shift`. Si la nave mide ±100 unidades y quieres que ocupe ±3000 unidades de vista, usa `shift = 5` (×32). Restricción: `shift + fs ≤ 14`, donde `fs = floor(log2(max(Fx,Fy)))` (con `focal = 80` → `fs = 6` → `shift ≤ 8`, y como el formato limita a 7, vale 0..7). Con focal 256 (`fs = 8`), `shift ≤ 6`.

---

## 8. Límites y presupuesto (68008 @ 7,5 MHz, hasta 640 KB)

### Límites duros del diseño

| Concepto | Límite | Motivo |
|---|---|---|
| Ventana 3D, ancho | ≤ **256** px, múltiplo de 4 (origen X también múltiplo de 4) | 4 píxeles por palabra; fila de 128 bytes |
| Ventana 3D, alto | ≤ **256** px | alto del modo 8 |
| Ventana por defecto | `w/2` de focal; el ejemplo usa 128×128 | decision de diseño |
| Colores | 8 puros + hasta 64 patrones (28 mezclas 50 % de serie) | tabla de 64 entradas |
| Vértices por modelo | **128** | índice de 7 bits en el formato |
| Puntos por cara | **15** | buffer `ql3d_pts` |
| Coordenadas de modelo | `i8` × 2^shift (shift 0..7) | formato compacto |
| Posición de objeto | `i16` (−32768..32767); `z` ≤ 32000 − radio | divisor de 16 bits |
| Radio envolvente | ≤ 65535 (útil ≤ ~32000) | `u16` |
| Plano cercano | ≥ 16 | evita divisiones por cero por redondeo |
| Objetos en escena | **32** | `QL3D_MAX_OBJECTS` |
| Proyección | coordenadas proyectadas saturadas a [−16384, 16383] | el producto vectorial usa diferencias de 16 bits |
| Polígonos | solo **convexos** | el relleno recorre dos aristas desde el vértice superior |
| Plano cercano | el objeto entero se descarta si lo cruza | sin recorte de polígonos |

### Memoria

| Elemento | Tamaño |
|---|---|
| Motor en ensamblador (`ql3d_asm.o`) | ≈ 8 KB |
| Referencia en C (`ql3d_c.o`, c68 `-O`) | ≈ 9,7 KB (solo si la enlazas) |
| Tablas (seno 640 B, recíprocos 512 B, patrones por defecto 512 B en el ensamblador) y datos | ≈ 2,3 KB |
| Vértices proyectados (128 × 8) + buffers de trabajo | ≈ 1,1 KB |
| Pantalla de 32 KB (×2 si hay doble buffer) | 32–64 KB |
| Un modelo típico | 60–400 bytes |

La memoria **no limita**: con 640 KB sobran más de 550 KB para modelos y juego. Lo que limita es **el tiempo**.

### Costes medidos (ciclos de un 68008 a 7,5 MHz emulado; motor en ensamblador)

Medidos con `qltest/bench*.c` en el sQLux parcheado de `QL_XCom` (modelo de ciclos del 68008 y contención de la RAM de vídeo emulados). **No son medidas de hardware real.**

| Operación | Ciclos | ms |
|---|---|---|
| `ql3d_begin` + `ql3d_end` con rectángulo vacío | ≈ 1 700 | 0,23 |
| borrado de 128×128 (8 KB) | 49 000 | 6,5 |
| borrado de un rectángulo de 40×40 px | 7 600 | 1,0 |
| copia a pantalla de 128×128 (8 KB) | 94 100 | 12,6 |
| copia de un rectángulo de 40×40 px | 11 300 | 1,5 |
| `ql3d_mat_euler` | 4 900 | 0,65 |
| `ql3d_mat_mul` | 6 000 | 0,79 |
| `ql3d_prepare` | 4 600 | 0,61 |
| `ql3d_xform`, 27 vértices (Cobra Mk III) | 39 500 | 5,27 (**1,45 k por vértice**) |
| triángulo de 20 px × 20 filas | 14 700 | 1,95 |
| triángulo de ≈ 55 px × 100 filas | 72 600 | 9,7 |
| cuadrilátero de 30×30 | 24 800 | 3,3 |
| línea de 95 px | 17 200 | 2,3 (≈ 170 ciclos por píxel) |

**Relleno de filas:** ≈ **370 ciclos por fila** más ≈ 6 por cada 4 píxeles más de ancho (1 palabra: 368; 8 px: 536; 32 px: 608; 100 px: 814). Domina la gestión de bordes y máscaras, no la escritura de píxeles.

**Fotograma completo** (`begin` + `draw` + `end`, ventana 128×128, objeto a `z = 2·radio + 64`, 16 fotogramas con giro, 31 modelos: 5 primitivas y las 26 naves):

| | Ciclos / fotograma | ms |
|---|---|---|
| **Ensamblador** (media de los 31 modelos) | **141 400** | **18,9** |
| Referencia en C (media) | 783 000 | 104,4 |
| Ensamblador: el más barato (cubo de la demo) / el más caro (Transporter) | 87 000 / 278 000 | 11,6 / 37,1 |

**Perfil del ensamblador** (Cobra Mk III y estación Coriolis, `qltest/prof_asm.sh`): relleno de filas 36–49 %, `xform` 12–21 %, preparación de triángulos 5–14 %, bucle de caras 8–10 %, borrado y copia 4–11 %, el resto (matrices, `prepare`, polígonos generales) < 6 % cada uno.

**Ejemplo completo en tiempo real** (`examples/demo_fov` en el emulador, con teclado, texto y copia a la pantalla de QDOS): **44–49 FPS** con ventana 128×128 y 128×192, **31–35 FPS** con 192×192. A 256×256 el borrado y la copia de la ventana entera cuestan ≈ 4 veces los de 128×128.

Consecuencias prácticas:

- A 128×128 caben **unas 5–6 naves medianas a 10 fps** (≈ 15–20 ms cada una) o **una a ≈ 45 fps** con todo el programa (el ejemplo, con texto y teclado).
- El **rectángulo sucio** es la mayor ganancia con objetos pequeños en ventanas grandes: se borra y copia el objeto, no la ventana.
- Con la ventana a pantalla completa (256×256) conviene limitar el área dibujada o mantener los objetos pequeños.
- **Contención de memoria de vídeo:** sQLux la modela para **toda la RAM interna (0x20000–0x3FFFF)** (datos y código) pero **solo a `SPEED=1`**; `qltest/run_ql.sh` usa `SPEED=0` por defecto, así que **todas las medidas de este informe, salvo las marcadas, no incluyen contención**. Además, con 640 KB QDOS carga el programa por encima de 0x40000 (buffer en 0xB7600, datos en 0xBF600, código en 0xB2F6E): buffer, datos y código ya están en RAM de expansión. En un QL sin ampliación todo quedaría en la RAM contendida y sería más lento. **Con contención** (`SPEED=1`, `bench_flip.c`) un fotograma de 128×128 cuesta ≈ 183 000 ciclos (buffer de expansión + copia) frente a los 141 000 de `SPEED=0`: la copia a la pantalla contendida y los accesos a ella pesan. Sin doble buffer el motor dibuja siempre en un buffer fuera de pantalla y copia solo el rectángulo sucio; con doble buffer dibuja directamente en la página oculta (§9).
- **Medida del ejemplo tras las optimizaciones y el doble buffer opcional** (sQLux a `SPEED=1`, sin doble buffer, cubo, ventana 128×192): 38 FPS, 26 ms por fotograma (15 ms de 3D, 4 de copia, 5 de texto). Las cifras de 44–49 FPS de arriba son anteriores y no se han repetido para las demás ventanas.

Para repetir las medidas: §10.

---

## 9. Técnicas de optimización (y de dónde salen)

**Ideas iniciales:**

1. **Culling sin normales**: la orientación se deduce de la geometría proyectada, producto vectorial de los 3 primeros puntos.
2. **Caras dependientes**: detalles que heredan la visibilidad de su cara padre sin cálculo propio.
3. **Relleno de polígonos convexos sin tablas de aristas**: dos aristas desde el vértice superior, pendientes en 16.16, división solo por arista (no por línea).
4. **Spans con máscaras de borde en tabla y `jmp` calculado** dentro de 32 `move.l` desenrollados (sin bucle ni contador).
5. **Borrado con `movem.l` de 10 registros** y solo en la ventana.
6. **Color por tramado 2×2** (par/impar) y color alterno por frame (dither temporal).
7. **Recorte barato**: rechazo trivial por caja, recorte Y analítico (multiplicando la pendiente), recorte X por línea en el relleno.
8. **Modelos compactos**: 3 bytes por vértice, 1 byte por índice, escala por modelo.
9. **Doble buffer con cambio de página por hardware** (escribiendo el registro de control de vídeo en `$18063`).

**Segunda ronda, optimizacion de `ql3d`:**

10. **Matriz 3×3 precalculada → 9 `muls.w` por vértice** (la demo encadena 3 rotaciones = 12).
11. **Distancia focal y aspecto fusionados en la matriz** (filas X e Y escaladas y la Y con signo cambiado): no hay multiplicaciones ni negaciones de proyección por vértice; el divisor se aplica con un único `divs.w`.
12. **Normalización diferida**: un solo `asr.l` por coordenada con el desplazamiento combinado de escala y punto fijo.
13. **Operando pequeño como fuente de `muls.w`** (el tiempo depende del patrón de bits de la fuente): coordenadas de vértice como fuente.
14. **Descarte a nivel de objeto**: esfera envolvente contra plano cercano/lejano y campo visual; se evita recorte de polígonos y comprobaciones por vértice. Objetos < 1 px se pintan como un punto.
15. **Culling previo al relleno** (producto vectorial antes de calcular pendientes): las caras traseras no pagan divisiones.
16. **Pendientes por tabla de recíprocos** (`dx · recip[dy]`, `dy = 3..255`) con casos especiales `dy = 1, 2` y división de dos pasos para `dy ≥ 256`. Evita 2 `divs.w` por arista. **Coste:** error de pendiente ≤ 0,2 % (≤ ~0,5 px en aristas muy largas); como cada arista se recorre siempre de arriba abajo, dos polígonos que comparten arista la rellenan idénticamente (sin grietas).
17. **Rectángulo sucio** (filas **y columnas**): se registra el rectángulo tocado en cada buffer; solo se borra y se copia eso. Cada polígono/línea/punto anota su caja.
18. **Patrón por paridad de fila absoluta** (no depende de dónde empiece el polígono: sin "nadado" del tramado).
19. **Reparto de registros**: pendientes en registros de direcciones (`add.l a5,d0`), bucle de scanline sin accesos a memoria salvo escrituras.

20. **Triángulo propio**: ordena los 3 vértices por y y rellena en dos tramos (borde largo + borde corto 1, luego borde largo + borde corto 2); cada borde se calcula de arriba abajo con la misma fórmula que el polígono general, así que da los mismos píxeles y no deja grietas con las caras vecinas. Sin recorrido de cadenas ni `edge_next`.
21. **Motor de filas común y dos variantes**: sin recorte horizontal si el polígono cabe en la ventana (el error de las pendientes por tabla es < 0,5 px, basta `xmin ≥ 1` y `xmax < w`) y con recorte si no. Palabra izquierda y derecha con máscara, palabras enteras de dos en dos con `move.l` por salto calculado (32 `move.l` desenrollados), caso de una sola palabra y de dos palabras contiguas aparte.
22. **Borrado y copia por bloques de 8 registros** (`movem.l`, 32 bytes), con cola de 0..7 `move.l` por salto calculado; si el rectángulo es de ancho completo (256 px) las filas son contiguas y se tratan como una sola tira.
23. **`ql3d_mat_euler` con 14 multiplicaciones** (simplificación exacta de los términos con 0 y con 16384).
24. **Líneas y puntos como caras**: sin orientación, color sólido, pueden depender de la cara anterior.
25. **Divisiones saturantes** en `prepare` (lo que hace `divs.w` al desbordar), idéntico en C y ensamblador.
26. **Salto de la comprobación por fila**: si todo el polígono cae dentro de la ventana no se comprueba el recorte en cada fila.

27. **Tabla por x en el relleno de filas** (`pr_masks`, 256 registros de 8 bytes: máscara y desplazamiento de palabra para cada extremo): sustituye ≈ 8 instrucciones de `lsr/add/and/lea` por fila por dos consultas (−36 ciclos por fila). Ojo: el modo indexado del 68000 solo admite desplazamiento de 8 bits y as68 lo trunca sin avisar; por eso el registro es de 8 bytes y el índice `x<<3`.
28. **Líneas con cuatro bucles especializados** (x dominante / y dominante × sentido): si dx ≥ dy el paso en x siempre se da, y si dy > dx el de y (comprobado por fuerza bruta para dx,dy < 200), así que se elimina la mitad de las comprobaciones; el error se lleva doblado (e2) y el giro de máscara es `ror/rol` con comprobación por el bit de salida. Mismos píxeles que el general (−25 % en una línea de 95 px, que incluye el recorte).
29. **Borrado y copia con un bucle de filas por cada cola de 0..7 longs, con y sin bloques**: se quitan el salto calculado, el `movea` y la comprobación de bloques de cada fila (−50 a −60 ciclos por fila; −20 % en rectángulos pequeños). Las tablas de saltos son de desplazamientos (`dc.w etiqueta-tabla`): as68 comprime `bra.w` a `bra.b` cuando el destino está cerca, de modo que una tabla de `bra.w` no tiene tamaño fijo.
30. **Matriz en la pila en orden z, x, y** en `xform`: los nueve coeficientes se leen con `(a4)+` en lugar de `d(a2)` (−3,5 % de `xform`).

**Ideas no aplicadas aún** (candidatas): bucle de borde desenrollado por pendiente cero; puntos de vértice compartidos entre caras ya proyectados en el formato de caras; modo 4 (512×256, 8 píxeles por palabra) ; ordenación de caras dentro de un modelo no convexo; iluminación por cara con normal precalculada; transformación perezosa de vértices (solo los de caras visibles; estimación: ahorro < 5 % porque obliga a comprobar cada vértice en cada cara); fusionar la palabra izquierda y derecha de un span corto en una sola operación de 32 bits; desenrollar la fila de dos en dos (pares/impares) para quitar el intercambio de patrón; línea de Bresenham desenrollada por octantes (hoy ≈ 240 ciclos por píxel; solo importa con muchas líneas largas).

### Notas de hardware

- Modo 8: 128 bytes por fila; palabra = 4 píxeles; `$20000` y `$28000` son las dos pantallas.
- Escribiendo en `$18063` (registro de control del generador de vídeo): el bit 7 elige la pantalla visible y los bits bajos el modo (con modo 8 el valor lleva un `8` en el nibble bajo); hacerlo en modo supervisor (`trap #0`, interrupciones enmascaradas), solo se debe hacer tras confirmar que se han relozalizado las variables del sistema al arrancar con F3 minerva y que no se encuentran en `$28000`.
- Para ejecutar con QDOS vivo, el camino seguro es buffer único + `ql3d_blit_to`.

### Doble buffer por hardware (Minerva + F3), opcional y automático

Con Minerva arrancada pulsando F3 hay dos páginas de pantalla de 32 KB (`$20000`, la visible al arrancar, y `$28000`) y las variables del sistema se mueven de `$28000` a `$30000` o más. Cambiar de página es el bit 7 de `$18063`. `include/ql3d_sys.h` + `src/ql3d_sys.c` + `asm/ql3d_sys.s` (opcionales, no forman parte de `ql3d_asm.s`):

- `ql3d_dual_screen()`: MT.INF (`trap #1`, D0=0) devuelve en A0 la base de las variables; si es ≥ `$30000` hay doble buffer.
- `ql3d_auto_init(work, SCREEN, x0, y0, w, h)` sustituye a `ql3d_init`: con doble buffer usa `ql3d_init(SCREEN, SCREEN+0x8000, …)`; sin él, el buffer `work` y `ql3d_blit_to`.
- `ql3d_present()` tras `ql3d_end()`: cambia de página (bit 7 de `$18063` en modo supervisor con `trap #0`, y la copia de QDOS en `SV_MCSTA` = `$34` de las variables) o copia el rectángulo sucio.
- `ql3d_auto_pages(p)` da las páginas para lo que el programa pinte aparte (texto, marcos: hay que pintarlo en todas); `ql3d_auto_shutdown()` vuelve a la página 0.

**¿Acelera?** Medido en sQLux **con contención del ZX8301** (`SPEED=1`; todas las demás medidas de este informe son con `SPEED=0`, sin contención), `qltest/bench_flip.c`: fotograma completo con buffer de expansión + `ql3d_blit_to` frente a dibujar directamente en la RAM de pantalla (igual de contendida que `$28000`):

| Ventana / objeto | A: buffer + copia | B: directo en pantalla | B/A |
|---|---|---|---|
| 128×128, z = 2·radio+64 | 182 900 ciclos | 176 100 | 0,96 (0,89–0,99 según modelo) |
| 192×192, z = 1,2·radio+64 | 213 200 | 202 300 | 0,95 |
| 256×256, z = radio+64 | 224 200 | 211 600 | 0,94 |

Es decir, un 4–6 % de media (hasta un 11 % con objetos pequeños): la RAM contendida penaliza dibujar y borrar en ella (~3× por byte en líneas visibles), así que lo que se gana al no copiar es poco. Pero nunca es peor, así que con dos páginas se usan siempre. Además evita que la copia se vea a medias (el cambio de página no espera al refresco: puede quedar un corte puntual).

**Qué está probado y qué no:** (1) el mecanismo del bit 7 de `$18063` en sQLux (`qltest/t_flip_ql.sh`: dibuja en las dos páginas y comprueba cuál se ve; sin QDOS, en modo supervisor con interrupciones enmascaradas); (2) el camino de doble buffer del ejemplo en PC (`-DQL3D_HOST_DUAL`): los fotogramas salen idénticos a los del camino de copia, también con la ventana de 256×256 que pisa el texto; (3) el camino sin doble buffer en sQLux con QDOS (`MT.INF` devuelve `$28000`). **Probado después por el usuario** con Minerva arrancada con F3 («funciona bien»), con QDOS vivo, tras corregir `SV_MCSTA` (primero se perdía el modo 8). **Sin verificar:** en qué plataforma (QL real o emulador), si hay cortes visibles al cambiar de página y las cifras de FPS allí; sQLux con esta ROM no reproduce el arranque con F3 (no ejecuta el BOOT). (`SV_MCSTA` es `$34`: comprobado en sQLux, vale 0 en modo 4 y 8 en modo 8, y coincide con el desensamblado de Minerva 1.98. Una primera versión usaba `$A1` de memoria: leía 0, escribía `$18063` con el modo 4 y además escribía en una variable del sistema ajena.)

---

## 10. Tests y medidas

### En PC (`make host`)

| Test | Qué comprueba | Resultado |
|---|---|---|
| `tests/test_faces_host.py` | 660 caras de 5 modelos en orientaciones/posiciones aleatorias: las caras dibujadas coinciden con el cálculo en coma flotante `normal·vista < 0` | 0 errores; el peor desacuerdo es una cara a 3,5° del canto |
| `tests/test_dirty_host.py` | tras 12 frames con buffer único y rectángulo sucio, la imagen es idéntica a dibujar el último frame desde cero | OK |
| `tests/test_prims_host.py` | puntos y líneas como caras: color sólido `colour & 7`, sin orientación, dependientes de la cara anterior | OK |
| `tests/test_host.c` | dibuja los modelos de ejemplo y vuelca PPM | funciona (inspección visual) |

### En el QL emulado (`make qltest`, directorio `qltest/`)

Se usa el **sQLux parcheado de `QL_XCom`** (`~/src/QL_XCom/tmp/sQLux`): ejecuta un QL de 640 KB con 68008 a 7,5 MHz sin ventana, cuenta ciclos exactos de cada instrucción, y admite un perfil por dirección de código, marcas de tiempo, volcado de pantalla y teclas por señal. Los programas de prueba salen por las marcas de `qprof.h` (escrituras a la ROM, sin efecto en un QL real).

| Programa | Para qué |
|---|---|
| `qltest/t_asm.c` + `build_t.sh` | Compara **cada rutina en ensamblador con su referencia en C** con datos aleatorios: resultado, píxeles de todo el buffer y todo el estado. `GROUPS=0x…` elige grupos. **La ejecución completa tarda más de 15 min: no la lances a la vez que otras medidas (se agota `T=900`; usa `T=2400`).** |
| `bench.c`, `bench_micro.c`, `bench_span.c` + `build_b.sh` | Ciclos por fotograma de los 31 modelos, coste unitario de cada rutina y ciclos por fila de relleno según la anchura (informes `*_report.py`) |
| `bench_cb.c` (+ `bench_cb_report.py`) | Ciclos por fila de copia y borrado según el ancho (5–64 palabras) |
| `bench_flip.c` (+ `bench_flip_report.py`) | Fotograma completo con buffer + copia frente a dibujar directo en la RAM de pantalla, **con contención** (`SPEED=1 T=400 ./build_b.sh asm bench_flip`; `EXTRA="-DWIN=192 -DPZK=12"`) |
| `t_flip_ql.sh` (+ `t_flip.c`, `t_flip_sys.s`) | Comprueba el bit 7 de `$18063` en sQLux sin QDOS (supervisor, interrupciones enmascaradas); `DUMPPAGE=0\|1` y volcado de la página visible |
| `build_sys.sh dbg_sys` | Prueba `asm/ql3d_sys.s` con QDOS (`MT.INF`, `SV_MCSTA`); `SKIP_BOOT=0 HOLD_KEY=0x3c` mantiene F3 al arrancar (con esta ROM no ejecuta el BOOT) |
| `prof_asm.sh`, `prof_demo.sh` | Perfil por rutina (ciclos) del motor y del ejemplo completo |
| `run_demo.sh` | Ejecuta `examples/demo_fov.win` con teclas (`f1 f2 f3 left …`) y capturas de pantalla |

Grupos de `t_asm.c` y casos aleatorios por grupo (todos con **0 diferencias**):

| Grupo | Casos |
|---|---|
| estructuras (tamaños y desplazamientos que el ensamblador da por fijos) | 20 comprobaciones |
| `pixels`, `pat_set`, `pat_default`, `set_projection`, `set_znear` | 400 + 100×128 + 200 |
| `init` | 100 |
| `begin`/`end`/`blit_to` (un buffer y doble buffer) | 80 secuencias de 6 fotogramas |
| `clear`/`blit` (anchos 1, impares, completo) | 300 rectángulos cada uno |
| matrices (`rot*`, `mul` con alias, `euler`, `transpose`, `vec`) | 768 + 80×6 + 700 |
| `plot` | 40 ventanas × hasta 60 puntos (dentro y fuera) |
| `xform` (31 modelos reales + sintéticos con desbordes de `divs.w`) | 31×8 + 300 |
| `tri` | 2 500 triángulos (ambos sentidos, fuera de ventana, x enorme) |
| `poly` (n de 4 a 15: convexos, nubes de puntos, muy lejos, x enorme) | 1 500 |
| `line` (dentro, fuera, ±32000) | 1 500 |
| `prepare`, `draw`, `draw_wire` (31 modelos, plano cercano/lejano, sub-píxel, desbordes) | 700 cada uno |
| escena (hasta 36 objetos, lista llena) | 60 |

Además `examples/` se ha ejecutado en el emulador con teclas reales (F1/F2/F3 y cursores), comprobando visualmente las capturas.

---

## 11. Pendiente y siguientes pasos

1. **Probar en un QL real y en otros emuladores** (QPC2, uQLx): hoy solo se ha ejecutado en sQLux. Comprobar colores de modo 8, `KEYROW`, el reloj de 50 Hz y la contención de vídeo con medidas reales.
2. **Page flip por hardware** (doble buffer): implementado como capa opcional y automática (§9, «Doble buffer por hardware»); probado por el usuario con Minerva+F3 (funciona). Pendiente: medir FPS reales con y sin doble buffer y anotar en qué plataforma se probó.
3. **Optimización adicional** (mejoras pequeñas, ver «Ideas no aplicadas» en §9): el relleno de filas está en ≈ 370 ciclos fijos por fila (sigue siendo ≈ 45 % del tiempo); desenrollarlo de dos en dos (quita un `exg` por fila), separar mejor los casos de 1 y 2 palabras y optimizar la preparación de triángulos/polígonos (10–14 %) darían quizá un 3–5 % entre todo. `xform` (1,45 k ciclos por vértice) está cerca de su mínimo con 8 registros de datos. La copia de bloques grandes está cerca del mínimo del bus de 8 bits (≈ 8,5 ciclos/byte).
4. Llevar el ejemplo a hardware real con las ventanas de 64×64 a 256×256 y medir FPS.
5. Modo 4 (512×256), iluminación por cara, ordenación de caras dentro de un modelo no convexo.

---

## 12. Instrucciones para otra sesión de Claude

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

---

## 13. Resumen de lo entregado

- API en C documentada y verificada; compila con el compilador real del QL.
- **Todo el motor en ensamblador**, verificado bit a bit contra la referencia en un 68008 emulado, con **≈ 5 veces menos tiempo por fotograma** que el C (18,9 ms frente a 104 ms de media a 128×128, sin contención de vídeo).
- Rectángulo sucio (filas y columnas), **líneas y puntos como caras**, camino propio para **triángulos**, `ql3d_mat_euler` con 14 multiplicaciones.
- Las **26 naves de la demo original** convertidas al formato de `ql3d`, con su tabla de patrones.
- Ejemplo `examples/demo_fov` (ventana de 64×64 a 256×256, 31 objetos, FPS y datos de rendimiento), ejecutado en el emulador a 44–49 FPS.
- **Doble buffer por hardware opcional y automático** (Minerva + F3, `ql3d_sys.h`), con medidas con contención de vídeo: ≈ 4–6 % más rápido que buffer + copia.
- Banco de pruebas y medidas en el QL emulado (`qltest/`) y tests en PC.
- Los costes del §8 son **medidas en ciclos del emulador**; falta contrastarlas con un QL real.
