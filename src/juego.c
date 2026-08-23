#include <stdlib.h>           // rand
#include "juego.h"
#include "configuracion.h"    // solo por CAMPO_X/CAMPO_Y/CAMPO_ANCHO/CAMPO_ALTO

#define ZONA_MUERTA   300     // el joystick nunca reposa exacto en el centro
// La mitad que antes (12), en la misma proporcion que VELOCIDAD: es
// "pixeles por TICK", y MS_TICK_JUEGO (Breakout-RP2040.c) corre al doble de
// frecuencia que antes, asi que a la mitad se mantiene la misma velocidad
// real (px/segundo) con el doble de resolucion temporal.
#define PASO_PALETA   6        // pixeles por tick al fondo del recorrido

static void poner_ladrillos(Juego *j) {
    for (int fila = 0; fila < LADRILLO_FILAS; fila++)
        for (int col = 0; col < LADRILLO_COLUMNAS; col++)
            j->ladrillos[fila][col] = 1;
    j->restantes = LADRILLOS_TOTAL;
}

void juego_sacar_pelota(Juego *j) {
    j->pelota_x = (j->paleta_x + PALETA_ANCHO / 2) * 8;
    j->pelota_y = (PALETA_Y - 6) * 8;
    j->velocidad_x = (rand() & 1) ? VELOCIDAD : -VELOCIDAD;  // lado al azar
    j->velocidad_y = -VELOCIDAD;                             // siempre arriba
}

void juego_iniciar(Juego *j) {
    j->paleta_x = CAMPO_X + (CAMPO_ANCHO - PALETA_ANCHO) / 2;
    j->puntos = 0;
    j->vidas = VIDAS_INICIALES;
    poner_ladrillos(j);
    juego_sacar_pelota(j);
    j->cuenta = CUENTA_PRIMERO;
    j->estado = JUEGO_MENU;
}

void juego_nueva_partida(Juego *j) {
    j->puntos = 0;
    j->vidas = VIDAS_INICIALES;
    j->paleta_x = CAMPO_X + (CAMPO_ANCHO - PALETA_ANCHO) / 2;
    poner_ladrillos(j);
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
            int borde_x = CAMPO_X + col * LADRILLO_ANCHO;
            if (x + PELOTA_TAM <= borde_x ||
                x >= borde_x + LADRILLO_ANCHO - 1) continue;

            j->ladrillos[fila][col] = 0;
            j->puntos += PUNTOS_POR_LADRILLO;
            j->restantes--;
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

    if (j->paleta_x < CAMPO_X) j->paleta_x = CAMPO_X;
    if (j->paleta_x > CAMPO_X + CAMPO_ANCHO - PALETA_ANCHO)
        j->paleta_x = CAMPO_X + CAMPO_ANCHO - PALETA_ANCHO;
}

// Rebote en la paleta: el punto de impacto decide el angulo de salida.
// Si le das con el borde izquierdo sale hacia la izquierda, y viceversa.
static int rebotar_en_paleta(Juego *j) {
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
    j->velocidad_x = desvio * 10 / (PALETA_ANCHO / 2);
    // Un rebote totalmente vertical dejaria la pelota rebotando eternamente
    // en la misma columna, asi que se le fuerza un minimo horizontal.
    // (10 y 4 son la mitad de los de antes -20 y 8-, en la misma proporcion
    // que VELOCIDAD: ver la nota de MS_TICK_JUEGO en Breakout-RP2040.c)
    if (j->velocidad_x > -4 && j->velocidad_x < 4)
        j->velocidad_x = (j->velocidad_x < 0) ? -4 : 4;

    return 1;
}

EventoJuego juego_actualizar(Juego *j, int eje_x) {
    EventoJuego eventos = EVENTO_NADA;

    mover_paleta(j, eje_x);

    // Los ejes se resuelven por separado. Asi, al chocar con un ladrillo,
    // sabemos que componente invertir: solo se deshace el eje que causo
    // el choque, no los dos.
    int anterior = j->pelota_x;
    j->pelota_x += j->velocidad_x;
    if (j->pelota_x < CAMPO_X * 8) {
        j->pelota_x = CAMPO_X * 8;
        j->velocidad_x = -j->velocidad_x;                 // muro izquierdo
        eventos |= EVENTO_MURO;
    }
    if (j->pelota_x > (CAMPO_X + CAMPO_ANCHO - PELOTA_TAM) * 8) {
        j->pelota_x = (CAMPO_X + CAMPO_ANCHO - PELOTA_TAM) * 8;
        j->velocidad_x = -j->velocidad_x;                 // muro derecho
        eventos |= EVENTO_MURO;
    }
    if (romper_ladrillo(j, j->pelota_x / 8, j->pelota_y / 8)) {
        j->pelota_x = anterior;
        j->velocidad_x = -j->velocidad_x;
        eventos |= EVENTO_LADRILLO;
    }

    anterior = j->pelota_y;
    j->pelota_y += j->velocidad_y;
    if (j->pelota_y < MURO_SUPERIOR * 8) {
        j->pelota_y = MURO_SUPERIOR * 8;
        j->velocidad_y = -j->velocidad_y;                 // techo
        eventos |= EVENTO_MURO;
    }
    if (romper_ladrillo(j, j->pelota_x / 8, j->pelota_y / 8)) {
        j->pelota_y = anterior;
        j->velocidad_y = -j->velocidad_y;
        eventos |= EVENTO_LADRILLO;
    }

    if (rebotar_en_paleta(j)) eventos |= EVENTO_PALETA;

    // La pelota se escapo por abajo (del CAMPO, no del lienzo entero: el
    // margen general de configuracion.h tambien pinta hueco muerto ahi).
    if (j->pelota_y / 8 > CAMPO_Y + CAMPO_ALTO) {
        j->vidas--;
        if (j->vidas <= 0) {
            j->estado = JUEGO_PERDIDO;
            return eventos;
        }
        return eventos | EVENTO_VIDA_PERDIDA;  // main pausa y saca de nuevo
    }

    if (j->restantes == 0) j->estado = JUEGO_GANADO;

    return eventos;
}
