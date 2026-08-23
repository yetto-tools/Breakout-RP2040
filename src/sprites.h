// ============================================================================
//  sprites.h - Bitmaps RGB565 del pajaro, dibujados a mano pixel a pixel.
//  Dos frames (ala arriba / ala abajo) para una animacion de aleteo simple:
//  render_flappy.c elige uno u otro segun el signo de la velocidad vertical,
//  sin necesitar un temporizador aparte.
// ============================================================================
#ifndef SPRITES_H
#define SPRITES_H

#include <stdint.h>

#define SPRITE_PAJARO_ANCHO 16
#define SPRITE_PAJARO_ALTO  12

// 0x0000 = transparente (ver lienzo_sprite).
extern const uint16_t SPRITE_PAJARO_ARRIBA[SPRITE_PAJARO_ANCHO * SPRITE_PAJARO_ALTO];
extern const uint16_t SPRITE_PAJARO_ABAJO[SPRITE_PAJARO_ANCHO * SPRITE_PAJARO_ALTO];

#endif // SPRITES_H
