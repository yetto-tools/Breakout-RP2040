// ============================================================================
//  juego.h - Las REGLAS del Tetris. Este modulo es el corazon del proyecto
//  y no incluye ni una sola cabecera del Pico SDK: no sabe que existe un OLED,
//  ni un joystick, ni el RP2040. Solo recibe numeros y actualiza el estado.
//
//  Eso significa que se puede leer, razonar y hasta probar en un PC sin tener
//  la placa delante. Todo el hardware vive en pantalla.c y entrada.c.
//
//  DEL BREAKOUT AL TETRIS: se hereda la arquitectura, no la fisica. Sigue
//  habiendo un CAMPO (antes de ladrillos, ahora una rejilla), una PIEZA que
//  se mueve con el joystick igual que la paleta, y la misma maquina de
//  estados (menu / cuenta atras / jugando / pausa / perdiste / ganaste) con
//  eventos como banderas que decide sonar quien llama.
//
//  PIEZAS: cada tetromino y cada una de sus 4 rotaciones se guarda como un
//  entero de 16 bits: 4 filas de 4 bits, un bit por celda de una caja 4x4.
//  Es la misma idea que los ladrillos del Breakout (una rejilla de 1 y 0)
//  pero empaquetada en un numero en vez de en una matriz.
// ============================================================================
#ifndef JUEGO_H
#define JUEGO_H

#include <stdint.h>

// --- Campo ---
#define CAMPO_COLUMNAS      10
#define CAMPO_FILAS         18
#define CELDA_PX             3      // lado de cada celda, en pixeles

// --- Piezas ---
#define PIEZA_TIPOS           7     // I, O, T, S, Z, J, L
#define PIEZA_ROTACIONES      4
#define PIEZA_CAJA             4    // cada pieza vive en una caja de 4x4

// --- Progreso ---
#define LINEAS_POR_NIVEL     10
#define NIVEL_MAXIMO          10    // llegar aqui es GANAR la partida

// --- Mando: DAS (delayed auto shift) para mover la pieza a los lados ---
#define ZONA_MUERTA          300    // el joystick nunca reposa exacto en el centro
#define DAS_INICIAL           10    // frames antes de que empiece a repetir
#define DAS_REPETICION         4    // frames entre repeticiones mientras se mantiene

// --- Caida ---
#define GRAVEDAD_BASE         20    // frames por descenso en el nivel 1
#define GRAVEDAD_PASO          2    // frames menos por cada nivel
#define GRAVEDAD_MINIMA        4    // no se acelera mas alla de esto
#define CAIDA_RAPIDA            2   // frames por descenso con el joystick hacia abajo

// Cuenta atras del principio. Va de menos a mas: 1, 2, 3 y arranca.
#define CUENTA_PRIMERO      1
#define CUENTA_ULTIMO       3

// Estados por los que pasa la partida.
typedef enum {
    JUEGO_MENU,        // pantalla de titulo, esperando el boton
    JUEGO_CUENTA,      // 1, 2, 3 antes de soltar la primera pieza
    JUEGO_JUGANDO,     // partida en curso
    JUEGO_PAUSADO,     // partida congelada, se reanuda con el boton
    JUEGO_PERDIDO,     // no cupo una pieza nueva: la torre llego arriba
    JUEGO_GANADO       // se alcanzo NIVEL_MAXIMO
} EstadoJuego;

// Lo que ha ocurrido en el ultimo paso. Son BANDERAS que se combinan con OR.
// Se consultan con &:
//
//     if (evento & EVENTO_GIRO) ...
//
// El juego solo dice QUE paso. Quien decide si eso hace ruido, congela la
// imagen o no hace nada es main: aqui no hay ni buzzer ni pantalla.
typedef enum {
    EVENTO_NADA    = 0,
    EVENTO_GIRO    = 1 << 0,   // la pieza roto
    EVENTO_ASIENTO = 1 << 1,   // la pieza toco fondo y se fijo en el campo
    EVENTO_LINEA   = 1 << 2    // una o mas lineas se completaron y desaparecieron
} EventoJuego;

// Todo el estado de la partida en una sola estructura: no hay variables
// globales sueltas y se ve de un vistazo que compone el juego. Hasta el
// "recuerdo" del joystick para el DAS y el giro vive aqui, no en estaticas
// escondidas dentro de juego.c: asi la partida entera es una foto fija.
typedef struct {
    uint8_t     campo[CAMPO_FILAS][CAMPO_COLUMNAS];  // 0 vacio, 1 ocupado

    int         pieza_tipo;         // 0..PIEZA_TIPOS-1
    int         pieza_rotacion;     // 0..3
    int         pieza_fila;         // esquina superior izq. de su caja 4x4
    int         pieza_columna;
    int         siguiente_tipo;     // para la vista previa de "SIGUIENTE"

    int         puntos;
    int         lineas;             // lineas totales eliminadas
    int         nivel;

    int         caida_contador;     // frames desde el ultimo descenso
    int         das_direccion;      // -1, 0, 1: lado que se pulsaba el frame anterior
    int         das_contador;       // frames que lleva ese lado mantenido
    int         arriba_anterior;    // para detectar el FLANCO de "girar"

    int         cuenta;             // numero visible en JUEGO_CUENTA
    EstadoJuego estado;
} Juego;

// Deja el juego listo en la pantalla de menu.
void juego_iniciar(Juego *j);

// Arranca una partida nueva: marcador a cero, campo vacio, primera pieza.
void juego_nueva_partida(Juego *j);

// Trae la pieza "siguiente" a juego y sortea otra para la vista previa. Si
// no cabe donde nace, la torre llego arriba: JUEGO_PERDIDO. La llama tanto
// juego_nueva_partida() como main, tras la pausa breve de EVENTO_LINEA.
void juego_siguiente_pieza(Juego *j);

// Pasa al siguiente numero de la cuenta atras. Al pasarse del ultimo, empieza
// la partida. Cuanto dura cada numero lo decide main: medir tiempo es
// hardware, y aqui no hay hardware.
void juego_avanzar_cuenta(Juego *j);

// Congela o reanuda la partida. En cualquier otro estado no hace nada, asi
// que main puede llamarla sin comprobar antes en que pantalla estamos.
void juego_alternar_pausa(Juego *j);

// Avanza un frame. 'eje_x' mueve la pieza a los lados (negativo = izquierda).
// 'eje_y' negativo gira la pieza (flanco, una vez por empuje) y positivo
// acelera la caida mientras se mantiene. Devuelve el evento ocurrido para
// que quien llama decida si pausa o hace ruido.
EventoJuego juego_actualizar(Juego *j, int eje_x, int eje_y);

// Consulta si la celda (fila, columna) de la caja 4x4 de una pieza, en una
// rotacion dada, esta ocupada. La usa render.c para dibujar tanto la pieza
// activa como la vista previa de "siguiente", sin duplicar las formas.
int juego_pieza_celda(int tipo, int rotacion, int fila, int columna);

#endif // JUEGO_H
