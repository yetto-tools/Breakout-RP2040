// ============================================================================
//  pintor.h - Dibuja y vuelca la imagen, pero en el SEGUNDO NUCLEO.
//
//  El RP2040 tiene dos Cortex-M0+ y hasta ahora solo se usaba uno. Este modulo
//  reparte el trabajo:
//
//    NUCLEO 0 (main)    leer el joystick, avanzar la simulacion, el sonido,
//                       la maquina de estados
//    NUCLEO 1 (aqui)    convertir el estado en pixeles (render) y mandarlo
//                       al OLED (pantalla)
//
//  Es la frontera del reparto, asi que encapsula a render y a pantalla: main
//  ya no los llama, solo le pasa a este modulo el estado que hay que ver.
//
//  COMO SE COMUNICAN: por una COLA (queue_t del SDK), no por variables
//  compartidas. main mete una copia del estado del juego y sigue a lo suyo; el
//  nucleo 1 la saca cuando puede. La cola lleva dentro un spin lock, asi que
//  los dos nucleos pueden usarla a la vez sin pisarse.
//
//  LA REGLA QUE LO SOSTIENE: el lienzo lo toca UN SOLO nucleo, el 1. Si los
//  dos dibujaran sobre el mismo framebuffer haria falta un segundo buffer y
//  turnarlos. Pasando una copia del estado por la cola, el problema no existe.
// ============================================================================
#ifndef PINTOR_H
#define PINTOR_H

#include <stdbool.h>
#include <stdint.h>
#include "juego.h"

// Enciende la pantalla, deja el panel en negro y lanza el nucleo 1.
void pintor_iniciar(void);

// Pide que se dibuje este estado. Copia lo que necesita y vuelve enseguida:
// el dibujo y el volcado pasan en el otro nucleo.
//
// Devuelve false si la cola estaba llena, es decir, si el nucleo 1 todavia
// anda con los frames anteriores. Ese frame simplemente no se pinta; la
// simulacion no se para por eso.
bool pintor_dibujar(const Juego *j, int record, bool vida_perdida);

// Cuantos frames lleva pintados el nucleo 1. main lo vigila para saber si
// sigue vivo: el watchdog es uno solo para todo el chip, y si lo refrescara
// el nucleo 0 sin mirar nada mas, un nucleo 1 colgado pasaria desapercibido.
uint32_t pintor_latidos(void);

#endif // PINTOR_H
