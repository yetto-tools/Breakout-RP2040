#include <stdlib.h>
#include <string.h>
#include "asteroides.h"
#include "configuracion.h"

#define Q                 256
#define ZONA_MUERTA       420
#define IMPULSO           7
#define VELOCIDAD_MAXIMA  (3 * Q)
#define BALA_VELOCIDAD    (5 * Q)
#define BALA_VIDA         54
#define RECARGA_FRAMES    10
#define NAVE_RADIO        7

// Seno de 32 angulos, escalado a 256. El coseno es seno(a + 8).
static const int16_t SENO[AST_ANGULOS] = {
       0,  50,  98, 142, 181, 213, 237, 251,
     256, 251, 237, 213, 181, 142,  98,  50,
       0, -50, -98,-142,-181,-213,-237,-251,
    -256,-251,-237,-213,-181,-142, -98, -50
};

static int dir_x(int angulo) { return SENO[angulo & 31]; }
static int dir_y(int angulo) { return -SENO[(angulo + 8) & 31]; }

int asteroide_radio(uint8_t tamano) {
    return tamano == 3 ? 16 : tamano == 2 ? 11 : 7;
}

static void envolver(int *x, int *y, int margen) {
    int xmin = (CAMPO_X_MIN - margen) * Q;
    int xmax = (CAMPO_X_MAX + margen) * Q;
    int ymin = (AST_HUD_ALTO - margen) * Q;
    int ymax = (ALTO - MARGEN_SEGURO_Y + margen) * Q;
    if (*x < xmin) *x = xmax;
    if (*x > xmax) *x = xmin;
    if (*y < ymin) *y = ymax;
    if (*y > ymax) *y = ymin;
}

static void reiniciar_nave(JuegoAsteroides *j) {
    j->nave.x = (ANCHO / 2) * Q;
    j->nave.y = ((AST_HUD_ALTO + ALTO - MARGEN_SEGURO_Y) / 2) * Q;
    j->nave.vx = 0;
    j->nave.vy = 0;
    j->nave.angulo = 0;
    j->nave.giro_tick = 0;
    j->nave.impulsando = 0;
    j->nave.invulnerable = 120;
    j->nave.recarga = 0;
}

static int slot_asteroide(JuegoAsteroides *j) {
    for (int i = 0; i < AST_MAXIMOS; i++)
        if (!j->asteroides[i].activo) return i;
    return -1;
}

static void crear_asteroide(JuegoAsteroides *j, int x, int y, int tamano,
                            int vx, int vy) {
    int i = slot_asteroide(j);
    if (i < 0) return;
    Asteroide *a = &j->asteroides[i];
    a->x = x;
    a->y = y;
    a->vx = vx;
    a->vy = vy;
    a->tamano = (uint8_t)tamano;
    a->forma = (uint8_t)rand();
    a->activo = 1;
}

static int velocidad_aleatoria(void) {
    int v = 34 + rand() % 48;
    return (rand() & 1) ? v : -v;
}

static void crear_nivel(JuegoAsteroides *j) {
    memset(j->asteroides, 0, sizeof(j->asteroides));
    memset(j->balas, 0, sizeof(j->balas));
    int cantidad = 3 + j->nivel;
    if (cantidad > AST_MAXIMOS) cantidad = AST_MAXIMOS;

    for (int i = 0; i < cantidad; i++) {
        int lado = rand() & 3;
        int x = CAMPO_X_MIN + rand() % CAMPO_ANCHO;
        int y = AST_HUD_ALTO + rand() % (ALTO - AST_HUD_ALTO - MARGEN_SEGURO_Y);
        if (lado == 0) x = CAMPO_X_MIN + 4;
        if (lado == 1) x = CAMPO_X_MAX - 4;
        if (lado == 2) y = AST_HUD_ALTO + 4;
        if (lado == 3) y = ALTO - MARGEN_SEGURO_Y - 4;
        crear_asteroide(j, x * Q, y * Q, 3,
                        velocidad_aleatoria(), velocidad_aleatoria());
    }
}

void asteroides_iniciar(JuegoAsteroides *j) {
    memset(j, 0, sizeof(*j));
    j->estado = AST_MENU;
    j->vidas = AST_VIDAS;
    j->nivel = 1;
    reiniciar_nave(j);
}

void asteroides_nueva_partida(JuegoAsteroides *j) {
    memset(j, 0, sizeof(*j));
    j->estado = AST_JUGANDO;
    j->vidas = AST_VIDAS;
    j->nivel = 1;
    reiniciar_nave(j);
    crear_nivel(j);
}

static void limitar_velocidad(int *v) {
    if (*v > VELOCIDAD_MAXIMA) *v = VELOCIDAD_MAXIMA;
    if (*v < -VELOCIDAD_MAXIMA) *v = -VELOCIDAD_MAXIMA;
}

static int distancia2(int x1, int y1, int x2, int y2) {
    int dx = (x1 - x2) / Q;
    int dy = (y1 - y2) / Q;
    return dx * dx + dy * dy;
}

static EventoAsteroides disparar(JuegoAsteroides *j) {
    if (j->nave.recarga > 0) return AST_EVENTO_NADA;
    for (int i = 0; i < BALAS_MAXIMAS; i++) {
        if (j->balas[i].activa) continue;
        Bala *b = &j->balas[i];
        int dx = dir_x(j->nave.angulo);
        int dy = dir_y(j->nave.angulo);
        b->x = j->nave.x + dx * 10;
        b->y = j->nave.y + dy * 10;
        b->vx = j->nave.vx + dx * BALA_VELOCIDAD / Q;
        b->vy = j->nave.vy + dy * BALA_VELOCIDAD / Q;
        b->vida = BALA_VIDA;
        b->activa = 1;
        j->nave.recarga = RECARGA_FRAMES;
        return AST_EVENTO_DISPARO;
    }
    return AST_EVENTO_NADA;
}

static EventoAsteroides actualizar_balas(JuegoAsteroides *j) {
    EventoAsteroides evento = AST_EVENTO_NADA;
    for (int i = 0; i < BALAS_MAXIMAS; i++) {
        Bala *b = &j->balas[i];
        if (!b->activa) continue;
        b->x += b->vx;
        b->y += b->vy;
        envolver(&b->x, &b->y, 1);
        if (--b->vida == 0) b->activa = 0;
        if (!b->activa) continue;

        for (int k = 0; k < AST_MAXIMOS; k++) {
            Asteroide *a = &j->asteroides[k];
            if (!a->activo) continue;
            int radio = asteroide_radio(a->tamano);
            if (distancia2(b->x, b->y, a->x, a->y) > radio * radio) continue;

            int x = a->x, y = a->y, vx = a->vx, vy = a->vy;
            int tamano = a->tamano;
            a->activo = 0;
            b->activa = 0;
            j->puntos += tamano == 3 ? 20 : tamano == 2 ? 50 : 100;
            if (tamano > 1) {
                crear_asteroide(j, x, y, tamano - 1, vy + 35, -vx - 20);
                crear_asteroide(j, x, y, tamano - 1, -vy - 25, vx + 30);
            }
            evento |= AST_EVENTO_IMPACTO;
            break;
        }
    }
    return evento;
}

static int quedan_asteroides(const JuegoAsteroides *j) {
    for (int i = 0; i < AST_MAXIMOS; i++)
        if (j->asteroides[i].activo) return 1;
    return 0;
}

EventoAsteroides asteroides_actualizar(JuegoAsteroides *j, int eje_x,
                                        int eje_y, int disparo) {
    EventoAsteroides evento = AST_EVENTO_NADA;
    if (j->estado != AST_JUGANDO) return evento;

    j->nave.giro_tick = (uint8_t)((j->nave.giro_tick + 1) % 3);
    if (j->nave.giro_tick == 0) {
        if (eje_x > ZONA_MUERTA) j->nave.angulo = (j->nave.angulo + 1) & 31;
        if (eje_x < -ZONA_MUERTA) j->nave.angulo = (j->nave.angulo - 1) & 31;
    }
    j->nave.impulsando = eje_y > ZONA_MUERTA;
    if (eje_y > ZONA_MUERTA) {
        j->nave.vx += dir_x(j->nave.angulo) * IMPULSO / Q;
        j->nave.vy += dir_y(j->nave.angulo) * IMPULSO / Q;
        limitar_velocidad(&j->nave.vx);
        limitar_velocidad(&j->nave.vy);
    } else if (eje_y < -ZONA_MUERTA) {
        // Hacia abajo actua como freno; no invierte de golpe la nave.
        j->nave.vx = j->nave.vx * 7 / 8;
        j->nave.vy = j->nave.vy * 7 / 8;
    }
    j->nave.vx = j->nave.vx * 255 / 256;
    j->nave.vy = j->nave.vy * 255 / 256;
    j->nave.x += j->nave.vx;
    j->nave.y += j->nave.vy;
    envolver(&j->nave.x, &j->nave.y, NAVE_RADIO);
    if (j->nave.invulnerable > 0) j->nave.invulnerable--;
    if (j->nave.recarga > 0) j->nave.recarga--;
    if (disparo) evento |= disparar(j);

    for (int i = 0; i < AST_MAXIMOS; i++) {
        Asteroide *a = &j->asteroides[i];
        if (!a->activo) continue;
        a->x += a->vx;
        a->y += a->vy;
        envolver(&a->x, &a->y, asteroide_radio(a->tamano));
    }
    evento |= actualizar_balas(j);

    if (j->nave.invulnerable == 0) {
        for (int i = 0; i < AST_MAXIMOS; i++) {
            Asteroide *a = &j->asteroides[i];
            if (!a->activo) continue;
            int radio = asteroide_radio(a->tamano) + NAVE_RADIO;
            if (distancia2(j->nave.x, j->nave.y, a->x, a->y) > radio * radio)
                continue;
            j->vidas--;
            evento |= AST_EVENTO_NAVE;
            if (j->vidas <= 0) j->estado = AST_PERDIDO;
            else reiniciar_nave(j);
            break;
        }
    }

    if (j->estado == AST_JUGANDO && !quedan_asteroides(j)) {
        j->nivel++;
        crear_nivel(j);
        reiniciar_nave(j);
        evento |= AST_EVENTO_NIVEL;
    }
    return evento;
}
