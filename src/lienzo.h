// ============================================================================
//  lienzo.h - El "papel" donde se dibuja. Es solo memoria RAM: no sabe nada
//  de I2C ni de la pantalla. Primero se dibuja aqui y al final se vuelca todo
//  de un golpe (ver pantalla.h). Asi no se ve parpadeo.
//
//  FORMATO DEL BUFFER (importante para entenderlo)
//    1024 bytes = 128 columnas x 8 paginas. Cada byte es una COLUMNA VERTICAL
//    de 8 pixeles, no una fila. El pixel (x, y) vive en:
//        byte  = x + (y / 8) * ANCHO
//        bit   = y % 8
// ============================================================================
#ifndef LIENZO_H
#define LIENZO_H

#include <stdint.h>
#include "configuracion.h"

#define LIENZO_TAM  (ANCHO * ALTO / 8)   // 1024 bytes

// Apaga todos los pixeles.
void lienzo_limpiar(void);

// Enciende (encendido = 1) o apaga (0) un pixel. Ignora coordenadas fuera.
void lienzo_punto(int x, int y, int encendido);

// Rectangulo relleno con la esquina superior izquierda en (x, y).
void lienzo_rectangulo(int x, int y, int ancho, int alto);

// El mismo rectangulo pero apagando pixeles: sirve para hacer hueco antes de
// escribir un cartel encima de lo que ya estaba dibujado.
void lienzo_borrar_rectangulo(int x, int y, int ancho, int alto);

// Vuelca un sprite monocromo con la esquina superior izquierda en (x, y).
// Formato del bitmap: filas de arriba a abajo, cada fila empaquetada en
// ceil(ancho/8) bytes, bit mas significativo primero (el bit 7 del primer
// byte es el pixel (0,0) de esa fila). Solo se ENCIENDEN los bits a 1; los
// bits a 0 se dejan tal cual estuviera el lienzo, asi los sprites se pueden
// solapar sin que el mas nuevo le coma un rectangulo negro al mas viejo.
void lienzo_sprite(int x, int y, int ancho, int alto, const uint8_t *bitmap);

// Acceso de solo lectura al buffer, para que pantalla.c lo envie por I2C.
const uint8_t *lienzo_buffer(void);

#endif // LIENZO_H
