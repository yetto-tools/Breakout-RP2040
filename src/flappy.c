#include "flappy.h"
#include "configuracion.h"     // ANCHO/ALTO del panel logico (240x280)
#include <stdlib.h>

#define CAMPO_ALTO      (ALTO - SUELO_ALTO)
#define HUECO_MIN_Y     (TUBO_MARGEN_HUECO + TUBO_HUECO / 2)
#define HUECO_MAX_Y     (CAMPO_ALTO - TUBO_MARGEN_HUECO - TUBO_HUECO / 2)

static int hueco_aleatorio(void) {
    int rango = HUECO_MAX_Y - HUECO_MIN_Y;
    return HUECO_MIN_Y + (rango > 0 ? rand() % rango : 0);
}

// Deja pajaro y tubos en su posicion de arranque. Se usa tanto al llegar al
// menu (para que ya se vea algo) como al pulsar el boton para jugar.
static void colocar_partida(JuegoFlappy *j) {
    j->pajaro_y = (ALTO / 2) * 8;
    j->velocidad_y = 0;
    j->puntos = 0;

    for (int i = 0; i < TUBOS_TOTAL; i++) {
        j->tubos[i].x = ANCHO + i * TUBO_ESPACIADO;
        j->tubos[i].hueco_y = hueco_aleatorio();
        j->tubos[i].contado = 0;
    }
}

void flappy_iniciar(JuegoFlappy *j) {
    j->mejor_puntaje = 0;
    j->estado = FLAPPY_MENU;
    colocar_partida(j);
}

void flappy_nueva_partida(JuegoFlappy *j) {
    colocar_partida(j);
    j->estado = FLAPPY_JUGANDO;
}

int flappy_actualizar(JuegoFlappy *j, int aletear) {
    if (j->estado != FLAPPY_JUGANDO) return 0;

    if (aletear) j->velocidad_y = IMPULSO_ALETEO;
    j->velocidad_y += GRAVEDAD;
    if (j->velocidad_y > CAIDA_MAXIMA) j->velocidad_y = CAIDA_MAXIMA;

    j->pajaro_y += j->velocidad_y;
    if (j->pajaro_y < 0) {          // techo blando: no mata, solo frena
        j->pajaro_y = 0;
        if (j->velocidad_y < 0) j->velocidad_y = 0;
    }

    int pajaro_y_px = j->pajaro_y / 8;
    int choque = 0;

    if (pajaro_y_px + PAJARO_ALTO >= CAMPO_ALTO) {
        pajaro_y_px = CAMPO_ALTO - PAJARO_ALTO;
        j->pajaro_y = pajaro_y_px * 8;
        choque = 1;
    }

    for (int i = 0; i < TUBOS_TOTAL; i++) {
        Tubo *t = &j->tubos[i];
        t->x -= TUBO_VELOCIDAD;

        if (t->x + TUBO_ANCHO < 0) {
            int x_maximo = j->tubos[0].x;
            for (int k = 1; k < TUBOS_TOTAL; k++)
                if (j->tubos[k].x > x_maximo) x_maximo = j->tubos[k].x;
            t->x = x_maximo + TUBO_ESPACIADO;
            t->hueco_y = hueco_aleatorio();
            t->contado = 0;
        }

        if (!t->contado && t->x + TUBO_ANCHO < PAJARO_X) {
            j->puntos += PUNTOS_POR_TUBO;
            t->contado = 1;
            if (j->puntos > j->mejor_puntaje) j->mejor_puntaje = j->puntos;
        }

        if (!choque && t->x < PAJARO_X + PAJARO_ANCHO && t->x + TUBO_ANCHO > PAJARO_X) {
            int hueco_arriba = t->hueco_y - TUBO_HUECO / 2;
            int hueco_abajo  = t->hueco_y + TUBO_HUECO / 2;
            if (pajaro_y_px < hueco_arriba || pajaro_y_px + PAJARO_ALTO > hueco_abajo)
                choque = 1;
        }
    }

    if (choque) j->estado = FLAPPY_PERDIDO;
    return choque;
}
