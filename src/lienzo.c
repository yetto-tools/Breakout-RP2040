#include "lienzo.h"

// El buffer es estatico: el juego no reserva memoria dinamica en ningun sitio.
// 240 x 280 x 2 bytes = 134400 bytes.
static uint16_t buffer[LIENZO_PIXELES];
static uint16_t color_actual = COLOR_BLANCO;

void lienzo_limpiar(void) {
    for (int i = 0; i < LIENZO_PIXELES; i++) buffer[i] = COLOR_NEGRO;
}

void lienzo_color(uint16_t color) {
    color_actual = color;
}

void lienzo_punto(int x, int y, int encendido) {
    if (x < 0 || x >= ANCHO || y < 0 || y >= ALTO) return;   // recorte
    buffer[x + y * ANCHO] = encendido ? color_actual : COLOR_NEGRO;
}

void lienzo_rectangulo(int x, int y, int ancho, int alto) {
    for (int j = 0; j < alto; j++)
        for (int i = 0; i < ancho; i++)
            lienzo_punto(x + i, y + j, 1);
}

void lienzo_borrar_rectangulo(int x, int y, int ancho, int alto) {
    for (int j = 0; j < alto; j++)
        for (int i = 0; i < ancho; i++)
            lienzo_punto(x + i, y + j, 0);
}

void lienzo_sprite(int x, int y, int ancho, int alto, const uint16_t *pixeles) {
    for (int j = 0; j < alto; j++) {
        int py = y + j;
        if (py < 0 || py >= ALTO) continue;
        for (int i = 0; i < ancho; i++) {
            int px = x + i;
            if (px < 0 || px >= ANCHO) continue;
            uint16_t color = pixeles[i + j * ancho];
            if (color != COLOR_NEGRO) buffer[px + py * ANCHO] = color;
        }
    }
}

const uint16_t *lienzo_buffer(void) {
    return buffer;
}
