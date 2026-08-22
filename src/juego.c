#include <stdlib.h>           // rand
#include "juego.h"
#include "configuracion.h"    // solo por ANCHO / ALTO del campo de juego

// Tabla de seno para 32 direcciones (11.25 grados cada una), escalada a
// +-127 (punto fijo, se divide entre 127 al usarla). coseno(a) = seno(a+8):
// desplazar 8 pasos son 90 grados, que es la definicion de coseno a partir
// del seno. Con esto la fisica no necesita floats en ningun sitio.
static const int8_t SENO32[ANGULO_PASOS] = {
      0,  25,  49,  71,  90, 106, 117, 125,
    127, 125, 117, 106,  90,  71,  49,  25,
      0, -25, -49, -71, -90,-106,-117,-125,
   -127,-125,-117,-106, -90, -71, -49, -25
};

static int seno(int angulo)   { return SENO32[angulo & (ANGULO_PASOS - 1)]; }
static int coseno(int angulo) { return SENO32[(angulo + ANGULO_PASOS / 4) & (ANGULO_PASOS - 1)]; }

// El angulo 0 es "hacia arriba" (norte, como SPRITE_NAVE_N) y crece en el
// sentido de las agujas del reloj, que en pantalla (Y crece hacia abajo) es
// justo lo que hace falta para que angulo 8 (90 grados) apunte al Este.
static int direccion_x(int angulo) { return seno(angulo); }
static int direccion_y(int angulo) { return -coseno(angulo); }

static void envolver(int *v, int limite_px) {
    int limite = limite_px * SUBPIXEL;
    if (*v < 0) *v += limite;
    if (*v >= limite) *v -= limite;
}

static bool circulos_solapan(int x1, int y1, int r1, int x2, int y2, int r2) {
    int dx = x1 - x2, dy = y1 - y2;
    int suma = (r1 + r2) * SUBPIXEL;
    return dx * dx + dy * dy <= suma * suma;
}

static int radio_asteroide(TamanoAsteroide t) {
    switch (t) {
        case ASTEROIDE_GRANDE:  return ASTEROIDE_RADIO_GRANDE;
        case ASTEROIDE_MEDIANO: return ASTEROIDE_RADIO_MEDIANO;
        default:                return ASTEROIDE_RADIO_PEQUENO;
    }
}

static int puntos_asteroide(TamanoAsteroide t) {
    switch (t) {
        case ASTEROIDE_GRANDE:  return PUNTOS_ASTEROIDE_GRANDE;
        case ASTEROIDE_MEDIANO: return PUNTOS_ASTEROIDE_MEDIANO;
        default:                return PUNTOS_ASTEROIDE_PEQUENO;
    }
}

// --- Asteroides ---

static void asignar_velocidad_aleatoria(int *vx, int *vy) {
    int velocidad = ASTEROIDE_VELOCIDAD_MIN +
        (int)(rand() % (ASTEROIDE_VELOCIDAD_MAX - ASTEROIDE_VELOCIDAD_MIN + 1));
    int angulo = rand() % ANGULO_PASOS;
    *vx = direccion_x(angulo) * velocidad / 127;
    *vy = direccion_y(angulo) * velocidad / 127;
}

static void spawn_asteroide(Juego *j, TamanoAsteroide tamano, int x, int y) {
    for (int i = 0; i < ASTEROIDES_MAX; i++) {
        if (j->asteroides[i].activo) continue;
        Asteroide *a = &j->asteroides[i];
        a->activo = true;
        a->x = x;
        a->y = y;
        a->tamano = tamano;
        asignar_velocidad_aleatoria(&a->vx, &a->vy);
        j->restantes++;
        return;
    }
    // Si no hay hueco (no deberia pasar con ASTEROIDES_MAX bien calculado)
    // simplemente se pierde ese fragmento: mejor eso que desbordar el array.
}

// La oleada inicial nace en los bordes, lejos del centro donde arranca la
// nave, para que nadie aparezca encima de un asteroide.
static void poner_asteroides(Juego *j) {
    for (int i = 0; i < ASTEROIDES_MAX; i++) j->asteroides[i].activo = false;
    j->restantes = 0;

    for (int i = 0; i < ASTEROIDES_INICIALES; i++) {
        int x, y;
        switch (rand() % 4) {
            case 0: x = 0;        y = rand() % ALTO;  break;   // borde izquierdo
            case 1: x = ANCHO - 1; y = rand() % ALTO;  break;   // borde derecho
            case 2: x = rand() % ANCHO; y = 0;         break;   // borde superior
            default: x = rand() % ANCHO; y = ALTO - 1; break;   // borde inferior
        }
        spawn_asteroide(j, ASTEROIDE_GRANDE, x * SUBPIXEL, y * SUBPIXEL);
    }
}

// Revienta un asteroide: si no era ya el mas pequeno, dos hijos de la talla
// de abajo salen de su misma posicion con velocidades nuevas al azar.
static void reventar_asteroide(Juego *j, int indice) {
    Asteroide *a = &j->asteroides[indice];
    TamanoAsteroide tamano = a->tamano;
    int x = a->x, y = a->y;

    j->puntos += puntos_asteroide(tamano);
    a->activo = false;
    j->restantes--;

    if (tamano == ASTEROIDE_PEQUENO) return;
    TamanoAsteroide hijo = (tamano == ASTEROIDE_GRANDE) ? ASTEROIDE_MEDIANO : ASTEROIDE_PEQUENO;
    for (int i = 0; i < ASTEROIDE_HIJOS; i++) spawn_asteroide(j, hijo, x, y);
}

// --- Nave ---

static void mover_nave(Juego *j, int eje_giro, int eje_empuje) {
    if (eje_giro > NAVE_GIRO_ZONA_MUERTA || eje_giro < -NAVE_GIRO_ZONA_MUERTA) {
        int giro = eje_giro * NAVE_GIRO_PASO_MAX / 2048;
        j->nave_angulo = (j->nave_angulo + giro) & (ANGULO_PASOS - 1);
    }

    j->nave_empujando = eje_empuje > NAVE_GIRO_ZONA_MUERTA;
    if (j->nave_empujando) {
        j->nave_vx += direccion_x(j->nave_angulo) * NAVE_ACELERACION / 127;
        j->nave_vy += direccion_y(j->nave_angulo) * NAVE_ACELERACION / 127;
    }

    // Freno suave: sin el, una nave que ya no se toca sigue derivando para
    // siempre a la misma velocidad (fisica real, pero dificil de controlar
    // en una pantalla tan pequena). No es realista a proposito.
    j->nave_vx -= j->nave_vx * NAVE_FRICCION_1024 / 1024;
    j->nave_vy -= j->nave_vy * NAVE_FRICCION_1024 / 1024;

    if (j->nave_vx >  NAVE_VELOCIDAD_MAX) j->nave_vx =  NAVE_VELOCIDAD_MAX;
    if (j->nave_vx < -NAVE_VELOCIDAD_MAX) j->nave_vx = -NAVE_VELOCIDAD_MAX;
    if (j->nave_vy >  NAVE_VELOCIDAD_MAX) j->nave_vy =  NAVE_VELOCIDAD_MAX;
    if (j->nave_vy < -NAVE_VELOCIDAD_MAX) j->nave_vy = -NAVE_VELOCIDAD_MAX;

    j->nave_x += j->nave_vx;
    j->nave_y += j->nave_vy;
    envolver(&j->nave_x, ANCHO);
    envolver(&j->nave_y, ALTO);

    if (j->nave_invulnerable > 0) j->nave_invulnerable--;
}

static void reaparecer_nave(Juego *j) {
    j->nave_x = (ANCHO / 2) * SUBPIXEL;
    j->nave_y = (ALTO  / 2) * SUBPIXEL;
    j->nave_vx = 0;
    j->nave_vy = 0;
    j->nave_invulnerable = NAVE_INVULNERABLE_FRAMES;
}

// --- Disparo del jugador ---

static void actualizar_disparo(Juego *j, bool disparo) {
    if (j->disparo_cooldown > 0) j->disparo_cooldown--;

    if (disparo && j->disparo_cooldown == 0) {
        for (int i = 0; i < BALA_JUGADOR_MAX; i++) {
            if (j->balas[i].activa) continue;
            j->balas[i].activa = true;
            j->balas[i].x = j->nave_x + direccion_x(j->nave_angulo) * NAVE_RADIO * SUBPIXEL / 127;
            j->balas[i].y = j->nave_y + direccion_y(j->nave_angulo) * NAVE_RADIO * SUBPIXEL / 127;
            j->balas_vida[i] = BALA_JUGADOR_VIDA_FRAMES;
            j->disparo_cooldown = DISPARO_COOLDOWN_FRAMES;
            break;
        }
    }

    int dx = direccion_x(j->nave_angulo) * BALA_JUGADOR_VELOCIDAD / 127;
    int dy = direccion_y(j->nave_angulo) * BALA_JUGADOR_VELOCIDAD / 127;
    for (int i = 0; i < BALA_JUGADOR_MAX; i++) {
        if (!j->balas[i].activa) continue;
        j->balas[i].x += dx;
        j->balas[i].y += dy;
        envolver(&j->balas[i].x, ANCHO);
        envolver(&j->balas[i].y, ALTO);
        j->balas_vida[i]--;
        if (j->balas_vida[i] <= 0) j->balas[i].activa = false;
    }
}

// --- Ciclo de vida de la partida ---

void juego_iniciar(Juego *j) {
    reaparecer_nave(j);
    j->nave_angulo = 0;
    j->nave_invulnerable = 0;
    j->nave_empujando = false;

    for (int i = 0; i < BALA_JUGADOR_MAX; i++) j->balas[i].activa = false;
    j->disparo_cooldown = 0;

    poner_asteroides(j);

    j->puntos = 0;
    j->vidas = VIDAS_INICIALES;
    j->cuenta = CUENTA_PRIMERO;
    j->estado = JUEGO_MENU;
}

void juego_nueva_partida(Juego *j) {
    juego_iniciar(j);
    j->estado = JUEGO_CUENTA;   // no se juega hasta que acabe la cuenta
}

void juego_avanzar_cuenta(Juego *j) {
    if (j->estado != JUEGO_CUENTA) return;
    j->cuenta++;
    if (j->cuenta > CUENTA_ULTIMO) j->estado = JUEGO_JUGANDO;
}

EventoJuego juego_actualizar(Juego *j, int eje_giro, int eje_empuje, bool disparo) {
    EventoJuego eventos = EVENTO_NADA;

    mover_nave(j, eje_giro, eje_empuje);

    // El cooldown solo llega a valer justo DISPARO_COOLDOWN_FRAMES en el
    // frame en que se acaba de disparar: es la unica funcion que lo pone a
    // ese valor exacto, y despues solo baja. Sirve para saber si hubo tiro
    // sin duplicar la condicion de "hay hueco y no hay cooldown".
    actualizar_disparo(j, disparo);
    if (j->disparo_cooldown == DISPARO_COOLDOWN_FRAMES) eventos |= EVENTO_DISPARO;

    for (int i = 0; i < ASTEROIDES_MAX; i++) {
        if (!j->asteroides[i].activo) continue;
        Asteroide *a = &j->asteroides[i];
        a->x += a->vx;
        a->y += a->vy;
        envolver(&a->x, ANCHO);
        envolver(&a->y, ALTO);
    }

    // Balas contra asteroides: una bala revienta como mucho un asteroide.
    for (int b = 0; b < BALA_JUGADOR_MAX; b++) {
        if (!j->balas[b].activa) continue;
        for (int i = 0; i < ASTEROIDES_MAX; i++) {
            if (!j->asteroides[i].activo) continue;
            if (!circulos_solapan(j->balas[b].x, j->balas[b].y, BALA_JUGADOR_RADIO,
                                  j->asteroides[i].x, j->asteroides[i].y,
                                  radio_asteroide(j->asteroides[i].tamano))) continue;
            j->balas[b].activa = false;
            reventar_asteroide(j, i);
            eventos |= EVENTO_ASTEROIDE;
            break;
        }
    }

    // La nave contra los asteroides: si no esta invulnerable (recien
    // reaparecida), el choque cuesta una vida y tambien revienta la roca.
    if (j->nave_invulnerable == 0) {
        for (int i = 0; i < ASTEROIDES_MAX; i++) {
            if (!j->asteroides[i].activo) continue;
            if (!circulos_solapan(j->nave_x, j->nave_y, NAVE_RADIO,
                                  j->asteroides[i].x, j->asteroides[i].y,
                                  radio_asteroide(j->asteroides[i].tamano))) continue;
            reventar_asteroide(j, i);
            eventos |= EVENTO_ASTEROIDE | EVENTO_VIDA_PERDIDA;
            j->vidas--;
            if (j->vidas <= 0) { j->estado = JUEGO_PERDIDO; return eventos; }
            reaparecer_nave(j);
            break;
        }
    }

    if (j->restantes == 0) j->estado = JUEGO_GANADO;

    return eventos;
}
