// ============================================================================
//  fuente.h - Texto sobre el lienzo con una fuente 5x7 dibujada a mano.
//  Solo hay digitos 0-9 y mayusculas A-Z: cualquier otro caracter (incluido
//  el espacio) se dibuja en blanco, que es justo lo que queremos.
// ============================================================================
#ifndef FUENTE_H
#define FUENTE_H

#define FUENTE_ANCHO    5    // columnas de pixeles por glifo
#define FUENTE_ALTO     7    // filas de pixeles por glifo
#define FUENTE_AVANCE   6    // ancho + 1 pixel de separacion

// Dibuja un caracter con su esquina superior izquierda en (x, y).
void fuente_caracter(int x, int y, char c);

// El mismo caracter pero ampliado: cada pixel del glifo se dibuja como un
// cuadrado de 'escala' x 'escala'. Con escala 1 es identico a fuente_caracter.
void fuente_caracter_grande(int x, int y, char c, int escala);

// Dibuja una cadena avanzando FUENTE_AVANCE pixeles por caracter.
void fuente_texto(int x, int y, const char *texto);

// Igual, pero calculando la x para que quede centrado en el ancho del panel.
void fuente_texto_centrado(int y, const char *texto);

// Version ampliada de fuente_texto: cada caracter se dibuja con fuente_caracter_grande.
void fuente_texto_grande(int x, int y, const char *texto, int escala);

// Igual que fuente_texto_centrado, pero ampliada.
void fuente_texto_grande_centrado(int y, const char *texto, int escala);

#endif // FUENTE_H
