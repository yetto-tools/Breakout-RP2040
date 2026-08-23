// ============================================================================
//  fuente_st7796s.h - Texto 5x7 sobre el lienzo por bandas del ST7796S.
//  Copia deliberada de fuente.c (misma tabla de glifos) en vez de compartir
//  codigo con el ST7789: cada panel tiene su propio lienzo/color/geometria y
//  asi ninguno depende del otro. Solo digitos 0-9 y mayusculas A-Z; cualquier
//  otro caracter (incluido el espacio) se deja en blanco.
// ============================================================================
#ifndef FUENTE_ST7796S_H
#define FUENTE_ST7796S_H

#define FUENTE_ST7796S_ANCHO   5   // columnas de pixeles por glifo
#define FUENTE_ST7796S_ALTO    7   // filas de pixeles por glifo
#define FUENTE_ST7796S_AVANCE  6   // ancho + 1 pixel de separacion

// Dibuja una cadena con su esquina superior izquierda en (x, y), en el color
// actual de lienzo_st7796s (lienzo_st7796s_color). Avanza FUENTE_ST7796S_AVANCE
// pixeles por caracter.
void fuente_st7796s_texto(int x, int y, const char *texto);

#endif // FUENTE_ST7796S_H
