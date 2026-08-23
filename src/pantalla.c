#include "pantalla.h"
#include "st7789.h"
#include "lienzo.h"
#include "configuracion.h"

static ST7789 display;

// Buffer de paso para pantalla_enviar_rect(): un rect sucio no es contiguo en
// el lienzo (cada fila esta separada por ANCHO pixeles), asi que hay que
// copiarlo fila a fila antes de poder mandarlo en una sola transferencia DMA.
// El mayor rect que se pide hoy es la franja del marcador (ANCHO x 20); 32
// filas de margen de sobra sin gastar memoria real (recordar: el RP2040 no
// tiene sitio para un segundo framebuffer completo, por eso se trabaja por
// rectangulos pequenos en vez de doblar el lienzo entero).
#define RECT_SCRATCH_FILAS   32
static uint16_t rect_scratch[ANCHO * RECT_SCRATCH_FILAS];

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

void pantalla_volcar_async(const uint16_t *buffer) {
    st7789_esperar_transferencia(&display);   // por si quedaba un envio anterior sin recoger
    st7789_dibujar_buffer_async(&display, 0, 0, ANCHO, ALTO, buffer);
}

void pantalla_esperar(void) {
    st7789_esperar_transferencia(&display);
}

void pantalla_volcar(const uint16_t *buffer) {
    pantalla_volcar_async(buffer);
    pantalla_esperar();
}

void pantalla_enviar_rect(uint16_t x, uint16_t y, uint16_t ancho, uint16_t alto) {
    // Recorte defensivo: a diferencia de lienzo.c, esta copia no comprueba
    // limites pixel a pixel (por velocidad), asi que un rect mal calculado
    // aqui leeria fuera del lienzo en vez de simplemente recortarse.
    if (x >= ANCHO || y >= ALTO) return;
    if (x + ancho > ANCHO) ancho = ANCHO - x;
    if (y + alto  > ALTO)  alto  = ALTO  - y;
    if (alto > RECT_SCRATCH_FILAS) alto = RECT_SCRATCH_FILAS;

    st7789_esperar_transferencia(&display);   // no puede haber dos envios a la vez

    const uint16_t *lienzo = lienzo_buffer();
    for (uint16_t fila = 0; fila < alto; fila++) {
        const uint16_t *origen = lienzo + x + (uint32_t)(y + fila) * ANCHO;
        uint16_t *destino = rect_scratch + (uint32_t)fila * ancho;
        for (uint16_t col = 0; col < ancho; col++)
            destino[col] = origen[col];
    }

    st7789_dibujar_buffer_async(&display, x, y, ancho, alto, rect_scratch);
}
