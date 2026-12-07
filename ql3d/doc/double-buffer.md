# Doble buffer por hardware (capa opcional)

`include/ql3d_sys.h` + `src/ql3d_sys.c` + `asm/ql3d_sys.s`. Solo para QL con QDOS.

Con **Minerva arrancada con F3** hay dos páginas de pantalla de 32 KB, `$20000` (la visible al arrancar) y `$28000`; las variables del sistema pasan de `$28000` a `$30000` o más. Cambiar de página es un bit (bit 7 de `$18063`), sin copiar. La capa elige sola:

- con dos páginas: dibuja directamente en la oculta y cambia de página;
- sin ellas: buffer de trabajo + `ql3d_blit_to` al `$20000`.

```c
#include "ql3d_sys.h"
ql3d_auto_init(work, (u8 *)0x20000, 48, 31, 160, 128);   /* en lugar de ql3d_init */
npg = ql3d_auto_pages(pg);                                /* pinta texto/marcos en TODAS las páginas */
for (;;) {
    ql3d_begin(0);  /* … dibujar … */  ql3d_end();
    ql3d_present();                                       /* cambia de página o copia el rectángulo sucio */
}
ql3d_auto_shutdown();                                     /* antes de salir */
```

- Enlaza además `build/ql3d_sys_c.o` y `build/ql3d_sys.o`.
- El modo 8 lo pone el programa antes (`MT.DMODE`); el cambio de página conserva los bits de modo guardados en `SV_MCSTA` (`$34`).
- `ql3d_dual_screen()` usa `MT.INF` (base de las variables ≥ `$30000` ⇒ doble buffer).
- Medido con contención de vídeo, dibujar directo en pantalla es un 4–6 % más rápido que buffer + copia (hasta 11 % con objetos pequeños) y evita ver la copia a medias.

**Estado:** probado por el usuario con Minerva+F3 («funciona»), sin precisar plataforma; no se sabe si hay cortes visibles al cambiar de página. Ver `informe.md` §9.
