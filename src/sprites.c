#include "sprites.h"
#include "lienzo.h"

#define _ COLOR_NEGRO      // transparente
#define O COLOR_BLANCO     // cuerpo de la pelota
#define B COLOR_CIAN       // brillo, arriba a la izquierda

const uint16_t SPRITE_PELOTA[SPRITE_PELOTA_LADO * SPRITE_PELOTA_LADO] = {
    _, _, O, O, O, O, _, _,
    _, O, B, O, O, O, O, _,
    O, B, O, O, O, O, O, O,
    O, O, O, O, O, O, O, O,
    O, O, O, O, O, O, O, O,
    O, O, O, O, O, O, O, O,
    _, O, O, O, O, O, O, _,
    _, _, O, O, O, O, _, _,
};

#undef _
#undef O
#undef B

#define _ COLOR_NEGRO      // transparente
#define H COLOR_ROJO       // cuerpo del corazon
#define L COLOR_BLANCO     // brillo, arriba a la izquierda

const uint16_t SPRITE_VIDA[SPRITE_VIDA_LADO * SPRITE_VIDA_LADO] = {
    _, _, H, H, _, _, H, H, _, _,
    _, H, L, H, H, H, H, H, H, _,
    H, L, H, H, H, H, H, H, H, H,
    H, H, H, H, H, H, H, H, H, H,
    H, H, H, H, H, H, H, H, H, H,
    H, H, H, H, H, H, H, H, H, H,
    _, H, H, H, H, H, H, H, H, _,
    _, _, H, H, H, H, H, H, _, _,
    _, _, _, H, H, H, H, _, _, _,
    _, _, _, _, H, H, _, _, _, _,
};

#undef _
#undef H
#undef L
