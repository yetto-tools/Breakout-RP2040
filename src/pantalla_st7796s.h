// ============================================================================
//  pantalla_st7796s.h - Acceso de alto nivel al TFT 4.0" 480x320 (ST7796S).
//
//  Espejo de pantalla.h para el panel alterno. Deliberadamente NO expone un
//  "volcar buffer completo": a 480x320 RGB565 (307200 bytes) no cabe un
//  framebuffer estatico en la RAM del RP2040 (~264 KB), asi que el unico
//  volcado que ofrece es por bandas, igual que pantalla_volcar_banda.
// ============================================================================
#ifndef PANTALLA_ST7796S_H
#define PANTALLA_ST7796S_H

#include <stdint.h>

// Configura el bus SPI y envia la secuencia de arranque del ST7796S.
void pantalla_st7796s_iniciar(void);

// Vuelca una franja horizontal de "alto" filas x ANCHO_ST7796S columnas,
// empezando en la fila y. El buffer debe traer exactamente alto * ANCHO_ST7796S
// pixeles contiguos en RGB565.
void pantalla_st7796s_volcar_banda(const uint16_t *buffer, int y, int alto);

#endif // PANTALLA_ST7796S_H
