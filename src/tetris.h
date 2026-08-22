// ============================================================================
//  tetris.h - Las REGLAS del Tetris. Igual que pacman.h/asteroides.h, este
//  modulo no incluye ni una sola cabecera del Pico SDK: no sabe que existe un
//  TFT, ni un joystick, ni el RP2040. Solo recibe numeros y actualiza estado.
//
//  PIEZAS: cada tetromino y cada una de sus 4 rotaciones se guarda como un
//  entero de 16 bits: 4 filas de 4 bits, un bit por celda de una caja 4x4.
//
//  CAMPO CON COLOR: a diferencia de un Tetris clasico que solo guarda 0/1,
//  aqui cada celda fijada guarda el TIPO de pieza que la doto (1..TET_TIPOS),
//  para que render_tetris.c pinte cada bloque ya asentado con el sprite de
//  su propio color en vez de un unico color plano.
// ============================================================================
#ifndef TETRIS_H
#define TETRIS_H

#include <stdint.h>

// --- Campo ---
#define TET_COLUMNAS         10
#define TET_FILAS             18
#define TET_CELDA             12     // lado de cada celda, en pixeles
#define TET_ORIGEN_X          14
#define TET_ORIGEN_Y           40
#define TET_HUD_ALTO           28

// --- Piezas ---
#define TET_TIPOS               7    // I, O, T, S, Z, J, L
#define TET_ROTACIONES          4
#define TET_CAJA                 4   // cada pieza vive en una caja de 4x4

// --- Progreso ---
#define TET_LINEAS_POR_NIVEL   10
#define TET_NIVEL_MAXIMO       10    // llegar aqui es GANAR la partida

// --- Mando: DAS (delayed auto shift) para mover la pieza a los lados ---
#define TET_ZONA_MUERTA       300    // el joystick nunca reposa exacto en el centro
#define TET_DAS_INICIAL         10   // frames antes de que empiece a repetir
#define TET_DAS_REPETICION       4   // frames entre repeticiones mientras se mantiene

// --- Caida ---
#define TET_GRAVEDAD_BASE       20   // frames por descenso en el nivel 1
#define TET_GRAVEDAD_PASO        2   // frames menos por cada nivel
#define TET_GRAVEDAD_MINIMA      4   // no se acelera mas alla de esto
#define TET_CAIDA_RAPIDA          2  // frames por descenso con el joystick hacia abajo

// Cuenta atras del principio. Va de menos a mas: 1, 2, 3 y arranca.
#define TET_CUENTA_PRIMERO      1
#define TET_CUENTA_ULTIMO       3

typedef enum {
    TET_MENU,        // pantalla de titulo, esperando el boton
    TET_CUENTA,      // 1, 2, 3 antes de soltar la primera pieza
    TET_JUGANDO,     // partida en curso
    TET_PAUSADO,     // partida congelada, se reanuda con el boton
    TET_PERDIDO,     // no cupo una pieza nueva: la torre llego arriba
    TET_GANADO       // se alcanzo TET_NIVEL_MAXIMO
} EstadoTetris;

// Lo que ha ocurrido en el ultimo paso. Son BANDERAS que se combinan con OR.
typedef enum {
    TET_EVENTO_NADA    = 0,
    TET_EVENTO_GIRO    = 1 << 0,   // la pieza roto
    TET_EVENTO_ASIENTO = 1 << 1,   // la pieza toco fondo y se fijo en el campo
    TET_EVENTO_LINEA   = 1 << 2    // una o mas lineas se completaron
} EventoTetris;

// Todo el estado de la partida en una sola estructura, igual que JuegoPac.
typedef struct {
    uint8_t      campo[TET_FILAS][TET_COLUMNAS];  // 0 vacio, 1..TET_TIPOS = tipo fijado

    int          pieza_tipo;         // 0..TET_TIPOS-1
    int          pieza_rotacion;     // 0..3
    int          pieza_fila;         // esquina superior izq. de su caja 4x4
    int          pieza_columna;
    int          siguiente_tipo;     // para la vista previa de "SIGUIENTE"

    int          puntos;
    int          lineas;             // lineas totales eliminadas
    int          nivel;

    int          caida_contador;     // frames desde el ultimo descenso
    int          das_direccion;      // -1, 0, 1: lado que se pulsaba el frame anterior
    int          das_contador;       // frames que lleva ese lado mantenido
    int          arriba_anterior;    // para detectar el FLANCO de "girar"

    int          cuenta;             // numero visible en TET_CUENTA
    EstadoTetris estado;
} JuegoTetris;

// Deja el juego listo en la pantalla de menu.
void tetris_iniciar(JuegoTetris *j);

// Arranca una partida nueva: marcador a cero, campo vacio, primera pieza.
void tetris_nueva_partida(JuegoTetris *j);

// Trae la pieza "siguiente" a juego y sortea otra para la vista previa. Si
// no cabe donde nace, la torre llego arriba: TET_PERDIDO.
void tetris_siguiente_pieza(JuegoTetris *j);

// Pasa al siguiente numero de la cuenta atras. Al pasarse del ultimo, empieza
// la partida.
void tetris_avanzar_cuenta(JuegoTetris *j);

// Congela o reanuda la partida.
void tetris_alternar_pausa(JuegoTetris *j);

// Avanza un frame. 'eje_x' mueve la pieza a los lados (negativo = izquierda).
// 'eje_y' negativo gira la pieza (flanco, una vez por empuje) y positivo
// acelera la caida mientras se mantiene.
EventoTetris tetris_actualizar(JuegoTetris *j, int eje_x, int eje_y);

// Consulta si la celda (fila, columna) de la caja 4x4 de una pieza, en una
// rotacion dada, esta ocupada. La usa render_tetris.c para dibujar tanto la
// pieza activa como la vista previa de "siguiente".
int tetris_pieza_celda(int tipo, int rotacion, int fila, int columna);

#endif // TETRIS_H
