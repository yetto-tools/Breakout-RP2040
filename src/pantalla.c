#include "pantalla.h"
#include "st7789.h"
#include "configuracion.h"

static ST7789 display;

void pantalla_iniciar(void) {
    ST7789_Config config = {
        .spi_port = SPI_PUERTO,
        .pin_sck  = PIN_SCK,
        .pin_mosi = PIN_MOSI,
        .pin_cs   = PIN_CS,
        .pin_dc   = PIN_DC,
        .pin_rst  = PIN_RST,
        .pin_bl   = PIN_BL,
        .baudrate = SPI_HZ,
    };
    st7789_init(&display, config);
    st7789_fill(&display, ANCHO, ALTO, 0x0000);   // negro antes de la primera partida
}

void pantalla_volcar(const uint16_t *buffer) {
    st7789_dibujar_buffer(&display, 0, 0, ANCHO, ALTO, buffer);
}
