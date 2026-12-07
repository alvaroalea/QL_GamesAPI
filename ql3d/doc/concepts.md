# Conceptos y convenciones

## Tipos

`i8 i16 i32 u8 u16 u32`. En c68 `i32 = long` (32 bits) y `short` 16; con `-DQL3D_HOST` (PC de 64 bits) `i32 = int`. No se usa `int` en estructuras compartidas con el ensamblador.

## Espacio de vista

x a la derecha, y hacia arriba, z hacia dentro de la pantalla; la cámara está en el origen mirando a +z. Unidades arbitrarias (`i16`). El **juego** pasa los objetos a coordenadas de vista; el motor solo aplica *objeto → vista* con la matriz y la posición dadas.

## Matrices y ángulos

- `i16 m[9]`, fila-mayor, formato **2.14** (16384 = 1,0). Se aplica `v' = m · v`.
- Ángulos `u8`: 0..255 = 0..360°. `ql3d_mat_euler(m, pitch, yaw, roll)` = `Rz(roll)·Rx(pitch)·Ry(yaw)`, idéntico a encadenar `rotz`, `rotx`, `roty`, pero con 14 multiplicaciones en vez de 54.

## Orientación de caras

Los vértices de cada cara se listan en sentido **antihorario visto desde fuera**. En pantalla salen en sentido horario y esas son las que se dibujan. `tools/qlmodel.py` incluye `check_outward()` para detectar caras mal orientadas en modelos convexos.

## Colores y patrones

Modo 8: 8 colores `G=4, R=2, B=1` (0 negro, 1 azul, 2 rojo, 3 magenta, 4 verde, 5 cian, 6 amarillo, 7 blanco). Una palabra de 16 bits = **4 píxeles** (byte alto: G/F; bajo: R/B; píxel 0 en los bits altos). La tabla de **64 patrones** `ql3d_pat` guarda por índice la palabra de filas pares y la de impares: tramados 2×2. Por defecto: 0..7 sólidos, 8..35 mezclas 50 % de cada par `a<b`; el resto es tuyo (`ql3d_pat_set`). `ql3d_pixels(c0,c1,c2,c3)` construye una palabra de 4 píxeles.

Las líneas y los puntos usan color sólido `colour & 7`.

## Rectángulo sucio

Cada frame recuerda las filas y columnas (palabras de 4 px) que ha tocado. `ql3d_begin` solo borra ese rectángulo y `ql3d_blit_to` copia el de este frame más el del anterior: el coste es el del objeto, no el de la ventana. Tras `ql3d_end`, `ql3d_s.dmin/dmax` (filas) y `dwl/dwr` (palabras) dan el rectángulo tocado, relativo a la ventana.

## Qué no hace

Z-buffer, iluminación, texturas, recorte de polígonos contra el plano cercano (el objeto que lo cruza se descarta entero), polígonos cóncavos, transparencia.
