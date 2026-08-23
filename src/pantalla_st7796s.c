#include "pantalla_st7796s.h"
#include "st7796s.h"
#include "configuracion.h"

static ST7796S display;

void pantalla_st7796s_iniciar(void) {
    ST7796S_Config config = {
        .spi_port = ST7796S_SPI_PUERTO,
        .pin_sck  = ST7796S_PIN_SCK,
        .pin_mosi = ST7796S_PIN_MOSI,
        .pin_cs   = ST7796S_PIN_CS,
        .pin_dc   = ST7796S_PIN_DC,
        .pin_rst  = ST7796S_PIN_RST,
        .pin_bl   = ST7796S_PIN_BL,
        .baudrate = ST7796S_SPI_HZ,
    };
    st7796s_init(&display, config);
    st7796s_fill(&display, ANCHO_ST7796S, ALTO_ST7796S, 0x0000);  // negro antes de usar el panel
}

void pantalla_st7796s_volcar_banda(const uint16_t *buffer, int y, int alto) {
    if (y < 0) {
        alto += y;
        y = 0;
    }
    if (y + alto > ALTO_ST7796S) alto = ALTO_ST7796S - y;
    if (alto <= 0) return;

    st7796s_dibujar_buffer(&display, 0, (uint16_t)y, ANCHO_ST7796S, (uint16_t)alto, buffer);
}
