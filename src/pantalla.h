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

// Envia los LIENZO_PIXELES pixeles del buffer al display en una sola transferencia.
void pantalla_volcar(const uint16_t *buffer);

#endif // PANTALLA_H
