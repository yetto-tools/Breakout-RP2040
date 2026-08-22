#include <stdlib.h>           // rand
#include "juego.h"
#include "configuracion.h"    // solo por ANCHO / ALTO del campo de juego

#define ZONA_MUERTA   300     // el joystick nunca reposa exacto en el centro

// --- Formacion ---

static void poner_invasores(Juego *j) {
    for (int fila = 0; fila < INVASOR_FILAS; fila++)
        for (int col = 0; col < INVASOR_COLUMNAS; col++)
            j->invasores[fila][col] = 1;
    j->restantes = INVASORES_TOTAL;

    j->formacion_x = (ANCHO - FORMACION_ANCHO_PX) / 2;
    j->formacion_y = FORMACION_Y_INICIAL;
    j->formacion_dir = 1;
    j->formacion_intervalo = FORMACION_INTERVALO_MAX;
    j->formacion_contador = j->formacion_intervalo;
}

// Menos invasores en pie, formacion mas rapida: el mismo efecto del arcade
// original, y ademas reutiliza 'restantes' que ya se llevaba la cuenta.
static void recalcular_intervalo(Juego *j) {
    int caidos = INVASORES_TOTAL - j->restantes;
    int paso = (FORMACION_INTERVALO_MAX - FORMACION_INTERVALO_MIN) * caidos
               / INVASORES_TOTAL;
    j->formacion_intervalo = FORMACION_INTERVALO_MAX - paso;
    if (j->formacion_intervalo < FORMACION_INTERVALO_MIN)
        j->formacion_intervalo = FORMACION_INTERVALO_MIN;
}

// Un paso lateral de toda la formacion. Al salirse por un borde, en vez de
// asomar solo la punta se invierte el sentido y se baja una fila: es lo que
// hace visible que la invasion se acerca.
static EventoJuego mover_formacion(Juego *j) {
    if (j->restantes == 0) return EVENTO_NADA;

    j->formacion_contador--;
    if (j->formacion_contador > 0) return EVENTO_NADA;
    j->formacion_contador = j->formacion_intervalo;

    int siguiente = j->formacion_x + j->formacion_dir * FORMACION_PASO;
    if (siguiente < 0 || siguiente > ANCHO - FORMACION_ANCHO_PX) {
        j->formacion_dir = -j->formacion_dir;
        j->formacion_y += FORMACION_DESCENSO;
        return EVENTO_MURO;
    }

    j->formacion_x = siguiente;
    return EVENTO_NADA;
}

// --- Jugador ---

static void mover_jugador(Juego *j, int eje_x) {
    if (eje_x > ZONA_MUERTA || eje_x < -ZONA_MUERTA)
        j->jugador_x += eje_x * JUGADOR_VELOCIDAD / 2048;

    if (j->jugador_x < 0) j->jugador_x = 0;
    if (j->jugador_x > ANCHO - JUGADOR_ANCHO) j->jugador_x = ANCHO - JUGADOR_ANCHO;
}

static bool solapan(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

// --- Disparos del jugador ---

static void disparar_jugador(Juego *j) {
    if (j->bala_jugador.activa) return;   // solo una bala en pantalla a la vez
    j->bala_jugador.activa = true;
    j->bala_jugador.x = j->jugador_x + JUGADOR_ANCHO / 2;
    j->bala_jugador.y = JUGADOR_Y - BALA_ALTO;
}

// Busca un invasor de la formacion que solape con la bala. Si lo encuentra
// lo apaga, suma puntos y devuelve 1.
static int impactar_formacion(Juego *j, int bx, int by) {
    for (int fila = 0; fila < INVASOR_FILAS; fila++) {
        int y = j->formacion_y + fila * (INVASOR_ALTO + INVASOR_SEP_Y);
        if (by + BALA_ALTO <= y || by >= y + INVASOR_ALTO) continue;

        for (int col = 0; col < INVASOR_COLUMNAS; col++) {
            if (!j->invasores[fila][col]) continue;
            if (j->atacante_activo && j->atacante_fila == fila &&
                j->atacante_col == col) continue;  // esta fuera, no aqui

            int x = j->formacion_x + col * INVASOR_ANCHO;
            if (bx + BALA_ANCHO <= x || bx >= x + INVASOR_ANCHO - 1) continue;

            j->invasores[fila][col] = 0;
            j->puntos += PUNTOS_POR_INVASOR;
            j->restantes--;
            recalcular_intervalo(j);
            return 1;
        }
    }
    return 0;
}

static EventoJuego actualizar_bala_jugador(Juego *j) {
    EventoJuego eventos = EVENTO_NADA;
    if (!j->bala_jugador.activa) return eventos;

    j->bala_jugador.y -= BALA_JUGADOR_VELOCIDAD;
    if (j->bala_jugador.y < 0) {
        j->bala_jugador.activa = false;
        return eventos;
    }

    if (j->atacante_activo &&
        solapan(j->bala_jugador.x, j->bala_jugador.y, BALA_ANCHO, BALA_ALTO,
                j->atacante_x, j->atacante_y, INVASOR_ANCHO - 1, INVASOR_ALTO)) {
        j->invasores[j->atacante_fila][j->atacante_col] = 0;
        j->atacante_activo = false;
        j->puntos += PUNTOS_POR_ATACANTE;
        j->restantes--;
        recalcular_intervalo(j);
        j->bala_jugador.activa = false;
        return eventos | EVENTO_ATACANTE;
    }

    if (impactar_formacion(j, j->bala_jugador.x, j->bala_jugador.y)) {
        j->bala_jugador.activa = false;
        eventos |= EVENTO_INVASOR;
    }
    return eventos;
}

// --- Disparos enemigos ---

static void lanzar_bala_enemigo(Juego *j, int x, int y) {
    for (int i = 0; i < BALAS_ENEMIGO_MAX; i++) {
        if (j->balas_enemigo[i].activa) continue;
        j->balas_enemigo[i].activa = true;
        j->balas_enemigo[i].x = x;
        j->balas_enemigo[i].y = y;
        return;
    }
}

static EventoJuego actualizar_balas_enemigo(Juego *j) {
    EventoJuego eventos = EVENTO_NADA;
    for (int i = 0; i < BALAS_ENEMIGO_MAX; i++) {
        Bala *b = &j->balas_enemigo[i];
        if (!b->activa) continue;

        b->y += BALA_ENEMIGO_VELOCIDAD;
        if (b->y > ALTO) { b->activa = false; continue; }

        if (solapan(b->x, b->y, BALA_ANCHO, BALA_ALTO,
                    j->jugador_x, JUGADOR_Y, JUGADOR_ANCHO, JUGADOR_ALTO)) {
            b->activa = false;
            eventos |= EVENTO_VIDA_PERDIDA;
        }
    }
    return eventos;
}

// --- Ataque en picada ---

static void iniciar_atacante(Juego *j) {
    // Hasta INVASOR_COLUMNAS*INVASOR_FILAS intentos: con la formacion casi
    // vacia, tirar una celda al azar y que este muerta es lo normal.
    for (int intento = 0; intento < INVASORES_TOTAL; intento++) {
        int fila = rand() % INVASOR_FILAS;
        int col  = rand() % INVASOR_COLUMNAS;
        if (!j->invasores[fila][col]) continue;

        j->atacante_activo = true;
        j->atacante_fila = fila;
        j->atacante_col  = col;
        j->atacante_x = j->formacion_x + col * INVASOR_ANCHO;
        j->atacante_y = j->formacion_y + fila * (INVASOR_ALTO + INVASOR_SEP_Y);
        j->atacante_fase = 0;
        j->atacante_dir_x = -j->formacion_dir;   // se despega contra el avance
        return;
    }
}

static void actualizar_atacante(Juego *j) {
    if (!j->atacante_activo) {
        j->atacante_espera--;
        if (j->atacante_espera <= 0) {
            iniciar_atacante(j);
            j->atacante_espera = ATACANTE_ESPERA_MIN_FRAMES +
                (int)(rand() % (ATACANTE_ESPERA_MAX_FRAMES - ATACANTE_ESPERA_MIN_FRAMES + 1));
        }
        return;
    }

    j->atacante_fase++;
    if (j->atacante_fase == ATACANTE_TRAMO_FRAMES)
        j->atacante_dir_x = -j->atacante_dir_x;   // segundo tramo de la "S"

    j->atacante_x += j->atacante_dir_x * ATACANTE_VELOCIDAD_X;
    if (j->atacante_x < 0) j->atacante_x = 0;
    if (j->atacante_x > ANCHO - INVASOR_ANCHO) j->atacante_x = ANCHO - INVASOR_ANCHO;
    j->atacante_y += ATACANTE_VELOCIDAD_Y;

    if ((rand() % 1000) < ATACANTE_DISPARO_PROB_1000)
        lanzar_bala_enemigo(j, j->atacante_x + INVASOR_ANCHO / 2, j->atacante_y + INVASOR_ALTO);

    if (j->atacante_y > ALTO) {
        // Volvio a salir por abajo sin que lo tocaran: reaparece en su
        // hueco de la formacion, que nunca dejo de contar como vivo.
        j->atacante_activo = false;
    }
}

// Colision directa del atacante contra la nave: se pierde una vida y el
// invasor se da por destruido (se llevo el golpe con la nave).
static EventoJuego colision_atacante_jugador(Juego *j) {
    if (!j->atacante_activo) return EVENTO_NADA;
    if (!solapan(j->atacante_x, j->atacante_y, INVASOR_ANCHO - 1, INVASOR_ALTO,
                 j->jugador_x, JUGADOR_Y, JUGADOR_ANCHO, JUGADOR_ALTO))
        return EVENTO_NADA;

    j->invasores[j->atacante_fila][j->atacante_col] = 0;
    j->atacante_activo = false;
    j->restantes--;
    recalcular_intervalo(j);
    return EVENTO_VIDA_PERDIDA;
}

// --- Ciclo de vida de la partida ---

void juego_iniciar(Juego *j) {
    j->jugador_x = (ANCHO - JUGADOR_ANCHO) / 2;
    j->puntos = 0;
    j->vidas = VIDAS_INICIALES;
    poner_invasores(j);
    j->bala_jugador.activa = false;
    for (int i = 0; i < BALAS_ENEMIGO_MAX; i++) j->balas_enemigo[i].activa = false;
    j->atacante_activo = false;
    j->atacante_espera = ATACANTE_ESPERA_MIN_FRAMES;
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

EventoJuego juego_actualizar(Juego *j, int eje_x, bool disparo) {
    EventoJuego eventos = EVENTO_NADA;

    mover_jugador(j, eje_x);
    if (disparo) {
        bool ya_activa = j->bala_jugador.activa;
        disparar_jugador(j);
        if (!ya_activa && j->bala_jugador.activa) eventos |= EVENTO_DISPARO;
    }

    eventos |= mover_formacion(j);
    eventos |= actualizar_bala_jugador(j);

    if (j->restantes > 0 && (rand() % 1000) < FORMACION_DISPARO_PROB_1000) {
        int col = rand() % INVASOR_COLUMNAS;
        for (int intento = 0; intento < INVASOR_COLUMNAS; intento++) {
            int c = (col + intento) % INVASOR_COLUMNAS;
            int fila_baja = -1;
            for (int fila = INVASOR_FILAS - 1; fila >= 0; fila--) {
                if (j->invasores[fila][c] &&
                    !(j->atacante_activo && j->atacante_fila == fila && j->atacante_col == c)) {
                    fila_baja = fila;
                    break;
                }
            }
            if (fila_baja < 0) continue;
            int x = j->formacion_x + c * INVASOR_ANCHO + INVASOR_ANCHO / 2;
            int y = j->formacion_y + fila_baja * (INVASOR_ALTO + INVASOR_SEP_Y) + INVASOR_ALTO;
            lanzar_bala_enemigo(j, x, y);
            break;
        }
    }

    actualizar_atacante(j);
    eventos |= colision_atacante_jugador(j);
    eventos |= actualizar_balas_enemigo(j);

    if (eventos & EVENTO_VIDA_PERDIDA) {
        j->vidas--;
        if (j->vidas <= 0) { j->estado = JUEGO_PERDIDO; return eventos; }
    }

    if (j->restantes > 0 && j->formacion_y + INVASOR_FILAS * (INVASOR_ALTO + INVASOR_SEP_Y)
                             >= FORMACION_Y_LIMITE) {
        j->estado = JUEGO_PERDIDO;
        return eventos;
    }

    if (j->restantes == 0 && !j->atacante_activo) j->estado = JUEGO_GANADO;

    return eventos;
}
