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

// ----------------------------------------------------------------------
// Bloques de Tetris: cuadrado de 12x12 con bisel de tres tonos por pieza.
// E = borde (negro, transparente), H = franja clara arriba/izquierda,
// C = color base de la pieza, S = franja oscura abajo/derecha. El mismo
// patron geometrico se repite para las 7 piezas, solo cambian los colores:
//
//   E E E E E E E E E E E E     <- fila 0:  borde
//   E H H H H H H H H H H E     <- fila 1:  bisel claro
//   E H C C C C C C C C S E  x8 <- filas 2..9: relleno con bisel a los lados
//   E H S S S S S S S S S E     <- fila 10: bisel oscuro
//   E E E E E E E E E E E E     <- fila 11: borde
// ----------------------------------------------------------------------
#define E COLOR_NEGRO
#define FILA_BORDE  E,E,E,E,E,E,E,E,E,E,E,E
#define FILA_CLARA  E,H,H,H,H,H,H,H,H,H,H,E
#define FILA_RELLENO E,H,C,C,C,C,C,C,C,C,S,E
#define FILA_OSCURA E,H,S,S,S,S,S,S,S,S,S,E
#define BLOQUE_PATRON \
    FILA_BORDE, FILA_CLARA, \
    FILA_RELLENO, FILA_RELLENO, FILA_RELLENO, FILA_RELLENO, \
    FILA_RELLENO, FILA_RELLENO, FILA_RELLENO, FILA_RELLENO, \
    FILA_OSCURA, FILA_BORDE

#define C 0x07FF   // cian
#define H 0xAFFF
#define S 0x0410
const uint16_t SPRITE_BLOQUE_I[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO] = { BLOQUE_PATRON };
#undef C
#undef H
#undef S

#define C 0xFFE0   // amarillo
#define H 0xFFF5
#define S 0x8400
const uint16_t SPRITE_BLOQUE_O[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO] = { BLOQUE_PATRON };
#undef C
#undef H
#undef S

#define C 0x781F   // morado
#define H 0xB81F
#define S 0x4010
const uint16_t SPRITE_BLOQUE_T[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO] = { BLOQUE_PATRON };
#undef C
#undef H
#undef S

#define C 0x07E0   // verde
#define H 0xAFE5
#define S 0x0400
const uint16_t SPRITE_BLOQUE_S[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO] = { BLOQUE_PATRON };
#undef C
#undef H
#undef S

#define C 0xF800   // rojo
#define H 0xFC10
#define S 0x8000
const uint16_t SPRITE_BLOQUE_Z[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO] = { BLOQUE_PATRON };
#undef C
#undef H
#undef S

#define C 0x001F   // azul
#define H 0x841F
#define S 0x0010
const uint16_t SPRITE_BLOQUE_J[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO] = { BLOQUE_PATRON };
#undef C
#undef H
#undef S

#define C 0xFC00   // naranja
#define H 0xFE30
#define S 0x8200
const uint16_t SPRITE_BLOQUE_L[SPRITE_BLOQUE_LADO * SPRITE_BLOQUE_LADO] = { BLOQUE_PATRON };
#undef C
#undef H
#undef S

#undef E
#undef FILA_BORDE
#undef FILA_CLARA
#undef FILA_RELLENO
#undef FILA_OSCURA
#undef BLOQUE_PATRON
