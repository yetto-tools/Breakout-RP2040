# Pac-Man RP2040

Version de Pac-Man para RP2040 con pantalla ST7789U3 240x280, joystick
analogico y buzzer pasivo.

## Controles

| Control | Accion |
|---|---|
| Izquierda / derecha | mover horizontalmente |
| Arriba / abajo | mover verticalmente |
| SW | iniciar o pausar/reanudar |

El mapeo coincide con la rama Snake: horizontal usa `-VRy` y vertical usa
`-VRx`, porque el modulo esta montado girado e invertido.

## Juego

- Laberinto de 15x17 completamente conectado.
- 127 puntos, cuatro energizantes y tres vidas.
- Cuatro fantasmas con seleccion de caminos y persecucion basica.
- Durante el energizante los fantasmas huyen y pueden ser comidos.
- Animacion de boca, fantasmas vulnerables intermitentes, pausa, victoria y
  derrota.

## Optimizacion RP2040

- SPI hardware a 30 MHz.
- DMA RGB565 de 16 bits con fallback automatico.
- Actualizaciones rectangulares de Pac-Man y los cuatro fantasmas.
- ADC hardware para ambos ejes.
- PWM hardware para efectos no bloqueantes.
- Fisica Q8 y temporizador del Pico SDK a 60 FPS.

## Compilar y cargar

```powershell
ninja -C build
```

En modo BOOTSEL, copia `build/Pacman-RP2040.uf2` a la unidad `RPI-RP2`.
