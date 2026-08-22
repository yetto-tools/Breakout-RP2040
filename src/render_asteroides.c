#include "render_asteroides.h"
#include "lienzo.h"
#include "fuente.h"
#include "sprites.h"
#include "configuracion.h"

static const int16_t SENO[AST_ANGULOS] = {
       0,  50,  98, 142, 181, 213, 237, 251,
     256, 251, 237, 213, 181, 142,  98,  50,
       0, -50, -98,-142,-181,-213,-237,-251,
    -256,-251,-237,-213,-181,-142, -98, -50
};

static int dir_x(int angulo) { return SENO[angulo & 31]; }
static int dir_y(int angulo) { return -SENO[(angulo + 8) & 31]; }

static void numero3(char *s, int numero) {
    if (numero > 999) numero = 999;
    s[0] = (char)('0' + numero / 100);
    s[1] = (char)('0' + (numero / 10) % 10);
    s[2] = (char)('0' + numero % 10);
    s[3] = '\0';
}

static void dibujar_hud(const JuegoAsteroides *j) {
    char puntos[4];
    numero3(puntos, j->puntos);
    lienzo_color(COLOR_BLANCO);
    fuente_texto_grande(CAMPO_X_MIN, MARGEN_SEGURO_Y, puntos, 2);

    for (int i = 0; i < j->vidas; i++)
        lienzo_sprite(CAMPO_X_MAX - SPRITE_CORAZON_ANCHO - i * 15,
                      MARGEN_SEGURO_Y, SPRITE_CORAZON_ANCHO,
                      SPRITE_CORAZON_ALTO, SPRITE_CORAZON);

    char nivel[] = {'L', (char)('0' + j->nivel % 10), '\0'};
    lienzo_color(COLOR_AMARILLO);
    fuente_texto_grande(108, MARGEN_SEGURO_Y, nivel, 2);

    lienzo_color(COLOR_GRIS);
    lienzo_linea(CAMPO_X_MIN, AST_HUD_ALTO - 2,
                 CAMPO_X_MAX - 1, AST_HUD_ALTO - 2);
}

static void dibujar_nave(const Nave *n) {
    if (n->invulnerable > 0 && ((n->invulnerable / 5) & 1)) return;
    int cx = n->x / 256, cy = n->y / 256;
    int punta_x = cx + dir_x(n->angulo) * 11 / 256;
    int punta_y = cy + dir_y(n->angulo) * 11 / 256;
    int izq_x = cx + dir_x(n->angulo + 12) * 8 / 256;
    int izq_y = cy + dir_y(n->angulo + 12) * 8 / 256;
    int der_x = cx + dir_x(n->angulo - 12) * 8 / 256;
    int der_y = cy + dir_y(n->angulo - 12) * 8 / 256;

    lienzo_color(COLOR_CIAN);
    lienzo_linea(punta_x, punta_y, izq_x, izq_y);
    lienzo_linea(izq_x, izq_y, cx, cy);
    lienzo_linea(cx, cy, der_x, der_y);
    lienzo_linea(der_x, der_y, punta_x, punta_y);
    lienzo_color(COLOR_BLANCO);
    lienzo_punto(punta_x, punta_y, 1);

    if (n->impulsando) {
        int llama_x = cx + dir_x(n->angulo + 16) * 11 / 256;
        int llama_y = cy + dir_y(n->angulo + 16) * 11 / 256;
        lienzo_color(COLOR_NARANJA);
        lienzo_linea(cx, cy, llama_x, llama_y);
    }
}

static void dibujar_asteroide(const Asteroide *a) {
    int cx = a->x / 256, cy = a->y / 256;
    int radio = asteroide_radio(a->tamano);
    int primero_x = 0, primero_y = 0, anterior_x = 0, anterior_y = 0;
    lienzo_color(a->tamano == 3 ? COLOR_GRIS :
                  a->tamano == 2 ? COLOR_NARANJA : COLOR_AMARILLO);

    for (int i = 0; i < 8; i++) {
        int variacion = ((a->forma >> (i & 7)) & 1) ? 2 : -1;
        int r = radio + variacion;
        int angulo = i * 4;
        int x = cx + dir_x(angulo) * r / 256;
        int y = cy + dir_y(angulo) * r / 256;
        if (i == 0) {
            primero_x = anterior_x = x;
            primero_y = anterior_y = y;
        } else {
            lienzo_linea(anterior_x, anterior_y, x, y);
            anterior_x = x;
            anterior_y = y;
        }
    }
    lienzo_linea(anterior_x, anterior_y, primero_x, primero_y);
}

static void dibujar_partida(const JuegoAsteroides *j) {
    dibujar_hud(j);
    for (int i = 0; i < AST_MAXIMOS; i++)
        if (j->asteroides[i].activo) dibujar_asteroide(&j->asteroides[i]);
    for (int i = 0; i < BALAS_MAXIMAS; i++) {
        if (!j->balas[i].activa) continue;
        lienzo_color(COLOR_BLANCO);
        lienzo_rectangulo(j->balas[i].x / 256 - 1,
                          j->balas[i].y / 256 - 1, 3, 3);
    }
    dibujar_nave(&j->nave);
}

static void dibujar_menu(void) {
    lienzo_color(COLOR_CIAN);
    fuente_texto_grande_centrado(52, "ASTEROIDES", 3);
    lienzo_color(COLOR_BLANCO);
    fuente_texto_grande_centrado(92, "RP2040", 3);
    lienzo_color(COLOR_GRIS);
    fuente_texto_grande_centrado(145, "LADOS GIRA", 2);
    fuente_texto_grande_centrado(168, "ARRIBA AVANZA", 2);
    fuente_texto_grande_centrado(190, "ABAJO FRENA", 2);
    lienzo_color(COLOR_AMARILLO);
    fuente_texto_grande_centrado(230, "SW DISPARA", 2);
}

void render_asteroides_dibujar(const JuegoAsteroides *j) {
    lienzo_limpiar();
    if (j->estado == AST_MENU) {
        dibujar_menu();
    } else if (j->estado == AST_PERDIDO) {
        lienzo_color(COLOR_ROJO);
        fuente_texto_grande_centrado(90, "GAME OVER", 3);
        char puntos[4];
        numero3(puntos, j->puntos);
        lienzo_color(COLOR_BLANCO);
        fuente_texto_grande_centrado(140, puntos, 3);
        lienzo_color(COLOR_AMARILLO);
        fuente_texto_grande_centrado(220, "PULSA SW", 2);
    } else {
        dibujar_partida(j);
    }
}
