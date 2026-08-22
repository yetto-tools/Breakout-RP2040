#include <stdlib.h>           // rand
#include "juego.h"
#include "configuracion.h"    // solo por ANCHO / ALTO del campo de juego

#define ZONA_MUERTA   300     // el joystick nunca reposa exacto en el centro
#define PASO_PALETA   12      // pixeles por frame al fondo del recorrido

static void poner_ladrillos(Juego *j) {
    for (int fila = 0; fila < LADRILLO_FILAS; fila++)
        for (int col = 0; col < LADRILLO_COLUMNAS; col++)
            j->ladrillos[fila][col] = 1;
    j->restantes = LADRILLOS_TOTAL;
}

static void reiniciar_powerup(Juego *j) {
    j->powerup_tipo = POWERUP_NINGUNO;
    j->powerup_x = 0;
    j->powerup_y = 0;
}

void juego_sacar_pelota(Juego *j) {
    j->pelota_x = (j->paleta_x + j->paleta_ancho / 2) * 8;
    j->pelota_y = (PALETA_Y - 6) * 8;
    j->velocidad_x = (rand() & 1) ? VELOCIDAD : -VELOCIDAD;  // lado al azar
    j->velocidad_y = -VELOCIDAD;                             // siempre arriba
    j->pelota2_activa = 0;
}

void juego_iniciar(Juego *j) {
    j->paleta_ancho = PALETA_ANCHO;
    j->paleta_x = CAMPO_X_MIN + (CAMPO_ANCHO - j->paleta_ancho) / 2;
    j->puntos = 0;
    j->vidas = VIDAS_INICIALES;
    poner_ladrillos(j);
    reiniciar_powerup(j);
    juego_sacar_pelota(j);
    j->cuenta = CUENTA_PRIMERO;
    j->estado = JUEGO_MENU;
}

void juego_nueva_partida(Juego *j) {
    j->puntos = 0;
    j->vidas = VIDAS_INICIALES;
    j->paleta_ancho = PALETA_ANCHO;
    j->paleta_x = CAMPO_X_MIN + (CAMPO_ANCHO - j->paleta_ancho) / 2;
    poner_ladrillos(j);
    reiniciar_powerup(j);
    juego_sacar_pelota(j);
    j->cuenta = CUENTA_PRIMERO;
    j->estado = JUEGO_CUENTA;   // no se juega hasta que acabe la cuenta
}

void juego_avanzar_cuenta(Juego *j) {
    if (j->estado != JUEGO_CUENTA) return;
    j->cuenta++;
    if (j->cuenta > CUENTA_ULTIMO) j->estado = JUEGO_JUGANDO;
}

void juego_alternar_pausa(Juego *j) {
    if      (j->estado == JUEGO_JUGANDO) j->estado = JUEGO_PAUSADO;
    else if (j->estado == JUEGO_PAUSADO) j->estado = JUEGO_JUGANDO;
    // Congelar es literalmente no llamar a juego_actualizar: como toda la
    // partida vive en la struct, al reanudar sigue exactamente donde estaba.
}

// Busca un ladrillo vivo que solape con la pelota (coordenadas en PIXELES).
// Si lo encuentra lo rompe, suma puntos y devuelve 1.
static int romper_ladrillo(Juego *j, int x, int y) {
    for (int fila = 0; fila < LADRILLO_FILAS; fila++) {
        int borde_y = LADRILLO_Y + fila * (LADRILLO_ALTO + LADRILLO_SEPARACION);
        // Descarta la fila entera si la pelota no la cruza verticalmente.
        if (y + PELOTA_TAM <= borde_y || y >= borde_y + LADRILLO_ALTO) continue;

        for (int col = 0; col < LADRILLO_COLUMNAS; col++) {
            if (!j->ladrillos[fila][col]) continue;
            int borde_x = CAMPO_X_MIN + col * LADRILLO_ANCHO;
            if (x + PELOTA_TAM <= borde_x ||
                x >= borde_x + LADRILLO_ANCHO - 1) continue;

            j->ladrillos[fila][col] = 0;
            j->puntos += PUNTOS_POR_LADRILLO;
            j->restantes--;

            if (j->powerup_tipo == POWERUP_NINGUNO &&
                rand() % POWERUP_PROBABILIDAD == 0) {
                j->powerup_tipo = (TipoPowerup)(1 + rand() % 6);
                j->powerup_x = borde_x + (LADRILLO_ANCHO - POWERUP_TAM) / 2;
                j->powerup_y = borde_y + LADRILLO_ALTO;
            }
            return 1;
        }
    }
    return 0;
}

// Mueve la paleta. El joystick controla VELOCIDAD, no posicion: cuanto mas
// lo inclinas, mas rapido se desplaza. Dentro de la zona muerta no se mueve.
static void mover_paleta(Juego *j, int eje_x) {
    if (eje_x > ZONA_MUERTA || eje_x < -ZONA_MUERTA)
        j->paleta_x += eje_x * PASO_PALETA / 2048;

    if (j->paleta_x < CAMPO_X_MIN) j->paleta_x = CAMPO_X_MIN;
    if (j->paleta_x > CAMPO_X_MAX - j->paleta_ancho)
        j->paleta_x = CAMPO_X_MAX - j->paleta_ancho;
}

// Rebote en la paleta: el punto de impacto decide el angulo de salida.
// Si le das con el borde izquierdo sale hacia la izquierda, y viceversa.
static int rebotar_en_paleta(Juego *j, int *pelota_x, int *pelota_y,
                             int *velocidad_x, int *velocidad_y) {
    int px = *pelota_x / 8;
    int py = *pelota_y / 8;

    int baja        = *velocidad_y > 0;
    int toca_alto   = py + PELOTA_TAM >= PALETA_Y && py < PALETA_Y + PALETA_ALTO;
    int toca_ancho  = px + PELOTA_TAM > j->paleta_x &&
                      px < j->paleta_x + j->paleta_ancho;
    if (!(baja && toca_alto && toca_ancho)) return 0;

    *pelota_y = (PALETA_Y - PELOTA_TAM) * 8;
    *velocidad_y = -*velocidad_y;

    int desvio = (px + PELOTA_TAM / 2) - (j->paleta_x + j->paleta_ancho / 2);
    int velocidad_lateral = abs(*velocidad_y);
    *velocidad_x = desvio * velocidad_lateral / (j->paleta_ancho / 2);
    // Un rebote totalmente vertical dejaria la pelota rebotando eternamente
    // en la misma columna, asi que se le fuerza un minimo horizontal.
    int minimo_lateral = velocidad_lateral / 4;
    if (*velocidad_x > -minimo_lateral && *velocidad_x < minimo_lateral)
        *velocidad_x = (*velocidad_x < 0) ? -minimo_lateral : minimo_lateral;

    return 1;
}

static EventoJuego actualizar_powerup(Juego *j) {
    if (j->powerup_tipo == POWERUP_NINGUNO) return EVENTO_NADA;

    j->powerup_y += POWERUP_CAIDA;

    int toca_alto = j->powerup_y + POWERUP_TAM >= PALETA_Y &&
                    j->powerup_y < PALETA_Y + PALETA_ALTO;
    int toca_ancho = j->powerup_x + POWERUP_TAM > j->paleta_x &&
                     j->powerup_x < j->paleta_x + j->paleta_ancho;
    if (toca_alto && toca_ancho) {
        TipoPowerup tipo = j->powerup_tipo;
        reiniciar_powerup(j);

        if (tipo == POWERUP_PALETA || tipo == POWERUP_PALETA_CORTA) {
            int centro = j->paleta_x + j->paleta_ancho / 2;
            j->paleta_ancho = tipo == POWERUP_PALETA ? PALETA_ANCHO_POWERUP
                                                     : PALETA_ANCHO_CORTA;
            j->paleta_x = centro - j->paleta_ancho / 2;
            if (j->paleta_x < CAMPO_X_MIN) j->paleta_x = CAMPO_X_MIN;
            if (j->paleta_x > CAMPO_X_MAX - j->paleta_ancho)
                j->paleta_x = CAMPO_X_MAX - j->paleta_ancho;
        } else if (tipo == POWERUP_LENTO) {
            j->velocidad_x = j->velocidad_x * 3 / 4;
            j->velocidad_y = j->velocidad_y * 3 / 4;
            if (j->velocidad_x > -8 && j->velocidad_x < 8)
                j->velocidad_x = j->velocidad_x < 0 ? -8 : 8;
            if (j->velocidad_y > -16 && j->velocidad_y < 16)
                j->velocidad_y = j->velocidad_y < 0 ? -16 : 16;
            if (j->pelota2_activa) {
                j->velocidad2_x = j->velocidad2_x * 3 / 4;
                j->velocidad2_y = j->velocidad2_y * 3 / 4;
                if (j->velocidad2_x > -8 && j->velocidad2_x < 8)
                    j->velocidad2_x = j->velocidad2_x < 0 ? -8 : 8;
                if (j->velocidad2_y > -16 && j->velocidad2_y < 16)
                    j->velocidad2_y = j->velocidad2_y < 0 ? -16 : 16;
            }
        } else if (tipo == POWERUP_VIDA && j->vidas < VIDAS_MAXIMAS) {
            j->vidas++;
        } else if (tipo == POWERUP_MULTIBOLA && !j->pelota2_activa) {
            j->pelota2_x = j->pelota_x;
            j->pelota2_y = j->pelota_y;
            j->velocidad2_x = -j->velocidad_x;
            j->velocidad2_y = j->velocidad_y;
            j->pelota2_activa = 1;
        } else if (tipo == POWERUP_RAPIDO) {
            j->velocidad_x = j->velocidad_x * 5 / 4;
            j->velocidad_y = j->velocidad_y * 5 / 4;
            if (j->velocidad_x > 48) j->velocidad_x = 48;
            if (j->velocidad_x < -48) j->velocidad_x = -48;
            if (j->velocidad_y > 48) j->velocidad_y = 48;
            if (j->velocidad_y < -48) j->velocidad_y = -48;
            if (j->pelota2_activa) {
                j->velocidad2_x = j->velocidad2_x * 5 / 4;
                j->velocidad2_y = j->velocidad2_y * 5 / 4;
                if (j->velocidad2_x > 48) j->velocidad2_x = 48;
                if (j->velocidad2_x < -48) j->velocidad2_x = -48;
                if (j->velocidad2_y > 48) j->velocidad2_y = 48;
                if (j->velocidad2_y < -48) j->velocidad2_y = -48;
            }
        }
        return (tipo == POWERUP_PALETA_CORTA || tipo == POWERUP_RAPIDO)
                   ? EVENTO_POWERUP_MALO
                   : EVENTO_POWERUP;
    }

    if (j->powerup_y >= ALTO) reiniciar_powerup(j);
    return EVENTO_NADA;
}

static EventoJuego actualizar_una_pelota(Juego *j, int *pelota_x,
                                          int *pelota_y, int *velocidad_x,
                                          int *velocidad_y) {
    EventoJuego eventos = EVENTO_NADA;

    // Los ejes se resuelven por separado para saber cual invertir al chocar.
    int anterior = *pelota_x;
    *pelota_x += *velocidad_x;
    if (*pelota_x < CAMPO_X_MIN * 8) {
        *pelota_x = CAMPO_X_MIN * 8;
        *velocidad_x = -*velocidad_x;
        eventos |= EVENTO_MURO;
    }
    if (*pelota_x > (CAMPO_X_MAX - PELOTA_TAM) * 8) {
        *pelota_x = (CAMPO_X_MAX - PELOTA_TAM) * 8;
        *velocidad_x = -*velocidad_x;
        eventos |= EVENTO_MURO;
    }
    if (romper_ladrillo(j, *pelota_x / 8, *pelota_y / 8)) {
        *pelota_x = anterior;
        *velocidad_x = -*velocidad_x;
        eventos |= EVENTO_LADRILLO;
    }

    anterior = *pelota_y;
    *pelota_y += *velocidad_y;
    if (*pelota_y < MURO_SUPERIOR * 8) {
        *pelota_y = MURO_SUPERIOR * 8;
        *velocidad_y = -*velocidad_y;
        eventos |= EVENTO_MURO;
    }
    if (romper_ladrillo(j, *pelota_x / 8, *pelota_y / 8)) {
        *pelota_y = anterior;
        *velocidad_y = -*velocidad_y;
        eventos |= EVENTO_LADRILLO;
    }

    if (rebotar_en_paleta(j, pelota_x, pelota_y, velocidad_x, velocidad_y))
        eventos |= EVENTO_PALETA;

    return eventos;
}

EventoJuego juego_actualizar(Juego *j, int eje_x) {
    EventoJuego eventos = EVENTO_NADA;

    mover_paleta(j, eje_x);
    eventos |= actualizar_powerup(j);

    eventos |= actualizar_una_pelota(j, &j->pelota_x, &j->pelota_y,
                                     &j->velocidad_x, &j->velocidad_y);
    if (j->pelota2_activa)
        eventos |= actualizar_una_pelota(j, &j->pelota2_x, &j->pelota2_y,
                                         &j->velocidad2_x, &j->velocidad2_y);

    // Una pelota puede caer sin perder una vida mientras quede la otra.
    if (j->pelota_y / 8 > ALTO) {
        if (j->pelota2_activa && j->pelota2_y / 8 <= ALTO) {
            j->pelota_x = j->pelota2_x;
            j->pelota_y = j->pelota2_y;
            j->velocidad_x = j->velocidad2_x;
            j->velocidad_y = j->velocidad2_y;
            j->pelota2_activa = 0;
        } else {
            j->pelota2_activa = 0;
            j->vidas--;
            if (j->vidas <= 0) {
                j->estado = JUEGO_PERDIDO;
                return eventos;
            }
            return eventos | EVENTO_VIDA_PERDIDA;
        }
    } else if (j->pelota2_activa && j->pelota2_y / 8 > ALTO) {
        j->pelota2_activa = 0;
    }

    if (j->restantes == 0) j->estado = JUEGO_GANADO;

    return eventos;
}
