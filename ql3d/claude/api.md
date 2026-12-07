# API resumida

Tipos `i8 i16 i32 u8 u16 u32` (`QL3D_HOST` para PC 64 bits). Cada función existe en asm y en C (`_c`) con salida idéntica.

```c
/* init */
void ql3d_init(u8 *screen0, u8 *screen1, i16 x0, i16 y0, i16 w, i16 h);   /* screen1 NULL = un buffer */
void ql3d_set_projection(i16 focal, i16 aspect256);
void ql3d_set_znear(i16 z);                                              /* >= 16 */
void ql3d_pat_default(void);  void ql3d_pat_set(i16 idx, u16 even, u16 odd);  u16 ql3d_pixels(i16 c0,i16 c1,i16 c2,i16 c3);
/* frame */
void ql3d_begin(u16 bg);  u8 *ql3d_end(void);  void ql3d_blit_to(u8 *dst_screen);
/* matrices (i16[9], 2.14) */
ql3d_mat_identity(m) rotx|roty|rotz(m,a) mul(r,a,b) euler(m,pitch,yaw,roll) transpose(r,a) vec(m,v3,out3)  /* out3 != v3 */
/* dibujo */
i32 ql3d_draw(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz);          /* -1 descartado, 0 punto/nada, >0 caras */
i32 ql3d_draw_wire(model, rot, px, py, pz, i16 colour);
i32 ql3d_prepare(model, rot, px, py, pz);                                         /* -1 / 0 punto / 1 listo → ql3d_o */
void ql3d_scene_reset(void); i16 ql3d_scene_add(model, rot, px, py, pz) /* -1 si llena */; i32 ql3d_scene_draw(void);
/* 2D y núcleos */
ql3d_plot(x,y,c) ql3d_line(x0,y0,x1,y1,c) ql3d_wire(model,c) ql3d_xform(model) ql3d_faces(model)
ql3d_poly(n,pts,pat_e,pat_o,twosided)  ql3d_tri(p0,p1,p2,pat_e,pat_o,twosided)  ql3d_clear(y0,y1,wl,wr,pat)  ql3d_blit(dst,y0,y1,wl,wr)
/* capa de sistema (ql3d_sys.h) */
i16 ql3d_dual_screen(void); void ql3d_auto_init(u8 *work,u8 *screen,i16 x0,i16 y0,i16 w,i16 h); void ql3d_present(void);
i16 ql3d_auto_pages(u8 **pages); void ql3d_auto_shutdown(void);
```

Límites: ventana ≤ 256×256 (w y x0 ×4), 128 vértices/modelo, 15 puntos/cara, 32 objetos en escena, 64 patrones, `QL3D_ZNEAR_MIN` 16, `z + radio ≤ 32000`, coordenadas de pantalla en [−16384, 16383], `ql3d_poly` n ∈ [3,15].

Colores modo 8: G=4, R=2, B=1 (0 negro … 7 blanco). Líneas/puntos: color sólido `colour & 7`.
Estructuras `ql3d_state/obj/sobj` con desplazamientos fijos usados por el ensamblador: no reordenar.
Detalle por función: `doc/api.md`.
