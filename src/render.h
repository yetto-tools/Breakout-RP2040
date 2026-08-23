// ============================================================================
//  render.h - Traduce el estado del juego a pixeles en el lienzo.
//
//  Es la frontera entre "que esta pasando" (juego.h) y "como se ve". Por eso
//  juego.c no dibuja nada y render.c no decide nada: si quisieras cambiar por
//  completo el aspecto del juego, este es el unico archivo que tocarias.
//
//  Nadie aqui habla con la pantalla: solo se pinta en RAM. El volcado por SPI
//  lo hace pantalla_volcar() / pantalla_enviar_rect().
// ============================================================================
#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>
#include "juego.h"

// Limpia el lienzo y dibuja lo que toque segun el estado: la pantalla de
// titulo, la partida en curso (con el cartel de PAUSA si esta congelada) o
// el mensaje de final de partida. Redibuja TODO el lienzo: se usa para las
// pantallas que no son criticas en fps (menu, cuenta, pausa, fin).
void render_dibujar(const Juego *j);

// La partida con el aviso de vida perdida encima, para la pausa breve.
void render_vida_perdida(const Juego *j);

// Una zona del lienzo que cambio y hay que reenviar a la pantalla.
typedef struct {
    uint16_t x, y, ancho, alto;
} RectSucio;

// Cuantos RectSucio como mucho puede llenar una llamada a
// render_dibujar_incremental (marcador + hasta 2 ladrillos + paleta + pelota).
#define RECTS_SUCIOS_MAX 6

// Dibuja el estado COMPLETO de una partida en curso (fondo, marcador, campo)
// y recuerda ese estado como base de comparacion. Hay que llamarla una sola
// vez cada vez que se ENTRA en JUEGO_JUGANDO (tras la cuenta atras, tras la
// pausa, tras el aviso de vida perdida...) y nunca dentro del bucle rapido:
// es la unica funcion de este par que hace falta enviar entera a la pantalla.
void render_iniciar_partida(const Juego *j);

// Actualiza SOLO lo que cambio desde la ultima llamada a esta funcion o a
// render_iniciar_partida(): borra la posicion vieja de la paleta/pelota y los
// ladrillos rotos, dibuja la nueva, y devuelve en 'rects' las zonas exactas
// del lienzo que hay que reenviar (como mucho RECTS_SUCIOS_MAX). El resto de
// la pantalla no ha cambiado un solo pixel y no hace falta tocarlo.
int render_dibujar_incremental(const Juego *j, RectSucio *rects);

#endif // RENDER_H
