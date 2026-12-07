# Conversor PT3 → PSG1 (`tools/`)

    python3 tools/pt3conv.py cancion.pt3 salida.bin [--res 4] [--verify] [--clock 750000|2500000] [--no-bias]

Necesita Python 3; con `--verify` también un `cc` en el PATH.

| Fichero | Función |
|---|---|
| `pt3conv.py` | Simula el módulo PT3 (intro + una pasada del bucle en régimen), parte cada canal en segmentos (nota, silencio, cambio de fila), convierte cada segmento en una macro por tick, deduplica macros, busca el bucle de sustain y funde las más parecidas si pasan de 64 instrumentos. Un cuadro = un tick, así que el *speed* queda resuelto. |
| `pt3play.py` | Reproductor de PT3 en Python (traducción de `QL_Mac/src/qamp/pt3.c`). |
| `pt3_tables.py` | Tablas de notas y volumen. |
| `check_pt3play.sh` | Compara `pt3play.py` con el reproductor C de QL_Mac (variable `MAC`). |

Opciones: `--res` (RES de la canción; debe coincidir con `PSG_RES`), `--clock` (reloj para el aviso de notas recortadas), `--verify` (compila el player en C y compara su traza con la de PT3: sonando/no, tono en centésimas, volumen, ruido, envolvente), `--no-bias` (desactiva el `TRANSP` inicial que compensa la tabla 0 de PT3, que queda 150 centésimas por encima del la = 440).

El informe de pérdidas sale por stderr.

## Límites conocidos

- Sin subpatrones (`CALL/RET`): los flujos son lineales; la deduplicación es solo de macros.
- Resultado en 11 módulos reales: sin pérdidas en los sencillos (`tests/data/demo.pt3`); en los complejos se pasa de 64 instrumentos (fusiones), el modo de envolvente `T>>k` no cubre periodos arbitrarios, y a veces el binario pesa más que el PT3. Peor caso: 10 % de canal-ticks que suenan en uno y no en el otro.
- A 2,5 MHz las notas 0–2 se recortan a 4095 (el conversor avisa).
