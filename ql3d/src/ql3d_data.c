/*
 * ql3d_data.c - datos globales del motor. Los comparten la version en ensamblador y la de referencia en C.
 */
#include "ql3d.h"

ql3d_state ql3d_s;
ql3d_obj   ql3d_o;
i16        ql3d_proj[QL3D_MAX_VERTS * 4];
i16        ql3d_pts[QL3D_MAX_POLY * 2];
u32        ql3d_pat[QL3D_NPATTERNS * 2];
ql3d_sobj  ql3d_scene[QL3D_MAX_OBJECTS];
u8         ql3d_order[QL3D_MAX_OBJECTS];
i16        ql3d_nscene;
