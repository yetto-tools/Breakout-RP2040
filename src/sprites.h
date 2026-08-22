// ============================================================================
//  sprites.h - El arte del juego, en bitmaps monocromos de verdad (no
//  rectangulos rellenos como en el Breakout/Invaders de este mismo repo).
//  Es DATOS puros: como musica.h, no incluye el Pico SDK ni sabe dibujar,
//  solo describe que pixeles van encendidos. Quien los vuelca al lienzo es
//  render.c, con lienzo_sprite() (ver lienzo.h).
//
//  FORMATO: igual que documenta lienzo_sprite() - filas de arriba a abajo,
//  cada fila empaquetada en bytes de 8 bits, bit mas significativo primero.
//
//  NAVE: 8 direcciones de 8x8, una por cada 45 grados. N/E/S/O salen de
//  rotar 90/180/270 grados la misma silueta bit a bit (por eso comparten
//  forma exacta); las 4 diagonales estan dibujadas a mano porque una
//  rotacion de 45 grados no tiene equivalente limpio en una rejilla de
//  pixeles. El angulo fino del juego (32 pasos, ver juego.h) se reduce a
//  una de estas 8 con angulo >> 2 solo para elegir el sprite: la fisica
//  (empuje, inercia) sigue usando el angulo fino.
//
//  ASTEROIDES: tres tamanos, cada uno una unica silueta ovalada/irregular
//  en vez de un circulo perfecto, para que no se confundan con una pelota.
// ============================================================================
#ifndef SPRITES_H
#define SPRITES_H

#include <stdint.h>

// --- Nave: 8x8, 1 byte por fila ---
#define NAVE_LADO   8

extern const uint8_t SPRITE_NAVE_N[NAVE_LADO];
extern const uint8_t SPRITE_NAVE_NE[NAVE_LADO];
extern const uint8_t SPRITE_NAVE_E[NAVE_LADO];
extern const uint8_t SPRITE_NAVE_SE[NAVE_LADO];
extern const uint8_t SPRITE_NAVE_S[NAVE_LADO];
extern const uint8_t SPRITE_NAVE_SW[NAVE_LADO];
extern const uint8_t SPRITE_NAVE_W[NAVE_LADO];
extern const uint8_t SPRITE_NAVE_NW[NAVE_LADO];

// Tabla indexada por angulo_sprite (0..7, ver arriba): N, NE, E, SE, S, SW, O, NO.
extern const uint8_t *const SPRITES_NAVE[8];

// --- Asteroides: cuadrados, 2 bytes por fila salvo el pequeno (1 byte) ---
#define ASTEROIDE_GRANDE_LADO    16
#define ASTEROIDE_MEDIANO_LADO   10
#define ASTEROIDE_PEQUENO_LADO    6

// Bitmaps planos (fila x bytes_por_fila seguidos), tal como los espera
// lienzo_sprite(): asi no hace falta ningun cast desde un array 2D.
extern const uint8_t SPRITE_ASTEROIDE_GRANDE[ASTEROIDE_GRANDE_LADO * 2];
extern const uint8_t SPRITE_ASTEROIDE_MEDIANO[ASTEROIDE_MEDIANO_LADO * 2];
extern const uint8_t SPRITE_ASTEROIDE_PEQUENO[ASTEROIDE_PEQUENO_LADO * 1];

#endif // SPRITES_H
