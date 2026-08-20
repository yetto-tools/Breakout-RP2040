// ============================================================================
//  pantalla.h - Driver del OLED SSD1306 por I2C.
//
//  Es el UNICO modulo que habla con el chip de la pantalla. Ofrece dos cosas:
//  encenderla y volcarle un buffer entero. Nada mas.
// ============================================================================
#ifndef PANTALLA_H
#define PANTALLA_H

#include <stdint.h>

// Configura el bus I2C y envia la secuencia de arranque del SSD1306.
void pantalla_iniciar(void);

// Envia los LIENZO_TAM bytes del buffer al display en una sola transferencia.
void pantalla_volcar(const uint8_t *buffer);

#endif // PANTALLA_H
