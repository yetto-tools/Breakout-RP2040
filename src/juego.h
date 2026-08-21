// ============================================================================
//  juego.h - Las REGLAS del Pong. Este modulo es el corazon del proyecto
//  y no incluye ni una sola cabecera del Pico SDK: no sabe que existe un OLED,
//  ni un joystick, ni el RP2040. Solo recibe numeros y actualiza el estado.
//
//  Eso significa que se puede leer, razonar y hasta probar en un PC sin tener
//  la placa delante. Todo el hardware vive en pantalla.c y entrada.c.
//
//  DEL BREAKOUT AL PONG: el campo se puso de pie. La paleta del jugador
//  sigue exactamente donde estaba (abajo, moviendose en horizontal con el
//  joystick), y se le añadio una gemela arriba controlada por una IA. Los
//  ladrillos desaparecen: el techo y el suelo, que antes eran muro y "fin de
//  vida", ahora son la porteria de cada lado. Quien deja pasar la pelota
//  por su lado le da el tanto al otro.
//
//  SUBPIXELES: la pelota se guarda multiplicada por 8 (1 unidad = 1/8 de
//  pixel). Con enteros no hay decimales, y sin esta escala la pelota solo
//  podria moverse en angulos muy toscos. Para dibujar se divide entre 8.
// ============================================================================
#ifndef JUEGO_H
#define JUEGO_H

#include <stdint.h>

// --- Paletas y pelota ---
#define PALETA_ANCHO        20
#define PALETA_ALTO         3
#define PALETA_Y             61      // paleta del jugador, abajo
#define PALETA_IA_Y           9      // paleta de la IA, justo bajo el marcador
#define PELOTA_TAM            2

// --- Campo ---
#define VELOCIDAD           16      // 16 subpixeles = 2 pixeles por frame
#define PUNTOS_PARA_GANAR    5

// Cuenta atras del principio. Va de menos a mas: 1, 2, 3 y arranca.
// Para hacerla al reves (3, 2, 1) basta con invertir estos dos numeros
// y cambiar el ++ por -- en juego_avanzar_cuenta().
#define CUENTA_PRIMERO      1
#define CUENTA_ULTIMO       3

// Estados por los que pasa la partida.
typedef enum {
    JUEGO_MENU,        // pantalla de titulo, esperando el boton
    JUEGO_CUENTA,      // 1, 2, 3 antes de soltar la pelota
    JUEGO_JUGANDO,     // partida en curso
    JUEGO_PAUSADO,     // partida congelada, se reanuda con el boton
    JUEGO_PERDIDO,     // la IA llego antes a PUNTOS_PARA_GANAR
    JUEGO_GANADO       // el jugador llego antes a PUNTOS_PARA_GANAR
} EstadoJuego;

// Lo que ha ocurrido en el ultimo paso. Son BANDERAS que se combinan con OR,
// porque en un mismo frame pueden pasar varias cosas (rebotar en una paleta
// y tocar una pared, por ejemplo). Se consultan con &:
//
//     if (evento & EVENTO_PALETA) ...
//
// El juego solo dice QUE paso. Quien decide si eso hace ruido, congela la
// imagen o no hace nada es main: aqui no hay ni buzzer ni pantalla.
typedef enum {
    EVENTO_NADA          = 0,
    EVENTO_MURO          = 1 << 0,   // rebote en pared lateral
    EVENTO_PALETA        = 1 << 1,   // rebote en una paleta (jugador o IA)
    EVENTO_PUNTO_JUGADOR = 1 << 2,   // la pelota paso de largo por arriba
    EVENTO_PUNTO_IA      = 1 << 3    // la pelota paso de largo por abajo
} EventoJuego;

// Todo el estado de la partida en una sola estructura: no hay variables
// globales sueltas y se ve de un vistazo que compone el juego.
typedef struct {
    int         paleta_x;                // paleta del jugador (abajo)
    int         paleta_ia_x;             // paleta de la IA (arriba)
    int         pelota_x, pelota_y;      // en subpixeles (pixel * 8)
    int         velocidad_x, velocidad_y;
    int         puntos;                  // tantos del jugador
    int         puntos_ia;               // tantos de la IA
    int         cuenta;                  // numero visible en JUEGO_CUENTA
    EstadoJuego estado;
} Juego;

// Deja el juego listo en la pantalla de menu.
void juego_iniciar(Juego *j);

// Arranca una partida nueva: marcador a cero, paletas centradas.
void juego_nueva_partida(Juego *j);

// Coloca la pelota en el centro del campo y la lanza en una direccion al azar.
void juego_sacar_pelota(Juego *j);

// Pasa al siguiente numero de la cuenta atras. Al pasarse del ultimo, empieza
// la partida. Cuanto dura cada numero lo decide main: medir tiempo es
// hardware, y aqui no hay hardware.
void juego_avanzar_cuenta(Juego *j);

// Congela o reanuda la partida. En cualquier otro estado no hace nada, asi
// que main puede llamarla sin comprobar antes en que pantalla estamos.
void juego_alternar_pausa(Juego *j);

// Avanza un frame. 'eje_x' es la lectura del joystick (-2048..2047) que
// mueve la paleta del jugador; la de la IA se mueve sola.
// Devuelve el evento ocurrido para que quien llama decida si pausa.
EventoJuego juego_actualizar(Juego *j, int eje_x);

#endif // JUEGO_H
