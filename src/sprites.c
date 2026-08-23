#include "sprites.h"
#include "lienzo.h"

#define _ COLOR_NEGRO      // transparente
#define Y COLOR_AMARILLO   // cuerpo
#define D COLOR_NARANJA    // ala
#define O COLOR_NARANJA    // pico (mismo tono que el ala)
#define W COLOR_BLANCO     // ojo
#define K 0x0841           // gris muy oscuro: contorno/pupila/patas (casi negro,
                            // pero distinto de 0x0000 para que no quede transparente)

// Ala abajo (reposo): el parche de ala (D) queda en la parte baja del cuerpo.
const uint16_t SPRITE_PAJARO_ABAJO[SPRITE_PAJARO_ANCHO * SPRITE_PAJARO_ALTO] = {
    _,_,_,_,Y,Y,Y,Y,Y,Y,_,_,_,_,_,_,
    _,_,_,Y,Y,Y,Y,Y,Y,Y,Y,_,_,_,_,_,
    _,_,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,_,_,_,_,
    _,Y,Y,Y,Y,Y,Y,Y,W,W,K,Y,O,_,_,_,
    _,Y,Y,Y,Y,Y,Y,Y,W,K,K,Y,O,O,_,_,
    Y,Y,Y,Y,Y,D,D,Y,Y,Y,Y,Y,O,O,O,_,
    Y,Y,Y,Y,D,D,D,D,Y,Y,Y,Y,O,O,_,_,
    Y,Y,Y,Y,D,D,D,D,Y,Y,Y,Y,_,_,_,_,
    _,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,_,_,_,_,_,
    _,Y,Y,Y,Y,Y,Y,Y,Y,Y,_,_,_,_,_,_,
    _,_,Y,Y,K,K,_,K,K,Y,_,_,_,_,_,_,
    _,_,_,_,K,_,_,_,K,_,_,_,_,_,_,_,
};

// Ala arriba (aleteo): el mismo parche sube a la parte alta del cuerpo, para
// dar la sensacion de que el ala se acaba de levantar.
const uint16_t SPRITE_PAJARO_ARRIBA[SPRITE_PAJARO_ANCHO * SPRITE_PAJARO_ALTO] = {
    _,_,_,_,Y,Y,Y,Y,Y,Y,_,_,_,_,_,_,
    _,_,_,Y,Y,D,D,Y,Y,Y,Y,_,_,_,_,_,
    _,_,Y,Y,D,D,D,Y,Y,Y,Y,Y,_,_,_,_,
    _,Y,Y,D,D,D,D,Y,W,W,K,Y,O,_,_,_,
    _,Y,Y,Y,D,D,Y,Y,W,K,K,Y,O,O,_,_,
    Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,O,O,O,_,
    Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,O,O,_,_,
    Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,_,_,_,_,
    _,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,_,_,_,_,_,
    _,Y,Y,Y,Y,Y,Y,Y,Y,Y,_,_,_,_,_,_,
    _,_,Y,Y,K,K,_,K,K,Y,_,_,_,_,_,_,
    _,_,_,_,K,_,_,_,K,_,_,_,_,_,_,_,
};

#undef _
#undef Y
#undef D
#undef O
#undef W
#undef K
