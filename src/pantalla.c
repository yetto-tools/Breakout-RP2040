#include "pantalla.h"
#include "st7796s.h"
#include "configuracion.h"

// El panel fisico conectado hoy es el ST7796S 4.0" 480x320 (ver
// configuracion.h): no hay un ST7789 240x280 aparte. El juego sigue
// diseñado para el lienzo de 240x280 (ANCHO/ALTO) sin cambios -- lo unico
// que cambia aqui es el chip destino y que el buffer se centra dentro del
// panel mas grande, con borde negro alrededor (ya lo deja negro el fill de
// pantalla_iniciar).
//
// Si mas adelante se conecta un ST7789 real por separado, este archivo es
// el UNICO que hay que revertir: volver a incluir st7789.h y quitar el
// offset (ver el driver equivalente en st7789.c/.h, que no se toco).
#define OFFSET_X ((ANCHO_ST7796S - ANCHO) / 2)
#define OFFSET_Y ((ALTO_ST7796S - ALTO) / 2)

#define BORDE_GROSOR 2
#define COLOR_BORDE  0xFFFF   // blanco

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

void pantalla_dibujar_borde(bool mostrar) {
    uint16_t color = mostrar ? COLOR_BORDE : 0x0000;

    // Cuatro tiras finas justo por fuera del area de 240x280: arriba, abajo,
    // izquierda y derecha. Quedan en el margen negro, fuera de la ventana que
    // toca pantalla_volcar/pantalla_volcar_banda, asi que el juego no las pisa.
    st7796s_rellenar_rectangulo(&display, OFFSET_X - BORDE_GROSOR, OFFSET_Y - BORDE_GROSOR,
                                 ANCHO + 2 * BORDE_GROSOR, BORDE_GROSOR, color);
    st7796s_rellenar_rectangulo(&display, OFFSET_X - BORDE_GROSOR, OFFSET_Y + ALTO,
                                 ANCHO + 2 * BORDE_GROSOR, BORDE_GROSOR, color);
    st7796s_rellenar_rectangulo(&display, OFFSET_X - BORDE_GROSOR, OFFSET_Y - BORDE_GROSOR,
                                 BORDE_GROSOR, ALTO + 2 * BORDE_GROSOR, color);
    st7796s_rellenar_rectangulo(&display, OFFSET_X + ANCHO, OFFSET_Y - BORDE_GROSOR,
                                 BORDE_GROSOR, ALTO + 2 * BORDE_GROSOR, color);
}
