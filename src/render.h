// ============================================================================
//  render.h - Traduce el estado del juego a pixeles en el lienzo.
//
//  Es la frontera entre "que esta pasando" (juego.h) y "como se ve". Por eso
//  juego.c no dibuja nada y render.c no decide nada: si quisieras cambiar por
//  completo el aspecto del juego, este es el unico archivo que tocarias.
//
//  Nadie aqui habla con la pantalla: solo se pinta en RAM. El volcado por I2C
//  lo hace main llamando a pantalla_volcar().
// ============================================================================
#ifndef RENDER_H
#define RENDER_H

#include "juego.h"

// Limpia el lienzo y dibuja lo que toque segun el estado: la pantalla de
// titulo, la partida en curso (con el cartel de PAUSA si esta congelada) o
// el mensaje de final de partida.
void render_dibujar(const Juego *j);

// La partida con el aviso de vida perdida encima, para la pausa breve.
void render_vida_perdida(const Juego *j);

#endif // RENDER_H
