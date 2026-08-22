// ============================================================================
//  sprites.h - Bitmaps RGB565 dibujados a mano, pixel a pixel. Primer paso
//  para dejar de usar rectangulos lisos ahora que hay color y resolucion de
//  sobra: por ahora solo la pelota, el resto del campo sigue en render.c
//  como bloques de color (paletas y ladrillos ya se ven bien asi).
// ============================================================================
#ifndef SPRITES_H
#define SPRITES_H

#include <stdint.h>

#define SPRITE_PELOTA_LADO 8
#define SPRITE_CORAZON_ANCHO 10
#define SPRITE_CORAZON_ALTO  10
#define SPRITE_BLOQUE_LADO   12

// Pelota redondeada de 8x8. 0x0000 = transparente (ver lienzo_sprite).
extern const uint16_t SPRITE_PELOTA[SPRITE_PELOTA_LADO * SPRITE_PELOTA_LADO];

// Corazon de vida de 10x10. El fondo negro es transparente.
extern const uint16_t SPRITE_CORAZON[SPRITE_CORAZON_ANCHO * SPRITE_CORAZON_ALTO];

// Bloques de Tetris, uno por tetromino (I, O, T, S, Z, J, L, en ese orden:
// el mismo orden que la tabla PIEZAS de tetris.c). Cada uno es un cuadrado
// de 12x12 con bisel: borde negro (que de paso queda transparente), franja
// clara arriba/izquierda y franja oscura abajo/derecha, para que se lean
// como piezas solidas incluso a este tamano tan pequeno.
extern const uint16_t SPRITE_BLOQUE_I[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO];
extern const uint16_t SPRITE_BLOQUE_O[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO];
extern const uint16_t SPRITE_BLOQUE_T[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO];
extern const uint16_t SPRITE_BLOQUE_S[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO];
extern const uint16_t SPRITE_BLOQUE_Z[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO];
extern const uint16_t SPRITE_BLOQUE_J[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO];
extern const uint16_t SPRITE_BLOQUE_L[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO];

#endif // SPRITES_H
