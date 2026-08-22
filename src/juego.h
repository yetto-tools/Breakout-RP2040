// ============================================================================
//  juego.h - Las REGLAS de este Space Invaders / Galaga simplificado. Nace
//  del Breakout de este mismo repositorio: la formacion de invasores ocupa el
//  lugar de los ladrillos (misma idea de cuadricula que se va vaciando a
//  disparos) y la nave del jugador es la paleta, ahora disparando hacia
//  arriba en vez de rebotando una pelota.
//
//  Como en el Breakout original, este modulo no incluye ni una sola cabecera
//  del Pico SDK: no sabe que existe un OLED, ni un joystick, ni el RP2040.
//  Solo recibe numeros y actualiza el estado. Todo el hardware vive en
//  pantalla.c y entrada.c.
//
//  SIN PAUSA A PROPOSITO: el joystick solo trae un pulsador fisico (ver
//  configuracion.h) y aqui hace falta entero para disparar. Meter una pausa
//  habria significado distinguir pulsacion corta de mantenida, mas estado
//  para poco beneficio en un arcade de partida corta. Se prefirio dejarlo
//  simple: un toque siempre dispara (o empieza partida, fuera de juego).
// ============================================================================
#ifndef JUEGO_H
#define JUEGO_H

#include <stdint.h>
#include <stdbool.h>

// --- Formacion de invasores ---
// Reutiliza la misma idea que los ladrillos del Breakout: una cuadricula con
// una celda por invasor, 1 = vivo. La formacion entera se desplaza en bloque
// (formacion_x, formacion_y) y las celdas solo guardan si el invasor de esa
// columna/fila sigue en pie; su posicion en pantalla siempre sale de sumar la
// celda al desplazamiento de la formacion.
#define INVASOR_COLUMNAS     8
#define INVASOR_FILAS        4
#define INVASOR_ANCHO        13     // se dibujan 12 px + 1 de separacion
#define INVASOR_ALTO         5
#define INVASOR_SEP_Y        3      // hueco vertical entre filas
#define INVASORES_TOTAL      (INVASOR_COLUMNAS * INVASOR_FILAS)
#define FORMACION_Y_INICIAL  11     // justo debajo de la barra del marcador
#define FORMACION_ANCHO_PX   (INVASOR_COLUMNAS * INVASOR_ANCHO)
#define FORMACION_PASO       2      // pixeles por paso horizontal
#define FORMACION_DESCENSO   4      // pixeles que baja al rebotar en un borde

// Cuanto se acelera la formacion segun van cayendo invasores: menos quedan,
// menos frames se esperan entre pasos. Es el efecto clasico del original.
#define FORMACION_INTERVALO_MAX   18   // frames por paso con la formacion completa
#define FORMACION_INTERVALO_MIN    3   // frames por paso con un solo invasor

// Si la formacion baja hasta esta fila, se acabo la partida: han invadido.
#define FORMACION_Y_LIMITE    52

// --- Nave del jugador ---
#define JUGADOR_ANCHO         9
#define JUGADOR_ALTO          3
#define JUGADOR_Y            59
#define JUGADOR_VELOCIDAD     3      // pixeles por frame al fondo del recorrido

// --- Disparos ---
// Un unico disparo del jugador a la vez, como en el arcade original: no se
// puede volver a apretar el gatillo hasta que el anterior sale de pantalla o
// impacta. Los invasores tienen su propio cupo, mas generoso, para que la
// pantalla no se quede callada mientras la formacion es grande.
#define BALA_ANCHO             1
#define BALA_ALTO              3
#define BALA_JUGADOR_VELOCIDAD 3
#define BALA_ENEMIGO_VELOCIDAD 2
#define BALAS_ENEMIGO_MAX      3
#define FORMACION_DISPARO_PROB_1000  4  // probabilidad por frame de que dispare la formacion

// --- Ataque en picada (el guino a Galaga) ---
// Solo un invasor atacante a la vez: se desprende de la formacion, traza una
// curva en "S" bajando hacia el jugador y, si no lo alcanza ni le disparan,
// reaparece en su sitio de la formacion al salir por abajo. Mientras esta
// fuera se dibuja en su posicion libre en vez de en la cuadricula.
// Los tiempos de espera se cuentan en FRAMES, no en milisegundos: igual que
// el resto del modulo, no sabe cuanto dura un frame (eso es cosa de main).
// A los ~28 ms/frame de este proyecto son, aproximadamente, 2.5 s y 6 s.
#define ATACANTE_VELOCIDAD_Y      2
#define ATACANTE_VELOCIDAD_X      2
#define ATACANTE_TRAMO_FRAMES     16   // frames antes de invertir el eje X (la "S")
#define ATACANTE_ESPERA_MIN_FRAMES   90
#define ATACANTE_ESPERA_MAX_FRAMES  215
#define ATACANTE_DISPARO_PROB_1000  6  // probabilidad por frame, en milesimas

#define VIDAS_INICIALES        3
#define PUNTOS_POR_INVASOR    10
#define PUNTOS_POR_ATACANTE   30

// Cuenta atras del principio. Va de menos a mas: 1, 2, 3 y arranca.
#define CUENTA_PRIMERO      1
#define CUENTA_ULTIMO       3

// Estados por los que pasa la partida.
typedef enum {
    JUEGO_MENU,        // pantalla de titulo, esperando el boton
    JUEGO_CUENTA,      // 1, 2, 3 antes de que se mueva la formacion
    JUEGO_JUGANDO,     // partida en curso
    JUEGO_PERDIDO,     // la formacion invadio, o se acabaron las vidas
    JUEGO_GANADO       // no quedan invasores
} EstadoJuego;

// Lo que ha ocurrido en el ultimo paso. Son BANDERAS que se combinan con OR:
// en un mismo frame pueden pasar varias cosas (el disparo del jugador
// destruye un invasor justo cuando la formacion rebota en un borde).
// El juego solo dice QUE paso; quien decide si eso hace ruido lo elige main.
typedef enum {
    EVENTO_NADA          = 0,
    EVENTO_DISPARO       = 1 << 0,   // el jugador acaba de disparar
    EVENTO_INVASOR       = 1 << 1,   // invasor de la formacion destruido
    EVENTO_ATACANTE      = 1 << 2,   // invasor atacante destruido (bonus)
    EVENTO_MURO          = 1 << 3,   // la formacion rebota en un borde
    EVENTO_VIDA_PERDIDA  = 1 << 4    // el jugador ha sido alcanzado
} EventoJuego;

typedef struct {
    int  x, y;     // esquina superior izquierda, en pixeles
    bool activa;
} Bala;

// Todo el estado de la partida en una sola estructura: no hay variables
// globales sueltas y se ve de un vistazo que compone el juego.
typedef struct {
    uint8_t     invasores[INVASOR_FILAS][INVASOR_COLUMNAS];  // 1 = vivo
    int         formacion_x, formacion_y;
    int         formacion_dir;           // +1 derecha, -1 izquierda
    int         formacion_contador;      // frames hasta el siguiente paso
    int         formacion_intervalo;     // se recalcula segun 'restantes'
    int         restantes;               // invasores vivos en la formacion

    int         jugador_x;
    Bala        bala_jugador;
    Bala        balas_enemigo[BALAS_ENEMIGO_MAX];

    bool        atacante_activo;
    int         atacante_fila, atacante_col;   // hueco que deja en la formacion
    int         atacante_x, atacante_y;        // posicion libre mientras ataca
    int         atacante_fase;                 // frames transcurridos del picado
    int         atacante_dir_x;                // sentido del tramo en curso
    int         atacante_espera;               // frames hasta el proximo intento

    int         puntos;
    int         vidas;
    int         cuenta;                  // numero visible en JUEGO_CUENTA
    EstadoJuego estado;
} Juego;

// Deja el juego listo en la pantalla de menu.
void juego_iniciar(Juego *j);

// Arranca una partida nueva: marcador a cero, vidas llenas, formacion puesta.
void juego_nueva_partida(Juego *j);

// Pasa al siguiente numero de la cuenta atras. Al pasarse del ultimo, empieza
// la partida. Cuanto dura cada numero lo decide main: medir tiempo es
// hardware, y aqui no hay hardware.
void juego_avanzar_cuenta(Juego *j);

// Avanza un frame. 'eje_x' es la lectura del joystick (-2048..2047) y
// 'disparo' es el flanco de pulsacion del boton. Devuelve el evento ocurrido
// para que quien llama decida que sonido hacer.
EventoJuego juego_actualizar(Juego *j, int eje_x, bool disparo);

#endif // JUEGO_H
