// ============================================================================
//  almacen.h - Guarda la puntuacion mas alta en la memoria flash, para que
//  sobreviva a apagar la placa.
//
//  Es otro adaptador de hardware: el juego no sabe que existe una flash, solo
//  main pregunta el record y lo guarda cuando toca.
//
//  DONDE SE GUARDA: en el ultimo sector de la flash de 2 MB, lo mas lejos
//  posible del programa, que se carga desde el principio. Un sector son 4 KB y
//  es la unidad minima que se puede borrar, aunque solo usemos 8 bytes.
//
//  CUIDADO: escribir en flash es caro (borrar un sector son decenas de ms) y
//  el sector aguanta un numero limitado de borrados. Por eso solo se graba al
//  acabar una partida, y solo si de verdad hay record nuevo.
// ============================================================================
#ifndef ALMACEN_H
#define ALMACEN_H

#include <stdbool.h>

// Lee lo guardado. Si la flash esta virgen o con basura, el record es 0.
void almacen_iniciar(void);

// La puntuacion mas alta conocida.
int almacen_record(void);

// Graba 'puntos' si superan al record actual. Devuelve true si hubo record
// nuevo (y por tanto escritura). Si no supera, no toca la flash.
bool almacen_guardar_record(int puntos);

#endif // ALMACEN_H
