#include "render.h"
#include "lienzo.h"
#include "fuente.h"
#include "configuracion.h"

#define MARCADOR_ALTO   8    // franja superior reservada al marcador
#define VIDA_TAM        4    // lado del cuadrito que representa una vida
#define VIDA_PASO       6    // separacion entre cuadritos
#define CARTEL_Y       40    // altura de los avisos sobre la partida
#define CUENTA_ESCALA   5    // el numero de la cuenta atras, x5 (25 x 35 px)
#define CUENTA_MARGEN   6    // hueco que se borra alrededor del numero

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
    fuente_texto(0, 0, texto);

    for (int i = 0; i < j->vidas; i++)
        lienzo_rectangulo(ANCHO - VIDA_TAM - i * VIDA_PASO, 1,
                          VIDA_TAM, VIDA_TAM);

    for (int x = 0; x < ANCHO; x++) lienzo_punto(x, MARCADOR_ALTO, 1);
}

// La formacion de invasores: un bloque por celda viva, igual que los
// ladrillos del Breakout del que viene este proyecto. El invasor que anda
// en picada NO se dibuja aqui: se pinta aparte, en su posicion libre.
static void dibujar_formacion(const Juego *j) {
    for (int fila = 0; fila < INVASOR_FILAS; fila++) {
        int y = j->formacion_y + fila * (INVASOR_ALTO + INVASOR_SEP_Y);
        for (int col = 0; col < INVASOR_COLUMNAS; col++) {
            if (!j->invasores[fila][col]) continue;
            if (j->atacante_activo && j->atacante_fila == fila &&
                j->atacante_col == col) continue;

            lienzo_rectangulo(j->formacion_x + col * INVASOR_ANCHO, y,
                              INVASOR_ANCHO - 1, INVASOR_ALTO);
        }
    }

    if (j->atacante_activo)
        lienzo_rectangulo(j->atacante_x, j->atacante_y,
                          INVASOR_ANCHO - 1, INVASOR_ALTO);
}

// La nave del jugador: el cuerpo y un pequeno canon centrado encima, para
// distinguirla de un invasor mas a simple vista.
static void dibujar_jugador(const Juego *j) {
    lienzo_rectangulo(j->jugador_x, JUGADOR_Y, JUGADOR_ANCHO, JUGADOR_ALTO);
    lienzo_rectangulo(j->jugador_x + JUGADOR_ANCHO / 2 - 1, JUGADOR_Y - 2, 2, 2);
}

static void dibujar_balas(const Juego *j) {
    if (j->bala_jugador.activa)
        lienzo_rectangulo(j->bala_jugador.x, j->bala_jugador.y, BALA_ANCHO, BALA_ALTO);

    for (int i = 0; i < BALAS_ENEMIGO_MAX; i++) {
        const Bala *b = &j->balas_enemigo[i];
        if (b->activa) lienzo_rectangulo(b->x, b->y, BALA_ANCHO, BALA_ALTO);
    }
}

static void dibujar_campo(const Juego *j) {
    dibujar_formacion(j);
    dibujar_jugador(j);
    dibujar_balas(j);
}

// Cartel sobre la partida: hace hueco borrando una franja y la enmarca con
// dos lineas, para que el texto se lea aunque haya invasores detras.
static void dibujar_cartel(int y, const char *texto) {
    int alto = FUENTE_ALTO + 6;
    lienzo_borrar_rectangulo(0, y - 3, ANCHO, alto);
    for (int x = 0; x < ANCHO; x++) {
        lienzo_punto(x, y - 3, 1);
        lienzo_punto(x, y - 3 + alto - 1, 1);
    }
    fuente_texto_centrado(y, texto);
}

// El numero de la cuenta atras, grande y en el centro, con el campo de juego
// visible detras para que se vea la formacion antes de que empiece a moverse.
static void dibujar_cuenta(int numero) {
    int ancho = FUENTE_ANCHO * CUENTA_ESCALA;
    int alto  = FUENTE_ALTO  * CUENTA_ESCALA;
    int x = (ANCHO - ancho) / 2;
    int y = (ALTO  - alto)  / 2;

    int mx = x - CUENTA_MARGEN, my = y - CUENTA_MARGEN;
    int mw = ancho + CUENTA_MARGEN * 2, mh = alto + CUENTA_MARGEN * 2;
    lienzo_borrar_rectangulo(mx, my, mw, mh);
    lienzo_rectangulo(mx, my, mw, 1);              // borde superior
    lienzo_rectangulo(mx, my + mh - 1, mw, 1);     // borde inferior
    lienzo_rectangulo(mx, my, 1, mh);              // borde izquierdo
    lienzo_rectangulo(mx + mw - 1, my, 1, mh);     // borde derecho

    fuente_caracter_grande(x, y, (char)('0' + numero), CUENTA_ESCALA);
}

static void dibujar_titulo(void) {
    fuente_texto_centrado(8, "SPACE");
    fuente_texto_centrado(18, "INVADERS");
    fuente_texto_centrado(28, "ERICK RASHON");
}

// El record guardado en flash. Se dibuja igual en el menu y en el final.
static void dibujar_record(int y, int record) {
    char texto[] = "RECORD 000";
    formatear_puntos(texto + 7, record);
    fuente_texto_centrado(y, texto);
}

static void dibujar_final(const Juego *j) {
    fuente_texto_centrado(14, j->estado == JUEGO_GANADO ? "GANASTE"
                                                        : "GAME OVER");
    char texto[] = "SCORE 000";
    formatear_puntos(texto + 6, j->puntos);
    fuente_texto_centrado(30, texto);
}

void render_dibujar(const Juego *j, int record) {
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

        case JUEGO_MENU:
            dibujar_titulo();
            dibujar_record(41, record);
            fuente_texto_centrado(49, "PULSA SW");
            // Ultima linea util del panel: 57 + FUENTE_ALTO = 64 justo.
            fuente_texto_centrado(57, VERSION_ETIQUETA);
            break;

        case JUEGO_PERDIDO:
        case JUEGO_GANADO:
            dibujar_final(j);
            dibujar_record(41, record);
            fuente_texto_centrado(52, "PULSA SW");
            break;
    }
}

void render_vida_perdida(const Juego *j) {
    lienzo_limpiar();
    dibujar_marcador(j);
    dibujar_campo(j);
    dibujar_cartel(CARTEL_Y, "VIDA MENOS");
}
