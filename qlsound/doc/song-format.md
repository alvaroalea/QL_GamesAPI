# Formato de canción `PSG1`

Todo en bytes; los valores de 16 bits son **big-endian** y se leen byte a byte (el 68000 no admite palabras en direcciones impares). Los offsets se cuentan desde el inicio del bloque.

## Cabecera (16 bytes)

| Offset | Contenido |
|---|---|
| +0 | `"PSG1"` |
| +4 | versión (1) |
| +5 | `RES`: pasos por semitono (debe coincidir con `PSG_RES` compilado) |
| +6 | flags: `PSG_F_NOISE`=1, `PSG_F_VIB`=2 (reservado), `PSG_F_ENV`=4, `PSG_F_LOOP`=8 (informativo: acaba en `JMP`, tocar con `loop = 1`) |
| +7 | ticks/s (informativo) |
| +8 / +10 / +12 | off16 del flujo del canal A / B / C |
| +14 | off16 de la tabla de instrumentos |

## Tabla de instrumentos

Hasta 64 `off16` (puede acortarse: solo hay que tener los usados), cada uno apunta a un registro de instrumento:

```
[0] dlen   bytes de datos
[1] ls     inicio del bucle de sustain (desplazamiento en los datos)
[2] le     fin del bucle (ls < le = bucle; ls == le = sin bucle)
datos: una entrada de longitud variable por tick
```

Entrada: byte base — bits 0-3 volumen, bit 4 `PSG_E_ENV` (el volumen pasa a modo envolvente), bit 5 `PSG_E_TONE`, bit 6 `PSG_E_NOISE`, bit 7 `PSG_E_EXT` (hay extras). Si hay extras sigue un byte con bit 0 `PSG_X_PITCH` (s8, desplazamiento de tono en 1/RES de semitono), bit 1 `PSG_X_NOISE` (byte, 5 bits), bit 2 `PSG_X_ENV` (byte: forma 0-3 en bits 0-3, desplazamiento `k` 0-7 en bits 4-6, bit 7 = disparar R13 en este tick); los bytes de esos extras siguen en ese orden.

Mientras la nota vive y hay bucle, al llegar a `le` se vuelve a `ls`. Al soltar (silencio) se salta a `le`. Al acabar los datos el canal calla. Una nota nueva reinicia la macro.

## Flujo de cada canal

| Byte | Significado |
|---|---|
| `$00-$5F` | nota (0..95) |
| `$60` `PSG_OP_REST` | silencio |
| `$61` `PSG_OP_HOLD` | mantener |
| `$80-$BF` `PSG_DUR(n)` | duración n = 1..64 ticks (se aplica a las notas siguientes) |
| `$C0-$FF` `PSG_INS(n)` | instrumento n = 0..63 |
| `$62` CALL off16 / `$63` RET | subrutina |
| `$64` JMP off16 | salto (fin del canal si `loop = 0`) |
| `$65` LOOP n / `$66` ENDLOOP | repetir n veces |
| `$67` STOP | fin del canal |
| `$68` TRANSP s8 | transposición **en pasos de 1/RES de semitono** |
| `$69` VOLMAX n | volumen máximo del canal |
| `$6A` MARK n | marca de sincronización (`psg_mark()`) |
| `$6B` DUR16 hi lo | duración de 16 bits |

Pila compartida de 4 niveles para CALL y LOOP. Opcodes reservados: se ignoran sin argumentos.

## Ejemplo (escala, canal A)

```c
static const unsigned char scale[] = {
    'P','S','G','1', 1, PSG_RES, 0, 50,
    0,22, 0,33, 0,34, 0,16,                     /* flujos A, B, C; instrumentos en 16 */
    0,18,                                       /* tabla: instrumento 0 en offset 18 */
    1, 0, 1, PSG_E_TONE | 15,                   /* instrumento 0: un dato, tono, volumen 15 */
    PSG_INS(0), PSG_DUR(10), 36,38,40,41,43,45,47,48, PSG_OP_STOP,   /* flujo A (22..32) */
    PSG_OP_STOP,                                /* B (33) */
    PSG_OP_STOP                                 /* C (34) */
};
```

Al calcular offsets: 16 (cabecera) + 2 por entrada de la tabla + 4 por instrumento de este ejemplo = 22.
