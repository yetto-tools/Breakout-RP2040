// ============================================================================
//  st7796s.h - Driver de bajo nivel del controlador ST7796S (SPI). Pantalla
//  TFT 4.0" 480x320. Es codigo generico, sin nada especifico del Breakout:
//  misma forma que st7789.h para que una capa superior pueda elegir panel.
// ============================================================================
#ifndef ST7796S_H
#define ST7796S_H

#include <stdint.h>

typedef struct {
    uint8_t  spi_port;   // 0 = spi0, 1 = spi1
    uint8_t  pin_sck;
    uint8_t  pin_mosi;
    uint8_t  pin_dc;
    uint8_t  pin_cs;
    uint8_t  pin_rst;
    uint8_t  pin_bl;
    uint32_t baudrate;
} ST7796S_Config;

typedef struct {
    ST7796S_Config config;
    int dma_tx;
} ST7796S;

void st7796s_init(ST7796S *display, ST7796S_Config config);
void st7796s_write_cmd(ST7796S *display, uint8_t cmd);
void st7796s_write_data(ST7796S *display, const uint8_t *data, uint32_t len);
void st7796s_set_window(ST7796S *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

// Rellena ancho x alto pixeles (desde 0,0) de un solo color. Se usa solo al
// iniciar, para dejar la GRAM en negro antes de encender la retroiluminacion.
void st7796s_fill(ST7796S *display, uint16_t ancho, uint16_t alto, uint16_t color);

// Igual que st7796s_fill pero en una posicion arbitraria (x, y): sirve para
// pintar bordes/marcos fuera de la ventana que despues use dibujar_buffer.
void st7796s_rellenar_rectangulo(ST7796S *display, uint16_t x, uint16_t y,
                                  uint16_t ancho, uint16_t alto, uint16_t color);

// Vuelca de un tiron un buffer RGB565 (orden nativo del host) sobre la
// ventana (x, y, x+ancho-1, y+alto-1) usando DMA, igual que st7789.
void st7796s_dibujar_buffer(ST7796S *display, uint16_t x, uint16_t y,
                             uint16_t ancho, uint16_t alto,
                             const uint16_t *pixeles);

#endif // ST7796S_H
