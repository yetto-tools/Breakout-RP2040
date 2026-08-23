// ============================================================================
//  flappy.h - Las REGLAS del Flappy Bird. No incluye nada del Pico SDK: solo
//  recibe "aletear si/no" y actualiza el estado. Todo el hardware vive en
//  pantalla.c y entrada.c (ver FlappyBird-RP2040.c).
//
//  SUBPIXELES: la altura del pajaro se guarda multiplicada por 8 (1 unidad =
//  1/8 de pixel), igual que la pelota en Breakout. Asi la gravedad puede
//  sumar poco a poco sin decimales y el movimiento sigue siendo suave.
// ============================================================================
#ifndef FLAPPY_H
#define FLAPPY_H

#include <stdint.h>

// --- Pajaro ---
#define PAJARO_X            60      // columna fija; el mundo se mueve, no el
#define PAJARO_ANCHO        16
#define PAJARO_ALTO         12
#define GRAVEDAD            3       // subpixeles/frame^2
#define IMPULSO_ALETEO      (-46)   // subpixeles/frame, hacia arriba
#define CAIDA_MAXIMA        64      // tope de velocidad al caer (8 px/frame)

// --- Tubos ---
#define TUBOS_TOTAL         3
#define TUBO_ANCHO          36
#define TUBO_HUECO          70      // alto libre entre el tubo de arriba y abajo
#define TUBO_ESPACIADO      130     // distancia horizontal entre tubos
#define TUBO_VELOCIDAD      2       // pixeles/frame
#define TUBO_MARGEN_HUECO   28      // el hueco nunca queda pegado al techo/suelo

// --- Campo ---
#define SUELO_ALTO          20      // franja solida al fondo del panel
#define PUNTOS_POR_TUBO     1

typedef enum {
    FLAPPY_MENU,       // pantalla de titulo, esperando el boton
    FLAPPY_JUGANDO,     // partida en curso
    FLAPPY_PERDIDO      // choco contra un tubo o el suelo
} EstadoFlappy;

typedef struct {
    int x;              // columna izquierda del tubo, en pixeles
    int hueco_y;         // centro vertical del hueco, en pixeles
    int contado;         // ya sumo el punto al pasar de largo al pajaro
} Tubo;

typedef struct {
    int pajaro_y;         // en subpixeles (pixel * 8)
    int velocidad_y;      // en subpixeles/frame
    Tubo tubos[TUBOS_TOTAL];
    int puntos;
    int mejor_puntaje;
    EstadoFlappy estado;
} JuegoFlappy;

// Deja el juego listo en la pantalla de menu (no reinicia mejor_puntaje).
void flappy_iniciar(JuegoFlappy *j);

// Arranca una partida nueva: pajaro al centro, tubos reubicados, marcador a cero.
void flappy_nueva_partida(JuegoFlappy *j);

// Avanza un frame. 'aletear' es el flanco de pulsacion del boton.
// Devuelve 1 si el pajaro acaba de chocar en este frame (para el sonido/musica).
int flappy_actualizar(JuegoFlappy *j, int aletear);

#endif // FLAPPY_H
