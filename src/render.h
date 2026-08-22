// ============================================================================
//  render.h - Traduce el estado del juego a pixeles en el lienzo.
//
//  Es la frontera entre "que esta pasando" (juego.h) y "como se ve". Por eso
//  juego.c no dibuja nada y render.c no decide nada: si quisieras cambiar por
//  completo el aspecto del juego, este es el unico archivo que tocarias. El
//  arte en si (los bitmaps) vive en sprites.h, no aqui: aqui solo se decide
//  DONDE va cada sprite.
//
//  Nadie aqui habla con la pantalla: solo se pinta en RAM. El volcado por I2C
//  lo hace src/pintor.c, llamando a pantalla_volcar_async().
//
//  QUIEN LO LLAMA: corre en el NUCLEO 1 (ver src/pintor.h). No hizo falta
//  cambiar nada aqui para eso: sigue siendo una funcion pura, sin estado
//  propio y sin incluir el SDK.
// ============================================================================
#ifndef RENDER_H
#define RENDER_H

#include "juego.h"

// Limpia el lienzo y dibuja lo que toque segun el estado: la pantalla de
// titulo, la partida en curso o el mensaje de final de partida.
//
// El record llega por parametro y no dentro de Juego a proposito: es un dato
// que vive en la flash (ver almacen.h), no una regla de la partida. Asi
// juego.h sigue sin saber que existe una memoria persistente.
void render_dibujar(const Juego *j, int record);

// La partida con el aviso de vida perdida encima, para la pausa breve.
void render_vida_perdida(const Juego *j);

#endif // RENDER_H
