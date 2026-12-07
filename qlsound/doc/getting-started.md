# Primeros pasos

## 1. Qué incluir

Tres ficheros: `include/psg.h`, `src/psg_play.c`, `src/psg_board.c`. Sin dependencias salvo, en el QL, `<qdos.h>` de c68 (solo para `mt_inf`, que da la base de las variables del sistema).

```
qcc -DPLAT_QL -Iqlsound/include juego.c qlsound/src/psg_play.c qlsound/src/psg_board.c -o juego
```

Con el gancho de interrupción opcional, añade `qlsound/src/psg_irq.s` al enlace (`qcc` lo ensambla con `as68`).

Opciones de compilación (en `psg.h`): `PSG_RES` (pasos por semitono: 1, 2, 4 u 8; por defecto 4; **debe coincidir con el `RES` de la canción**), `PSG_OPT_NOISE` y `PSG_OPT_ENV` (compilar ruido / envolvente; a 0 ahorran código y las canciones que los usan se rechazan), `PSG_QLION_LEGACY` (writer de 8 accesos para la QLiont), `PSG_SYSVARS_FN=f` (función propia para localizar las variables del sistema).

## 2. Ciclo de vida

```c
#include "psg.h"

const psg_desc_t *d = psg_search();   /* 1. detectar (solo lecturas) */
if (!d) { /* sin sonido: el juego sigue */ }
else {
    psg_init(d);                      /* 2. tablas para el reloj de la placa; chip en silencio */
    psg_play(song, 1);                /* 3. empezar música (en bucle) */
}
...
psg_tick();                           /* 4. cada 1/50 s (1/60 s en NTSC) */
...
psg_stop();                           /* 5. al salir */
```

Si conoces la placa y no quieres detectarla, construye el descriptor a mano:

```c
psg_desc_t d;
psg_desc_make(&d, PSG_ID_QSOUND, 2000000UL, (volatile psg_u8 *)pia);  /* QSound a 2 MHz */
psg_init(&d);
```

## 3. El tick

`psg_tick()` avanza un tick de música: lee los flujos, actualiza el *shadow* de los 14 registros y **solo escribe al chip los que han cambiado**. No llama al sistema operativo ni a la librería de C, no multiplica ni divide. Opciones:

- desde una interrupción periódica (`MT.LPOLL`, cada 20 ms): lo ideal; la música no depende del framerate;
- desde el bucle del juego si va a framerate fijo de 50 Hz;
- con el **gancho opcional de la librería**: `psg_irq_on(psg_tick)` (de `include/psg_irq.h`; hay que enlazar `src/psg_irq.s`, ensamblado con `as68`) y `psg_irq_off()` antes de salir. Si tu programa ya tiene su propio gancho de 50 Hz, llama a `psg_tick()` desde él.

La música es una máquina de estados compartida: **no llames a la API desde el programa principal mientras una interrupción llama a `psg_tick()`** si puede darse una carrera (por ejemplo `psg_play` en mitad de un tick). Lo habitual es hacer `psg_play`/`psg_stop` fuera de la interrupción con ella inhibida, o activar una bandera que la interrupción atienda.

## 4. Música y efectos

- `psg_play(song, loop)`: música de 3 canales. `loop = 1` respeta los `JMP` del flujo; con `0` un `JMP` acaba el canal. La música se para sola cuando acaban sus tres canales.
- `psg_sfx(sfx, loop)`: un efecto es el **flujo A** de una canción `PSG1` (con sus propios instrumentos) y suena en el **canal C** del chip. Mientras suena, el flujo C de la música no avanza ni suena, así que **la música no debe usar el canal C**. Sin prioridades: las decide quien llama. `psg_stop()`/`psg_play()` no cortan el efecto.
- `psg_pause(PSG_HOLD|PSG_MUTE)` / `psg_resume()`; `psg_fade(speed)`; `psg_mark()` para sincronizar el juego con la música (opcode `MARK n`).

## 5. Dónde conseguir canciones

- Convertir un módulo PT3: `python3 tools/pt3conv.py cancion.pt3 cancion.bin` ([converter.md](converter.md)). Incrusta el `.bin` en tu programa (array en C, fichero cargado a memoria, `incbin`…).
- Escribir a mano (efectos cortos): [song-format.md](song-format.md). Ejemplo en `examples/psg_minimal.c`.

Los datos de la canción pueden estar en cualquier dirección (los flujos son bytes sin alineación). Las tablas internas de palabras las crea la librería en direcciones pares.

## 6. Verificar

    make test        # PC: periodos contra el oráculo, canción, envolvente, pausa, fade, loop, SFX
    make example     # examples/psg_ql.c para probar en la máquina real

Cuando pruebes en una placa real, `psg_ql.c` imprime la placa detectada y toca una escala con pausa y fade.
