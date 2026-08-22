#include "render_pacman.h"
#include "lienzo.h"
#include "fuente.h"
#include "sprites.h"
#include "configuracion.h"

#define RADIO_PAC 6

static void numero3(char *s, int numero) {
    if (numero > 999) numero = 999;
    s[0] = (char)('0' + numero / 100);
    s[1] = (char)('0' + (numero / 10) % 10);
    s[2] = (char)('0' + numero % 10);
    s[3] = '\0';
}

static void dibujar_hud(const JuegoPac *j) {
    char puntos[4];
    numero3(puntos, j->puntos);
    lienzo_color(COLOR_BLANCO);
    fuente_texto_grande(CAMPO_X_MIN, MARGEN_SEGURO_Y, puntos, 2);
    for (int i = 0; i < j->vidas; i++)
        lienzo_sprite(CAMPO_X_MAX - SPRITE_CORAZON_ANCHO - i * 15,
                      MARGEN_SEGURO_Y, SPRITE_CORAZON_ANCHO,
                      SPRITE_CORAZON_ALTO, SPRITE_CORAZON);
}

static void dibujar_laberinto(const JuegoPac *j) {
    for (int fila = 0; fila < PAC_FILAS; fila++) {
        for (int col = 0; col < PAC_COLUMNAS; col++) {
            int x = PAC_ORIGEN_X + col * PAC_CELDA;
            int y = PAC_ORIGEN_Y + fila * PAC_CELDA;
            char celda = j->mapa[fila][col];
            if (celda == '#') {
                lienzo_color(COLOR_AZUL);
                lienzo_rectangulo(x + 1, y + 1, PAC_CELDA - 2, PAC_CELDA - 2);
                lienzo_color(0x0010);
                lienzo_rectangulo(x + 3, y + 3, PAC_CELDA - 6, PAC_CELDA - 6);
            } else if (celda == '.') {
                lienzo_color(COLOR_AMARILLO);
                lienzo_rectangulo(x + PAC_CELDA / 2,
                                  y + PAC_CELDA / 2, 2, 2);
            } else if (celda == 'o') {
                lienzo_color(COLOR_BLANCO);
                lienzo_rectangulo(x + PAC_CELDA / 2 - 2,
                                  y + PAC_CELDA / 2 - 2, 6, 6);
            }
        }
    }
}

static int valor_absoluto(int x) { return x < 0 ? -x : x; }

static void dibujar_pacman(const JuegoPac *j) {
    if (j->invulnerable > 0 && ((j->invulnerable / 5) & 1)) return;
    int cx = j->pacman.x / 256;
    int cy = j->pacman.y / 256;
    int boca_abierta = ((j->tick / 5) & 1) != 0;
    lienzo_color(COLOR_AMARILLO);
    for (int dy = -RADIO_PAC; dy <= RADIO_PAC; dy++) {
        for (int dx = -RADIO_PAC; dx <= RADIO_PAC; dx++) {
            if (dx * dx + dy * dy > RADIO_PAC * RADIO_PAC) continue;
            int boca = 0;
            if (boca_abierta) {
                if (j->pacman.direccion == PAC_DIR_DERECHA)
                    boca = dx >= 0 && valor_absoluto(dy) * 2 <= dx;
                else if (j->pacman.direccion == PAC_DIR_IZQUIERDA)
                    boca = dx <= 0 && valor_absoluto(dy) * 2 <= -dx;
                else if (j->pacman.direccion == PAC_DIR_ARRIBA)
                    boca = dy <= 0 && valor_absoluto(dx) * 2 <= -dy;
                else if (j->pacman.direccion == PAC_DIR_ABAJO)
                    boca = dy >= 0 && valor_absoluto(dx) * 2 <= dy;
            }
            if (!boca) lienzo_punto(cx + dx, cy + dy, 1);
        }
    }
}

static void dibujar_fantasma(const JuegoPac *j, int indice) {
    static const uint16_t COLORES[PAC_FANTASMAS] = {
        COLOR_ROJO, 0xF81F, COLOR_CIAN, COLOR_NARANJA
    };
    const Fantasma *g = &j->fantasmas[indice];
    int cx = g->x / 256, cy = g->y / 256;
    uint16_t color = COLORES[indice];
    if (j->poder_frames > 0)
        color = (j->poder_frames < 120 && ((j->poder_frames / 10) & 1))
                    ? COLOR_BLANCO : COLOR_AZUL;

    lienzo_color(color);
    for (int dy = -6; dy <= 1; dy++)
        for (int dx = -6; dx <= 6; dx++)
            if (dy >= 0 || dx * dx + dy * dy <= 36)
                lienzo_punto(cx + dx, cy + dy, 1);
    lienzo_rectangulo(cx - 6, cy, 13, 6);
    lienzo_color(COLOR_NEGRO);
    lienzo_rectangulo(cx - 4, cy + 4, 3, 2);
    lienzo_rectangulo(cx + 2, cy + 4, 3, 2);
    lienzo_color(COLOR_BLANCO);
    lienzo_rectangulo(cx - 4, cy - 2, 3, 3);
    lienzo_rectangulo(cx + 2, cy - 2, 3, 3);
    lienzo_color(COLOR_AZUL);
    lienzo_punto(cx - 3, cy - 1, 1);
    lienzo_punto(cx + 3, cy - 1, 1);
}

static void dibujar_partida(const JuegoPac *j) {
    dibujar_hud(j);
    dibujar_laberinto(j);
    dibujar_pacman(j);
    for (int i = 0; i < PAC_FANTASMAS; i++) dibujar_fantasma(j, i);

    if (j->estado == PAC_PAUSADO) {
        lienzo_color(COLOR_NEGRO);
        lienzo_rectangulo(62, 130, 116, 28);
        lienzo_color(COLOR_BLANCO);
        fuente_texto_grande_centrado(137, "PAUSA", 2);
    }
}

void render_pacman_dibujar(const JuegoPac *j) {
    lienzo_limpiar();
    if (j->estado == PAC_MENU) {
        lienzo_color(COLOR_AMARILLO);
        fuente_texto_grande_centrado(65, "PAC MAN", 4);
        lienzo_color(COLOR_CIAN);
        fuente_texto_grande_centrado(115, "RP2040", 3);
        lienzo_color(COLOR_BLANCO);
        fuente_texto_grande_centrado(170, "JOYSTICK MUEVE", 2);
        lienzo_color(COLOR_AMARILLO);
        fuente_texto_grande_centrado(225, "PULSA SW", 2);
    } else if (j->estado == PAC_GANADO || j->estado == PAC_PERDIDO) {
        lienzo_color(j->estado == PAC_GANADO ? COLOR_VERDE : COLOR_ROJO);
        fuente_texto_grande_centrado(90,
            j->estado == PAC_GANADO ? "GANASTE" : "GAME OVER", 3);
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
