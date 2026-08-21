// ============================================================================
//  juego.c - Las reglas del Snake. Ni una linea de hardware.
// ============================================================================
#include <stdlib.h>     // rand
#include "juego.h"

// --- El anillo ---------------------------------------------------------------
//
// El cuerpo vive en un array circular. 'cabeza' es el indice de la celda mas
// nueva; las anteriores se recorren hacia atras dando la vuelta al llegar a
// cero. Avanzar es escribir una celda nueva y mover el indice: la cola se
// "olvida" sola al quedar fuera de 'largo', sin mover ni un byte.
static int indice(int base, int atras) {
    int i = (base - atras) % CELDAS_TOTAL;
    return i < 0 ? i + CELDAS_TOTAL : i;
}

Celda juego_segmento(const Juego *j, int i) {
    return j->cuerpo[indice(j->cabeza, i)];
}

bool juego_hay_cuerpo(const Juego *j, int c, int f) {
    for (int i = 0; i < j->largo; i++) {
        Celda s = juego_segmento(j, i);
        if (s.c == c && s.f == f) return true;
    }
    return false;
}

// --- Comida ------------------------------------------------------------------
//
// Se sortea una celda libre. Repetir el sorteo hasta acertar es rapidisimo
// mientras quede sitio de sobra, pero degenera cuando la serpiente ocupa casi
// todo el tablero: con 5 huecos libres de 416, la mayoria de tiros fallan.
// Por eso, si el sorteo no acierta en unos cuantos intentos, se pasa a
// recorrer el tablero y coger el primer hueco. Asi nunca se cuelga.
static void poner_comida(Juego *j) {
    if (j->largo >= CELDAS_TOTAL) return;      // tablero lleno: no cabe

    for (int intento = 0; intento < 64; intento++) {
        int c = rand() % COLUMNAS;
        int f = rand() % FILAS;
        if (!juego_hay_cuerpo(j, c, f)) {
            j->comida.c = (uint8_t)c;
            j->comida.f = (uint8_t)f;
            return;
        }
    }

    for (int f = 0; f < FILAS; f++)
        for (int c = 0; c < COLUMNAS; c++)
            if (!juego_hay_cuerpo(j, c, f)) {
                j->comida.c = (uint8_t)c;
                j->comida.f = (uint8_t)f;
                return;
            }
}

// --- Arranque ----------------------------------------------------------------

// Coloca una serpiente corta en el centro, mirando a la derecha. Se escribe
// de cola a cabeza para que los indices del anillo queden en orden.
static void colocar_serpiente(Juego *j) {
    int c = COLUMNAS / 2;
    int f = FILAS / 2;

    j->cabeza = 0;
    j->largo  = LARGO_INICIAL;

    for (int i = 0; i < LARGO_INICIAL; i++) {
        // i = 0 es la cabeza, asi que los siguientes van quedando a su
        // izquierda: la serpiente nace ya estirada y apuntando a la derecha.
        j->cuerpo[indice(0, i)].c = (uint8_t)(c - i);
        j->cuerpo[indice(0, i)].f = (uint8_t)f;
    }

    j->direccion = DIR_DERECHA;
    j->pedida    = DIR_DERECHA;
    j->espera    = j->pasos;
}

void juego_iniciar(Juego *j) {
    j->puntos  = 0;
    j->vidas   = VIDAS_INICIALES;
    j->pasos   = PASOS_INICIAL;
    j->comidas = 0;
    j->cuenta  = CUENTA_PRIMERO;
    j->estado  = JUEGO_MENU;
    colocar_serpiente(j);
    poner_comida(j);
}

void juego_nueva_partida(Juego *j) {
    j->puntos  = 0;
    j->vidas   = VIDAS_INICIALES;
    j->pasos   = PASOS_INICIAL;
    j->comidas = 0;
    j->cuenta  = CUENTA_PRIMERO;
    colocar_serpiente(j);
    poner_comida(j);
    j->estado = JUEGO_CUENTA;
}

void juego_reaparecer(Juego *j) {
    if (j->vidas <= 0) {
        j->estado = JUEGO_PERDIDO;
        return;
    }
    colocar_serpiente(j);
    poner_comida(j);
    j->estado = JUEGO_JUGANDO;
}

void juego_avanzar_cuenta(Juego *j) {
    if (j->estado != JUEGO_CUENTA) return;

    if (j->cuenta >= CUENTA_ULTIMO) {
        j->cuenta = CUENTA_PRIMERO;
        j->estado = JUEGO_JUGANDO;
    } else {
        j->cuenta++;
    }
}

void juego_alternar_pausa(Juego *j) {
    if      (j->estado == JUEGO_JUGANDO) j->estado = JUEGO_PAUSADO;
    else if (j->estado == JUEGO_PAUSADO) j->estado = JUEGO_JUGANDO;
}

// --- Giros -------------------------------------------------------------------
//
// El giro se APUNTA y no se aplica hasta el proximo avance. Si se aplicara al
// instante, un golpe rapido de joystick en diagonal podria meter dos giros
// entre dos pasos y hacer que la serpiente se doblara sobre su propio cuello.
// Guardando solo la ultima intencion, entre paso y paso siempre hay un giro
// como mucho.
static EventoJuego leer_giro(Juego *j, int eje_x, int eje_y) {
    Direccion nueva = j->pedida;

    // Gana el eje mas desplazado: con el mando en diagonal hay que elegir uno.
    int ax = eje_x < 0 ? -eje_x : eje_x;
    int ay = eje_y < 0 ? -eje_y : eje_y;

    if (ax < ZONA_MUERTA && ay < ZONA_MUERTA) return EVENTO_NADA;

    if (ax >= ay) nueva = eje_x > 0 ? DIR_DERECHA : DIR_IZQUIERDA;
    else          nueva = eje_y > 0 ? DIR_ARRIBA  : DIR_ABAJO;

    // Media vuelta seria comerse el cuello: se ignora. Se compara contra la
    // direccion REAL, no contra la pedida, porque es la que estara vigente
    // cuando el giro llegue a aplicarse.
    if (nueva == DIRECCION_OPUESTA(j->direccion)) return EVENTO_NADA;
    if (nueva == j->pedida) return EVENTO_NADA;

    j->pedida = nueva;
    return EVENTO_GIRO;
}

// --- Un paso -----------------------------------------------------------------

EventoJuego juego_actualizar(Juego *j, int eje_x, int eje_y) {
    if (j->estado != JUEGO_JUGANDO) return EVENTO_NADA;

    EventoJuego evento = leer_giro(j, eje_x, eje_y);

    // El joystick se lee todos los frames (asi el mando responde al momento),
    // pero la serpiente solo avanza cuando toca.
    if (--j->espera > 0) return evento;
    j->espera = j->pasos;

    j->direccion = j->pedida;

    Celda cabeza = juego_segmento(j, 0);
    int c = cabeza.c;
    int f = cabeza.f;

    switch (j->direccion) {
        case DIR_ARRIBA:    f--; break;
        case DIR_ABAJO:     f++; break;
        case DIR_IZQUIERDA: c--; break;
        case DIR_DERECHA:   c++; break;
    }

    // Choque contra el muro.
    if (c < 0 || c >= COLUMNAS || f < 0 || f >= FILAS) {
        j->vidas--;
        return evento | EVENTO_VIDA_PERDIDA;
    }

    // Choque contra el propio cuerpo. La ULTIMA celda no cuenta: en el mismo
    // paso en que la cabeza entra, la cola sale, asi que perseguirse de cerca
    // es legal. Sin esta salvedad, girar pegado a la cola mataria sin motivo.
    for (int i = 0; i < j->largo - 1; i++) {
        Celda s = juego_segmento(j, i);
        if (s.c == c && s.f == f) {
            j->vidas--;
            return evento | EVENTO_VIDA_PERDIDA;
        }
    }

    bool come = (c == j->comida.c && f == j->comida.f);

    // Avanzar: una celda nueva en la cabeza. Si no ha comido, 'largo' se queda
    // igual y la celda del final deja de contar automaticamente; si ha comido,
    // 'largo' crece y esa celda se conserva. La cola nunca se mueve.
    j->cabeza = indice(j->cabeza, -1);
    j->cuerpo[j->cabeza].c = (uint8_t)c;
    j->cuerpo[j->cabeza].f = (uint8_t)f;

    if (!come) return evento;

    if (j->largo < CELDAS_TOTAL) j->largo++;
    j->puntos += PUNTOS_POR_COMIDA;
    j->comidas++;
    evento |= EVENTO_COMIDA;

    if (j->largo >= CELDAS_TOTAL) {     // no cabe nada mas: partida perfecta
        j->estado = JUEGO_GANADO;
        return evento;
    }

    // Cada COMIDAS_POR_NIVEL piezas, un frame menos entre pasos.
    if (j->comidas % COMIDAS_POR_NIVEL == 0 && j->pasos > PASOS_MINIMO) {
        j->pasos--;
        evento |= EVENTO_ACELERA;
    }

    poner_comida(j);
    return evento;
}
