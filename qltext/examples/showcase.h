/* showcase.h -- pagina de muestra con todas las caracteristicas; la usan showcase_host.c (PPM en PC) y showcase_ql.c (QL). */
#include "qltext.h"
#include "qltext_fonts.h"

static void showcase(qt_ctx *c)
{
    static qt_font e8, xs, xl, v2, v3, v5, big, fs;
    int x, mode4 = c->mode == QT_MODE4;

    qt_font_init(&e8, qtf_elite8);
    qt_font_init(&xs, qtf_xcom_s);
    qt_font_init(&xl, qtf_xcom_l);
    qt_font_init(&fs, qtf_fs5x7);
    qt_font_init(&v2, mode4 ? qtf_scumm_v2_4c : qtf_scumm_v2);
    qt_font_init(&v3, mode4 ? qtf_scumm_v3_4c : qtf_scumm_v3);
    qt_font_init(&v5, mode4 ? qtf_scumm_v5_4c : qtf_scumm_v5);
    qt_font_init(&big, mode4 ? qtf_scumm_big_4c : qtf_scumm_big);
    qt_set_clip(c, 0, 0, c->w, c->h);
    qt_fill(c, 0, 0, c->w, c->h, QT_BLUE);
    qt_set_flags(c, 0);
    qt_set_xor(c, 0);
    qt_set_linegap(c, 0);

    /* fuentes, opaco / transparente */
    qt_set_font(c, &e8);  qt_set_colors(c, QT_WHITE, QT_BLACK);       qt_puts(c, 8, 4, "Elite 8x8 opaco");
    qt_set_colors(c, QT_YELLOW, QT_TRANSPARENT);                       qt_puts(c, 4 + 8 * 16, 4, "transp");
    qt_set_font(c, &xs);  qt_set_colors(c, QT_WHITE, QT_TRANSPARENT);  qt_puts(c, 8, 16, "XCom pequena 6x9 (Hello World)");
    qt_set_font(c, &xl);  qt_set_colors(c, QT_YELLOW, QT_TRANSPARENT); qt_puts(c, 8, 28, "XCom grande proporcional");
    qt_set_font(c, &fs);  qt_set_colors(c, QT_GREEN, QT_TRANSPARENT);  qt_puts(c, 8, 42, "FS 5X7: HEADING 270 ALT 3500 (min)");
    qt_set_font(c, &v2);  qt_set_colors(c, QT_WHITE, QT_TRANSPARENT);  qt_puts(c, 8, 52, "SCUMM V2 6x8: Hola, esto es una prueba");
    qt_set_font(c, &v3);  qt_set_colors(c, QT_CYAN, QT_TRANSPARENT);   qt_puts(c, 8, 62, "SCUMM V3 proporcional: El ni\361o s\355 vio");
    qt_set_font(c, &v5);  qt_set_colors(c, QT_MAGENTA, QT_TRANSPARENT); qt_puts(c, 8, 73, "SCUMM V5 (Monkey Island): \277qu\351? \241Ol\351!");

    /* sombra y contorno */
    qt_set_font(c, &v5);  qt_set_colors(c, QT_WHITE, QT_TRANSPARENT); qt_set_edge(c, QT_BLACK); qt_set_flags(c, QT_F_SHADOW);
    qt_puts(c, 8, 86, "Con sombra (SCUMM)");
    qt_set_font(c, &xl); qt_set_flags(c, QT_F_OUTLINE); qt_set_colors(c, QT_YELLOW, QT_TRANSPARENT);
    qt_puts(c, 120, 85, "Contorno");
    qt_set_flags(c, 0);
    qt_set_font(c, &big); qt_set_colors(c, QT_WHITE, QT_TRANSPARENT); qt_set_edge(c, QT_BLACK);
    qt_puts(c, 8, 98, "Fuente grande");

    /* XOR: dibujar dos veces borra */
    qt_set_font(c, &xs); qt_fill(c, 8, 122, 100, 24, QT_RED);
    qt_set_xor(c, 1); qt_set_colors(c, QT_WHITE, QT_TRANSPARENT);
    qt_puts(c, 12, 126, "XOR XOR XOR"); qt_puts(c, 12, 135, "XOR XOR XOR"); qt_puts(c, 12, 135, "XOR XOR XOR");
    qt_set_xor(c, 0);
    qt_set_font(c, &xs); qt_set_colors(c, QT_WHITE, QT_TRANSPARENT); qt_puts(c, 112, 123, "<- 2a linea: XOR x2");

    /* codigos de control: color en el texto */
    qt_set_flags(c, QT_F_CTRL);
    qt_puts(c, 8, 150, "Color " QT_CC_INK "2" "rojo " QT_CC_INK "4" "verde " QT_CC_INK "6" "amarillo " QT_CC_PAPER "2" QT_CC_INK "7" "papel rojo");
    qt_set_flags(c, 0);

    /* alineacion respecto a una x */
    qt_set_font(c, &xs);
    x = c->w * 3 / 4;
    qt_fill(c, x, 163, 1, 31, QT_RED);
    qt_set_colors(c, QT_WHITE, QT_TRANSPARENT);
    qt_putsa(c, x, 164, "izquierda", QT_LEFT);
    qt_putsa(c, x, 174, "centrado", QT_CENTER);
    qt_putsa(c, x, 184, "derecha", QT_RIGHT);

    /* parrafos: izquierda, justificado en celdas (Elite), justificado con papel */
    qt_set_font(c, &v3); qt_set_colors(c, QT_WHITE, QT_TRANSPARENT);
    qt_para(c, 8, 160, 120, "Texto ajustado a un ancho dado: las palabras se reparten en lineas.", QT_LEFT);
    qt_set_font(c, &xs); qt_set_flags(c, QT_F_CELLS); qt_set_colors(c, QT_YELLOW, QT_TRANSPARENT);
    qt_para(c, 8, 205, 120, "Justificado en celdas enteras como en Elite, sin salir del ancho.", QT_JUSTIFY);
    qt_set_flags(c, 0); qt_set_colors(c, QT_GREEN, QT_BLACK);
    qt_para(c, c->w / 2 + 8, 205, c->w / 2 - 24 > 110 ? 110 : c->w / 2 - 24, "Justificado con fondo opaco y colores.", QT_JUSTIFY);
}
