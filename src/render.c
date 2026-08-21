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

// De coordenadas de rejilla a pixeles. Se dibuja CELDA-1 y no CELDA para
// dejar un pixel de aire entre casillas: sin ese hueco la serpiente se ve como
// una barra maciza y no se distinguen los segmentos.
static void dibujar_celda(int c, int f) {
    lienzo_rectangulo(REJILLA_X0 + c * CELDA,
                      REJILLA_Y0 + f * CELDA,
                      CELDA - 1, CELDA - 1);
}

// La comida se dibuja hueca (un marco de 1 px) para que no se confunda con un
// segmento del cuerpo, que va macizo.
static void dibujar_comida(const Juego *j) {
    int x = REJILLA_X0 + j->comida.c * CELDA;
    int y = REJILLA_Y0 + j->comida.f * CELDA;
    int lado = CELDA - 1;

    lienzo_rectangulo(x, y, lado, 1);
    lienzo_rectangulo(x, y + lado - 1, lado, 1);
    lienzo_rectangulo(x, y, 1, lado);
    lienzo_rectangulo(x + lado - 1, y, 1, lado);
}

// La serpiente entera. La cabeza se marca con un punto en el centro para que
// se vea hacia donde va cuando esta enroscada.
static void dibujar_serpiente(const Juego *j) {
    for (int i = 0; i < j->largo; i++) {
        Celda s = juego_segmento(j, i);
        dibujar_celda(s.c, s.f);
    }

    Celda cabeza = juego_segmento(j, 0);
    lienzo_punto(REJILLA_X0 + cabeza.c * CELDA + 1,
                 REJILLA_Y0 + cabeza.f * CELDA + 1, 0);
}

static void dibujar_campo(const Juego *j) {
    dibujar_comida(j);
    dibujar_serpiente(j);
}

// Cartel sobre la partida: hace hueco borrando una franja y la enmarca con
// dos lineas, para que el texto se lea aunque haya cuerpo detras.
static void dibujar_cartel(int y, const char *texto) {
    int alto = FUENTE_ALTO + 6;
    lienzo_borrar_rectangulo(0, y - 3, ANCHO, alto);
    for (int x = 0; x < ANCHO; x++) {
        lienzo_punto(x, y - 3, 1);
        lienzo_punto(x, y - 3 + alto - 1, 1);
    }
    fuente_texto_centrado(y, texto);
}

// El numero de la cuenta atras, grande y en el centro, con el tablero visible
// detras para que se vea donde va a salir la serpiente.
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
    fuente_texto_centrado(8, "SNAKE");
    fuente_texto_centrado(18, "RP2040");
    fuente_texto_centrado(28, "ERICK RASHON");
}

// El record guardado en flash. Se dibuja igual en el menu y en el final.
static void dibujar_record(int y, int record) {
    char texto[] = "RECORD 000";
    formatear_puntos(texto + 7, record);
    fuente_texto_centrado(y, texto);
}

static void dibujar_final(const Juego *j) {
    fuente_texto_centrado(14, j->estado == JUEGO_GANADO ? "PERFECTO"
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

        case JUEGO_PAUSADO:
            // La partida se sigue viendo debajo: solo se le pone el cartel.
            dibujar_marcador(j);
            dibujar_campo(j);
            dibujar_cartel(CARTEL_Y, "PAUSA");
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
