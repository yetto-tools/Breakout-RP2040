// ============================================================================
//  pantalla.h - Driver del TFT ST7789 por SPI.
//
//  Es el UNICO modulo que habla con el chip de la pantalla. Ofrece dos cosas:
//  encenderla y volcarle un buffer entero. Nada mas.
// ============================================================================
#ifndef PANTALLA_H
#define PANTALLA_H

#include <stdint.h>
#include <stdbool.h>

// Configura el bus SPI y envia la secuencia de arranque del ST7789.
void pantalla_iniciar(void);

// Dibuja (mostrar=true) o borra (mostrar=false) un marco delgado alrededor
// del lienzo de 240x280, en el margen negro del panel fisico. Solo se nota
// en un panel mas grande que el lienzo (como el ST7796S centrado); util
// para ver el limite del campo mientras se juega sin dejarlo puesto en las
// pantallas de menu/cuenta/fin de partida.
void pantalla_dibujar_borde(bool mostrar);

// Envia los LIENZO_PIXELES pixeles del buffer al display en una sola transferencia.
void pantalla_volcar(const uint16_t *buffer);

// Actualiza solo una franja horizontal del framebuffer. Las franjas ocupan
// todo el ancho, por lo que sus pixeles son contiguos en RAM y DMA puede
// transmitirlos directamente sin crear otro buffer.
void pantalla_volcar_banda(const uint16_t *buffer, int y, int alto);

#endif // PANTALLA_H
