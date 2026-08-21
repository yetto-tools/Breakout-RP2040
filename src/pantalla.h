// ============================================================================
//  pantalla.h - Driver del OLED SSD1306 por I2C, con volcado por DMA.
//
//  Es el UNICO modulo que habla con el chip de la pantalla.
//
//  POR QUE DMA: mandar el lienzo entero son 1025 bytes por un bus de 400 kHz,
//  unos 23 ms. Antes la CPU se quedaba mirando como salian los bits. Ahora se
//  lo encarga al DMA y vuelve al bucle: la simulacion y el sonido corren
//  mientras la imagen viaja. Ese es el grueso del tiempo de un frame.
//
//  A cambio hay una regla que respetar: entre volcar y volcar hay que dejar
//  que el anterior acabe. De eso se encargan pantalla_esperar() y la propia
//  pantalla_volcar_async(), que espera al principio.
//
//  QUIEN LO LLAMA: con dos nucleos, este modulo ya no lo usa main. Vive
//  detras de src/pintor.h, que corre en el NUCLEO 1. No hace falta ningun
//  cambio aqui para eso: pantalla.c sigue sin saber que existe un segundo
//  nucleo, igual que no sabe que existe el joystick.
// ============================================================================
#ifndef PANTALLA_H
#define PANTALLA_H

#include <stdint.h>
#include <stdbool.h>

// Configura el bus I2C, reserva el canal de DMA y envia la secuencia de
// arranque del SSD1306.
void pantalla_iniciar(void);

// Programa el envio del buffer y vuelve enseguida. Copia lo que necesita, asi
// que el lienzo se puede volver a dibujar en cuanto esta funcion vuelve.
void pantalla_volcar_async(const uint8_t *buffer);

// true si todavia se esta enviando la imagen anterior.
bool pantalla_ocupada(void);

// Espera a que termine el envio en curso (con un tope, por si el panel no
// contesta). Solo hace falta antes de apagar o para volcados sincronos.
void pantalla_esperar(void);

// Envio bloqueante: el async de arriba mas la espera. Comodo en el arranque.
void pantalla_volcar(const uint8_t *buffer);

#endif // PANTALLA_H
