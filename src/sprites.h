// ============================================================================
//  sprites.h - Bitmaps RGB565 dibujados a mano, pixel a pixel. Sirven para
//  dejar de usar rectangulos lisos ahora que hay color y resolucion de
//  sobra: la pelota redondeada y el corazon de las vidas. La paleta y los
//  ladrillos siguen en render.c como bloques de color -ya se ven bien asi-.
// ============================================================================
#ifndef SPRITES_H
#define SPRITES_H

#include <stdint.h>

#define SPRITE_PELOTA_LADO 8

// Pelota redondeada de 8x8. 0x0000 = transparente (ver lienzo_sprite).
extern const uint16_t SPRITE_PELOTA[SPRITE_PELOTA_LADO * SPRITE_PELOTA_LADO];

#define SPRITE_VIDA_LADO 10

// Corazon de 10x10 para el indicador de vidas. 0x0000 = transparente.
extern const uint16_t SPRITE_VIDA[SPRITE_VIDA_LADO * SPRITE_VIDA_LADO];

#endif // SPRITES_H
