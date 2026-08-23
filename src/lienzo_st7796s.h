// ============================================================================
//  lienzo_st7796s.h - "Papel" por bandas para el TFT 4.0" 480x320 (ST7796S).
//
//  480x320 RGB565 (307200 bytes) no cabe como framebuffer completo en la RAM
//  del RP2040 (ver configuracion.h), asi que este lienzo no guarda el cuadro
//  entero: guarda solo una franja horizontal de ALTURA_BANDA_ST7796S filas.
//
//  USO
//    lienzo_st7796s_iniciar_banda(y0);         // abre una franja en y=y0
//    lienzo_st7796s_color(...);
//    lienzo_st7796s_punto/rectangulo/sprite(...); // en coordenadas ABSOLUTAS
//                                                   // de pantalla; lo que cae
//                                                   // fuera de la franja actual
//                                                   // se recorta solo
//    lienzo_st7796s_enviar_banda();            // la vuelca por SPI/DMA
//
//  Quien dibuja no necesita saber donde empieza la franja: se llama con las
//  mismas coordenadas (x, y) que usaria sobre un lienzo completo.
// ============================================================================
#ifndef LIENZO_ST7796S_H
#define LIENZO_ST7796S_H

#include <stdint.h>
#include "configuracion.h"

// Filas por franja: 480 x 40 x 2 bytes = 38400 bytes, comodo en RAM. Ajustar
// aqui si hace falta mas o menos granularidad (mas filas = menos llamadas a
// enviar_banda pero mas RAM por franja).
#define ALTURA_BANDA_ST7796S 40

// Abre una franja nueva en la fila absoluta y0 (se recorta contra el borde
// inferior del panel) y la deja en negro.
void lienzo_st7796s_iniciar_banda(int y0);

// Fija el color de trazo que usaran punto/rectangulo mientras este "encendido".
void lienzo_st7796s_color(uint16_t color);

// Enciende o apaga un pixel en coordenadas absolutas de pantalla. Si (x, y)
// cae fuera del panel o de la franja abierta, no hace nada.
void lienzo_st7796s_punto(int x, int y, int encendido);

// Rectangulo relleno con la esquina superior izquierda en (x, y) absolutos.
void lienzo_st7796s_rectangulo(int x, int y, int ancho, int alto);

// El mismo rectangulo pero apagando pixeles.
void lienzo_st7796s_borrar_rectangulo(int x, int y, int ancho, int alto);

// Vuelca un sprite RGB565 con su esquina superior izquierda en (x, y)
// absolutos. 0x0000 (negro) se trata como transparente, igual que lienzo.c.
void lienzo_st7796s_sprite(int x, int y, int ancho, int alto, const uint16_t *pixeles);

// Envia por SPI/DMA la franja abierta actualmente (solo las filas que caben
// dentro del panel).
void lienzo_st7796s_enviar_banda(void);

#endif // LIENZO_ST7796S_H
