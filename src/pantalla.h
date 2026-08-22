// ============================================================================
//  pantalla.h - Driver del TFT ST7789 por SPI.
//
//  Es el UNICO modulo que habla con el chip de la pantalla. Ofrece dos cosas:
//  encenderla y volcarle un buffer entero. Nada mas.
// ============================================================================
#ifndef PANTALLA_H
#define PANTALLA_H

#include <stdint.h>

// Configura el bus SPI y envia la secuencia de arranque del ST7789.
void pantalla_iniciar(void);

// Llena el panel directamente, sin framebuffer ni DMA. Util para comprobar
// de forma aislada alimentacion, inicializacion y bus SPI.
void pantalla_color(uint16_t color);

// Envia los LIENZO_PIXELES pixeles del buffer al display en una sola transferencia.
void pantalla_volcar(const uint16_t *buffer);

// Actualiza solo una franja horizontal del framebuffer. Las franjas ocupan
// todo el ancho, por lo que sus pixeles son contiguos en RAM y DMA puede
// transmitirlos directamente sin crear otro buffer.
void pantalla_volcar_banda(const uint16_t *buffer, int y, int alto);

// Actualiza un rectangulo del framebuffer. Un buffer de trabajo pequeno
// compacta las filas y DMA las envia sin desperdiciar el resto del ancho.
void pantalla_volcar_region(const uint16_t *buffer, int x, int y,
                             int ancho, int alto);

#endif // PANTALLA_H
