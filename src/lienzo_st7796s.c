#include "lienzo_st7796s.h"
#include "pantalla_st7796s.h"

#define COLOR_NEGRO_LOCAL 0x0000

static uint16_t buffer[ANCHO_ST7796S * ALTURA_BANDA_ST7796S];
static uint16_t color_actual = 0xFFFF;
static int banda_y0;      // fila absoluta donde empieza la franja abierta
static int banda_alto;    // filas realmente usables de esta franja (recortadas)

void lienzo_st7796s_iniciar_banda(int y0) {
    if (y0 < 0) y0 = 0;
    banda_y0 = y0;
    banda_alto = ALTURA_BANDA_ST7796S;
    if (banda_y0 + banda_alto > ALTO_ST7796S) banda_alto = ALTO_ST7796S - banda_y0;
    if (banda_alto < 0) banda_alto = 0;

    for (int i = 0; i < ANCHO_ST7796S * ALTURA_BANDA_ST7796S; i++) buffer[i] = COLOR_NEGRO_LOCAL;
}

void lienzo_st7796s_color(uint16_t color) {
    color_actual = color;
}

void lienzo_st7796s_punto(int x, int y, int encendido) {
    if (x < 0 || x >= ANCHO_ST7796S) return;
    int fila_local = y - banda_y0;
    if (fila_local < 0 || fila_local >= banda_alto) return;   // fuera de la franja
    buffer[x + fila_local * ANCHO_ST7796S] = encendido ? color_actual : COLOR_NEGRO_LOCAL;
}

void lienzo_st7796s_rectangulo(int x, int y, int ancho, int alto) {
    for (int j = 0; j < alto; j++)
        for (int i = 0; i < ancho; i++)
            lienzo_st7796s_punto(x + i, y + j, 1);
}

void lienzo_st7796s_borrar_rectangulo(int x, int y, int ancho, int alto) {
    for (int j = 0; j < alto; j++)
        for (int i = 0; i < ancho; i++)
            lienzo_st7796s_punto(x + i, y + j, 0);
}

void lienzo_st7796s_sprite(int x, int y, int ancho, int alto, const uint16_t *pixeles) {
    for (int j = 0; j < alto; j++) {
        int fila_local = (y + j) - banda_y0;
        if (fila_local < 0 || fila_local >= banda_alto) continue;
        for (int i = 0; i < ancho; i++) {
            int px = x + i;
            if (px < 0 || px >= ANCHO_ST7796S) continue;
            uint16_t color = pixeles[i + j * ancho];
            if (color != COLOR_NEGRO_LOCAL) buffer[px + fila_local * ANCHO_ST7796S] = color;
        }
    }
}

void lienzo_st7796s_enviar_banda(void) {
    if (banda_alto <= 0) return;
    pantalla_st7796s_volcar_banda(buffer, banda_y0, banda_alto);
}
