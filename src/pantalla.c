#include "pantalla.h"
#include "st7789.h"
#include "configuracion.h"
#include <string.h>

#define REGION_PIXELES (48 * 48)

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
    display.dma_ok = PANTALLA_USAR_DMA;
    st7789_fill(&display, ANCHO, ALTO, 0x0000);   // negro antes de la primera partida
}

void pantalla_color(uint16_t color) {
    st7789_fill(&display, ANCHO, ALTO, color);
}

void pantalla_volcar(const uint16_t *buffer) {
    st7789_dibujar_buffer(&display, 0, 0, ANCHO, ALTO, buffer);
}

void pantalla_volcar_banda(const uint16_t *buffer, int y, int alto) {
    if (y < 0) {
        alto += y;
        y = 0;
    }
    if (y + alto > ALTO) alto = ALTO - y;
    if (alto <= 0) return;

    st7789_dibujar_buffer(&display, 0, (uint16_t)y, ANCHO, (uint16_t)alto,
                          buffer + y * ANCHO);
}

void pantalla_volcar_region(const uint16_t *buffer, int x, int y,
                             int ancho, int alto) {
    if (x < 0) { ancho += x; x = 0; }
    if (y < 0) { alto += y; y = 0; }
    if (x + ancho > ANCHO) ancho = ANCHO - x;
    if (y + alto > ALTO) alto = ALTO - y;
    if (ancho <= 0 || alto <= 0) return;

    static uint16_t region[REGION_PIXELES];
    int fila = 0;
    while (fila < alto) {
        int filas = REGION_PIXELES / ancho;
        if (filas > alto - fila) filas = alto - fila;
        for (int j = 0; j < filas; j++)
            memcpy(region + j * ancho,
                   buffer + x + (y + fila + j) * ANCHO,
                   (size_t)ancho * sizeof(uint16_t));
        st7789_dibujar_buffer(&display, (uint16_t)x, (uint16_t)(y + fila),
                              (uint16_t)ancho, (uint16_t)filas, region);
        fila += filas;
    }
}
