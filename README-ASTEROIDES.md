# Asteroides RP2040

Version de Asteroids para Raspberry Pi Pico/RP2040, pantalla ST7789U3
240x280 por SPI, joystick analogico y buzzer pasivo.

## Controles

| Control | Accion |
|---|---|
| Izquierda / derecha | girar la nave |
| Arriba | aplicar impulso |
| Abajo | frenar |
| SW | iniciar y disparar (se puede mantener pulsado) |

Los objetos envuelven los cuatro limites del campo. Los asteroides grandes se
dividen en medianos y despues en pequenos. Al limpiar el campo comienza un
nivel con mas asteroides. La nave dispone de tres vidas y reaparece con dos
segundos de invulnerabilidad intermitente.

## Uso del RP2040

- SPI hardware a 30 MHz para estabilidad con cables de protoboard.
- DMA de 16 bits para transferir RGB565 directamente.
- Actualizaciones rectangulares: solo se envian las zonas anteriores y nuevas
  de nave, asteroides y balas.
- ADC hardware para los dos ejes del joystick.
- PWM hardware para el buzzer, con efectos no bloqueantes.
- Temporizador del Pico SDK para mantener 60 FPS.
- Fisica Q8 y tabla trigonometrica entera: el bucle no calcula `sin`, `cos` ni
  usa punto flotante.

PIO y el segundo nucleo se mantienen libres porque el RP2040 ya dispone de
SPI, DMA, ADC y PWM dedicados para estas tareas. Anadidos aqui no aumentarian
el ancho de banda de la pantalla y si exigirian sincronizacion adicional.

## Compilar

```powershell
ninja -C build
```

El firmware resultante es `build/Asteroides-RP2040.uf2`.

La velocidad del bus se configura mediante `SPI_HZ` en
`src/configuracion.h`.
