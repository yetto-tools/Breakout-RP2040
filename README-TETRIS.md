# Tetris RP2040

Version de Tetris para RP2040 con pantalla ST7789U3 240x280, joystick
analogico y buzzer pasivo. Hereda la arquitectura hexagonal de Pac-Man y
Asteroides en esta misma rama.

## Controles

| Control | Accion |
|---|---|
| Izquierda / derecha | mover la pieza |
| Arriba | girar la pieza |
| Abajo | caida rapida (mantener) |
| SW | iniciar / pausar y reanudar |

El mapeo coincide con Pac-Man: horizontal usa `-VRy` y vertical usa `VRx`,
porque el modulo esta montado girado.

## Juego

- Campo de 10x18 con los 7 tetrominos clasicos (I, O, T, S, Z, J, L).
- DAS (delayed auto shift) para deslizar la pieza a los lados con el
  joystick analogico sin que se dispare una columna por milisegundo.
- Sistema de puntos 100/300/500/800 por 1/2/3/4 lineas de golpe, escalado
  por nivel. Cada 10 lineas sube el nivel y la gravedad se acelera, hasta
  el nivel 10 (victoria).
- Vista previa de la pieza "SIGUIENTE" y marcador de puntos, lineas y
  nivel en un panel lateral.
- Cuenta atras al empezar, pausa, y pantallas de victoria/derrota.

## Optimizacion RP2040

- SPI hardware a 30 MHz con DMA RGB565 de 16 bits (fallback automatico si
  DMA falla).
- Actualizaciones parciales: solo se vuelca por SPI el rectangulo donde se
  movio la pieza activa; el campo fijado y el panel lateral no se
  reenvian si no cambiaron. Redibujo completo solo al fijarse una pieza,
  limpiar lineas o cambiar de pantalla.
- Boton del joystick por **interrupcion de GPIO** (flanco de bajada) en
  vez de sondeo por frame, con anti-rebote por tiempo en el propio
  callback: un clic no se pierde aunque el frame este ocupado dibujando,
  y no hace falta preguntar el pin 60 veces por segundo.
- ADC hardware para ambos ejes del joystick.
- PWM hardware para el buzzer, sin bloquear el bucle del juego.
- Sprites de bloque de 12x12 con bisel de tres tonos por pieza, en vez de
  rectangulos lisos, y el mismo temporizador del Pico SDK a 60 FPS que
  usan Pac-Man y Asteroides.

## Compilar y cargar

```powershell
ninja -C build
```

En modo BOOTSEL, copia `build/Tetris-RP2040.uf2` a la unidad `RPI-RP2`.
