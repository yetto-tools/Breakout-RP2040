#include "pantalla.h"
#include "st7796s.h"
#include "configuracion.h"
#include <string.h>

// El panel fisico conectado hoy es el ST7796S 4.0" 480x320 (ver
// configuracion.h): no hay un ST7789 240x280 aparte. El juego sigue
// diseñado para el lienzo de 240x280 (ANCHO/ALTO) sin cambios -- lo unico
// que cambia aqui es el chip destino y que el buffer se centra dentro del
// panel mas grande, con borde negro alrededor (ya lo deja negro el fill de
// pantalla_iniciar).
#define OFFSET_X ((ANCHO_ST7796S - ANCHO) / 2)
#define OFFSET_Y ((ALTO_ST7796S - ALTO) / 2)

#define REGION_PIXELES (48 * 48)

static ST7796S display;

void pantalla_iniciar(void) {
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
    st7796s_fill(&display, ANCHO_ST7796S, ALTO_ST7796S, 0x0000);  // todo el panel en negro
}

void pantalla_color(uint16_t color) {
    st7796s_rellenar_rectangulo(&display, OFFSET_X, OFFSET_Y, ANCHO, ALTO, color);
}

void pantalla_volcar(const uint16_t *buffer) {
    st7796s_dibujar_buffer(&display, OFFSET_X, OFFSET_Y, ANCHO, ALTO, buffer);
}

void pantalla_volcar_banda(const uint16_t *buffer, int y, int alto) {
    if (y < 0) {
        alto += y;
        y = 0;
    }
    if (y + alto > ALTO) alto = ALTO - y;
    if (alto <= 0) return;

    st7796s_dibujar_buffer(&display, OFFSET_X, (uint16_t)(OFFSET_Y + y),
                            ANCHO, (uint16_t)alto, buffer + y * ANCHO);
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
        st7796s_dibujar_buffer(&display, (uint16_t)(OFFSET_X + x), (uint16_t)(OFFSET_Y + y + fila),
                                (uint16_t)ancho, (uint16_t)filas, region);
        fila += filas;
    }
}
