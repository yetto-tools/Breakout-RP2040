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
//  NADA de este modulo bloquea: ni los efectos ni las melodias. sonido_tono()
//  y sonido_melodia() solo programan lo que hay que oir y vuelven enseguida.
//  Quien lo use debe llamar a sonido_actualizar() a menudo (varias veces por
//  frame si puede) para que las notas se callen y se encadenen a su hora.
// ============================================================================
#ifndef SONIDO_H
#define SONIDO_H

#include <stdint.h>
#include <stdbool.h>

// Una nota de una melodia. 'hz' a 0 es un silencio.
typedef struct {
    uint16_t hz;
    uint16_t ms;
} Nota;

// Configura el PWM del pin del buzzer.
void sonido_iniciar(void);

// Arranca una nota y vuelve inmediatamente (no bloquea).
void sonido_tono(unsigned hz, unsigned ms);

// Apaga la nota que ya cumplio su tiempo y encadena la siguiente de la
// melodia. Es el motor del modulo: sin llamarlo, el sonido se queda colgado.
void sonido_actualizar(void);

// Corta el sonido ahora mismo.
void sonido_silencio(void);

// Empieza a tocar una melodia y vuelve inmediatamente. Las notas van saliendo
// desde sonido_actualizar(), asi que el juego sigue corriendo mientras suena.
// Un sonido_tono() posterior la corta: solo suena una cosa a la vez.
void sonido_melodia(const Nota *notas, int cantidad);

// true mientras queda melodia por tocar. Sirve para no pisar una fanfarria
// con otra, no para bloquear esperandola.
bool sonido_ocupado(void);

#endif // SONIDO_H
