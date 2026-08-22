#include <stdlib.h>
#include <string.h>
#include "pacman.h"

#define Q                   256
#define VELOCIDAD_PAC       Q
#define ZONA_MUERTA         420
#define PODER_FRAMES        480
#define INVULNERABLE_FRAMES 120
#define RADIO_COLISION      9

static const char MAPA_INICIAL[PAC_FILAS][PAC_COLUMNAS + 1] = {
    "###############",
    "#o....###....o#",
    "#.##.#.#.#.##.#",
    "#.............#",
    "#.##.#...#.##.#",
    "#....#####....#",
    "###.#.....#.###",
    "#...#.###.#...#",
    "#.#...   ...#.#",
    "#...#.###.#...#",
    "###.#.....#.###",
    "#....#####....#",
    "#.##.#...#.##.#",
    "#.............#",
    "#.##.#.#.#.##.#",
    "#o...#...#...o#",
    "###############"
};

static const int DIR_X[5] = {0, -1, 1, 0, 0};
static const int DIR_Y[5] = {0, 0, 0, -1, 1};

static DireccionPac opuesta(DireccionPac d) {
    if (d == PAC_DIR_IZQUIERDA) return PAC_DIR_DERECHA;
    if (d == PAC_DIR_DERECHA) return PAC_DIR_IZQUIERDA;
    if (d == PAC_DIR_ARRIBA) return PAC_DIR_ABAJO;
    if (d == PAC_DIR_ABAJO) return PAC_DIR_ARRIBA;
    return PAC_DIR_NINGUNA;
}

static int centro_x(int col) {
    return (PAC_ORIGEN_X + col * PAC_CELDA + PAC_CELDA / 2) * Q;
}

static int centro_y(int fila) {
    return (PAC_ORIGEN_Y + fila * PAC_CELDA + PAC_CELDA / 2) * Q;
}

static int columna_de(int x) {
    return (x / Q - PAC_ORIGEN_X) / PAC_CELDA;
}

static int fila_de(int y) {
    return (y / Q - PAC_ORIGEN_Y) / PAC_CELDA;
}

static int es_pared(const JuegoPac *j, int col, int fila) {
    if (col < 0 || col >= PAC_COLUMNAS || fila < 0 || fila >= PAC_FILAS)
        return 1;
    return j->mapa[fila][col] == '#';
}

static int puede_ir(const JuegoPac *j, int col, int fila, DireccionPac d) {
    return d != PAC_DIR_NINGUNA &&
           !es_pared(j, col + DIR_X[d], fila + DIR_Y[d]);
}

static int en_centro(int x, int y, int *col, int *fila) {
    *col = columna_de(x);
    *fila = fila_de(y);
    if (*col < 0 || *col >= PAC_COLUMNAS || *fila < 0 || *fila >= PAC_FILAS)
        return 0;
    return x == centro_x(*col) && y == centro_y(*fila);
}

static void contar_pellets(JuegoPac *j) {
    j->pellets = 0;
    for (int f = 0; f < PAC_FILAS; f++)
        for (int c = 0; c < PAC_COLUMNAS; c++)
            if (j->mapa[f][c] == '.' || j->mapa[f][c] == 'o') j->pellets++;
}

static void reiniciar_posiciones(JuegoPac *j) {
    j->pacman.x = centro_x(7);
    j->pacman.y = centro_y(13);
    j->pacman.direccion = PAC_DIR_IZQUIERDA;
    j->pacman.pedida = PAC_DIR_IZQUIERDA;

    const int cols[PAC_FANTASMAS] = {6, 7, 8, 7};
    const int filas[PAC_FANTASMAS] = {8, 8, 8, 10};
    for (int i = 0; i < PAC_FANTASMAS; i++) {
        Fantasma *g = &j->fantasmas[i];
        g->inicio_col = cols[i];
        g->inicio_fila = filas[i];
        g->x = centro_x(cols[i]);
        g->y = centro_y(filas[i]);
        g->direccion = (i & 1) ? PAC_DIR_IZQUIERDA : PAC_DIR_DERECHA;
    }
    j->invulnerable = INVULNERABLE_FRAMES;
}

void pacman_iniciar(JuegoPac *j) {
    memset(j, 0, sizeof(*j));
    j->estado = PAC_MENU;
    j->vidas = PAC_VIDAS_INICIALES;
    reiniciar_posiciones(j);
}

void pacman_nueva_partida(JuegoPac *j) {
    memset(j, 0, sizeof(*j));
    for (int f = 0; f < PAC_FILAS; f++)
        memcpy(j->mapa[f], MAPA_INICIAL[f], PAC_COLUMNAS);
    contar_pellets(j);
    j->vidas = PAC_VIDAS_INICIALES;
    j->estado = PAC_JUGANDO;
    reiniciar_posiciones(j);
}

void pacman_alternar_pausa(JuegoPac *j) {
    if (j->estado == PAC_JUGANDO) j->estado = PAC_PAUSADO;
    else if (j->estado == PAC_PAUSADO) j->estado = PAC_JUGANDO;
}

static DireccionPac leer_direccion(int horizontal, int vertical) {
    int ah = horizontal < 0 ? -horizontal : horizontal;
    int av = vertical < 0 ? -vertical : vertical;
    if (ah < ZONA_MUERTA && av < ZONA_MUERTA) return PAC_DIR_NINGUNA;
    if (ah >= av)
        return horizontal > 0 ? PAC_DIR_DERECHA : PAC_DIR_IZQUIERDA;
    return vertical > 0 ? PAC_DIR_ARRIBA : PAC_DIR_ABAJO;
}

static EventoPac mover_pacman(JuegoPac *j, int horizontal, int vertical) {
    DireccionPac nueva = leer_direccion(horizontal, vertical);
    if (nueva != PAC_DIR_NINGUNA) j->pacman.pedida = nueva;

    int col, fila;
    if (en_centro(j->pacman.x, j->pacman.y, &col, &fila)) {
        if (puede_ir(j, col, fila, j->pacman.pedida))
            j->pacman.direccion = j->pacman.pedida;
        if (!puede_ir(j, col, fila, j->pacman.direccion))
            j->pacman.direccion = PAC_DIR_NINGUNA;
    }

    j->pacman.x += DIR_X[j->pacman.direccion] * VELOCIDAD_PAC;
    j->pacman.y += DIR_Y[j->pacman.direccion] * VELOCIDAD_PAC;

    col = columna_de(j->pacman.x);
    fila = fila_de(j->pacman.y);
    if (col < 0 || col >= PAC_COLUMNAS || fila < 0 || fila >= PAC_FILAS)
        return PAC_EVENTO_NADA;
    char *celda = &j->mapa[fila][col];
    if (*celda == '.') {
        *celda = ' ';
        j->pellets--;
        j->puntos += 10;
        return PAC_EVENTO_PUNTO;
    }
    if (*celda == 'o') {
        *celda = ' ';
        j->pellets--;
        j->puntos += 50;
        j->poder_frames = PODER_FRAMES;
        return PAC_EVENTO_PODER;
    }
    return PAC_EVENTO_NADA;
}

static DireccionPac elegir_direccion(const JuegoPac *j, const Fantasma *g) {
    int col = columna_de(g->x), fila = fila_de(g->y);
    DireccionPac mejor = PAC_DIR_NINGUNA;
    int mejor_valor = j->poder_frames > 0 ? -100000 : 100000;
    for (DireccionPac d = PAC_DIR_IZQUIERDA; d <= PAC_DIR_ABAJO; d++) {
        if (!puede_ir(j, col, fila, d)) continue;
        if (d == opuesta(g->direccion)) continue;
        int nx = col + DIR_X[d], ny = fila + DIR_Y[d];
        int px = columna_de(j->pacman.x), py = fila_de(j->pacman.y);
        int dx = nx - px; if (dx < 0) dx = -dx;
        int dy = ny - py; if (dy < 0) dy = -dy;
        int valor = dx + dy + rand() % 3;
        if ((j->poder_frames == 0 && valor < mejor_valor) ||
            (j->poder_frames > 0 && valor > mejor_valor)) {
            mejor_valor = valor;
            mejor = d;
        }
    }
    if (mejor == PAC_DIR_NINGUNA &&
        puede_ir(j, col, fila, opuesta(g->direccion)))
        mejor = opuesta(g->direccion);
    return mejor;
}

static void mover_fantasmas(JuegoPac *j) {
    for (int i = 0; i < PAC_FANTASMAS; i++) {
        // Tres de cada cuatro frames: ligeramente mas lentos que Pac-Man.
        if (((j->tick + (uint32_t)i) & 3u) == 0) continue;
        Fantasma *g = &j->fantasmas[i];
        int col, fila;
        if (en_centro(g->x, g->y, &col, &fila))
            g->direccion = elegir_direccion(j, g);
        g->x += DIR_X[g->direccion] * VELOCIDAD_PAC;
        g->y += DIR_Y[g->direccion] * VELOCIDAD_PAC;
    }
}

static int colision(int x1, int y1, int x2, int y2) {
    int dx = (x1 - x2) / Q;
    int dy = (y1 - y2) / Q;
    return dx * dx + dy * dy <= RADIO_COLISION * RADIO_COLISION;
}

static EventoPac comprobar_fantasmas(JuegoPac *j) {
    if (j->invulnerable > 0) return PAC_EVENTO_NADA;
    for (int i = 0; i < PAC_FANTASMAS; i++) {
        Fantasma *g = &j->fantasmas[i];
        if (!colision(j->pacman.x, j->pacman.y, g->x, g->y)) continue;
        if (j->poder_frames > 0) {
            g->x = centro_x(g->inicio_col);
            g->y = centro_y(g->inicio_fila);
            g->direccion = PAC_DIR_IZQUIERDA;
            j->puntos += 200;
            return PAC_EVENTO_FANTASMA;
        }
        j->vidas--;
        if (j->vidas <= 0) j->estado = PAC_PERDIDO;
        else reiniciar_posiciones(j);
        return PAC_EVENTO_VIDA;
    }
    return PAC_EVENTO_NADA;
}

EventoPac pacman_actualizar(JuegoPac *j, int eje_horizontal, int eje_vertical) {
    if (j->estado != PAC_JUGANDO) return PAC_EVENTO_NADA;
    j->tick++;
    if (j->poder_frames > 0) j->poder_frames--;
    if (j->invulnerable > 0) j->invulnerable--;

    EventoPac evento = mover_pacman(j, eje_horizontal, eje_vertical);
    mover_fantasmas(j);
    evento |= comprobar_fantasmas(j);
    if (j->pellets == 0 && j->estado == PAC_JUGANDO) {
        j->estado = PAC_GANADO;
        evento |= PAC_EVENTO_GANAR;
    }
    return evento;
}
