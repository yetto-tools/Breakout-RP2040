#include "render.h"
#include "lienzo.h"
#include "fuente.h"
#include "configuracion.h"

#define MARCADOR_ALTO   8    // franja superior reservada al marcador
#define CAMPO_X         0
#define CAMPO_Y        (MARCADOR_ALTO + 1)
#define CAMPO_ANCHO_PX (CAMPO_COLUMNAS * CELDA_PX)     // 30
#define CAMPO_ALTO_PX  (CAMPO_FILAS   * CELDA_PX)      // 54, cabe justo hasta el borde

#define PANEL_X        CAMPO_ANCHO_PX                  // 30: donde empieza la columna lateral
#define PANEL_TEXTO_X  (PANEL_X + 2)

#define PREVIA_Y       (CAMPO_Y + FUENTE_ALTO + 2)
#define PREVIA_TAM     (PIEZA_CAJA * CELDA_PX)          // 12x12
#define NIVEL_Y        (PREVIA_Y + PREVIA_TAM + 3)
#define LINEAS_Y       (NIVEL_Y + FUENTE_ALTO + 3)

#define CARTEL_Y       26    // altura de los avisos sobre la partida
#define CUENTA_ESCALA   4    // el numero de la cuenta atras, x4 (20 x 28 px)
#define CUENTA_MARGEN   5    // hueco que se borra alrededor del numero

// Escribe 'digitos' cifras de 'valor' en 'destino', de mas a menos
// significativa. No usamos sprintf: arrastra medio printf al binario solo
// para formatear un numero de pocas cifras.
static void formatear_numero(char *destino, int valor, int digitos) {
    for (int i = digitos - 1; i >= 0; i--) {
        destino[i] = (char)('0' + valor % 10);
        valor /= 10;
    }
}

// Franja superior: puntos a la izquierda, linea divisoria debajo.
static void dibujar_marcador(const Juego *j) {
    char texto[5];
    formatear_numero(texto, j->puntos, 4);
    texto[4] = '\0';
    fuente_texto(0, 0, texto);

    for (int x = 0; x < ANCHO; x++) lienzo_punto(x, MARCADOR_ALTO, 1);
}

// El campo: las celdas ya fijadas y la pieza que esta cayendo encima. Una
// linea vertical separa el campo de la columna lateral.
static void dibujar_campo(const Juego *j) {
    for (int f = 0; f < CAMPO_FILAS; f++)
        for (int c = 0; c < CAMPO_COLUMNAS; c++)
            if (j->campo[f][c])
                lienzo_rectangulo(CAMPO_X + c * CELDA_PX, CAMPO_Y + f * CELDA_PX,
                                  CELDA_PX, CELDA_PX);

    for (int f = 0; f < PIEZA_CAJA; f++) {
        int gf = j->pieza_fila + f;
        if (gf < 0) continue;               // parte de la caja aun fuera de la vista
        for (int c = 0; c < PIEZA_CAJA; c++) {
            if (!juego_pieza_celda(j->pieza_tipo, j->pieza_rotacion, f, c)) continue;
            lienzo_rectangulo(CAMPO_X + (j->pieza_columna + c) * CELDA_PX,
                              CAMPO_Y + gf * CELDA_PX, CELDA_PX, CELDA_PX);
        }
    }

    for (int y = CAMPO_Y; y < ALTO; y++) lienzo_punto(PANEL_X, y, 1);
}

// Columna lateral: la pieza que viene despues, el nivel y las lineas.
static void dibujar_panel(const Juego *j) {
    fuente_texto(PANEL_TEXTO_X, CAMPO_Y, "SIGUIENTE");

    for (int f = 0; f < PIEZA_CAJA; f++)
        for (int c = 0; c < PIEZA_CAJA; c++)
            if (juego_pieza_celda(j->siguiente_tipo, 0, f, c))
                lienzo_rectangulo(PANEL_TEXTO_X + c * CELDA_PX, PREVIA_Y + f * CELDA_PX,
                                  CELDA_PX, CELDA_PX);

    char nivel[] = "NIVEL 000";
    formatear_numero(nivel + 6, j->nivel, 3);
    fuente_texto(PANEL_TEXTO_X, NIVEL_Y, nivel);

    char lineas[] = "LINEAS 000";
    formatear_numero(lineas + 7, j->lineas, 3);
    fuente_texto(PANEL_TEXTO_X, LINEAS_Y, lineas);
}

// Cartel sobre la partida: hace hueco borrando una franja y la enmarca con
// dos lineas, para que el texto se lea aunque el campo siga detras.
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
// visible detras para que se vea donde va a caer la primera pieza.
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
    fuente_texto_centrado(8, "TETRIS");
    fuente_texto_centrado(18, "RP2040");
    fuente_texto_centrado(28, "ERICK RASHON");
}

// El record guardado en flash. Se dibuja igual en el menu y en el final.
static void dibujar_record(int y, int record) {
    char texto[] = "RECORD 0000";
    formatear_numero(texto + 7, record, 4);
    fuente_texto_centrado(y, texto);
}

static void dibujar_final(const Juego *j) {
    fuente_texto_centrado(14, j->estado == JUEGO_GANADO ? "GANASTE"
                                                        : "GAME OVER");
    char texto[] = "SCORE 0000";
    formatear_numero(texto + 6, j->puntos, 4);
    fuente_texto_centrado(30, texto);
}

void render_dibujar(const Juego *j, int record) {
    lienzo_limpiar();

    switch (j->estado) {
        case JUEGO_JUGANDO:
            dibujar_marcador(j);
            dibujar_campo(j);
            dibujar_panel(j);
            break;

        case JUEGO_CUENTA:
            dibujar_marcador(j);
            dibujar_campo(j);
            dibujar_panel(j);
            dibujar_cuenta(j->cuenta);
            break;

        case JUEGO_PAUSADO:
            // La partida se sigue viendo debajo: solo se le pone el cartel.
            dibujar_marcador(j);
            dibujar_campo(j);
            dibujar_panel(j);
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

void render_linea(const Juego *j) {
    lienzo_limpiar();
    dibujar_marcador(j);
    dibujar_campo(j);
    dibujar_panel(j);
    dibujar_cartel(CARTEL_Y, "LINEA");
}
