// ============================================================================
//  render_flappy.h - Convierte el estado del Flappy Bird en pixeles. Frontera
//  entre "que esta pasando" (flappy.h) y "como se ve": flappy.c no dibuja
//  nada y este modulo no decide nada.
// ============================================================================
#ifndef RENDER_FLAPPY_H
#define RENDER_FLAPPY_H

#include "flappy.h"

// Limpia el lienzo y dibuja cielo, suelo, tubos (salvo en el menu), pajaro y
// el texto que toque segun el estado (titulo, marcador, o fin de partida).
void render_flappy_dibujar(const JuegoFlappy *j);

#endif // RENDER_FLAPPY_H
