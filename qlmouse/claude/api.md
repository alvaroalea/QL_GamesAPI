# qlmouse — resumen del API

Detalle y firmas exactas: `include/qlmouse.h` y `doc/api.md`.

- **Init**: `qmo_set_options`, `qmo_present`, `qmo_detect`, `qmo_init`, `qmo_shutdown`, `qmo_device`, `qmo_name`.
- **Lectura**: `qmo_poll`, `qmo_update`, `qmo_irq_on`, `qmo_clock_on`, `qmo_irq_off`, `qmo_tick`, `qmo_time`.
- **Estado**: `qmo_x`, `qmo_y`, `qmo_buttons`, `qmo_pressed`, `qmo_released`, `qmo_dclick`, `qmo_wheel`, `qmo_get(qmo_state_t*)`, `qmo_set_pos`, `qmo_set_bounds`, `qmo_set_speed`, `qmo_set_dclick`, `qmo_kbd_config`, `qmo_mice_tune`, `qmo_mice_calibrate`.
- **Puntero**: `qmo_cursor_make`, `qmo_cursor_std`, `qmo_set_cursor`, `qmo_get_cursor`.
- **Superficies/dibujo**: `qmo_surface`, `qmo_surface_base`, `qmo_surfaces_auto`, `qmo_page_show`, `qmo_show`, `qmo_hide`, `qmo_hide_all`, `qmo_forget`, `qmo_shown`, `qmo_hit`, `qmo_guard`, `qmo_set_visible`, `qmo_get_visible`.
- **Tipos**: `qmo_state_t` (`x y dx dy buttons pressed released dclick wheel px py`), `qmo_cursor_t` (`w h hx hy ink paper mask[16] inkbits[16]`).
- **Capa de hardware interna** (`src/qlmouse_int.h`, no usar desde programas): `qmo_hw_poll_on/off`, `qmo_hw_ext_on/off/take/pa`, `qmo_hw_keyrow`, `qmo_hw_sysvars`, `qmo_hw_page`.
