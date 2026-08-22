// ============================================================================
//  entrada.h - Joystick analogico: eje X por ADC y pulsador por GPIO.
//  Traduce el hardware a numeros que el juego entiende, sin interpretarlos.
// ============================================================================
#ifndef ENTRADA_H
#define ENTRADA_H

#include <stdbool.h>

// Configura el ADC y el pin del pulsador (con pull-up interna).
void entrada_iniciar(void);

// Posicion de cada eje centrada en cero: -2048 .. +2047.
// Cual de los dos mueve la paleta lo decide main, no este modulo: depende de
// como este montado el joystick en la protoboard, no de como funciona el ADC.
int entrada_eje_x(void);    // VRx, negativo hacia la izquierda
int entrada_eje_y(void);    // VRy, el sentido depende del modulo

// true solo en el FLANCO de pulsacion, no mientras se mantiene apretado.
// Asi un pulsado largo no cuenta como muchas pulsaciones seguidas.
bool entrada_boton_pulsado(void);

// true durante todo el tiempo que el boton permanece abajo. Se usa para
// disparo continuo; el propio juego limita la cadencia.
bool entrada_boton_activo(void);

#endif // ENTRADA_H
