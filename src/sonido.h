// ============================================================================
//  sonido.h - Buzzer pasivo por PWM. Es un adaptador de hardware, igual que
//  pantalla.c o entrada.c: el unico modulo que sabe que existe un altavoz.
//
//  IMPORTANTE - buzzer PASIVO, no activo:
//    Un buzzer ACTIVO lleva un oscilador dentro: le das corriente y pita
//    siempre en el mismo tono. No sirve para hacer musica.
//    Un buzzer PASIVO no tiene oscilador: suena a la frecuencia con la que tu
//    le muevas el pin. Por eso podemos tocar notas, y por eso usamos PWM.
//
//  Los efectos NO bloquean: sonido_tono() arranca la nota y vuelve enseguida,
//  para no frenar el bucle del juego. Quien lo use debe llamar a
//  sonido_actualizar() en cada vuelta para que la nota se calle a su hora.
// ============================================================================
#ifndef SONIDO_H
#define SONIDO_H

#include <stdint.h>

// Una nota de una melodia. 'hz' a 0 es un silencio.
typedef struct {
    uint16_t hz;
    uint16_t ms;
} Nota;

// Configura el PWM del pin del buzzer.
void sonido_iniciar(void);

// Arranca una nota y vuelve inmediatamente (no bloquea).
void sonido_tono(unsigned hz, unsigned ms);

// Apaga la nota si ya se le acabo el tiempo. Llamar una vez por frame.
void sonido_actualizar(void);

// Corta el sonido ahora mismo.
void sonido_silencio(void);

// Toca una melodia entera. Esta SI bloquea, asi que solo se usa en las
// pantallas donde el juego esta parado (menu, victoria, derrota).
void sonido_melodia(const Nota *notas, int cantidad);

#endif // SONIDO_H
