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

// Corazon rojo con sombra oscura y un pequeno brillo rosado.
#define R COLOR_ROJO
#define S 0x8000
#define L 0xF9CB

const uint16_t SPRITE_CORAZON[SPRITE_CORAZON_ANCHO * SPRITE_CORAZON_ALTO] = {
    _, R, R, _, _, _, R, R, _, _,
    R, L, R, R, _, R, R, R, R, _,
    R, R, R, R, R, R, R, R, R, R,
    R, R, R, R, R, R, R, R, R, R,
    _, R, R, R, R, R, R, R, R, _,
    _, _, R, R, R, R, R, R, _, _,
    _, _, _, R, R, R, R, _, _, _,
    _, _, _, _, R, R, _, _, _, _,
    _, _, _, _, S, S, _, _, _, _,
    _, _, _, _, _, _, _, _, _, _,
};

#undef _
#undef O
#undef B
#undef R
#undef S
#undef L
