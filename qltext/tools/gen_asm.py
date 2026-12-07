#!/usr/bin/env python3
"""gen_asm.py -- genera asm/qltext_asm.s (as68). NO editar el .s a mano: se cambia aqui y se regenera (make asm).

Rutinas (convencion de c68: argumentos por la pila, d0 = resultado, se conservan d2-d7/a2-a6):
  long qt_layout_a(blob, s, n, x, js, out)          = qt_layout_c
  void qt_rows8_a(job) / qt_rows4_a(job)            = qt_rows8_c / qt_rows4_c
  long qt_cells8_a(cjob) / qt_cells4_a(cjob)        = qt_cells8_c / qt_cells4_c
Los desplazamientos de qt_job / qt_cjob / qt_js / qt_glyph son los de include/qltext.h (solo QL: punteros y long de 4 bytes).
"""
import os
import sys

out = []


def w(s=""):
    out.append(s)


def i(s):
    out.append("\t" + s)


def head():
    w("! AUTOGENERADO por tools/gen_asm.py -- no editar a mano.")
    w("! qltext: nucleo en ensamblador (as68). Referencia: src/qltext.c (qt_layout_c, qt_rows8_c/qt_rows4_c, qt_cells8_c/qt_cells4_c).")
    w("")
    for n in ("qt_layout_a", "qt_rows8_a", "qt_rows4_a", "qt_cells8_a", "qt_cells4_a"):
        w("\t.globl\t_" + n)
    w("\t.text")
    w("")


def lookup():
    w("! ---- busqueda de glifo: a0 = blob, d5.w = primer codigo, d6.w = numero de glifos; d0.l = codigo -> d1.l = desplazamiento (0 = ausente)")
    w("! (pliega a-z si la fuente lo pide y cae en el glifo por omision, como glyph_rec de qltext.c). Destruye d0, d1.")
    w("qtl_rec:")
    i("btst\t#1,4(a0)")
    i("beq\tqtl_1")
    i("cmp.w\t#97,d0")
    i("bcs\tqtl_1")
    i("cmp.w\t#122,d0")
    i("bhi\tqtl_1")
    i("sub.w\t#32,d0")
    w("qtl_1:")
    i("bsr\tqtl_t")
    i("tst.w\td1")
    i("bne\tqtl_ok")
    i("moveq\t#0,d0")
    i("move.b\t11(a0),d0")
    i("beq\tqtl_ok")
    i("bsr\tqtl_t")
    w("qtl_ok:")
    i("and.l\t#$FFFF,d1")
    i("rts")
    w("qtl_t:")
    i("move.w\td0,d1")
    i("sub.w\td5,d1")
    i("cmp.w\td6,d1")
    i("bcc\tqtl_n")
    i("add.w\td1,d1")
    i("move.w\t16(a0,d1.w),d1")
    i("rts")
    w("qtl_n:")
    i("moveq\t#0,d1")
    i("rts")
    w("")
    w("! prepara d5/d6 desde la cabecera de a0")
    w("qtl_hdr:")
    i("moveq\t#0,d5")
    i("move.b\t8(a0),d5")
    i("moveq\t#0,d6")
    i("move.b\t9(a0),d6")
    i("bne\tqtl_h1")
    i("move.w\t#256,d6")
    w("qtl_h1:")
    i("rts")
    w("")


def layout():
    w("! ---- long qt_layout_a(const u8 *blob, const u8 *s, long n, long x, qt_js *js, qt_glyph *out)")
    w("_qt_layout_a:")
    i("movem.l\td2-d6/a2-a5,-(a7)")                        # 36 bytes
    i("move.l\t40(a7),a0")
    i("move.l\t44(a7),a1")
    i("move.l\t48(a7),d3")
    i("move.l\t52(a7),d4")
    i("move.l\t56(a7),a2")
    i("move.l\t60(a7),a3")
    i("bsr\tqtl_hdr")
    i("subq.l\t#1,d3")
    i("blt\tqly_end")
    w("qly_loop:")
    i("moveq\t#0,d0")
    i("move.b\t(a1)+,d0")
    i("move.w\td0,d2")                                     # d2 = codigo original
    i("bsr\tqtl_rec")
    i("tst.l\td1")
    i("beq\tqly_sp")
    i("move.l\ta0,a5")
    i("adda.l\td1,a5")
    i("tst.b\t2(a5)")
    i("beq\tqly_noink")
    i("move.b\t1(a5),d1")
    i("ext.w\td1")
    i("ext.l\td1")
    i("add.l\td4,d1")
    i("move.l\ta5,(a3)+")
    i("move.w\td1,(a3)+")
    i("clr.w\t(a3)+")
    w("qly_noink:")
    i("moveq\t#0,d1")
    i("move.b\t(a5),d1")
    i("add.l\td1,d4")
    w("qly_sp:")
    i("cmp.b\t#32,d2")
    i("bne\tqly_next")
    i("add.l\t0(a2),d4")                                   # extra
    i("move.l\t4(a2),d0")                                  # rem
    i("beq\tqly_next")
    i("add.l\td0,12(a2)")                                  # acc += rem
    i("move.l\t12(a2),d1")
    i("cmp.l\t8(a2),d1")
    i("blt\tqly_next")
    i("sub.l\t8(a2),d1")
    i("move.l\td1,12(a2)")
    i("add.l\t16(a2),d4")                                  # unit
    w("qly_next:")
    i("dbra\td3,qly_loop")
    w("qly_end:")
    i("clr.l\t(a3)")
    i("move.l\td4,d0")
    i("movem.l\t(a7)+,d2-d6/a2-a5")
    i("rts")
    w("")


def rows(mode):
    """mode 8: nibbles (4 px por palabra); mode 4: bytes (8 px por palabra)."""
    m8 = mode == 8
    px = "8" if m8 else "4"
    per = 8 if m8 else 4                 # palabras por long de 32 px
    lsz = 16 if m8 else 8                # bytes de pantalla por long
    rolc = "#4" if m8 else "#8"
    w("! ---- void qt_rows%s_a(qt_job *j)" % px)
    w("_qt_rows%s_a:" % px)
    i("movem.l\td2-d7/a2-a6,-(a7)")                        # 44 bytes
    i("lea\t-12(a7),a7")                                   # 0 = filas que quedan, 4 = longs que quedan, 8 = desplazamiento de la fila del glifo
    i("move.l\t56(a7),a6")                                 # job
    i("move.l\t16(a6),0(a7)")
    i("move.l\t12(a6),d0")
    i("mulu\t22(a6),d0")                                   # r0 * rowbytes (la palabra baja de rowbytes es el valor)
    i("move.l\td0,8(a7)")
    i("move.l\t0(a6),a5")                                  # fila de pantalla actual
    i("lea\tqtm_mask(pc),a0")
    i("tst.l\t0(a7)")
    i("ble\tqr%s_end" % px)
    w("qr%s_row:" % px)
    # ---- poner a cero el buffer
    i("move.l\t56(a6),a2")
    i("move.l\t24(a6),d1")
    i("move.l\ta2,a3")
    w("qr%s_z:" % px)
    i("clr.l\t(a3)+")
    i("dbra\td1,qr%s_z" % px)
    # ---- componer
    i("moveq\t#-1,d7")
    i("cmp.l\t#2,20(a6)")
    i("bne\tqr%s_m4" % px)
    i("move.l\t#$FFFF0000,d7")
    w("qr%s_m4:" % px)
    i("move.l\t24(a6),d5")
    i("lsl.l\t#5,d5")
    i("move.l\t8(a7),d6")
    i("move.l\t8(a6),a3")
    w("qr%s_g:" % px)
    i("move.l\t(a3),d0")
    i("beq\tqr%s_gd" % px)
    i("move.l\td0,a1")
    i("move.l\t4(a1,d6.l),d1")
    i("and.l\td7,d1")
    i("beq\tqr%s_gn" % px)
    i("move.w\t4(a3),d0")
    i("ext.l\td0")
    i("cmp.l\td5,d0")
    i("bge\tqr%s_gn" % px)
    i("tst.l\td0")
    i("bpl\tqr%s_gp" % px)
    i("cmp.l\t#-32,d0")
    i("ble\tqr%s_gn" % px)
    i("neg.l\td0")
    i("lsl.l\td0,d1")
    i("beq\tqr%s_gn" % px)
    i("moveq\t#0,d0")
    w("qr%s_gp:" % px)
    i("move.l\td0,d2")
    i("lsr.l\t#5,d2")
    i("lsl.l\t#2,d2")
    i("and.l\t#31,d0")
    i("move.l\td1,d3")
    i("lsr.l\td0,d3")
    i("or.l\td3,0(a2,d2.l)")
    i("tst.l\td0")
    i("beq\tqr%s_gn" % px)
    i("moveq\t#32,d3")
    i("sub.l\td0,d3")
    i("lsl.l\td3,d1")
    i("or.l\td1,4(a2,d2.l)")
    w("qr%s_gn:" % px)
    i("addq.l\t#8,a3")
    i("bra\tqr%s_g" % px)
    w("qr%s_gd:" % px)
    # ---- recorte
    i("move.l\t36(a6),a4")
    i("move.l\ta2,a3")
    i("move.l\t24(a6),d1")
    i("subq.l\t#1,d1")
    w("qr%s_c:" % px)
    i("move.l\t(a4)+,d0")
    i("and.l\td0,(a3)+")
    i("dbra\td1,qr%s_c" % px)
    # ---- volcado: a2 = buf + l0*4, a3 = pantalla + l0*lsz, a4 = caja + l0*4
    i("move.l\t28(a6),d0")
    i("move.l\t32(a6),d1")
    i("sub.l\td0,d1")
    i("move.l\td1,4(a7)")
    i("move.l\t56(a6),a2")
    i("move.l\td0,d1")
    i("lsl.l\t#2,d1")
    i("adda.l\td1,a2")
    i("lsl.l\t#%d,d0" % (4 if m8 else 3))
    i("move.l\ta5,a3")
    i("adda.l\td0,a3")
    i("move.l\t48(a6),d4")                                 # P
    i("move.l\t52(a6),d5")                                 # Q
    i("move.l\t44(a6),d0")
    i("beq\tqr%s_T" % px)
    i("cmp.l\t#1,d0")
    i("beq\tqr%s_O" % px)
    # ---- XOR
    w("qr%s_X:" % px)
    i("move.l\t(a2)+,d0")
    i("beq\tqr%s_Xs" % px)
    i("moveq\t#%d,d2" % (per - 1))
    i("move.l\ta3,a1")
    w("qr%s_Xn:" % px)
    i("rol.l\t%s,d0" % rolc)
    if m8:
        i("move.w\td0,d1")
        i("and.w\t#15,d1")
        i("beq\tqr8_Xz")
        i("add.w\td1,d1")
        i("move.w\t0(a0,d1.w),d1")
    else:
        i("move.b\td0,d1")
        i("beq\tqr4_Xz")
        i("lsl.w\t#8,d1")
        i("move.b\td0,d1")
    i("move.w\td4,d3")
    i("and.w\td1,d3")
    i("eor.w\td3,(a1)")
    w("qr%s_Xz:" % px)
    i("addq.l\t#2,a1")
    i("dbra\td2,qr%s_Xn" % px)
    w("qr%s_Xs:" % px)
    i("lea\t%d(a3),a3" % lsz)
    i("subq.l\t#1,4(a7)")
    i("bpl\tqr%s_X" % px)
    i("bra\tqr%s_nx" % px)
    # ---- transparente
    w("qr%s_T:" % px)
    i("move.l\t(a2)+,d0")
    i("beq\tqr%s_Ts" % px)
    i("moveq\t#%d,d2" % (per - 1))
    i("move.l\ta3,a1")
    w("qr%s_Tn:" % px)
    i("rol.l\t%s,d0" % rolc)
    if m8:
        i("move.w\td0,d1")
        i("and.w\t#15,d1")
        i("beq\tqr8_Tz")
        i("add.w\td1,d1")
        i("move.w\t0(a0,d1.w),d1")
    else:
        i("move.b\td0,d1")
        i("beq\tqr4_Tz")
        i("lsl.w\t#8,d1")
        i("move.b\td0,d1")
    i("move.w\t(a1),d3")
    i("eor.w\td4,d3")
    i("and.w\td1,d3")
    i("eor.w\td3,(a1)")
    w("qr%s_Tz:" % px)
    i("addq.l\t#2,a1")
    i("dbra\td2,qr%s_Tn" % px)
    w("qr%s_Ts:" % px)
    i("lea\t%d(a3),a3" % lsz)
    i("subq.l\t#1,4(a7)")
    i("bpl\tqr%s_T" % px)
    i("bra\tqr%s_nx" % px)
    # ---- opaco: caja | tinta
    w("qr%s_O:" % px)
    i("move.l\t40(a6),a4")
    i("move.l\t28(a6),d0")
    i("lsl.l\t#2,d0")
    i("adda.l\td0,a4")
    w("qr%s_Ol:" % px)
    i("move.l\t(a2)+,d0")
    i("move.l\t(a4)+,d1")
    i("or.l\td0,d1")
    i("beq\tqr%s_Os" % px)
    i("moveq\t#%d,d2" % (per - 1))
    i("move.l\ta3,a1")
    w("qr%s_On:" % px)
    i("rol.l\t%s,d0" % rolc)
    i("rol.l\t%s,d1" % rolc)
    if m8:
        i("move.w\td1,d3")
        i("and.w\t#15,d3")
        i("beq\tqr8_Oz")
        i("move.w\td0,d6")
        i("and.w\t#15,d6")
        i("add.w\td6,d6")
        i("move.w\t0(a0,d6.w),d6")
    else:
        i("move.b\td1,d3")
        i("beq\tqr4_Oz")
        i("move.b\td0,d6")
        i("lsl.w\t#8,d6")
        i("move.b\td0,d6")
    i("move.w\td4,d7")
    i("eor.w\td5,d7")
    i("and.w\td6,d7")
    i("eor.w\td5,d7")                                      # q = Q ^ ((P ^ Q) & M)
    if m8:
        i("cmp.w\t#15,d3")
        i("beq\tqr8_Of")
        i("add.w\td3,d3")
        i("move.w\t0(a0,d3.w),d3")
    else:
        i("cmp.b\t#255,d3")
        i("beq\tqr4_Of")
        i("lsl.w\t#8,d3")                                  # d3.w = b << 8 (el byte bajo de d3 sigue siendo b)
        i("move.b\td1,d3")
    i("move.w\td3,d6")
    i("not.w\td6")
    i("and.w\t(a1),d6")
    i("and.w\td3,d7")
    i("or.w\td7,d6")
    i("move.w\td6,(a1)")
    i("bra\tqr%s_Oz" % px)
    w("qr%s_Of:" % px)
    i("move.w\td7,(a1)")
    w("qr%s_Oz:" % px)
    i("addq.l\t#2,a1")
    i("dbra\td2,qr%s_On" % px)
    w("qr%s_Os:" % px)
    i("lea\t%d(a3),a3" % lsz)
    i("subq.l\t#1,4(a7)")
    i("bpl\tqr%s_Ol" % px)
    # ---- siguiente fila
    w("qr%s_nx:" % px)
    i("add.l\t4(a6),a5")
    i("move.l\t20(a6),d0")
    i("add.l\td0,8(a7)")
    i("subq.l\t#1,0(a7)")
    i("bgt\tqr%s_row" % px)
    w("qr%s_end:" % px)
    i("lea\t12(a7),a7")
    i("movem.l\t(a7)+,d2-d7/a2-a6")
    i("rts")
    w("")


def cells(mode):
    """celdas alineadas: Mode 8 = un long por fila (8 px), Mode 4 = una palabra por fila."""
    m8 = mode == 8
    px = "8" if m8 else "4"
    ws = "l" if m8 else "w"
    step = 4 if m8 else 2
    w("! ---- long qt_cells%s_a(qt_cjob *j)" % px)
    w("_qt_cells%s_a:" % px)
    i("movem.l\td2-d7/a2-a6,-(a7)")                        # 44 bytes
    i("move.l\t48(a7),a6")                                 # job
    i("move.l\t8(a6),a0")                                  # blob
    i("move.l\t12(a6),a2")                                 # s
    i("move.l\t0(a6),a4")                                  # dst: celda actual
    i("move.l\t36(a6),a3")                                 # fm
    i("move.w\t30(a6),d4")                                 # P
    i("move.w\t34(a6),d2")                                 # Q
    if m8:
        i("move.w\td4,d0")
        i("swap\td4")
        i("move.w\td0,d4")
        i("move.w\td2,d0")
        i("swap\td2")
        i("move.w\td0,d2")
    i("move.l\td4,d3")
    i("eor.l\td2,d3")                                      # D = P ^ Q
    i("moveq\t#0,d7")                                      # caracteres dibujados
    w("qc%s_ch:" % px)
    i("cmp.l\t16(a6),d7")
    i("bge\tqc%s_done" % px)
    i("bsr\tqtl_hdr")
    i("moveq\t#0,d0")
    i("move.b\t(a2),d0")
    i("bsr\tqtl_rec")
    i("tst.l\td1")
    i("beq\tqc%s_done" % px)
    i("move.l\ta0,a1")
    i("adda.l\td1,a1")
    i("addq.l\t#4,a1")                                     # filas del glifo
    i("moveq\t#0,d6")
    i("move.b\t5(a0),d6")                                  # rowbytes
    i("move.l\t20(a6),d5")
    i("subq.l\t#1,d5")
    i("move.l\ta4,a5")
    i("move.l\t24(a6),d0")
    i("beq\tqc%s_T" % px)
    i("cmp.l\t#1,d0")
    i("beq\tqc%s_O" % px)

    # X
    w("qc%s_X:" % px)
    i("moveq\t#0,d1")
    i("move.b\t(a1),d1")
    i("adda.l\td6,a1")
    if m8:
        i("add.w\td1,d1")
        i("add.w\td1,d1")
        i("move.l\t0(a3,d1.w),d1")
    else:
        i("move.w\td1,d0")
        i("lsl.w\t#8,d1")
        i("move.b\td0,d1")
    i("and.%s\td4,d1" % ws)
    i("eor.%s\td1,(a5)" % ws)
    i("add.l\t4(a6),a5")
    i("dbra\td5,qc%s_X" % px)
    i("bra\tqc%s_nx" % px)
    # O
    w("qc%s_O:" % px)
    i("moveq\t#0,d1")
    i("move.b\t(a1),d1")
    i("adda.l\td6,a1")
    if m8:
        i("add.w\td1,d1")
        i("add.w\td1,d1")
        i("move.l\t0(a3,d1.w),d1")
    else:
        i("move.w\td1,d0")
        i("lsl.w\t#8,d1")
        i("move.b\td0,d1")
    i("and.%s\td3,d1" % ws)
    i("eor.%s\td2,d1" % ws)
    i("move.%s\td1,(a5)" % ws)
    i("add.l\t4(a6),a5")
    i("dbra\td5,qc%s_O" % px)
    i("bra\tqc%s_nx" % px)
    # T
    w("qc%s_T:" % px)
    i("moveq\t#0,d1")
    i("move.b\t(a1),d1")
    i("adda.l\td6,a1")
    if m8:
        i("add.w\td1,d1")
        i("add.w\td1,d1")
        i("move.l\t0(a3,d1.w),d1")
    else:
        i("move.w\td1,d0")
        i("lsl.w\t#8,d1")
        i("move.b\td0,d1")
    i("move.%s\t(a5),d0" % ws)
    i("eor.%s\td4,d0" % ws)
    i("and.%s\td1,d0" % ws)
    i("eor.%s\td0,(a5)" % ws)
    i("add.l\t4(a6),a5")
    i("dbra\td5,qc%s_T" % px)
    w("qc%s_nx:" % px)
    i("addq.l\t#1,a2")
    i("addq.l\t#%d,a4" % step)
    i("addq.l\t#1,d7")
    i("bra\tqc%s_ch" % px)
    w("qc%s_done:" % px)
    i("move.l\td7,d0")
    i("movem.l\t(a7)+,d2-d7/a2-a6")
    i("rts")
    w("")


def main():
    head()
    lookup()
    layout()
    rows(8)
    rows(4)
    cells(8)
    cells(4)
    w("qtm_mask:")
    w("\tdc.w\t$0000,$0303,$0C0C,$0F0F,$3030,$3333,$3C3C,$3F3F")
    w("\tdc.w\t$C0C0,$C3C3,$CCCC,$CFCF,$F0F0,$F3F3,$FCFC,$FFFF")
    w("")
    sys.stdout.write("\n".join(out))


if __name__ == "__main__":
    main()
