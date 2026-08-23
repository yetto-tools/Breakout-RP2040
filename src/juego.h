// ============================================================================
//  juego.h - Las REGLAS del Breakout. Este modulo es el corazon del proyecto
//  y no incluye ni una sola cabecera del Pico SDK: no sabe que existe un OLED,
//  ni un joystick, ni el RP2040. Solo recibe numeros y actualiza el estado.
//  (Si incluye configuracion.h, pero ese archivo tampoco toca el SDK: son
//  solo numeros de pines y de layout, se podrian copiar y pegar aqui mismo.)
//
//  Eso significa que se puede leer, razonar y hasta probar en un PC sin tener
//  la placa delante. Todo el hardware vive en pantalla.c y entrada.c.
//
//  SUBPIXELES: la pelota se guarda multiplicada por 8 (1 unidad = 1/8 de
//  pixel). Con enteros no hay decimales, y sin esta escala la pelota solo
//  podria moverse en angulos muy toscos. Para dibujar se divide entre 8.
// ============================================================================
#ifndef JUEGO_H
#define JUEGO_H

#include <stdint.h>
#include "configuracion.h"   // CAMPO_X/CAMPO_Y/CAMPO_ANCHO/CAMPO_ALTO: no es
                             // el SDK del Pico, son solo numeros de layout

// --- Ladrillos ---
// 10 columnas x LADRILLO_ANCHO llenan CAMPO_ANCHO exacto (ver
// configuracion.h): si MARGEN_JUEGO cambia, este numero cambia solo.
#define LADRILLO_COLUMNAS   10
#define LADRILLO_FILAS      6
#define LADRILLO_ANCHO      (CAMPO_ANCHO / LADRILLO_COLUMNAS)
#define LADRILLO_ALTO       14
#define LADRILLO_Y          (CAMPO_Y + 32)   // fila superior de ladrillos
#define LADRILLO_SEPARACION 4                // hueco vertical entre filas
#define LADRILLOS_TOTAL     (LADRILLO_COLUMNAS * LADRILLO_FILAS)

// --- Paleta y pelota ---
#define PALETA_ANCHO        56
#define PALETA_ALTO         10
// 12 px de colchon entre la paleta y el borde inferior del campo (igual que
// antes de que existiera el margen general).
#define PALETA_Y            (CAMPO_Y + CAMPO_ALTO - PALETA_ALTO - 12)
#define PELOTA_TAM          8       // coincide con SPRITE_PELOTA_LADO

// --- Campo ---
#define MURO_SUPERIOR       (CAMPO_Y + 22)   // justo debajo de la barra del marcador
// 16 subpixeles = 2 pixeles por TICK. Es la mitad que antes (32/4px) porque
// MS_TICK_JUEGO (Breakout-RP2040.c) ahora corre al doble de frecuencia
// (~60 Hz en vez de ~30 Hz): a la mitad de subpixeles/tick, la pelota se
// mueve a la MISMA velocidad real (px/segundo) pero con el doble de pasos
// intermedios, o sea, se ve mas fluida sin ser mas rapida ni mas dificil.
#define VELOCIDAD           16
#define VIDAS_INICIALES     3
#define PUNTOS_POR_LADRILLO 10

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
    JUEGO_PERDIDO,     // se acabaron las vidas
    JUEGO_GANADO       // no quedan ladrillos
} EstadoJuego;

// Lo que ha ocurrido en el ultimo paso. Son BANDERAS que se combinan con OR,
// porque en un mismo frame pueden pasar varias cosas (romper un ladrillo y
// tocar un muro, por ejemplo). Se consultan con &:
//
//     if (evento & EVENTO_LADRILLO) ...
//
// El juego solo dice QUE paso. Quien decide si eso hace ruido, congela la
// imagen o no hace nada es main: aqui no hay ni buzzer ni pantalla.
typedef enum {
    EVENTO_NADA         = 0,
    EVENTO_MURO         = 1 << 0,   // rebote en pared o techo
    EVENTO_LADRILLO     = 1 << 1,   // ladrillo roto
    EVENTO_PALETA       = 1 << 2,   // rebote en la paleta
    EVENTO_VIDA_PERDIDA = 1 << 3    // la pelota se escapo por abajo
} EventoJuego;

// Todo el estado de la partida en una sola estructura: no hay variables
// globales sueltas y se ve de un vistazo que compone el juego.
typedef struct {
    uint8_t     ladrillos[LADRILLO_FILAS][LADRILLO_COLUMNAS];  // 1 = vivo
    int         paleta_x;
    int         pelota_x, pelota_y;      // en subpixeles (pixel * 8)
    int         velocidad_x, velocidad_y;
    int         puntos;
    int         vidas;
    int         restantes;               // ladrillos vivos
    int         cuenta;                  // numero visible en JUEGO_CUENTA
    EstadoJuego estado;
} Juego;

// Deja el juego listo en la pantalla de menu.
void juego_iniciar(Juego *j);

// Arranca una partida nueva: marcador a cero, vidas llenas, ladrillos puestos.
void juego_nueva_partida(Juego *j);

// Coloca la pelota sobre la paleta y la lanza hacia arriba.
void juego_sacar_pelota(Juego *j);

// Pasa al siguiente numero de la cuenta atras. Al pasarse del ultimo, empieza
// la partida. Cuanto dura cada numero lo decide main: medir tiempo es
// hardware, y aqui no hay hardware.
void juego_avanzar_cuenta(Juego *j);

// Congela o reanuda la partida. En cualquier otro estado no hace nada, asi
// que main puede llamarla sin comprobar antes en que pantalla estamos.
void juego_alternar_pausa(Juego *j);

// Avanza un frame. 'eje_x' es la lectura del joystick (-2048..2047).
// Devuelve el evento ocurrido para que quien llama decida si pausa.
EventoJuego juego_actualizar(Juego *j, int eje_x);

#endif // JUEGO_H
