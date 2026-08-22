#include <string.h>
#include "lienzo.h"

// El buffer es estatico: el juego no reserva memoria dinamica en ningun sitio.
static uint8_t buffer[LIENZO_TAM];

void lienzo_limpiar(void) {
    memset(buffer, 0, LIENZO_TAM);
}

void lienzo_punto(int x, int y, int encendido) {
    if (x < 0 || x >= ANCHO || y < 0 || y >= ALTO) return;   // recorte
    int indice = x + (y / 8) * ANCHO;
    uint8_t mascara = (uint8_t)(1u << (y & 7));
    if (encendido) buffer[indice] |=  mascara;
    else           buffer[indice] &= (uint8_t)~mascara;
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

void lienzo_sprite(int x, int y, int ancho, int alto, const uint8_t *bitmap) {
    int bytes_por_fila = (ancho + 7) / 8;
    for (int fila = 0; fila < alto; fila++) {
        const uint8_t *inicio_fila = bitmap + fila * bytes_por_fila;
        for (int col = 0; col < ancho; col++) {
            uint8_t byte = inicio_fila[col / 8];
            if (byte & (0x80u >> (col & 7)))
                lienzo_punto(x + col, y + fila, 1);
        }
    }
}

const uint8_t *lienzo_buffer(void) {
    return buffer;
}
