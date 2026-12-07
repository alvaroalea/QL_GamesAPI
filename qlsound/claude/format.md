# Formato `PSG1` (para generar canciones)

Definición normativa: comentario al final de `include/psg.h`. Resumen:

```
+0 "PSG1"  +4 version=1  +5 RES  +6 flags(NOISE=1,VIB=2,ENV=4,LOOP=8 informativo)  +7 ticks/s
+8 off16 flujo A  +10 off16 B  +12 off16 C  +14 off16 tabla de instrumentos     (cabecera = 16 bytes, off16 big-endian)
tabla: hasta 64 off16 -> instrumento: [dlen][ls][le] datos...
   entrada: base = vol(bits0-3) | ENV 0x10 | TONE 0x20 | NOISE 0x40 | EXT 0x80
            si EXT: byte ext (bit0 PITCH s8 en 1/RES semitono, bit1 NOISE byte, bit2 ENV byte[forma0-3|k<<4|trigger 0x80]) + los bytes en ese orden
   ls<le: bucle de sustain; al soltar la nota salta a le; acabados los datos el canal calla
flujo: $00-$5F nota | $60 REST | $61 HOLD | $80-$BF DUR(1..64) | $C0-$FF INS(0..63)
       $62 CALL off16 | $63 RET | $64 JMP off16 | $65 LOOP n | $66 ENDLOOP | $67 STOP
       $68 TRANSP s8 (pasos de 1/RES de semitono) | $69 VOLMAX n | $6A MARK n | $6B DUR16 hi lo
pila CALL/LOOP compartida: 4 niveles
```

Reglas al generar:
- Calcula offsets a mano con cuidado: cabecera 16 + tabla (2 bytes por instrumento) + registros de instrumento (3 + dlen cada uno) → flujo A; luego B y C. Un canal sin música lleva `PSG_OP_STOP`.
- Valores de 16 bits siempre big-endian, bytes sin alineación.
- Efecto = canción PSG1 completa; solo cuenta el flujo A (suena en el canal C). Evita CALL/LOOP profundos (pila 4).
- `RES` de la cabecera == `PSG_RES` compilado.
- Verifica siempre cargándola: `psg_play(song, 0) == 0`, y con `make test` y luego `build/psg_test fichero.bin [ticks] [clock] [loop]` (vuelca la traza de registros por tick).
- Para módulos PT3 usa el conversor: `python3 tools/pt3conv.py in.pt3 out.bin --verify`.
