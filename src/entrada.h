// ============================================================================
//  entrada.h - Joystick analogico: ejes por ADC + DMA y pulsador por
//  interrupcion. Traduce el hardware a numeros que el juego entiende, sin
//  interpretarlos.
//
//  Los ejes se leen en modo "round-robin": el ADC alterna solo entre los dos
//  canales y el DMA va sacando cada muestra de su FIFO, sin que la CPU pida
//  conversiones ni espere a que terminen. entrada_eje_x/y() nunca bloquean:
//  devuelven el ultimo promedio ya calculado y, de paso, comprueban si hay
//  una tanda nueva lista para promediar la siguiente. Detalle en src/entrada.c.
// ============================================================================
#ifndef ENTRADA_H
#define ENTRADA_H

#include <stdbool.h>

// Configura primero el pulsador (interrupcion + pull-up interna) y despues
// el ADC en modo round-robin + DMA. Ese orden es a proposito: si el ADC
// tardara o fallara al iniciar, el boton ya estaria listo. Termina con una
// espera CON TOPE (50 ms) a la primera tanda de muestras, para que los ejes
// den un valor valido desde la primera llamada sin arriesgarse a colgar el
// programa si esa tanda nunca llega.
void entrada_iniciar(void);

// Posicion de cada eje centrada en cero: -2048 .. +2047.
// Cual de los dos mueve la paleta lo decide main, no este modulo: depende de
// como este montado el joystick en la protoboard, no de como funciona el ADC.
int entrada_eje_x(void);    // VRx, negativo hacia la izquierda
int entrada_eje_y(void);    // VRy, el sentido depende del modulo

// true solo en el FLANCO de pulsacion, no mientras se mantiene apretado.
// Asi un pulsado largo no cuenta como muchas pulsaciones seguidas.
bool entrada_boton_pulsado(void);

#endif // ENTRADA_H
