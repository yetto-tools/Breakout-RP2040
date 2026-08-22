#include "lienzo.h"
#include <string.h>

// El buffer es estatico: el juego no reserva memoria dinamica en ningun sitio.
// 240 x 280 x 2 bytes = 134400 bytes.
static uint16_t buffer[LIENZO_PIXELES];
static uint16_t color_actual = COLOR_BLANCO;

void lienzo_limpiar(void) {
    memset(buffer, 0, sizeof(buffer));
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

void lienzo_linea(int x0, int y0, int x1, int y1) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;

    while (1) {
        lienzo_punto(x0, y0, 1);
        if (x0 == x1 && y0 == y1) break;
        int doble = error * 2;
        if (doble >= dy) { error += dy; x0 += sx; }
        if (doble <= dx) { error += dx; y0 += sy; }
    }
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
