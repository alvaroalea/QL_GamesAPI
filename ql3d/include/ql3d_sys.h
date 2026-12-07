/* ql3d_sys.h - capa OPCIONAL de sistema (QDOS/Minerva): doble buffer por hardware con eleccion automatica.
 *
 * Minerva arrancada con F3 deja DOS paginas de pantalla de 32 KB, $20000 (la que se ve al arrancar) y $28000; las variables del
 * sistema pasan de $28000 a $30000 o mas. Cambiar de pagina es un bit (bit 7 de $18063), sin copiar nada. Medido en sQLux con
 * contencion del ZX8301 (SPEED=1, qltest/bench_flip.c): dibujar directamente en la RAM de pantalla es mas rapido que dibujar en
 * un buffer de RAM de expansion y copiar el rectangulo sucio (un 4-6 % de media, hasta un 11 % con objetos pequenos), asi que
 * si hay dos paginas se usan siempre; si no, buffer de trabajo + ql3d_blit_to().
 *
 * Uso:   ql3d_auto_init(work, SCREEN, x0, y0, w, h);   (en lugar de ql3d_init)
 *        bucle:  ql3d_begin(0); ql3d_draw(...); ql3d_end();  ... ql3d_present();
 *        al terminar: ql3d_auto_shutdown();
 * Si el programa pinta algo mas en pantalla (texto, marcos), debe hacerlo en todas las paginas: ql3d_auto_pages().
 */
#ifndef QL3D_SYS_H
#define QL3D_SYS_H
#include "ql3d.h"

/* 1 si hay doble buffer por hardware (variables del sistema en $30000 o mas), 0 si no. Se calcula una vez. */
i16 ql3d_dual_screen(void);
/* Como ql3d_init, eligiendo el modo: work = buffer de trabajo de 32 KB (solo se usa sin doble buffer), screen = pantalla de
 * QDOS ($20000). Con doble buffer, ql3d_init(screen, screen + 0x8000, ...) y se muestra la pagina 0. */
void ql3d_auto_init(u8 *work, u8 *screen, i16 x0, i16 y0, i16 w, i16 h);
/* Hace visible el fotograma que acaba de dibujarse (tras ql3d_end): cambia de pagina (doble buffer) o copia el rectangulo sucio
 * a la pantalla (ql3d_blit_to). */
void ql3d_present(void);
/* Numero de paginas de pantalla (1 o 2); si pages != 0, escribe sus direcciones (pages[0] = la visible al principio). */
i16 ql3d_auto_pages(u8 **pages);
/* Con doble buffer, vuelve a mostrar la pagina 0 (llamar antes de salir). */
void ql3d_auto_shutdown(void);
#endif
