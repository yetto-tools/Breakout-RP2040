#include <stdlib.h>           // rand
#include "tetris.h"

// Cada pieza y cada una de sus 4 rotaciones, como 16 bits: 4 filas de 4 bits.
// El bit mas significativo de cada fila es la columna 0 de su caja 4x4.
static const uint16_t PIEZAS[TET_TIPOS][TET_ROTACIONES] = {
    { 0x0F00, 0x2222, 0x0F00, 0x2222 },  // I
    { 0x6600, 0x6600, 0x6600, 0x6600 },  // O (no cambia al girar)
    { 0x4E00, 0x4640, 0x0E40, 0x4C40 },  // T
    { 0x6C00, 0x4620, 0x6C00, 0x4620 },  // S
    { 0xC600, 0x2640, 0xC600, 0x2640 },  // Z
    { 0x8E00, 0x6440, 0x0E20, 0x44C0 },  // J
    { 0x2E00, 0x4460, 0x0E80, 0xC440 },  // L
};

int tetris_pieza_celda(int tipo, int rotacion, int fila, int columna) {
    int bit = 15 - (fila * TET_CAJA + columna);
    return (PIEZAS[tipo][rotacion] >> bit) & 1;
}

// True si la pieza (en esa posicion y rotacion) se sale del campo o pisa una
// celda ya ocupada. Por encima del campo (fila negativa) se deja pasar.
static int colisiona(const JuegoTetris *j, int tipo, int rotacion, int fila,
                      int columna) {
    for (int f = 0; f < TET_CAJA; f++) {
        for (int c = 0; c < TET_CAJA; c++) {
            if (!tetris_pieza_celda(tipo, rotacion, f, c)) continue;

            int gf = fila + f, gc = columna + c;
            if (gc < 0 || gc >= TET_COLUMNAS || gf >= TET_FILAS) return 1;
            if (gf >= 0 && j->campo[gf][gc]) return 1;
        }
    }
    return 0;
}

void tetris_siguiente_pieza(JuegoTetris *j) {
    j->pieza_tipo     = j->siguiente_tipo;
    j->siguiente_tipo = rand() % TET_TIPOS;
    j->pieza_rotacion = 0;
    j->pieza_fila     = 0;
    j->pieza_columna  = (TET_COLUMNAS - TET_CAJA) / 2;

    // No cupo ni recien nacida: la torre llego arriba del todo.
    if (colisiona(j, j->pieza_tipo, 0, j->pieza_fila, j->pieza_columna))
        j->estado = TET_PERDIDO;
}

static void reiniciar_partida(JuegoTetris *j) {
    for (int f = 0; f < TET_FILAS; f++)
        for (int c = 0; c < TET_COLUMNAS; c++)
            j->campo[f][c] = 0;

    j->puntos = 0;
    j->lineas = 0;
    j->nivel  = 1;

    j->caida_contador  = 0;
    j->das_direccion   = 0;
    j->das_contador    = 0;
    j->arriba_anterior = 0;

    j->siguiente_tipo = rand() % TET_TIPOS;
    tetris_siguiente_pieza(j);
}

void tetris_iniciar(JuegoTetris *j) {
    reiniciar_partida(j);
    j->cuenta = TET_CUENTA_PRIMERO;
    j->estado = TET_MENU;
}

void tetris_nueva_partida(JuegoTetris *j) {
    reiniciar_partida(j);
    j->cuenta = TET_CUENTA_PRIMERO;
    j->estado = TET_CUENTA;   // no se juega hasta que acabe la cuenta
}

void tetris_avanzar_cuenta(JuegoTetris *j) {
    if (j->estado != TET_CUENTA) return;
    j->cuenta++;
    if (j->cuenta > TET_CUENTA_ULTIMO) j->estado = TET_JUGANDO;
}

void tetris_alternar_pausa(JuegoTetris *j) {
    if      (j->estado == TET_JUGANDO) j->estado = TET_PAUSADO;
    else if (j->estado == TET_PAUSADO) j->estado = TET_JUGANDO;
}

// Intenta desplazar la pieza (dc columnas, df filas). Si no cabe en el
// sitio nuevo, no se mueve y devuelve 0.
static int mover_pieza(JuegoTetris *j, int dc, int df) {
    int fila = j->pieza_fila + df;
    int columna = j->pieza_columna + dc;
    if (colisiona(j, j->pieza_tipo, j->pieza_rotacion, fila, columna)) return 0;
    j->pieza_fila = fila;
    j->pieza_columna = columna;
    return 1;
}

// DAS (delayed auto shift): el primer toque mueve una columna al instante;
// si se mantiene, espera TET_DAS_INICIAL frames y luego repite cada
// TET_DAS_REPETICION.
static void mover_pieza_x(JuegoTetris *j, int eje_x) {
    int direccion = 0;
    if      (eje_x < -TET_ZONA_MUERTA) direccion = -1;
    else if (eje_x >  TET_ZONA_MUERTA) direccion =  1;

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
    if (j->das_contador >= TET_DAS_INICIAL &&
        (j->das_contador - TET_DAS_INICIAL) % TET_DAS_REPETICION == 0)
        mover_pieza(j, direccion, 0);
}

// Gira la pieza al siguiente estado. Sin "wall kick": si no cabe girada
// donde esta, sencillamente no gira.
static int girar_pieza(JuegoTetris *j) {
    int nueva = (j->pieza_rotacion + 1) % TET_ROTACIONES;
    if (colisiona(j, j->pieza_tipo, nueva, j->pieza_fila, j->pieza_columna))
        return 0;
    j->pieza_rotacion = nueva;
    return 1;
}

// Copia la pieza activa al campo, celda a celda, guardando su TIPO+1 (0
// sigue significando "vacio") para que render_tetris.c pinte cada bloque
// fijado con el color de la pieza que lo doto.
static void fijar_pieza(JuegoTetris *j) {
    for (int f = 0; f < TET_CAJA; f++) {
        for (int c = 0; c < TET_CAJA; c++) {
            if (!tetris_pieza_celda(j->pieza_tipo, j->pieza_rotacion, f, c))
                continue;
            int gf = j->pieza_fila + f, gc = j->pieza_columna + c;
            if (gf >= 0 && gf < TET_FILAS)
                j->campo[gf][gc] = (uint8_t)(j->pieza_tipo + 1);
        }
    }
}

// Busca filas completas, las borra y baja todo lo de encima. Devuelve
// cuantas desaparecieron.
static int limpiar_lineas(JuegoTetris *j) {
    int completas = 0;
    int f = TET_FILAS - 1;

    while (f >= 0) {
        int llena = 1;
        for (int c = 0; c < TET_COLUMNAS; c++)
            if (!j->campo[f][c]) { llena = 0; break; }

        if (!llena) { f--; continue; }

        completas++;
        for (int arriba = f; arriba > 0; arriba--)
            for (int c = 0; c < TET_COLUMNAS; c++)
                j->campo[arriba][c] = j->campo[arriba - 1][c];
        for (int c = 0; c < TET_COLUMNAS; c++)
            j->campo[0][c] = 0;
    }

    return completas;
}

// Cuantos frames pasan entre cada descenso por gravedad. Baja con el nivel
// hasta TET_GRAVEDAD_MINIMA: a partir de ahi ya no se acelera mas.
static int frames_por_descenso(int nivel) {
    int f = TET_GRAVEDAD_BASE - (nivel - 1) * TET_GRAVEDAD_PASO;
    return f < TET_GRAVEDAD_MINIMA ? TET_GRAVEDAD_MINIMA : f;
}

EventoTetris tetris_actualizar(JuegoTetris *j, int eje_x, int eje_y) {
    if (j->estado != TET_JUGANDO) return TET_EVENTO_NADA;
    EventoTetris eventos = TET_EVENTO_NADA;

    mover_pieza_x(j, eje_x);

    int arriba_ahora = eje_y < -TET_ZONA_MUERTA;
    if (arriba_ahora && !j->arriba_anterior && girar_pieza(j))
        eventos |= TET_EVENTO_GIRO;
    j->arriba_anterior = arriba_ahora;

    int abajo = eje_y > TET_ZONA_MUERTA;
    int intervalo = abajo ? TET_CAIDA_RAPIDA : frames_por_descenso(j->nivel);

    j->caida_contador++;
    if (j->caida_contador < intervalo) return eventos;
    j->caida_contador = 0;

    if (mover_pieza(j, 0, 1)) return eventos;   // sigue cayendo

    // Toco fondo: se fija, se comprueban lineas y se decide que pasa despues.
    fijar_pieza(j);
    eventos |= TET_EVENTO_ASIENTO;

    int completas = limpiar_lineas(j);
    if (completas == 0) {
        tetris_siguiente_pieza(j);   // caso normal: la siguiente entra ya
        return eventos;
    }

    // 100/300/500/800 puntos por 1/2/3/4 lineas a la vez, escalado por nivel.
    static const int PUNTOS_POR_LINEAS[5] = { 0, 100, 300, 500, 800 };
    j->puntos += PUNTOS_POR_LINEAS[completas] * j->nivel;
    j->lineas += completas;

    j->nivel = 1 + j->lineas / TET_LINEAS_POR_NIVEL;
    if (j->nivel >= TET_NIVEL_MAXIMO) {
        j->nivel = TET_NIVEL_MAXIMO;
        j->estado = TET_GANADO;
        return eventos;
    }

    // La siguiente pieza no entra todavia: main pausa un instante mostrando
    // el aviso de linea, y la trae cuando esa pausa termine.
    return eventos | TET_EVENTO_LINEA;
}
