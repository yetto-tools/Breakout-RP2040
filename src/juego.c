#include <stdlib.h>           // rand
#include "juego.h"
#include "configuracion.h"    // solo por ANCHO / ALTO del campo de juego

#define ZONA_MUERTA     300    // el joystick nunca reposa exacto en el centro
#define PASO_PALETA     6      // jugador: pixeles por frame al fondo del recorrido
#define PASO_PALETA_IA  4      // IA: mas lenta que el maximo del jugador, para
                                // que la partida se pueda ganar

void juego_sacar_pelota(Juego *j) {
    j->pelota_x = (ANCHO / 2) * 8;
    j->pelota_y = (ALTO / 2) * 8;
    j->velocidad_x = (rand() & 1) ? VELOCIDAD : -VELOCIDAD;  // lado al azar
    j->velocidad_y = (rand() & 1) ? VELOCIDAD : -VELOCIDAD;  // sentido al azar
}

void juego_iniciar(Juego *j) {
    j->paleta_x    = (ANCHO - PALETA_ANCHO) / 2;
    j->paleta_ia_x = (ANCHO - PALETA_ANCHO) / 2;
    j->puntos = 0;
    j->puntos_ia = 0;
    juego_sacar_pelota(j);
    j->cuenta = CUENTA_PRIMERO;
    j->estado = JUEGO_MENU;
}

void juego_nueva_partida(Juego *j) {
    j->puntos = 0;
    j->puntos_ia = 0;
    j->paleta_x    = (ANCHO - PALETA_ANCHO) / 2;
    j->paleta_ia_x = (ANCHO - PALETA_ANCHO) / 2;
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

// Mueve la paleta del jugador. El joystick controla VELOCIDAD, no posicion:
// cuanto mas lo inclinas, mas rapido se desplaza. Dentro de la zona muerta
// no se mueve. Identica a la del Breakout: es la pieza que mas se reutiliza.
static void mover_paleta(Juego *j, int eje_x) {
    if (eje_x > ZONA_MUERTA || eje_x < -ZONA_MUERTA)
        j->paleta_x += eje_x * PASO_PALETA / 2048;

    if (j->paleta_x < 0) j->paleta_x = 0;
    if (j->paleta_x > ANCHO - PALETA_ANCHO) j->paleta_x = ANCHO - PALETA_ANCHO;
}

// Mueve la paleta de la IA: no hay joystick, asi que el "mando" es la
// diferencia entre su centro y el de la pelota. Se limita a PASO_PALETA_IA
// por frame -- mas lento que el maximo del jugador -- para que baste con
// jugar bien para ganarle, no haga falta ser mas rapido que ella.
static void mover_paleta_ia(Juego *j) {
    int centro_ia      = j->paleta_ia_x + PALETA_ANCHO / 2;
    int centro_pelota  = j->pelota_x / 8;

    if      (centro_pelota < centro_ia - 1) j->paleta_ia_x -= PASO_PALETA_IA;
    else if (centro_pelota > centro_ia + 1) j->paleta_ia_x += PASO_PALETA_IA;

    if (j->paleta_ia_x < 0) j->paleta_ia_x = 0;
    if (j->paleta_ia_x > ANCHO - PALETA_ANCHO) j->paleta_ia_x = ANCHO - PALETA_ANCHO;
}

// Rebote en la paleta del jugador (abajo): el punto de impacto decide el
// angulo de salida. Si le das con el borde izquierdo sale hacia la
// izquierda, y viceversa. Igual que en el Breakout.
static int rebotar_en_jugador(Juego *j) {
    int px = j->pelota_x / 8;
    int py = j->pelota_y / 8;

    int baja        = j->velocidad_y > 0;
    int toca_alto   = py + PELOTA_TAM >= PALETA_Y && py < PALETA_Y + PALETA_ALTO;
    int toca_ancho  = px + PELOTA_TAM > j->paleta_x &&
                      px < j->paleta_x + PALETA_ANCHO;
    if (!(baja && toca_alto && toca_ancho)) return 0;

    j->pelota_y = (PALETA_Y - PELOTA_TAM) * 8;
    j->velocidad_y = -VELOCIDAD;

    int desvio = (px + PELOTA_TAM / 2) - (j->paleta_x + PALETA_ANCHO / 2);
    j->velocidad_x = desvio * 20 / (PALETA_ANCHO / 2);
    // Un rebote totalmente vertical dejaria la pelota rebotando eternamente
    // en la misma columna, asi que se le fuerza un minimo horizontal.
    if (j->velocidad_x > -4 && j->velocidad_x < 4)
        j->velocidad_x = (j->velocidad_x < 0) ? -4 : 4;

    return 1;
}

// Rebote en la paleta de la IA (arriba): el mismo calculo de angulo que
// arriba, en espejo -- la pelota tiene que estar SUBIENDO para tocarla, y
// sale hacia abajo.
static int rebotar_en_ia(Juego *j) {
    int px = j->pelota_x / 8;
    int py = j->pelota_y / 8;

    int sube        = j->velocidad_y < 0;
    int toca_alto   = py <= PALETA_IA_Y + PALETA_ALTO && py + PELOTA_TAM > PALETA_IA_Y;
    int toca_ancho  = px + PELOTA_TAM > j->paleta_ia_x &&
                      px < j->paleta_ia_x + PALETA_ANCHO;
    if (!(sube && toca_alto && toca_ancho)) return 0;

    j->pelota_y = (PALETA_IA_Y + PALETA_ALTO) * 8;
    j->velocidad_y = VELOCIDAD;

    int desvio = (px + PELOTA_TAM / 2) - (j->paleta_ia_x + PALETA_ANCHO / 2);
    j->velocidad_x = desvio * 20 / (PALETA_ANCHO / 2);
    if (j->velocidad_x > -4 && j->velocidad_x < 4)
        j->velocidad_x = (j->velocidad_x < 0) ? -4 : 4;

    return 1;
}

EventoJuego juego_actualizar(Juego *j, int eje_x) {
    EventoJuego eventos = EVENTO_NADA;

    mover_paleta(j, eje_x);
    mover_paleta_ia(j);

    j->pelota_x += j->velocidad_x;
    if (j->pelota_x < 0) {
        j->pelota_x = 0;
        j->velocidad_x = -j->velocidad_x;                 // pared izquierda
        eventos |= EVENTO_MURO;
    }
    if (j->pelota_x > (ANCHO - PELOTA_TAM) * 8) {
        j->pelota_x = (ANCHO - PELOTA_TAM) * 8;
        j->velocidad_x = -j->velocidad_x;                 // pared derecha
        eventos |= EVENTO_MURO;
    }

    j->pelota_y += j->velocidad_y;

    if (rebotar_en_jugador(j)) eventos |= EVENTO_PALETA;
    if (rebotar_en_ia(j))      eventos |= EVENTO_PALETA;

    // La pelota paso de largo por arriba, mas alla de la IA: tanto del jugador.
    if (j->pelota_y / 8 < 0) {
        j->puntos++;
        if (j->puntos >= PUNTOS_PARA_GANAR) {
            j->estado = JUEGO_GANADO;
            return eventos;
        }
        return eventos | EVENTO_PUNTO_JUGADOR;  // main pausa y saca de nuevo
    }

    // La pelota paso de largo por abajo, mas alla del jugador: tanto de la IA.
    if (j->pelota_y / 8 > ALTO) {
        j->puntos_ia++;
        if (j->puntos_ia >= PUNTOS_PARA_GANAR) {
            j->estado = JUEGO_PERDIDO;
            return eventos;
        }
        return eventos | EVENTO_PUNTO_IA;       // main pausa y saca de nuevo
    }

    return eventos;
}
