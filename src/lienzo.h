// ============================================================================
//  lienzo.h - El "papel" donde se dibuja. Es solo memoria RAM: no sabe nada
//  de SPI ni de la pantalla. Primero se dibuja aqui y al final se vuelca todo
//  de un golpe (ver pantalla.h). Asi no se ve parpadeo.
//
//  FORMATO DEL BUFFER
//    Un uint16_t RGB565 por pixel, en orden de fila (el pixel (x, y) vive en
//    buffer[x + y * ANCHO]). pantalla.c es quien conoce el orden de bytes
//    que espera el chip: aqui el color es siempre 0xRRRRRGGGGGGBBBBB nativo.
// ============================================================================
#ifndef LIENZO_H
#define LIENZO_H

#include <stdint.h>
#include "configuracion.h"

#define LIENZO_PIXELES  (ANCHO * ALTO)

// Colores RGB565 basicos, para que juego/render no tengan que calcularlos.
#define COLOR_NEGRO     0x0000
#define COLOR_BLANCO    0xFFFF
#define COLOR_ROJO      0xF800
#define COLOR_NARANJA   0xFC00
#define COLOR_AMARILLO  0xFFE0
#define COLOR_VERDE     0x07E0
#define COLOR_CIAN      0x07FF
#define COLOR_AZUL      0x001F
#define COLOR_MAGENTA   0xF81F
#define COLOR_GRIS      0x8410

// Apaga todos los pixeles (los deja en negro).
void lienzo_limpiar(void);

// Fija el color de trazo que usaran punto/rectangulo mientras este "encendido".
void lienzo_color(uint16_t color);

// Enciende (encendido != 0, con el color actual) o apaga (0, negro) un pixel.
// Ignora coordenadas fuera del lienzo.
void lienzo_punto(int x, int y, int encendido);

// Rectangulo relleno con la esquina superior izquierda en (x, y), del color actual.
void lienzo_rectangulo(int x, int y, int ancho, int alto);

// Linea entera por Bresenham, util para graficos vectoriales sin sprites
// rotados ni operaciones de punto flotante.
void lienzo_linea(int x0, int y0, int x1, int y1);

// El mismo rectangulo pero apagando pixeles: sirve para hacer hueco antes de
// escribir un cartel encima de lo que ya estaba dibujado.
void lienzo_borrar_rectangulo(int x, int y, int ancho, int alto);

// Vuelca un sprite RGB565 de ancho x alto con su esquina superior izquierda
// en (x, y). El color 0x0000 (negro) se trata como transparente: como el
// fondo del lienzo siempre es negro, "no dibujar" y "dibujar negro" son lo
// mismo, asi que los sprites pueden dejar huecos con solo poner 0x0000 ahi.
void lienzo_sprite(int x, int y, int ancho, int alto, const uint16_t *pixeles);

// Acceso de solo lectura al buffer, para que pantalla.c lo envie por SPI.
const uint16_t *lienzo_buffer(void);

#endif // LIENZO_H
