# api\_sound — API de sonido para juegos en Sinclair QL

Nov 18, 2026 · @Alvaro

## 1. Propósito, alcance y convenciones

`api_sound` especifica un motor de música para juegos de Sinclair QL (CPU 68000/68008) sobre un PSG compatible con el AY-3-8910. Un LLM que lea este documento debe poder implementar el player (versiones C, C con ensamblador, ensamblador pura) y el conversor en Python sin más contexto.

**Alcance actual:** música de 3 canales, entrada principal PT3, formato binario propio y API con pausa/mute. **Fuera de alcance por ahora:** efectos de sonido (SFX) y compatibilidad MIDI como prioridad.

**Objetivo de ingeniería:** mínimo consumo de memoria y de ciclos de CPU por tick. Cuando haya que elegir, se prefiere menos accesos a memoria y menos escrituras al chip.

**Etiquetas de estado** usadas en todo el documento:

- **\[DECIDIDO\]**: confirmado por el autor del proyecto. Es un requisito, no se cambia sin consultar.
- **\[BORRADOR\]**: propuesta razonada, pendiente de validar al implementar. Se puede ajustar si se documenta el motivo.
- **\[PENDIENTE\]**: sin decidir. No inventar la respuesta: preguntar al autor o marcarla como supuesto explícito.

Si un dato necesario no aparece aquí, no se debe suponer: se pregunta o se declara como supuesto.

## 2. Plataforma objetivo y restricciones

La plataforma es el Sinclair QL con un PSG compatible con el AY-3-8910 añadido como tarjeta o implementado en un core. Hay fragmentación de modelos: cambian la frecuencia del chip y la forma de acceder a sus registros. **\[DECIDIDO\]** El player nunca toca el hardware directamente: solo rellena un *shadow* de registros y un *writer* intercambiable los vuelca.

**Restricciones de la CPU 68000/68008**

- El QL original lleva un 68008 (bus de datos de 8 bits): cada acceso a palabra o larga cuesta el doble o más. Medir el coste en accesos a memoria, no en ciclos fijos, y minimizar accesos a palabra y larga.
- Un acceso a palabra o larga en dirección impar provoca *address error*. Los streams de música son de **bytes sin alineación**; los argumentos de 16 bits se leen byte a byte. Las tablas de palabras van en direcciones pares.
- En el QL original la memoria de pantalla (primeros 32 KB de RAM) frena a la CPU. Conviene situar código, datos y shadow fuera de esa zona. **\[BORRADOR\]** Verificar según el modelo.
- Con el player en C hay que usar la ABI del compilador; en ensamblador se usa la convención de la sección 9.

**Placas y relojes soportados** **\[DECIDIDO\]** (relojes de 0,75, 2 y 2,5 MHz; 1,77 y 1 MHz posibles en el futuro). Los datos de detección y escritura salen del código de referencia de Marble Madness QL (nostromo20, `music.asm`), que a su vez sigue la capa AY del port de Lemmings; deben contrastarse en hardware real.

| Placa | Reloj PSG | Detección (solo lecturas) | Escritura de un registro (d0 = registro, d2 = valor) |
| --- | --- | --- | --- |
| QSound | 0,75 MHz | Variable de sistema `SV.AYJMP` (offset $164) distinta de cero, y `SV_RAMT` (offset $20) no superior a $C2000 | 6 `move.b` en $C2000: dato, control $0F/$0A, valor, control $0E/$0A (control en +2) |
| QIMSI Gold | 2 MHz | Byte en $1C000 igual a 2 durante 8 lecturas seguidas (solo si no hay vector QSound) | 1 `move.b`: registro n en $1C440 + 4·n |
| PiStorm | 0,75 MHz | Larga en $1C0C8 igual a "QLPS" ($514C5053) | 2 `move.b` en $1C140: selección en +0, dato en +1 |
| QLion / Next | 2,5 MHz | Palabra en $80001E igual a "L0" ($4C30) o "N1" a "N3" ($4E31 a $4E33). En un 68008 (bus de 20 bits) esa lectura cae en la ROM y no tiene efectos | 8 `move.b` en $800028 (control en +2): latch con 5, 5, 0 y valor con 4, 4, 0 |

Orden de sondeo del código de referencia: QLion/Next, PiStorm, QSound, QIMSI Gold. Si ninguna coincide, no hay PSG. El coste de escribir un registro va de 1 acceso (QIMSI) a 8 (QLion), así que **escribir solo lo que cambia es obligatorio**.

**El reloj no se puede medir por software**: el AY no tiene registro que lo refleje. Sale de la placa identificada, de una variable del sistema o del usuario.

## 3. Resumen de decisiones cerradas

Estas son las decisiones del autor; cada una se desarrolla en la sección indicada. Las filas \[BORRADOR\] son propuestas aún sin validar con código.

| Tema | Decisión | Estado | Sección |
| --- | --- | --- | --- |
| Formato | Formato binario propio; PT3 y MIDI solo como entrada, convertidos con scripts de Python. Nunca MIDI a PT3 | DECIDIDO | 4, 10 |
| Implementaciones | Tres versiones del player (C, C con ensamblador optimizado, ensamblador) sobre el mismo formato y la misma estructura de estado | DECIDIDO | 4, 9 |
| Acceso al chip | Shadow de R0 a R13 más writer intercambiable por placa; escritura solo de registros que cambian | DECIDIDO | 5 |
| Detección | `psg_search()` detecta la placa y devuelve descriptor con id, reloj y writer; `psg_init` también acepta reloj manual | DECIDIDO | 5 |
| Reloj | Tabla de periodos calculada en `psg_init` según el reloj; el formato guarda alturas, no periodos | DECIDIDO | 5 |
| Tono | Dominio de altura: nota·RES + offset de 1 byte con signo, consulta a tabla; RES = 4 por defecto | DECIDIDO | 6 |
| Notas | 96 notas (las de PT3); no se amplía; MIDI no es prioridad | DECIDIDO | 7, 10 |
| Instrumentos | Macros por tick: volumen, pitch, ruido y mixer; envolvente hardware opcional (opción D) | DECIDIDO | 6 |
| Envolvente hardware | Solo modo relativo al periodo del tono; el absoluto queda para más adelante | DECIDIDO | 6 |
| Patrones | Un stream de bytes por canal, sin lista de órdenes, duraciones en ticks resueltas por el conversor, sin tempo en ejecución | DECIDIDO | 7 |
| Ticks perdidos | Se ignoran: sin recuperar, sin acelerar, sin saltar música | DECIDIDO | 8 |
| Pausa | `psg_pause` congela el estado, con variante HOLD o MUTE; `psg_resume` reanuda | DECIDIDO | 8 |
| Concurrencia | Contador `lock`; el tick retorna sin hacer nada si está activo | DECIDIDO | 8 |
| API | `psg_search`, `psg_init`, `psg_play`, `psg_stop`, `psg_pause`, `psg_resume`, `psg_tick`, `psg_fade`, `psg_mark` | DECIDIDO | 9 |
| SFX | Aplazados; de momento solo música | DECIDIDO | 12 |
| Mapa de opcodes y cabecera | Esquema detallado de la sección 7 | BORRADOR | 7 |
| Ruido y envolvente entre canales | Prioridad fija A > B > C para el ruido; dueño de la envolvente: canal de menor índice | BORRADOR | 6 |

## 4. Arquitectura general

&#91;embedded content: arquitectura · 8 etapas, de PT3 al PSG\]

El player no conoce PT3 ni MIDI: solo lee el binario propio. Añadir otro formato de entrada exige únicamente otro script de conversión. **\[DECIDIDO\]**

**Scripts de Python**

1. PT3 a representación intermedia (eventos por tick, independiente del chip).
2. MIDI a la misma representación, con un fichero de mapeo (instrumento GM a instrumento propio; batería a ruido más envolvente). Mejor esfuerzo, no es prioridad.
3. Representación intermedia a binario propio, con optimizaciones: deduplicar patrones, tablas y deltas.

**Por qué no usar PT3 directamente en el QL**

- Está pensado para un chip concreto y para Vortex Tracker, no para minimizar ciclos.
- Interpretar patrones comprimidos, ornamentos, samples y tablas de notas cuesta CPU, y el replayer ocupa del orden de 1,5 a 2 KB (cifra aproximada).

**Por qué no convertir MIDI a PT3**

- MIDI no tiene instrumentos ni envolventes hardware y es polifónico; reducirlo a 3 canales obliga a decidir arpegios, prioridades y percusión.
- Esa decisión se toma una sola vez, hacia el formato propio.

**Diseño elegido** (híbrido de memoria y CPU): un stream de comandos por canal, una tabla de instrumentos con macros por tick y subpatrones reutilizables. Los eventos son bytes simples, sin parseo complejo.

## 5. Backend, detección y tabla de periodos

**Shadow y flush \[DECIDIDO\]**

- El player escribe solo en un shadow de 14 bytes (R0 a R13). Una rutina `flush` independiente compara el shadow con una copia de lo que tiene el chip y llama al writer solo para los registros que cambiaron.
- Contrato del writer (como en el código de referencia): registro en `d0.b`, valor en `d2.b`, el writer solo puede usar `a1` y `d3`. **\[BORRADOR\]**
- R13 (forma de envolvente) es la excepción: escribirlo reinicia la envolvente. Se escribe solo cuando el player marca un disparo nuevo, no por simple diferencia ni cada tick.
- El writer se elige en `psg_init`: puntero a rutina, o parcheo de la llamada si se quiere evitar la indirección.

**`psg_search()` \[DECIDIDO\]**

- Detecta la placa con las sondas de la sección 2 (solo lecturas, en orden seguro) y devuelve un descriptor `{id, reloj, writer}`.
- El código de referencia no lee los registros del chip: identifica la placa por firmas de memoria o variables del sistema. Sondear direcciones sin hardware puede dar error de bus en algunos modelos, así que solo se prueban las direcciones de la lista y en modo supervisor.
- `psg_init(desc)` acepta también un descriptor construido a mano, para forzar placa y reloj.

**Tabla de periodos \[DECIDIDO\]: se calcula en `psg_init` según el reloj**

- Tamaño: 96·RES palabras (768 bytes con RES = 4), en dirección par. Se indexa con la altura `pitch = nota·RES + offset`, acotada a \[0, 96·RES − 1\].
- Frecuencia de cada nota: nota 0 es el do más grave de PT3 (aprox. 32,7 Hz) y la nota 45 es el la a 440 Hz, con `f = 440·2^((nota − 45)/12)`. **\[BORRADOR\]** Contrastar con una tabla de PT3.
- Periodo: `periodo = redondeo(reloj / (16·f))`, acotado a \[1, 4095\] (12 bits).
- Cálculo en el 68000 **\[BORRADOR\]**: obtener solo la octava más grave con aritmética entera de punto fijo (4 bits fraccionarios de guarda), derivar las demás con desplazamiento a la derecha y redondear una sola vez al final. Solo se ejecuta en init, el coste no importa.
- **Oráculo de pruebas:** el script de Python que genera la misma tabla para cada reloj. El init del 68000 debe coincidir con él con diferencia de como mucho 1 en el periodo.

**Rango útil por reloj** (periodo de 12 bits):

| Reloj | Nota más grave sin recorte | Observación |
| --- | --- | --- |
| 0,75 MHz | aprox. 11 Hz, cubre toda la tabla | Error de afinación grande en agudos (más de 15 centésimas por encima de \~1 kHz) |
| 1 MHz | aprox. 15 Hz, cubre toda la tabla | Posible en el futuro |
| 1,77 MHz | aprox. 27 Hz, cubre toda la tabla | Posible en el futuro |
| 2 MHz | aprox. 30,5 Hz, cubre toda la tabla | Reloj de la QIMSI Gold |
| 2,5 MHz | aprox. 38 Hz, las notas 0 a 2 se recortan | Error de afinación notable solo por encima de \~3 kHz |

El conversor debe avisar de las notas que quedan fuera de rango o muy desafinadas para cada reloj objetivo, y puede transponer octavas si conviene.

**Ruido y envolvente: periodos absolutos \[BORRADOR\]**

- El periodo de ruido (5 bits) es absoluto y cambia el timbre de la percusión según el reloj. Opción elegida para la API: tabla pequeña de 31 valores escalada en init según `reloj / reloj_referencia`.
- El código de referencia usa otra vía: periodos guardados para 2 MHz y convertidos al escribir con suma y desplazamiento (3/8 para 0,75 MHz, 5/4 para 2,5 MHz), con caché. Con 1,77 MHz ya no basta un desplazamiento y haría falta un `mulu` con factor precalculado en init.

## 6. Modelo de sonido: altura, instrumentos, ruido y envolvente

**Altura (pitch) con una sola forma \[DECIDIDO\]**

- Toda la altura se calcula en un dominio entero de fracciones de semitono: `pitch = nota·RES + offset` (más vibrato, portamento y transposición·RES). El offset por tick es un byte con signo en esas mismas unidades.
- El periodo sale de una única lectura de palabra: `tabla[pitch]`. Por tick: leer, sumar, acotar el rango y leer la tabla. Sin multiplicaciones ni divisiones.
- Arpegios = offsets múltiplos de RES. Detune, vibrato y portamento = offsets o incrementos pequeños. Todo es independiente del reloj, porque solo la tabla depende de él.
- `RES = 4` por defecto (25 centésimas por paso; offset de ±31 semitonos). Es una constante de compilación, y la cabecera de la canción la repite para detectar desajustes.

| RES | Paso | Tabla de periodos |
| --- | --- | --- |
| 2 | 50 centésimas | 384 bytes |
| 4 (por defecto) | 25 centésimas | 768 bytes |
| 8 | 12,5 centésimas | 1,5 KB |

Limitación conocida: en agudos con reloj bajo el redondeo del periodo manda sobre RES, y en graves ocurre lo contrario.

**Instrumentos: macros por tick \[DECIDIDO\]**

Se eligió el nivel de macros de volumen, pitch y ruido/mixer (estilo samples y ornamentos de PT3), con envolvente hardware opcional. Se descartaron solo volumen (demasiado plano para convertir PT3) y envolventes paramétricas (más difíciles de aproximar desde samples de PT3).

- **Cabecera de instrumento \[BORRADOR\]:** flags de lo que usa (ruido, pitch, envolvente, vibrato), longitud y punto de bucle.
- **Entrada por tick \[BORRADOR\]:** un byte base con volumen de 4 bits, bits de tono y ruido activos en el mixer y un bit "hay bytes extra". Bytes opcionales solo si hacen falta: offset de pitch (s8), periodo de ruido (5 bits) y parámetros de envolvente (forma y periodo relativo).
- **Fin de macro:** bucle de sustain mientras dure la nota; al soltarla sale por la cola.
- **Compilación condicional:** la cabecera de la canción indica qué usa (ruido, vibrato, envolvente). El player se compila o ensambla (`#if` o `ifne`) solo con esas partes, de modo que una canción simple no paga el coste de la envolvente.

**Volumen**

El volumen de salida está limitado por el máximo del canal (`VOLMAX`) y por el fade global (`psg_fade`). **\[PENDIENTE\]** Fórmula exacta (resta saturada o escala) al implementar; debe ser barata y no usar divisiones.

**Mixer R7 \[BORRADOR\]**

Se recalcula cada tick a partir de los bits de tono y ruido de la macro de cada canal y se escribe una vez, solo si cambia.

**Ruido (R6) \[BORRADOR\]**

- Hay un único generador de ruido compartido por los 3 canales.
- Cada macro puede pedir un periodo de ruido de 5 bits. Si varios canales lo piden, gana siempre el mismo por prioridad fija A > B > C: se procesan los canales en orden inverso para que el último en escribir sea el A.
- El conversor debe avisar de los conflictos y colocar la percusión en un solo canal.

**Envolvente hardware, opción D \[DECIDIDO como opcional\]**

- Hay un único generador de envolvente (R11 y R12 para el periodo, R13 para la forma), compartido por los 3 canales. La macro activa el modo envolvente en el volumen del canal (bit 4) y fija la forma.
- Dueño de la envolvente **\[BORRADOR\]**: el canal de menor índice que la pida; los demás vuelven a su volumen normal.
- R13 se escribe solo al empezar la nota. R11 y R12 se escriben cuando cambian, con el mismo diff que el resto.
- **Periodo relativo al del tono \[DECIDIDO\]:** `T >> k` con un desplazamiento de octavas. Sigue la nota solo, escala con el reloj sin hacer nada y cuesta un desplazamiento y una resta. Cubre el bajo tipo *buzz* de PT3.
- **Periodo absoluto \[PENDIENTE\]:** para sirenas y barridos independientes del tono. Dependería del reloj y habría que escalarlo con el factor de init. Se añadiría más adelante como un flag más de la macro, solo si aparecen canciones PT3 que lo necesiten.

## 7. Formato binario de canción

El esquema de patrones es **\[DECIDIDO\]**: un stream de bytes por canal, sin lista de órdenes aparte, con duraciones en ticks ya resueltas por el conversor y sin tempo en ejecución. La numeración concreta de opcodes y la cabecera son **\[BORRADOR\]**: se fijan en la primera implementación y deben quedar idénticas en el conversor y en las tres versiones del player.

**Principios**

- Tres streams de bytes (canales A, B, C), sin alineación. Los argumentos de 16 bits se leen byte a byte, en big-endian **\[BORRADOR\]**.
- El orden de la canción es un patrón más, que solo contiene llamadas (`CALL`). No hay lista de órdenes.
- Cada canal tiene su propia cuenta atrás en ticks. La mayoría de ticks solo ejecutan la macro del instrumento y no leen el stream.
- La duración y el instrumento son estado persistente del canal: una nota ocupa 1 byte.
- El player no tiene concepto de *speed*: el conversor traduce el *speed* de PT3 (y sus cambios) a ticks enteros, repartiendo el redondeo para que el error no se acumule.

**Cabecera \[BORRADOR\]**

- Versión del formato y valor de `RES` (el player lo compara con el suyo).
- Flags de lo que usa la canción: ruido, vibrato/portamento, envolvente hardware.
- Ticks por segundo, solo informativo (50 o 60).
- Offsets de los tres streams y de la tabla de instrumentos.
- **\[PENDIENTE\]** Si los offsets son absolutos desde el inicio de la canción (recomendado, límite de 64 KB por canción) o relativos, y si se incluye el rango de pitch usado para recortar la tabla de periodos.

**Mapa de opcodes (1 byte) \[BORRADOR\]**

| Rango | Significado |
| --- | --- |
| $00 a $5F | Nota 0 a 95 (usa la duración actual) |
| $60 | Silencio (suelta la nota, usa la duración actual) |
| $61 | Mantener (alarga la nota sin reiniciarla) |
| $62 a $7F | Comandos (tabla siguiente) |
| $80 a $BF | Fija la duración actual a (opcode − $80) + 1, es decir 1 a 64 ticks |
| $C0 a $FF | Fija el instrumento actual a (opcode − $C0), es decir 0 a 63 |

Los dos bits altos bastan para decodificar: `0x` nota o comando, `10` duración, `11` instrumento.

**Comandos ($62 a $7F), numeración orientativa \[BORRADOR\]**

| Opcode | Comando | Argumentos | Función |
| --- | --- | --- | --- |
| $62 | CALL | off16 | Llama a un subpatrón; pila de 4 niveles |
| $63 | RET | ninguno | Vuelve del subpatrón |
| $64 | JMP | off16 | Salto; sirve de bucle de canción con el punto de bucle donde se quiera |
| $65 | LOOP | n | Repite n veces hasta el ENDLOOP; comparte la pila con CALL |
| $66 | ENDLOOP | ninguno | Fin del bucle |
| $67 | STOP | ninguno | Fin del canal |
| $68 | TRANSP | s8 | Transposición en semitonos |
| $69 | VOLMAX | n | Volumen máximo del canal |
| $6A | MARK | n | Marca de sincronización que el juego puede leer con `psg_mark` |
| $6B | DUR16 | 2 bytes | Duración larga en ticks |
| $6C | SLIDE | por definir | Portamento hacia otra nota **\[PENDIENTE\]** |
| $6D a $7F | Reservados |  | Eventos globales de ruido y envolvente, y ampliaciones |

**Límites que impone el formato:** 96 notas, 64 instrumentos, 64 duraciones directas, 4 niveles de anidamiento.

**Ejemplo ilustrativo \[BORRADOR\]** (con la numeración orientativa anterior): `C1 87 24 28 2B 60 67` = instrumento 1, duración 8 ticks, notas 36, 40 y 43, silencio de 8 ticks, fin del canal.

## 8. Motor de reproducción

**Tick \[DECIDIDO\]:** cada llamada a `psg_tick()` avanza exactamente un tick. El API no se apropia de la interrupción: quien llame (interrupción de 50/60 Hz, tarea de polling de QDOS/SMSQ o el bucle del juego) decide cuándo.

**Secuencia de un tick \[BORRADOR\]**

1. Si `lock` es distinto de cero o el player está en pausa, retornar de inmediato.
2. Para cada canal (en orden C, B, A, para que A gane en el ruido): si la cuenta atrás de la nota llegó a 0, leer opcodes del stream hasta consumir una nota o silencio (fija la nueva cuenta atrás a la duración actual).
3. Ejecutar una entrada de la macro del instrumento: volumen, offset de pitch, ruido, envolvente.
4. Calcular `pitch`, acotarlo y leer el periodo en la tabla. Aplicar `VOLMAX` y fade. Escribir en el shadow.
5. Recalcular R7, ruido y envolvente (si está compilada la opción D).
6. `flush`: escribir al chip solo los registros que cambiaron.

Coste esperado: unas pocas lecturas de byte por canal activo, una lectura de macro y una de tabla por canal, y la escritura de hasta 14 registros (menos con diff).

**Estado \[BORRADOR\]**

- **Por canal:** puntero al stream, ticks restantes, duración actual, instrumento y posición en su macro, pitch actual, transposición, volumen máximo y pila de 4 niveles para `CALL` y `LOOP`. Se accede con `(An)+d16` desde un registro base, con los datos del tick en registros de datos. `movem` solo si compensa.
- **Global:** shadow de R0 a R13, copia del estado del chip para el diff, tabla de periodos, puntero al writer, flags (`lock`, pausa, `dirty`), fade y última marca.
- Las tres versiones del player (C, C con ensamblador, ensamblador) comparten esta estructura y el formato de datos.

**Ticks perdidos \[DECIDIDO\]:** se ignoran. El player sigue como si no hubiera pasado nada: sin ticks de recuperación, sin acelerar y sin saltar trozos de música. Si pierde ticks, la música se retrasa. Es responsabilidad del programa principal mantener estables las interrupciones o pausar antes de una operación larga.

**Concurrencia: contador `lock` \[DECIDIDO\]**

- Cada función del API que se llama desde el programa principal sube `lock` al entrar y lo baja al salir. `psg_tick()` retorna sin hacer nada si lo ve activo; ese tick se pierde, según la política anterior.
- No requiere modo supervisor ni enmascarar interrupciones. Cada modificación del contador es una única instrucción de lectura-modificación-escritura (`addq.b` y `subq.b` sobre memoria), y la CPU no atiende interrupciones en mitad de una instrucción.
- Evita escrituras entrelazadas al chip entre el programa principal y la interrupción.

**Pausa y reanudación \[DECIDIDO\]**

- `psg_pause(PSG_HOLD | PSG_MUTE)`: congela el estado (posiciones, contadores, macros) y `psg_tick()` retorna casi al instante.
- `PSG_MUTE`: se fuerza silencio en el chip (mixer R7 con todos los canales apagados) y el shadow queda intacto. El código de referencia de Marble Madness usa otra técnica equivalente: cambiar el puntero del writer por un envoltorio que fuerza R8 a R10 a 0.
- `PSG_HOLD`: el chip conserva sus últimos registros. El tono sostenido sigue sonando y la envolvente hardware sigue ciclando, así que solo sirve para pausas muy cortas.
- `psg_resume()`: marca todo el shadow como sucio para reescribirlo en el siguiente tick. R13 se reescribe solo si la envolvente estaba activa, porque reescribirlo la reinicia.
- Contrato para el programa principal: antes de bloquear interrupciones o tardar más de un tick (por ejemplo, un redibujado largo), llamar a `psg_pause(PSG_MUTE)`.

**Fade y marcas \[BORRADOR\]**

- `psg_fade(velocidad)`: baja el volumen máximo global cada N ticks hasta el silencio (HeroQuest lo hace cada 5 frames).
- `psg_mark()`: devuelve el valor de la última marca `MARK n` ejecutada, para sincronizar el juego con la música.

## 9. API pública y ABI

La lista de funciones es **\[DECIDIDO\]**. Los tipos, valores de retorno y la ABI de ensamblador son **\[BORRADOR\]**.

| Función | Qué hace |
| --- | --- |
| `psg_search()` | Detecta la placa (sección 5) y devuelve un descriptor `{id, reloj, writer}`, o 0 si no hay PSG |
| `psg_init(desc)` | Fija el writer, calcula la tabla de periodos y de ruido según el reloj, deja el chip en silencio |
| `psg_play(song, loop)` | Empieza la canción; `loop` indica si al llegar al final se reinicia |
| `psg_stop()` | Detiene la música y silencia el chip |
| `psg_pause(modo)` | Congela la reproducción; modo `PSG_HOLD` o `PSG_MUTE` |
| `psg_resume()` | Reanuda desde donde estaba |
| `psg_tick()` | Avanza un tick; se llama desde la interrupción o el bucle del juego |
| `psg_fade(velocidad)` | Fade-out opcional del volumen máximo global |
| `psg_mark()` | Última marca de sincronización ejecutada |

**Reglas de uso**

- `psg_tick()` no debe llamar a trampas de QDOS ni depender del sistema operativo, porque puede ejecutarse dentro de una interrupción. Debe preservar todos los registros.
- Las demás funciones usan el contador `lock` (sección 8) y se llaman solo desde el programa principal.
- Las tres versiones del player (C, C con ensamblador, ensamblador) exponen exactamente esta API y comparten formato de datos y estructura de estado.
- **\[PENDIENTE\]** Cómo interactúa `loop` con los comandos `JMP` del stream: propuesta, que `loop = 0` pare en el primer `STOP` o salto de bucle y `loop = 1` los respete.

**Convención de ensamblador \[BORRADOR\]**

- Argumentos en `d0` (valor) y `a0` (puntero); valor de retorno en `d0`.
- `psg_tick` preserva todos los registros. Las demás funciones pueden usar `d0`, `d1`, `a0` y `a1` como registros de trabajo.
- Dentro del player, las variables globales se alcanzan con un registro base propio y los canales con `(An)+d16`. Un solo registro base reduce el coste en el 68008.
- Las tablas lejanas se alcanzan con `lea` y `adda.l`, porque el direccionamiento relativo al PC llega solo a 16 bits.
- La versión C usa la ABI estándar del compilador que se utilice.

**Ejemplo de uso en C \[BORRADOR\]**

```c
psg_desc_t *d = psg_search();
if (d) {
    psg_init(d);
    psg_play(song_data, 1);
}

/* en la interrupción de 50 Hz o en el bucle del juego: */
psg_tick();

/* antes de un redibujado largo: */
psg_pause(PSG_MUTE);
/* ... redibujar ... */
psg_resume();
```

## 10. Conversores: PT3 principal, MIDI mejor esfuerzo

PT3 es la entrada principal y el conversor MIDI queda para el final, con poca ambición. Ambos escriben el binario de la sección 7 pasando por la representación intermedia.

**Estrategia del conversor PT3 \[BORRADOR\]**

- **Conversión estructural:** mapear patrones, samples y ornamentos de PT3 a patrones e instrumentos propios. Es compacto y conserva la reutilización, pero pierde lo que no encaja.
- **Validación por simulación:** emular el player de PT3 en Python y grabar los registros tick a tick; simular también nuestro formato en Python; comparar la traza con la original y medir la diferencia en pitch y volumen. Sirve como test de regresión automático del conversor.
- **Informe de pérdidas:** el conversor debe avisar de cada aproximación o descarte.

**Qué se mapea bien**

| Elemento de PT3 | Destino |
| --- | --- |
| 96 notas | 96 notas, directo |
| Ornamentos (offsets en semitonos por tick) | Offset de pitch de la macro, múltiplo de RES |
| *Speed* y sus cambios | Duraciones en ticks enteros, con el redondeo repartido |
| Columna de volumen y volumen del sample | Volumen de la macro y `VOLMAX` |
| Ruido | Ruido en la macro del instrumento |

**Qué se pierde o se aproxima (cada caso va al informe de pérdidas)**

- **Desplazamientos de tono de los samples:** están en periodos absolutos y suenan distinto según la nota; nuestros offsets son proporcionales. El conversor aproxima respecto a una nota de referencia o parte el instrumento por rango de notas.
- **Acumulación de tono** en samples y deslizamientos: hay que expandirlos a offsets explícitos por tick. Verificar el comportamiento exacto contra el replayer de PT3.
- **Envolvente hardware:** solo cabe si su periodo guarda una relación estable con el tono, porque nuestro modo es relativo. Si no, se aproxima o se descarta con aviso.
- **Tablas de notas de PT3** (hay varias): se usan solo como índices; el detune propio de cada tabla desaparece.
- **Conflictos de ruido y envolvente** entre canales: se resuelven con la prioridad fija de la sección 6 y se avisa.

**Scripts auxiliares \[BORRADOR\]**

- Generador de la tabla de periodos por reloj (oráculo de pruebas del `psg_init`, sección 5).
- Aviso de notas fuera de rango o desafinadas para cada reloj objetivo, con transposición de octavas opcional.
- Casos de prueba: usar PT3 reales del autor para ver qué características se usan de verdad, sobre todo la envolvente hardware, y priorizar el esfuerzo en ellas. **\[PENDIENTE\]** El autor aún no ha aportado PT3 de prueba.

**Conversor MIDI \[BORRADOR\]**

Mejor esfuerzo: 3 pistas asignadas a los 3 canales con un fichero de mapeo de instrumentos (GM a instrumento propio; batería a ruido más envolvente). Sin asignación dinámica de voces.

## 11. Lecciones de los ejemplos analizados

Se analizaron dos players existentes para QL, aportados por el autor. Ninguno es un formato genérico, pero sirven de referencia práctica. Un LLM que implemente este API puede consultarlos como modelo de estilo de código.

- **Marble Madness QL** (nostromo20, `src/music.asm` y `music.inc`): port a 68000 del driver del Atari ST, en ensamblador.
- **HeroQuest QL** (alvaroalea, `src/music.c` y `music.h`): traducción a C del reproductor del Spectrum 128K (Z80), con los efectos de borde del original.

| Aspecto | Marble Madness QL | HeroQuest QL |
| --- | --- | --- |
| Origen | Driver del Atari ST | Reproductor del Spectrum 128K |
| Datos de música | Eventos de 2 bytes sin compresión: nota o reposo o comando, y un byte con duración, ligadura y acorde. Bucles con profundidad 4, sin subrutinas | Lista de patrones por canal con bucles, subpatrones, saltos, transposición y marca de sincronización; notas de 1 byte con duración e instrumento como estado |
| Instrumentos | Macros de solo volumen por tick con bucle de sustain | 32 instrumentos con tono en semitonos, ruido, lista de volumen con duraciones, vibrato con retardo y ráfaga de ruido; portamento entre notas |
| Envolvente hardware | No (solo escribe R0 a R10) | No (solo escribe R0 a R10) |
| Voces y canales | 4 voces sobre 3 canales; cada nota nueva roba el canal al que le queda menos tiempo | 3 canales |
| SFX | Programa de registros con esperas y un barrido de periodo; roba el canal C | Reproduce frame a frame escrituras grabadas del original; solo suenan con la música desactivada |
| Reloj | Periodos de referencia a 2 MHz convertidos al escribir (3/8 y 5/4) con caché | Tablas generadas por el empaquetador de Python para el reloj de la QSound |
| Escritura al chip | Solo registros cambiados | Sin comparar; vuelca dos veces por frame |
| Ticks perdidos | Sin recuperación | Los recupera (hasta 3 seguidos) sin escribir al chip |

**Qué se aprovecha**

- **Backend por placa** con writer intercambiable y detección por firmas (sección 2).
- **Escritura solo de lo que cambia.** Es imprescindible: un registro cuesta de 1 a 8 accesos de bus según la placa.
- **Mute que mantiene el estado** corriendo en silencio, y un halt aparte.
- **Retorno inmediato del tick** cuando está desactivado, y secuenciador que corre solo cuando vence la cuenta atrás.
- **Contador `lock`** (HeroQuest): el programa principal lo sube mientras toca el estado y la interrupción salta ese tick. Evita la carrera sin enmascarar interrupciones.
- **Modelo de datos de HeroQuest** (patrones, subpatrones, macros de tono, ruido y volumen): es el destino natural de la conversión desde PT3. El de Marble Madness (eventos de 2 bytes sin compresión) gasta más memoria.
- **Extras:** fade-out (HeroQuest baja el volumen máximo cada 5 frames) y marcas de sincronización.
- **Detalles de 68008:** un solo registro base a las variables globales, y `lea` con `adda.l` para tablas lejanas.

**Qué no copiar**

- La escritura sin diff y el doble volcado por frame de HeroQuest: son del orden de 20 a 26 escrituras de registro por frame (estimación), más de 100 accesos de bus en QSound.
- La emulación de direcciones de 16 bits con macros y las rutinas de multiplicación y división por software de la traducción a C. En 68000 se usan `mulu` y `divu`, o mejor se precalculan los pasos en el conversor.
- La política de ticks perdidos de HeroQuest, contraria a la decidida aquí (sección 8).
- La temporización fraccionaria `k·tempo + m` de Marble Madness: aquí el conversor resuelve todo a ticks enteros.
- La asignación dinámica de 4 voces a 3 canales en ejecución: aquí se hace, si hace falta, en el conversor.

## 12. Pendiente, fuera de alcance y cuestiones abiertas

**Fuera de alcance por decisión del autor**

- **Efectos de sonido (SFX):** aplazados; de momento solo un motor de música completo. El diseño no debe impedir añadirlos después: el canal C queda libre de reservas y cada canal es una única estructura de estado. Propuesta aparcada, sin decidir: un SFX como mini-stream del mismo motor (mismos opcodes e instrumentos, pitch en vez de periodos), una voz que roba el canal C mientras suena, con prioridad por efecto y funciones `psg_sfx(id, prio)`, `psg_sfx_stop()` y `psg_sfx_playing()`. La música del canal robado sigue contando por debajo con la salida suprimida.
- **MIDI:** no es prioridad; no se amplía el rango de 96 notas por MIDI.

**Cuestiones abiertas**

| Tema | Qué falta | Propuesta actual |
| --- | --- | --- |
| Presupuesto | El autor no ha fijado ciclos por tick ni RAM y ROM disponibles | Medir en accesos a memoria y minimizarlos |
| Cabecera | Offsets absolutos o relativos; si lleva el rango de pitch para recortar la tabla | Offsets absolutos desde el inicio de la canción |
| Opcodes | Numeración definitiva de comandos y parámetros de `SLIDE` | Tabla orientativa de la sección 7 |
| Macro | Disposición exacta de bits y bytes extra de cada entrada | Sección 6 |
| Volumen | Fórmula de combinación de macro, `VOLMAX` y fade | Debe ser barata y sin divisiones |
| Loop | Cómo interactúa `loop` de `psg_play` con `JMP` y `STOP` | `loop = 0` para en el primer final, `loop = 1` respeta los saltos |
| Envolvente | Modo de periodo absoluto | Solo si aparecen PT3 que lo necesiten |
| Relojes futuros | 1,77 MHz y 1 MHz: no se conoce la placa ni su forma de acceso | Escalado con factor precalculado en init |
| Ruido | Tabla en init o conversión al escribir con caché | Tabla de 31 valores en init |
| Integración con el sistema | Convivir con la lista de polling de QDOS/SMSQ o trabajar de forma autónoma | El API no se apropia de la interrupción |
| Frecuencias de nota | Confirmar la correspondencia nota 0 = 32,7 Hz y nota 45 = 440 Hz con las tablas de PT3 | Sección 5 |
| Hardware real | Direcciones y protocolos de escritura salen solo del código de referencia | Contrastar en hardware o emulador |
| Casos de prueba | El autor aún no ha aportado PT3 reales | Pedir dos o tres para ver qué características usan |

## 13. Reglas para el LLM que implemente

**Obligatorio**

- Respetar todo lo marcado **\[DECIDIDO\]**. Si algo parece una mala idea, señalarlo al autor antes de cambiarlo.
- Tratar **\[BORRADOR\]** como punto de partida: se puede ajustar, documentando el motivo, y manteniendo el conversor y las tres versiones del player sincronizados.
- No inventar datos que falten (**\[PENDIENTE\]**): preguntar o declarar un supuesto explícito.
- El player nunca escribe en el hardware: solo en el shadow. Solo el `flush` y el writer tocan el chip, y solo los registros que cambiaron.
- Todos los streams de música se leen por bytes; las tablas de palabras van en direcciones pares.
- La tabla de periodos se calcula en `psg_init` y se prueba contra el script de Python.

**Errores a evitar**

- Leer palabras o largas de un stream en dirección impar (*address error*).
- Escribir R13 cada tick (reinicia la envolvente y suena a trino) o en cada diferencia en lugar de al disparar.
- Usar `clr` sobre registros de hardware en el 68000: lee antes de escribir. El código de referencia usa `move.b #0`.
- Divisiones o multiplicaciones por tick; guardar periodos en los datos de la canción; suponer un reloj de 1,77 MHz.
- Recuperar o acelerar ticks perdidos (la política es ignorarlos).
- Sondear direcciones de hardware que no estén en la lista de la sección 2.
- Llamar al sistema operativo desde `psg_tick()`.
- Mezclar en el formato conceptos de PT3 o de MIDI: el player solo conoce el binario propio.

**Orden de implementación sugerido \[BORRADOR\]**

1. Script de Python: tabla de periodos por reloj y simulador de nuestro formato (genera la traza de registros por tick).
2. Codificador del binario propio y conversor PT3 con informe de pérdidas; comparar la traza con la del player de PT3.
3. Player en C. Comparar su traza de registros, tick a tick, con la del simulador de Python.
4. Player en C con ensamblador en las rutinas calientes (macro por canal, cálculo de pitch, flush).
5. Player completo en ensamblador.
6. Backends por placa y `psg_search`, probados en emulador y en hardware real.
7. Conversor MIDI, si hay tiempo.

**Criterio de calidad:** las tres versiones del player deben producir exactamente la misma traza de registros para la misma canción y el mismo reloj.
