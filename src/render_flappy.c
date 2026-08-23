#include <stdio.h>
#include "render_flappy.h"
#include "lienzo.h"
#include "fuente.h"
#include "sprites.h"
#include "configuracion.h"

#define COLOR_CIELO      0x5D9F   // celeste
#define COLOR_SUELO      0xDD90   // arena/tierra
#define COLOR_TUBO       COLOR_VERDE
#define COLOR_TUBO_TAPA  0x0500   // verde mas oscuro, la boca del tubo

#define CAMPO_ALTO_FLAPPY (ALTO - SUELO_ALTO)

static void dibujar_tubo(const Tubo *t) {
    int hueco_arriba = t->hueco_y - TUBO_HUECO / 2;
    int hueco_abajo  = t->hueco_y + TUBO_HUECO / 2;

    lienzo_color(COLOR_TUBO);
    lienzo_rectangulo(t->x, 0, TUBO_ANCHO, hueco_arriba);
    lienzo_rectangulo(t->x, hueco_abajo, TUBO_ANCHO, CAMPO_ALTO_FLAPPY - hueco_abajo);

    lienzo_color(COLOR_TUBO_TAPA);
    lienzo_rectangulo(t->x - 3, hueco_arriba - 8, TUBO_ANCHO + 6, 8);
    lienzo_rectangulo(t->x - 3, hueco_abajo, TUBO_ANCHO + 6, 8);
}

void render_flappy_dibujar(const JuegoFlappy *j) {
    lienzo_color(COLOR_CIELO);
    lienzo_rectangulo(0, 0, ANCHO, CAMPO_ALTO_FLAPPY);
    lienzo_color(COLOR_SUELO);
    lienzo_rectangulo(0, CAMPO_ALTO_FLAPPY, ANCHO, SUELO_ALTO);

    if (j->estado != FLAPPY_MENU)
        for (int i = 0; i < TUBOS_TOTAL; i++)
            dibujar_tubo(&j->tubos[i]);

    const uint16_t *sprite = (j->velocidad_y < 0) ? SPRITE_PAJARO_ARRIBA : SPRITE_PAJARO_ABAJO;
    lienzo_sprite(PAJARO_X, j->pajaro_y / 8, SPRITE_PAJARO_ANCHO, SPRITE_PAJARO_ALTO, sprite);

    char texto[20];
    switch (j->estado) {
        case FLAPPY_MENU:
            fuente_texto_grande_centrado(60, "FLAPPY", 2);
            fuente_texto_grande_centrado(84, "BIRD", 2);
            fuente_texto_centrado(170, "PULSA SW");
            break;

        case FLAPPY_JUGANDO:
            snprintf(texto, sizeof texto, "%d", j->puntos);
            fuente_texto_grande_centrado(10, texto, 2);
            break;

        case FLAPPY_PERDIDO:
            fuente_texto_centrado(90, "GAME OVER");
            snprintf(texto, sizeof texto, "PUNTOS %d", j->puntos);
            fuente_texto_centrado(112, texto);
            snprintf(texto, sizeof texto, "MEJOR %d", j->mejor_puntaje);
            fuente_texto_centrado(127, texto);
            fuente_texto_centrado(170, "PULSA SW");
            break;
    }
}
