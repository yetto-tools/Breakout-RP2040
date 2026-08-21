// ============================================================================
//  juego.h - Las REGLAS del Snake. Este modulo es el corazon del proyecto
//  y no incluye ni una sola cabecera del Pico SDK: no sabe que existe un OLED,
//  ni un joystick, ni el RP2040. Solo recibe numeros y actualiza el estado.
//
//  Eso significa que se puede leer, razonar y hasta probar en un PC sin tener
//  la placa delante. Todo el hardware vive en pantalla.c y entrada.c.
//
//  LA REJILLA: a diferencia del Breakout, aqui no hay subpixeles ni angulos.
//  La serpiente se mueve de celda en celda sobre una rejilla de 32 x 13, y
//  cada celda son 4 x 4 pixeles del panel. Trabajar en celdas y no en pixeles
//  hace que las colisiones sean comparaciones de enteros exactas: o dos celdas
//  son la misma o no lo son, sin margenes ni redondeos.
// ============================================================================
#ifndef JUEGO_H
#define JUEGO_H

#include <stdint.h>
#include <stdbool.h>

// --- La rejilla ---
// El panel son 128 x 64. La franja de arriba (0..8) es del marcador, asi que
// el tablero empieza en y=10 y ocupa 13 filas de 4 px: 10..61.
#define CELDA           4       // lado de una celda, en pixeles
#define REJILLA_X0      0       // primera columna, en pixeles
#define REJILLA_Y0      10      // primera fila, en pixeles
#define COLUMNAS        32      // 32 * 4 = 128 px de ancho
#define FILAS           13      // 13 * 4 = 52 px de alto
#define CELDAS_TOTAL    (COLUMNAS * FILAS)

// --- Ritmo ---
// La serpiente no avanza cada frame: eso serian 35 celdas por segundo y no
// habria quien lo jugara. Avanza cada N frames, y N baja segun creces.
#define PASOS_INICIAL   6       // 6 frames * 28 ms = ~168 ms por celda
#define PASOS_MINIMO    2       // el techo de velocidad: ~56 ms por celda
#define COMIDAS_POR_NIVEL 4     // cada 4 comidas se acelera un frame

#define LARGO_INICIAL   3
#define VIDAS_INICIALES 3
#define PUNTOS_POR_COMIDA 10

// Cuanto hay que mover el joystick para que cuente como un giro. El mando
// descansa cerca del centro y siempre tiembla un poco.
#define ZONA_MUERTA     700

// Cuenta atras del principio. Va de menos a mas: 1, 2, 3 y arranca.
#define CUENTA_PRIMERO  1
#define CUENTA_ULTIMO   3

// Estados por los que pasa la partida.
typedef enum {
    JUEGO_MENU,        // pantalla de titulo, esperando el boton
    JUEGO_CUENTA,      // 1, 2, 3 antes de que la serpiente eche a andar
    JUEGO_JUGANDO,     // partida en curso
    JUEGO_PAUSADO,     // partida congelada, se reanuda con el boton
    JUEGO_PERDIDO,     // se acabaron las vidas
    JUEGO_GANADO       // la serpiente llena el tablero
} EstadoJuego;

// Hacia donde mira la serpiente. El orden importa: DIRECCION_OPUESTA() se
// apoya en que cada par contrario esta separado por 2.
typedef enum {
    DIR_ARRIBA = 0,
    DIR_DERECHA,
    DIR_ABAJO,
    DIR_IZQUIERDA
} Direccion;

#define DIRECCION_OPUESTA(d)   (((d) + 2) % 4)

// Lo que ha ocurrido en el ultimo paso. Son BANDERAS que se combinan con OR,
// porque en un mismo frame pueden pasar varias cosas. Se consultan con &:
//
//     if (evento & EVENTO_COMIDA) ...
//
// El juego solo dice QUE paso. Quien decide si eso hace ruido, congela la
// imagen o no hace nada es main: aqui no hay ni buzzer ni pantalla.
typedef enum {
    EVENTO_NADA         = 0,
    EVENTO_GIRO         = 1 << 0,   // la serpiente ha cambiado de rumbo
    EVENTO_COMIDA       = 1 << 1,   // se ha comido una pieza
    EVENTO_ACELERA      = 1 << 2,   // se ha subido un escalon de velocidad
    EVENTO_VIDA_PERDIDA = 1 << 3    // choque contra el muro o contra si misma
} EventoJuego;

// Una casilla del tablero. En bytes, porque el estado entero se COPIA de un
// nucleo al otro en cada frame (ver pintor.h) y aqui el tamano si se nota.
typedef struct {
    uint8_t c, f;      // columna y fila
} Celda;

// Todo el estado de la partida en una sola estructura: no hay variables
// globales sueltas y se ve de un vistazo que compone el juego.
//
// El cuerpo es un ANILLO, no una lista que se desplaza: avanzar seria mover
// cientos de celdas una posicion cada frame. En vez de eso se mueve el indice
// de la cabeza y se olvida la cola, que es trabajo constante por frame sin
// importar lo larga que sea la serpiente.
typedef struct {
    Celda       cuerpo[CELDAS_TOTAL];
    int         cabeza;                  // indice del anillo donde esta la cabeza
    int         largo;                   // celdas ocupadas ahora mismo
    Direccion   direccion;               // hacia donde avanza
    Direccion   pedida;                  // giro pedido, se aplica al avanzar
    Celda       comida;
    int         pasos;                   // frames entre avance y avance
    int         espera;                  // frames que faltan para el proximo
    int         comidas;                 // para saber cuando acelerar
    int         puntos;
    int         vidas;
    int         cuenta;                  // numero visible en JUEGO_CUENTA
    EstadoJuego estado;
} Juego;

// Deja el juego listo en la pantalla de menu.
void juego_iniciar(Juego *j);

// Arranca una partida nueva: marcador a cero, vidas llenas, serpiente corta.
void juego_nueva_partida(Juego *j);

// Vuelve a poner la serpiente en el centro tras perder una vida. Si no
// quedaban vidas, pasa a JUEGO_PERDIDO.
void juego_reaparecer(Juego *j);

// Pasa al siguiente numero de la cuenta atras. Al pasarse del ultimo, empieza
// la partida. Cuanto dura cada numero lo decide main: medir tiempo es
// hardware, y aqui no hay hardware.
void juego_avanzar_cuenta(Juego *j);

// Congela o reanuda la partida. En cualquier otro estado no hace nada, asi
// que main puede llamarla sin comprobar antes en que pantalla estamos.
void juego_alternar_pausa(Juego *j);

// Avanza un frame. 'eje_x' y 'eje_y' son las lecturas del joystick
// (-2048..2047). Devuelve el evento ocurrido.
EventoJuego juego_actualizar(Juego *j, int eje_x, int eje_y);

// Consultas que necesita el render para dibujar sin conocer el anillo.
Celda juego_segmento(const Juego *j, int i);   // i = 0 es la cabeza
bool  juego_hay_cuerpo(const Juego *j, int c, int f);

#endif // JUEGO_H
