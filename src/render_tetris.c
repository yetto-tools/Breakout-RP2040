#include "render_tetris.h"
#include "lienzo.h"
#include "fuente.h"
#include "sprites.h"
#include "configuracion.h"

// Un sprite de bloque por tipo de pieza, en el mismo orden que la tabla
// PIEZAS de tetris.c (I, O, T, S, Z, J, L). campo[f][c] guarda tipo+1, asi
// que un bloque fijado se pinta con BLOQUES[campo[f][c] - 1].
static const uint16_t *const BLOQUES[TET_TIPOS] = {
    SPRITE_BLOQUE_I, SPRITE_BLOQUE_O, SPRITE_BLOQUE_T, SPRITE_BLOQUE_S,
    SPRITE_BLOQUE_Z, SPRITE_BLOQUE_J, SPRITE_BLOQUE_L,
};

#define PANEL_X   (TET_ORIGEN_X + TET_COLUMNAS * TET_CELDA + 14)

static void numero(char *s, int valor, int digitos) {
    if (valor < 0) valor = 0;
    int tope = 1;
    for (int i = 0; i < digitos; i++) tope *= 10;
    if (valor >= tope) valor = tope - 1;
    s[digitos] = '\0';
    for (int i = digitos - 1; i >= 0; i--) {
        s[i] = (char)('0' + valor % 10);
        valor /= 10;
    }
}

// Dibuja las celdas ocupadas de una pieza (tipo, rotacion) con su caja 4x4
// anclada en pixeles (x0, y0). La usan tanto la pieza activa sobre el campo
// como la vista previa de "siguiente" en el panel lateral.
static void dibujar_pieza_en(int tipo, int rotacion, int x0, int y0) {
    for (int f = 0; f < TET_CAJA; f++) {
        for (int c = 0; c < TET_CAJA; c++) {
            if (!tetris_pieza_celda(tipo, rotacion, f, c)) continue;
            lienzo_sprite(x0 + c * TET_CELDA, y0 + f * TET_CELDA,
                          SPRITE_BLOQUE_LADO, SPRITE_BLOQUE_LADO,
                          BLOQUES[tipo]);
        }
    }
}

static void dibujar_borde_campo(void) {
    int ancho = TET_COLUMNAS * TET_CELDA;
    int alto = TET_FILAS * TET_CELDA;
    lienzo_color(COLOR_GRIS);
    lienzo_rectangulo(TET_ORIGEN_X - 2, TET_ORIGEN_Y - 2, ancho + 4, 2);
    lienzo_rectangulo(TET_ORIGEN_X - 2, TET_ORIGEN_Y + alto, ancho + 4, 2);
    lienzo_rectangulo(TET_ORIGEN_X - 2, TET_ORIGEN_Y - 2, 2, alto + 4);
    lienzo_rectangulo(TET_ORIGEN_X + ancho, TET_ORIGEN_Y - 2, 2, alto + 4);
}

static void dibujar_campo(const JuegoTetris *j) {
    dibujar_borde_campo();
    for (int f = 0; f < TET_FILAS; f++)
        for (int c = 0; c < TET_COLUMNAS; c++)
            if (j->campo[f][c])
                lienzo_sprite(TET_ORIGEN_X + c * TET_CELDA,
                              TET_ORIGEN_Y + f * TET_CELDA,
                              SPRITE_BLOQUE_LADO, SPRITE_BLOQUE_LADO,
                              BLOQUES[j->campo[f][c] - 1]);

    if (j->estado == TET_JUGANDO || j->estado == TET_PAUSADO)
        dibujar_pieza_en(j->pieza_tipo, j->pieza_rotacion,
                         TET_ORIGEN_X + j->pieza_columna * TET_CELDA,
                         TET_ORIGEN_Y + j->pieza_fila * TET_CELDA);
}

static void dibujar_panel(const JuegoTetris *j) {
    lienzo_color(COLOR_BLANCO);
    fuente_texto(PANEL_X, TET_ORIGEN_Y, "SIGUIENTE");

    lienzo_color(COLOR_GRIS);
    lienzo_rectangulo(PANEL_X, TET_ORIGEN_Y + 10, TET_CAJA * TET_CELDA + 4,
                      TET_CAJA * TET_CELDA + 4);
    dibujar_pieza_en(j->siguiente_tipo, 0, PANEL_X + 2, TET_ORIGEN_Y + 12);

    int y = TET_ORIGEN_Y + 10 + TET_CAJA * TET_CELDA + 4 + 16;
    char texto[6];

    lienzo_color(COLOR_AMARILLO);
    fuente_texto(PANEL_X, y, "PUNTOS");
    lienzo_color(COLOR_BLANCO);
    numero(texto, j->puntos, 5);
    fuente_texto(PANEL_X, y + 10, texto);

    y += 28;
    lienzo_color(COLOR_CIAN);
    fuente_texto(PANEL_X, y, "LINEAS");
    lienzo_color(COLOR_BLANCO);
    numero(texto, j->lineas, 3);
    fuente_texto(PANEL_X, y + 10, texto);

    y += 28;
    lienzo_color(COLOR_VERDE);
    fuente_texto(PANEL_X, y, "NIVEL");
    lienzo_color(COLOR_BLANCO);
    numero(texto, j->nivel, 2);
    fuente_texto(PANEL_X, y + 10, texto);
}

static void dibujar_partida(const JuegoTetris *j) {
    dibujar_campo(j);
    dibujar_panel(j);

    if (j->estado == TET_PAUSADO) {
        lienzo_color(COLOR_NEGRO);
        lienzo_rectangulo(62, 130, 116, 28);
        lienzo_color(COLOR_BLANCO);
        fuente_texto_grande_centrado(137, "PAUSA", 2);
    }
}

static void dibujar_cuenta(const JuegoTetris *j) {
    dibujar_campo(j);
    dibujar_panel(j);
    lienzo_color(COLOR_NEGRO);
    lienzo_rectangulo(90, 120, 60, 40);
    lienzo_color(COLOR_AMARILLO);
    char c[2] = { (char)('0' + j->cuenta), '\0' };
    fuente_texto_grande_centrado(128, c, 4);
}

void render_tetris_dibujar(const JuegoTetris *j) {
    lienzo_limpiar();
    if (j->estado == TET_MENU) {
        lienzo_color(COLOR_CIAN);
        fuente_texto_grande_centrado(65, "TETRIS", 4);
        lienzo_color(COLOR_AMARILLO);
        fuente_texto_grande_centrado(115, "RP2040", 3);
        lienzo_color(COLOR_BLANCO);
        fuente_texto_grande_centrado(170, "JOYSTICK MUEVE", 2);
        fuente_texto_grande_centrado(195, "ARRIBA GIRA", 2);
        lienzo_color(COLOR_AMARILLO);
        fuente_texto_grande_centrado(225, "PULSA SW", 2);
    } else if (j->estado == TET_CUENTA) {
        dibujar_cuenta(j);
    } else if (j->estado == TET_GANADO || j->estado == TET_PERDIDO) {
        lienzo_color(j->estado == TET_GANADO ? COLOR_VERDE : COLOR_ROJO);
        fuente_texto_grande_centrado(90,
            j->estado == TET_GANADO ? "GANASTE" : "GAME OVER", 3);
        char texto[6];
        numero(texto, j->puntos, 5);
        lienzo_color(COLOR_BLANCO);
        fuente_texto_grande_centrado(140, texto, 3);
        lienzo_color(COLOR_AMARILLO);
        fuente_texto_grande_centrado(220, "PULSA SW", 2);
    } else {
        dibujar_partida(j);
    }
}
