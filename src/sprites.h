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

// Pelota redondeada de 8x8. 0x0000 = transparente (ver lienzo_sprite).
extern const uint16_t SPRITE_PELOTA[SPRITE_PELOTA_LADO * SPRITE_PELOTA_LADO];

#endif // SPRITES_H
