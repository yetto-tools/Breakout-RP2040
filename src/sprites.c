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
