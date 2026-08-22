#include "render.h"
#include "lienzo.h"
#include "fuente.h"
#include "sprites.h"
#include "configuracion.h"

#define MARCADOR_ALTO   8    // franja superior reservada al marcador
#define VIDA_TAM        4    // lado del cuadrito que representa una vida
#define VIDA_PASO       6    // separacion entre cuadritos
#define CARTEL_Y       40    // altura de los avisos sobre la partida
#define CUENTA_ESCALA   5    // el numero de la cuenta atras, x5 (25 x 35 px)
#define CUENTA_MARGEN   6    // hueco que se borra alrededor del numero
#define BALA_TAM        2    // lado del cuadradito que representa una bala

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

// Desplazamiento (en las 8 direcciones del sprite) contrario a hacia donde
// apunta la nave: es donde va la llama del propulsor. Mismo orden que
// SPRITES_NAVE: N, NE, E, SE, S, SO, O, NO.
static const int8_t LLAMA_DX[8] = { 0, -1, -1, -1,  0,  1,  1,  1 };
static const int8_t LLAMA_DY[8] = { 1,  1,  0, -1, -1, -1,  0,  1 };

// La nave: se elige uno de los 8 sprites segun el angulo fino (ver juego.h).
// Mientras esta invulnerable (recien reaparecida) parpadea saltandose la
// mitad de los frames, para que se note sin necesitar texto ni color.
static void dibujar_nave(const Juego *j) {
    if (j->nave_invulnerable > 0 && (j->nave_invulnerable & 2)) return;

    int direccion = (j->nave_angulo / ANGULO_SPRITE_DIV) & 7;
    int cx = j->nave_x / SUBPIXEL;
    int cy = j->nave_y / SUBPIXEL;
    lienzo_sprite(cx - NAVE_LADO / 2, cy - NAVE_LADO / 2, NAVE_LADO, NAVE_LADO,
                  SPRITES_NAVE[direccion]);

    // Llama del propulsor: un cuadradito pegado a la popa mientras se empuja.
    if (j->nave_empujando) {
        int distancia = NAVE_LADO / 2 + 1;
        int fx = cx + LLAMA_DX[direccion] * distancia;
        int fy = cy + LLAMA_DY[direccion] * distancia;
        lienzo_rectangulo(fx - 1, fy - 1, 2, 2);
    }
}

static void dibujar_asteroides(const Juego *j) {
    for (int i = 0; i < ASTEROIDES_MAX; i++) {
        const Asteroide *a = &j->asteroides[i];
        if (!a->activo) continue;

        int lado;
        const uint8_t *bitmap;
        switch (a->tamano) {
            case ASTEROIDE_GRANDE:
                lado = ASTEROIDE_GRANDE_LADO;
                bitmap = SPRITE_ASTEROIDE_GRANDE;
                break;
            case ASTEROIDE_MEDIANO:
                lado = ASTEROIDE_MEDIANO_LADO;
                bitmap = SPRITE_ASTEROIDE_MEDIANO;
                break;
            default:
                lado = ASTEROIDE_PEQUENO_LADO;
                bitmap = SPRITE_ASTEROIDE_PEQUENO;
                break;
        }
        lienzo_sprite(a->x / SUBPIXEL - lado / 2, a->y / SUBPIXEL - lado / 2,
                      lado, lado, bitmap);
    }
}

static void dibujar_balas(const Juego *j) {
    for (int i = 0; i < BALA_JUGADOR_MAX; i++) {
        if (!j->balas[i].activa) continue;
        lienzo_rectangulo(j->balas[i].x / SUBPIXEL - BALA_TAM / 2,
                          j->balas[i].y / SUBPIXEL - BALA_TAM / 2,
                          BALA_TAM, BALA_TAM);
    }
}

static void dibujar_campo(const Juego *j) {
    dibujar_asteroides(j);
    dibujar_nave(j);
    dibujar_balas(j);
}

// Cartel sobre la partida: hace hueco borrando una franja y la enmarca con
// dos lineas, para que el texto se lea aunque haya asteroides detras.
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
// visible detras para que se vea el mapa de asteroides antes de empezar.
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
    fuente_texto_centrado(8, "ASTEROIDS");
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
