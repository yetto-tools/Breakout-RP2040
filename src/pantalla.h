// ============================================================================
//  pantalla.h - Driver del TFT ST7789 por SPI.
//
//  Es el UNICO modulo que habla con el chip de la pantalla. El volcado va
//  por DMA (ver st7789.h): pantalla_volcar_async() arranca el envio y vuelve
//  enseguida, para que el resto del bucle principal siga trabajando mientras
//  el SPI manda los pixeles solo.
// ============================================================================
#ifndef PANTALLA_H
#define PANTALLA_H

#include <stdint.h>

// Configura el bus SPI y envia la secuencia de arranque del ST7789.
void pantalla_iniciar(void);

// Arranca el envio del lienzo por DMA y vuelve sin esperar a que termine.
void pantalla_volcar_async(const uint16_t *buffer);

// Bloquea hasta que el envio en curso (si lo hay) termine. Hay que llamarla
// antes de volver a escribir en el buffer que se esta enviando.
void pantalla_esperar(void);

// Envio de toda la vida: arranca y espera a que termine. Para las pantallas
// que ya van a dormir con sleep_ms despues (menu, cuenta, pausa) no hace
// falta la version asincrona.
void pantalla_volcar(const uint16_t *buffer);

// Envia SOLO una zona rectangular del lienzo (rects sucios, ver render.h).
// Bloquea hasta que el envio anterior (si lo hay) termino -no puede haber dos
// transferencias a la vez-, copia la zona a un buffer de paso interno (hace
// falta: el rectangulo no es contiguo en el lienzo, que va fila a fila de
// ANCHO en ANCHO) y arranca el envio nuevo, que SI queda asincrono: no espera
// a que termine antes de volver.
void pantalla_enviar_rect(uint16_t x, uint16_t y, uint16_t ancho, uint16_t alto);

#endif // PANTALLA_H
