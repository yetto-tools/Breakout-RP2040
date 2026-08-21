#include <stdlib.h>           // rand
#include "juego.h"

// Cada pieza y cada una de sus 4 rotaciones, como 16 bits: 4 filas de 4 bits.
// El bit mas significativo de cada fila es la columna 0 de su caja 4x4.
// Es la misma tabla en todas las implementaciones de Tetris que empaquetan
// las formas en enteros: no hay nada que "calcular", son los 7 tetrominos.
static const uint16_t PIEZAS[PIEZA_TIPOS][PIEZA_ROTACIONES] = {
    { 0x0F00, 0x2222, 0x0F00, 0x2222 },  // I
    { 0x6600, 0x6600, 0x6600, 0x6600 },  // O (no cambia al girar)
    { 0x4E00, 0x4640, 0x0E40, 0x4C40 },  // T
    { 0x6C00, 0x4620, 0x6C00, 0x4620 },  // S
    { 0xC600, 0x2640, 0xC600, 0x2640 },  // Z
    { 0x8E00, 0x6440, 0x0E20, 0x44C0 },  // J
    { 0x2E00, 0x4460, 0x0E80, 0xC440 },  // L
};

int juego_pieza_celda(int tipo, int rotacion, int fila, int columna) {
    int bit = 15 - (fila * PIEZA_CAJA + columna);
    return (PIEZAS[tipo][rotacion] >> bit) & 1;
}

// True si la pieza (en esa posicion y rotacion) se sale del campo o pisa una
// celda ya ocupada. Por encima del campo (fila negativa) se deja pasar: asi
// una pieza puede nacer con parte de su caja 4x4 todavia fuera de la vista.
static int colisiona(const Juego *j, int tipo, int rotacion, int fila, int columna) {
    for (int f = 0; f < PIEZA_CAJA; f++) {
        for (int c = 0; c < PIEZA_CAJA; c++) {
            if (!juego_pieza_celda(tipo, rotacion, f, c)) continue;

            int gf = fila + f, gc = columna + c;
            if (gc < 0 || gc >= CAMPO_COLUMNAS || gf >= CAMPO_FILAS) return 1;
            if (gf >= 0 && j->campo[gf][gc]) return 1;
        }
    }
    return 0;
}

void juego_siguiente_pieza(Juego *j) {
    j->pieza_tipo     = j->siguiente_tipo;
    j->siguiente_tipo = rand() % PIEZA_TIPOS;
    j->pieza_rotacion = 0;
    j->pieza_fila     = 0;
    j->pieza_columna  = (CAMPO_COLUMNAS - PIEZA_CAJA) / 2;

    // No cupo ni recien nacida: la torre llego arriba del todo.
    if (colisiona(j, j->pieza_tipo, 0, j->pieza_fila, j->pieza_columna))
        j->estado = JUEGO_PERDIDO;
}

// Deja el campo y el marcador en cero. Lo comparten iniciar() y
// nueva_partida(): sin este pequeno ayudante habria que repetir ocho
// asignaciones en los dos sitios.
static void reiniciar_partida(Juego *j) {
    for (int f = 0; f < CAMPO_FILAS; f++)
        for (int c = 0; c < CAMPO_COLUMNAS; c++)
            j->campo[f][c] = 0;

    j->puntos = 0;
    j->lineas = 0;
    j->nivel  = 1;

    j->caida_contador  = 0;
    j->das_direccion   = 0;
    j->das_contador    = 0;
    j->arriba_anterior = 0;

    j->siguiente_tipo = rand() % PIEZA_TIPOS;
    juego_siguiente_pieza(j);
}

void juego_iniciar(Juego *j) {
    reiniciar_partida(j);
    j->cuenta = CUENTA_PRIMERO;
    j->estado = JUEGO_MENU;
}

void juego_nueva_partida(Juego *j) {
    reiniciar_partida(j);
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

// Intenta desplazar la pieza (dc columnas, df filas). Si no cabe en el
// sitio nuevo, no se mueve y devuelve 0.
static int mover_pieza(Juego *j, int dc, int df) {
    int fila = j->pieza_fila + df;
    int columna = j->pieza_columna + dc;
    if (colisiona(j, j->pieza_tipo, j->pieza_rotacion, fila, columna)) return 0;
    j->pieza_fila = fila;
    j->pieza_columna = columna;
    return 1;
}

// Mueve la pieza a los lados con DAS (delayed auto shift): el primer toque
// mueve una columna al instante; si se mantiene, espera DAS_INICIAL frames y
// luego repite cada DAS_REPETICION. Sin esto, mover con un joystick analogico
// seria: o un salto por cada milisegundo que se aguanta, o solo un paso por
// empuje entero (hay que soltar y volver a inclinar para cada columna).
static void mover_pieza_x(Juego *j, int eje_x) {
    int direccion = 0;
    if      (eje_x < -ZONA_MUERTA) direccion = -1;
    else if (eje_x >  ZONA_MUERTA) direccion =  1;

    if (direccion == 0) {
        j->das_direccion = 0;
        j->das_contador = 0;
        return;
    }

    if (direccion != j->das_direccion) {
        mover_pieza(j, direccion, 0);
        j->das_direccion = direccion;
        j->das_contador = 0;
        return;
    }

    j->das_contador++;
    if (j->das_contador >= DAS_INICIAL &&
        (j->das_contador - DAS_INICIAL) % DAS_REPETICION == 0)
        mover_pieza(j, direccion, 0);
}

// Gira la pieza al siguiente estado de PIEZA_ROTACIONES. Sin "wall kick": si
// no cabe girada donde esta, sencillamente no gira. Es la version simple del
// giro (la de los primeros Tetris, antes del Super Rotation System).
static int girar_pieza(Juego *j) {
    int nueva = (j->pieza_rotacion + 1) % PIEZA_ROTACIONES;
    if (colisiona(j, j->pieza_tipo, nueva, j->pieza_fila, j->pieza_columna))
        return 0;
    j->pieza_rotacion = nueva;
    return 1;
}

// Copia la pieza activa al campo, celda a celda. A partir de aqui deja de
// existir como "pieza que cae": es parte del paisaje, igual que cualquier
// otra celda ocupada.
static void fijar_pieza(Juego *j) {
    for (int f = 0; f < PIEZA_CAJA; f++) {
        for (int c = 0; c < PIEZA_CAJA; c++) {
            if (!juego_pieza_celda(j->pieza_tipo, j->pieza_rotacion, f, c)) continue;
            int gf = j->pieza_fila + f, gc = j->pieza_columna + c;
            if (gf >= 0 && gf < CAMPO_FILAS) j->campo[gf][gc] = 1;
        }
    }
}

// Busca filas completas, las borra y baja todo lo de encima. Devuelve
// cuantas desaparecieron. Tras bajar una fila hay que revisar la MISMA
// posicion otra vez (ahora tiene lo que antes estaba una fila mas arriba),
// asi que el indice solo avanza cuando la fila no estaba completa.
static int limpiar_lineas(Juego *j) {
    int completas = 0;
    int f = CAMPO_FILAS - 1;

    while (f >= 0) {
        int llena = 1;
        for (int c = 0; c < CAMPO_COLUMNAS; c++)
            if (!j->campo[f][c]) { llena = 0; break; }

        if (!llena) { f--; continue; }

        completas++;
        for (int arriba = f; arriba > 0; arriba--)
            for (int c = 0; c < CAMPO_COLUMNAS; c++)
                j->campo[arriba][c] = j->campo[arriba - 1][c];
        for (int c = 0; c < CAMPO_COLUMNAS; c++)
            j->campo[0][c] = 0;
    }

    return completas;
}

// Cuantos frames pasan entre cada descenso por gravedad. Baja con el nivel
// hasta GRAVEDAD_MINIMA: a partir de ahi ya no se acelera mas.
static int frames_por_descenso(int nivel) {
    int f = GRAVEDAD_BASE - (nivel - 1) * GRAVEDAD_PASO;
    return f < GRAVEDAD_MINIMA ? GRAVEDAD_MINIMA : f;
}

EventoJuego juego_actualizar(Juego *j, int eje_x, int eje_y) {
    EventoJuego eventos = EVENTO_NADA;

    mover_pieza_x(j, eje_x);

    int arriba_ahora = eje_y < -ZONA_MUERTA;
    if (arriba_ahora && !j->arriba_anterior && girar_pieza(j))
        eventos |= EVENTO_GIRO;
    j->arriba_anterior = arriba_ahora;

    int abajo = eje_y > ZONA_MUERTA;
    int intervalo = abajo ? CAIDA_RAPIDA : frames_por_descenso(j->nivel);

    j->caida_contador++;
    if (j->caida_contador < intervalo) return eventos;
    j->caida_contador = 0;

    if (mover_pieza(j, 0, 1)) return eventos;   // sigue cayendo, nada mas que hacer

    // Tocó fondo: se fija, se comprueban lineas y se decide que pasa despues.
    fijar_pieza(j);
    eventos |= EVENTO_ASIENTO;

    int completas = limpiar_lineas(j);
    if (completas == 0) {
        juego_siguiente_pieza(j);   // caso normal: la siguiente pieza entra ya
        return eventos;
    }

    // 100/300/500/800 puntos por 1/2/3/4 lineas a la vez, escalado por nivel:
    // limpiar varias de golpe vale muchisimo mas que limpiarlas una a una.
    static const int PUNTOS_POR_LINEAS[5] = { 0, 100, 300, 500, 800 };
    j->puntos += PUNTOS_POR_LINEAS[completas] * j->nivel;
    j->lineas += completas;

    j->nivel = 1 + j->lineas / LINEAS_POR_NIVEL;
    if (j->nivel >= NIVEL_MAXIMO) {
        j->nivel = NIVEL_MAXIMO;
        j->estado = JUEGO_GANADO;
        return eventos;   // partida terminada: sin pausa de "LINEA", va al cartel final
    }

    // La siguiente pieza no entra todavia: main pausa un instante mostrando
    // el aviso de linea, y la trae el cuando esa pausa termine.
    return eventos | EVENTO_LINEA;
}
