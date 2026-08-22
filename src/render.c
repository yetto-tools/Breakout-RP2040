#include "render.h"
#include "lienzo.h"
#include "fuente.h"
#include "sprites.h"
#include "configuracion.h"

#define MARCADOR_ALTO   28   // franja superior reservada al marcador
#define VIDA_PASO       16   // separacion entre cuadritos
#define CARTEL_Y        150  // altura de los avisos sobre la partida
#define CUENTA_ESCALA   10   // el numero de la cuenta atras, x10 (50 x 70 px)
#define CUENTA_MARGEN   16   // hueco que se borra alrededor del numero

// Un color por fila de ladrillos, de arriba a abajo: mismo efecto "arcoiris"
// que en las maquinas Breakout clasicas y ayuda a distinguir filas de un
// vistazo aunque no haya separacion vertical grande.
static const uint16_t COLOR_FILA[LADRILLO_FILAS] = {
    COLOR_ROJO, COLOR_NARANJA, COLOR_AMARILLO,
    COLOR_VERDE, COLOR_CIAN,   COLOR_AZUL,
};

// Escribe el marcador con 3 digitos (centenas, decenas, unidades) en 'destino'.
// No usamos sprintf: arrastra medio printf al binario para formatear 3 cifras.
static void formatear_puntos(char *destino, int puntos) {
    destino[0] = (char)('0' + (puntos / 100) % 10);
    destino[1] = (char)('0' + (puntos / 10)  % 10);
    destino[2] = (char)('0' + puntos % 10);
}

// Franja superior: puntos a la izquierda, vidas a la derecha, linea divisoria.
static void dibujar_marcador(const Juego *j) {
    char texto[4];
    formatear_puntos(texto, j->puntos);
    texto[3] = '\0';
    lienzo_color(COLOR_BLANCO);
    fuente_texto_grande(CAMPO_X_MIN, MARGEN_SEGURO_Y, texto, 2);

    for (int i = 0; i < j->vidas; i++)
        lienzo_sprite(CAMPO_X_MAX - SPRITE_CORAZON_ANCHO - i * VIDA_PASO,
                      MARGEN_SEGURO_Y,
                      SPRITE_CORAZON_ANCHO, SPRITE_CORAZON_ALTO,
                      SPRITE_CORAZON);

    lienzo_color(COLOR_GRIS);
    for (int x = CAMPO_X_MIN; x < CAMPO_X_MAX; x++)
        lienzo_punto(x, MARCADOR_ALTO, 1);
}

// Campo de juego: ladrillos vivos, paleta y pelota.
static void dibujar_campo(const Juego *j) {
    for (int fila = 0; fila < LADRILLO_FILAS; fila++) {
        lienzo_color(COLOR_FILA[fila]);
        for (int col = 0; col < LADRILLO_COLUMNAS; col++)
            if (j->ladrillos[fila][col])
                lienzo_rectangulo(
                    CAMPO_X_MIN + col * LADRILLO_ANCHO,
                    LADRILLO_Y + fila * (LADRILLO_ALTO + LADRILLO_SEPARACION),
                    LADRILLO_ANCHO - 2,     // deja el hueco horizontal
                    LADRILLO_ALTO);
    }

    // Paleta con un filo mas claro arriba: nada de bitmap todavia, pero ya
    // no es un bloque plano.
    lienzo_color(COLOR_CIAN);
    lienzo_rectangulo(j->paleta_x, PALETA_Y, j->paleta_ancho, PALETA_ALTO);
    lienzo_color(COLOR_BLANCO);
    lienzo_rectangulo(j->paleta_x, PALETA_Y, j->paleta_ancho, 2);

    lienzo_sprite(j->pelota_x / 8, j->pelota_y / 8,
                  SPRITE_PELOTA_LADO, SPRITE_PELOTA_LADO, SPRITE_PELOTA);
    if (j->pelota2_activa)
        lienzo_sprite(j->pelota2_x / 8, j->pelota2_y / 8,
                      SPRITE_PELOTA_LADO, SPRITE_PELOTA_LADO, SPRITE_PELOTA);

    if (j->powerup_tipo != POWERUP_NINGUNO) {
        uint16_t color = j->powerup_tipo == POWERUP_PALETA    ? COLOR_CIAN :
                         j->powerup_tipo == POWERUP_LENTO     ? COLOR_AZUL :
                         j->powerup_tipo == POWERUP_MULTIBOLA ? COLOR_MAGENTA :
                         j->powerup_tipo == POWERUP_RAPIDO    ? COLOR_NARANJA :
                         j->powerup_tipo == POWERUP_PALETA_CORTA ? COLOR_ROJO :
                                                               COLOR_VERDE;
        lienzo_color(color);
        lienzo_rectangulo(j->powerup_x, j->powerup_y,
                          POWERUP_TAM, POWERUP_TAM);
        lienzo_color(COLOR_BLANCO);
        if (j->powerup_tipo == POWERUP_PALETA) {
            lienzo_rectangulo(j->powerup_x + 2, j->powerup_y + 5, 8, 2);
        } else if (j->powerup_tipo == POWERUP_PALETA_CORTA) {
            lienzo_rectangulo(j->powerup_x + 4, j->powerup_y + 5, 4, 2);
        } else if (j->powerup_tipo == POWERUP_RAPIDO) {
            lienzo_rectangulo(j->powerup_x + 2, j->powerup_y + 3, 2, 6);
            lienzo_rectangulo(j->powerup_x + 6, j->powerup_y + 3, 2, 6);
            lienzo_rectangulo(j->powerup_x + 4, j->powerup_y + 5, 6, 2);
        } else if (j->powerup_tipo == POWERUP_MULTIBOLA) {
            lienzo_rectangulo(j->powerup_x + 2, j->powerup_y + 4, 3, 3);
            lienzo_rectangulo(j->powerup_x + 7, j->powerup_y + 4, 3, 3);
        } else if (j->powerup_tipo == POWERUP_LENTO) {
            lienzo_rectangulo(j->powerup_x + 5, j->powerup_y + 2, 2, 8);
            lienzo_rectangulo(j->powerup_x + 2, j->powerup_y + 5, 8, 2);
        } else {
            lienzo_rectangulo(j->powerup_x + 5, j->powerup_y + 2, 2, 8);
            lienzo_rectangulo(j->powerup_x + 2, j->powerup_y + 5, 8, 2);
        }
    }
}

// Cartel sobre la partida: hace hueco borrando una franja y la enmarca con
// dos lineas, para que el texto se lea aunque haya ladrillos detras.
static void dibujar_cartel(int y, const char *texto) {
    int escala = 2;
    int alto = FUENTE_ALTO * escala + 12;
    lienzo_borrar_rectangulo(CAMPO_X_MIN, y - 6, CAMPO_ANCHO, alto);
    lienzo_color(COLOR_BLANCO);
    for (int x = CAMPO_X_MIN; x < CAMPO_X_MAX; x++) {
        lienzo_punto(x, y - 6, 1);
        lienzo_punto(x, y - 6 + alto - 1, 1);
    }
    fuente_texto_grande_centrado(y, texto, escala);
}

// El numero de la cuenta atras, grande y en el centro, con el campo de juego
// visible detras para que se vea donde va a salir la pelota.
static void dibujar_cuenta(int numero) {
    int ancho = FUENTE_ANCHO * CUENTA_ESCALA;
    int alto  = FUENTE_ALTO  * CUENTA_ESCALA;
    int x = (ANCHO - ancho) / 2;
    int y = (ALTO  - alto)  / 2;

    // Hueco en negro y marco, para que el numero no se confunda con los
    // ladrillos que hay debajo.
    int mx = x - CUENTA_MARGEN, my = y - CUENTA_MARGEN;
    int mw = ancho + CUENTA_MARGEN * 2, mh = alto + CUENTA_MARGEN * 2;
    lienzo_borrar_rectangulo(mx, my, mw, mh);
    lienzo_color(COLOR_AMARILLO);
    lienzo_rectangulo(mx, my, mw, 2);              // borde superior
    lienzo_rectangulo(mx, my + mh - 2, mw, 2);     // borde inferior
    lienzo_rectangulo(mx, my, 2, mh);              // borde izquierdo
    lienzo_rectangulo(mx + mw - 2, my, 2, mh);     // borde derecho

    lienzo_color(COLOR_BLANCO);
    fuente_caracter_grande(x, y, (char)('0' + numero), CUENTA_ESCALA);
}

static void dibujar_titulo(void) {
    lienzo_color(COLOR_ROJO);
    fuente_texto_grande_centrado(40, "BREAKOUT", 4);
    lienzo_color(COLOR_CIAN);
    fuente_texto_grande_centrado(80, "RP2040", 3);
    lienzo_color(COLOR_BLANCO);
    fuente_texto_grande_centrado(115, "ERICK RASHON", 2);
}

static void dibujar_final(const Juego *j) {
    lienzo_color(j->estado == JUEGO_GANADO ? COLOR_VERDE : COLOR_ROJO);
    fuente_texto_grande_centrado(90, j->estado == JUEGO_GANADO ? "GANASTE"
                                                               : "GAME OVER", 3);
    char texto[] = "SCORE 000";
    formatear_puntos(texto + 6, j->puntos);
    lienzo_color(COLOR_BLANCO);
    fuente_texto_grande_centrado(140, texto, 2);
}

void render_dibujar(const Juego *j) {
    lienzo_limpiar();

    switch (j->estado) {
        case JUEGO_JUGANDO:
            dibujar_marcador(j);
            dibujar_campo(j);
            break;

        case JUEGO_CUENTA:
            dibujar_marcador(j);
            dibujar_campo(j);
            dibujar_cuenta(j->cuenta);
            break;

        case JUEGO_PAUSADO:
            // La partida se sigue viendo debajo: solo se le pone el cartel.
            dibujar_marcador(j);
            dibujar_campo(j);
            dibujar_cartel(CARTEL_Y, "PAUSA");
            break;

        case JUEGO_MENU:
            dibujar_titulo();
            lienzo_color(COLOR_AMARILLO);
            fuente_texto_grande_centrado(230, "PULSA SW", 2);
            break;

        case JUEGO_PERDIDO:
        case JUEGO_GANADO:
            dibujar_final(j);
            lienzo_color(COLOR_AMARILLO);
            fuente_texto_grande_centrado(230, "PULSA SW", 2);
            break;
    }
}

void render_vida_perdida(const Juego *j) {
    lienzo_limpiar();
    dibujar_marcador(j);
    dibujar_campo(j);
    dibujar_cartel(CARTEL_Y, "VIDA MENOS");
}
