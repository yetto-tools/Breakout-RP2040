#include "render.h"
#include "lienzo.h"
#include "fuente.h"
#include "sprites.h"
#include "configuracion.h"

#define MARCADOR_ALTO   20   // franja superior reservada al marcador
#define GROSOR_MARCO    2    // grosor de la franja de color en el borde del lienzo
#define COLOR_MARCO     COLOR_AZUL
#define VIDA_TAM        10   // lado del corazon que representa una vida (SPRITE_VIDA_LADO)
#define VIDA_PASO       16   // separacion entre corazones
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

// Marco de color pegado al borde EXTERIOR del lienzo entero (fuera del
// margen general de CAMPO_*, ver configuracion.h): entre este marco y el
// campo de juego queda una franja negra, como el paspartu de un cuadro. Es
// estatico -no depende de nada del estado-, asi que solo se dibuja en los
// redibujados completos (render_dibujar / render_iniciar_partida /
// render_vida_perdida), nunca en el render incremental de cada frame.
static void dibujar_marco(void) {
    lienzo_color(COLOR_MARCO);
    lienzo_rectangulo(0, 0, ANCHO, GROSOR_MARCO);                     // arriba
    lienzo_rectangulo(0, ALTO - GROSOR_MARCO, ANCHO, GROSOR_MARCO);   // abajo
    lienzo_rectangulo(0, 0, GROSOR_MARCO, ALTO);                      // izquierda
    lienzo_rectangulo(ANCHO - GROSOR_MARCO, 0, GROSOR_MARCO, ALTO);   // derecha
}

// Franja superior: puntos a la izquierda, vidas a la derecha, linea divisoria.
// Todo relativo a CAMPO_X/CAMPO_Y (configuracion.h): es lo que centra el
// marcador junto con el resto de la partida dentro del margen general.
static void dibujar_marcador(const Juego *j) {
    char texto[4];
    formatear_puntos(texto, j->puntos);
    texto[3] = '\0';
    lienzo_color(COLOR_BLANCO);
    fuente_texto_grande(CAMPO_X + 4, CAMPO_Y + 4, texto, 2);

    for (int i = 0; i < j->vidas; i++)
        lienzo_sprite(CAMPO_X + CAMPO_ANCHO - VIDA_TAM - i * VIDA_PASO, CAMPO_Y + 5,
                      SPRITE_VIDA_LADO, SPRITE_VIDA_LADO, SPRITE_VIDA);

    lienzo_color(COLOR_GRIS);
    for (int x = CAMPO_X; x < CAMPO_X + CAMPO_ANCHO; x++)
        lienzo_punto(x, CAMPO_Y + MARCADOR_ALTO, 1);
}

// Campo de juego: ladrillos vivos, paleta y pelota.
static void dibujar_campo(const Juego *j) {
    for (int fila = 0; fila < LADRILLO_FILAS; fila++) {
        lienzo_color(COLOR_FILA[fila]);
        for (int col = 0; col < LADRILLO_COLUMNAS; col++)
            if (j->ladrillos[fila][col])
                lienzo_rectangulo(
                    CAMPO_X + col * LADRILLO_ANCHO,
                    LADRILLO_Y + fila * (LADRILLO_ALTO + LADRILLO_SEPARACION),
                    LADRILLO_ANCHO - 2,     // deja el hueco horizontal
                    LADRILLO_ALTO);
    }

    // Paleta con un filo mas claro arriba: nada de bitmap todavia, pero ya
    // no es un bloque plano.
    lienzo_color(COLOR_CIAN);
    lienzo_rectangulo(j->paleta_x, PALETA_Y, PALETA_ANCHO, PALETA_ALTO);
    lienzo_color(COLOR_BLANCO);
    lienzo_rectangulo(j->paleta_x, PALETA_Y, PALETA_ANCHO, 2);

    lienzo_sprite(j->pelota_x / 8, j->pelota_y / 8,
                  SPRITE_PELOTA_LADO, SPRITE_PELOTA_LADO, SPRITE_PELOTA);
}

// Cartel sobre la partida: hace hueco borrando una franja y la enmarca con
// dos lineas, para que el texto se lea aunque haya ladrillos detras.
static void dibujar_cartel(int y, const char *texto) {
    int escala = 2;
    int alto = FUENTE_ALTO * escala + 12;
    lienzo_borrar_rectangulo(0, y - 6, ANCHO, alto);
    lienzo_color(COLOR_BLANCO);
    for (int x = 0; x < ANCHO; x++) {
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
    dibujar_marco();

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
    dibujar_marco();
    dibujar_marcador(j);
    dibujar_campo(j);
    dibujar_cartel(CARTEL_Y, "VIDA MENOS");
}

// --- Render incremental: solo para JUEGO_JUGANDO ---------------------------
//
// dibujar_campo()/dibujar_marcador() redibujan TODO cada vez (ladrillos vivos
// incluidos, aunque no se hayan tocado). Aqui en cambio se compara contra
// 'anterior' -la ultima Juego que se envio a la pantalla- y solo se toca lo
// que de verdad cambio: eso es lo que luego se manda por DMA en rects_sucios.
static Juego anterior;

static void agregar_rect(RectSucio *rects, int *n, int x, int y, int ancho, int alto) {
    if (*n >= RECTS_SUCIOS_MAX) return;   // no deberia pasar nunca (ver el limite)
    rects[*n].x = (uint16_t)x;
    rects[*n].y = (uint16_t)y;
    rects[*n].ancho = (uint16_t)ancho;
    rects[*n].alto = (uint16_t)alto;
    (*n)++;
}

void render_iniciar_partida(const Juego *j) {
    lienzo_limpiar();
    dibujar_marco();
    dibujar_marcador(j);
    dibujar_campo(j);
    anterior = *j;
}

int render_dibujar_incremental(const Juego *j, RectSucio *rects) {
    int n = 0;

    // --- Marcador: solo si cambiaron los puntos o las vidas ---
    // La linea divisoria (fila MARCADOR_ALTO) no entra en el borrado ni en el
    // rect que se envia: nunca cambia, asi que no hace falta ni redibujarla
    // ni reenviarla.
    if (j->puntos != anterior.puntos || j->vidas != anterior.vidas) {
        lienzo_borrar_rectangulo(CAMPO_X, CAMPO_Y, CAMPO_ANCHO, MARCADOR_ALTO);
        dibujar_marcador(j);
        agregar_rect(rects, &n, CAMPO_X, CAMPO_Y, CAMPO_ANCHO, MARCADOR_ALTO);
    }

    // --- Ladrillos rotos en este paso (como mucho 2: uno por eje) ---
    for (int fila = 0; fila < LADRILLO_FILAS; fila++) {
        for (int col = 0; col < LADRILLO_COLUMNAS; col++) {
            if (anterior.ladrillos[fila][col] && !j->ladrillos[fila][col]) {
                int x = CAMPO_X + col * LADRILLO_ANCHO;
                int y = LADRILLO_Y + fila * (LADRILLO_ALTO + LADRILLO_SEPARACION);
                lienzo_borrar_rectangulo(x, y, LADRILLO_ANCHO - 2, LADRILLO_ALTO);
                agregar_rect(rects, &n, x, y, LADRILLO_ANCHO - 2, LADRILLO_ALTO);
            }
        }
    }

    // --- Paleta: solo si se movio ---
    if (j->paleta_x != anterior.paleta_x) {
        int x0 = j->paleta_x < anterior.paleta_x ? j->paleta_x : anterior.paleta_x;
        int x1 = j->paleta_x > anterior.paleta_x ? j->paleta_x : anterior.paleta_x;
        x1 += PALETA_ANCHO;

        lienzo_borrar_rectangulo(x0, PALETA_Y, x1 - x0, PALETA_ALTO + 2);
        lienzo_color(COLOR_CIAN);
        lienzo_rectangulo(j->paleta_x, PALETA_Y, PALETA_ANCHO, PALETA_ALTO);
        lienzo_color(COLOR_BLANCO);
        lienzo_rectangulo(j->paleta_x, PALETA_Y, PALETA_ANCHO, 2);

        agregar_rect(rects, &n, x0, PALETA_Y, x1 - x0, PALETA_ALTO + 2);
    }

    // --- Pelota: SIEMPRE se borra y se redibuja (practicamente siempre se
    // mueve, y si no se hiciera asi un borrado de paleta o ladrillo que caiga
    // encima de su posicion la dejaria borrada sin que nadie la repintase) ---
    {
        int ox = anterior.pelota_x / 8, oy = anterior.pelota_y / 8;
        int nx = j->pelota_x / 8,       ny = j->pelota_y / 8;

        int x0 = ox < nx ? ox : nx, y0 = oy < ny ? oy : ny;
        int x1 = ox > nx ? ox : nx, y1 = oy > ny ? oy : ny;
        x1 += PELOTA_TAM; y1 += PELOTA_TAM;

        lienzo_borrar_rectangulo(x0, y0, x1 - x0, y1 - y0);
        lienzo_sprite(nx, ny, SPRITE_PELOTA_LADO, SPRITE_PELOTA_LADO, SPRITE_PELOTA);

        agregar_rect(rects, &n, x0, y0, x1 - x0, y1 - y0);
    }

    anterior = *j;
    return n;
}
