// ============================================================================
//  sonido.h - Buzzer pasivo, la onda cuadrada la genera una maquina de
//  estados de PIO (ver sonido.pio). Es un adaptador de hardware, igual que
//  pantalla.c o entrada.c: el unico modulo que sabe que existe un altavoz.
//
//  IMPORTANTE - buzzer PASIVO, no activo:
//    Un buzzer ACTIVO lleva un oscilador dentro: le das corriente y pita
//    siempre en el mismo tono. No sirve para hacer musica.
//    Un buzzer PASIVO no tiene oscilador: suena a la frecuencia con la que tu
//    le muevas el pin. Por eso podemos tocar notas.
//
//  Los efectos NO bloquean: sonido_tono() arranca la nota y vuelve enseguida.
//  Quien la apaga a su hora es una alarma de hardware (interrupcion), no hay
//  que sondear nada cada vuelta del bucle principal.
// ============================================================================
#ifndef SONIDO_H
#define SONIDO_H

#include <stdint.h>

// Una nota de una melodia. 'hz' a 0 es un silencio.
typedef struct {
    uint16_t hz;
    uint16_t ms;
} Nota;

// Arranca la maquina de estados de PIO que mueve el pin del buzzer.
void sonido_iniciar(void);

// Arranca una nota y vuelve inmediatamente (no bloquea).
void sonido_tono(unsigned hz, unsigned ms);

// Corta el sonido ahora mismo (y cancela la alarma pendiente, si la hay).
void sonido_silencio(void);

// Toca una melodia entera. Esta SI bloquea, asi que solo se usa en las
// pantallas donde el juego esta parado (menu, victoria, derrota).
void sonido_melodia(const Nota *notas, int cantidad);

#endif // SONIDO_H
