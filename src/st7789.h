// ============================================================================
//  st7789.h - Driver de bajo nivel del controlador ST7789 (SPI). Es codigo
//  de terceros/generico, sin nada especifico del Breakout: pantalla.c es
//  quien lo convierte en la interfaz que usa el resto del juego.
//
//  El volcado del framebuffer usa DMA: la CPU arranca la transferencia y
//  puede seguir trabajando mientras el SPI la manda sola. Solo se admite una
//  instancia con DMA activa a la vez (firmware de un solo display).
// ============================================================================
#ifndef ST7789_H
#define ST7789_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t  spi_port;   // 0 = spi0, 1 = spi1
    uint8_t  pin_sck;
    uint8_t  pin_mosi;
    uint8_t  pin_dc;
    uint8_t  pin_cs;
    uint8_t  pin_rst;
    uint8_t  pin_bl;
    uint32_t baudrate;
} ST7789_Config;

typedef struct {
    ST7789_Config config;
    int           dma_chan;
    volatile bool dma_listo;          // lo pone a true la interrupcion del DMA
    bool          transferencia_activa;
} ST7789;

void st7789_init(ST7789 *display, ST7789_Config config);
void st7789_write_cmd(ST7789 *display, uint8_t cmd);
void st7789_write_data(ST7789 *display, const uint8_t *data, uint32_t len);
void st7789_set_window(ST7789 *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

// Rellena ancho x alto pixeles (desde 0,0) de un solo color. Se usa solo al
// iniciar, para dejar la GRAM en negro antes de encender la retroiluminacion.
void st7789_fill(ST7789 *display, uint16_t ancho, uint16_t alto, uint16_t color);

// Arranca por DMA el envio de un buffer RGB565 (orden nativo del host) sobre
// la ventana (x, y, x+ancho-1, y+alto-1) y VUELVE SIN ESPERAR a que termine.
// El propio DMA hace tambien el intercambio de bytes (el host es
// little-endian, el chip espera cada pixel en big-endian): por eso la
// pantalla pasa a marcos SPI de 16 bits solo mientras dura esta
// transferencia (los comandos siguen yendo en marcos de 8 bits).
void st7789_dibujar_buffer_async(ST7789 *display, uint16_t x, uint16_t y,
                                  uint16_t ancho, uint16_t alto,
                                  const uint16_t *pixeles);

// Bloquea -en bajo consumo, con __wfi()- hasta que la transferencia en curso
// (si la hay) termine de verdad: primero el DMA, luego el propio SPI, que
// puede seguir vaciando su FIFO unos ciclos mas. Deja el CS en alto al salir.
// Hay que llamarla antes de volver a escribir en el buffer que se envio.
void st7789_esperar_transferencia(ST7789 *display);

#endif // ST7789_H
