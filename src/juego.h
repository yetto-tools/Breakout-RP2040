// ============================================================================
//  juego.h - Las REGLAS del Breakout. Este modulo es el corazon del proyecto
//  y no incluye ni una sola cabecera del Pico SDK: no sabe que existe un OLED,
//  ni un joystick, ni el RP2040. Solo recibe numeros y actualiza el estado.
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

// --- Ladrillos ---
// Constantes recalculadas para el panel TFT 240x280 (antes eran para el
// OLED 128x64): 10 columnas x 24 px llenan el ancho exacto, y con 6 filas
// se aprovecha el alto de sobra sin invadir la zona de la paleta.
#define LADRILLO_COLUMNAS   9
#define LADRILLO_FILAS      6
#define LADRILLO_ANCHO      24      // se dibujan 22 px + 2 de separacion
#define LADRILLO_ALTO       14
#define LADRILLO_Y          40      // fuera de las esquinas curvas superiores
#define LADRILLO_SEPARACION 4       // hueco vertical entre filas
#define LADRILLOS_TOTAL     (LADRILLO_COLUMNAS * LADRILLO_FILAS)

// --- Paleta y pelota ---
#define PALETA_ANCHO        56
#define PALETA_ANCHO_POWERUP 80
#define PALETA_ANCHO_CORTA  36
#define PALETA_ALTO         10
#define PALETA_Y            250
#define PELOTA_TAM          8       // coincide con SPRITE_PELOTA_LADO

// --- Power-ups ---
#define POWERUP_TAM         12
#define POWERUP_CAIDA       2       // pixeles por frame
#define POWERUP_PROBABILIDAD 5      // 1 de cada 5 ladrillos
#define VIDAS_MAXIMAS       5

// --- Campo ---
#define MURO_SUPERIOR       30      // justo debajo de la barra del marcador
#define VELOCIDAD           32      // 32 subpixeles = 4 pixeles por frame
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

typedef enum {
    POWERUP_NINGUNO,
    POWERUP_PALETA,
    POWERUP_LENTO,
    POWERUP_VIDA,
    POWERUP_MULTIBOLA,
    POWERUP_PALETA_CORTA,
    POWERUP_RAPIDO
} TipoPowerup;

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
    EVENTO_VIDA_PERDIDA = 1 << 3,   // la pelota se escapo por abajo
    EVENTO_POWERUP      = 1 << 4,   // la paleta recogio una mejora
    EVENTO_POWERUP_MALO = 1 << 5    // la paleta recogio una penalizacion
} EventoJuego;

// Todo el estado de la partida en una sola estructura: no hay variables
// globales sueltas y se ve de un vistazo que compone el juego.
typedef struct {
    uint8_t     ladrillos[LADRILLO_FILAS][LADRILLO_COLUMNAS];  // 1 = vivo
    int         paleta_x;
    int         paleta_ancho;
    int         pelota_x, pelota_y;      // en subpixeles (pixel * 8)
    int         velocidad_x, velocidad_y;
    int         pelota2_x, pelota2_y;
    int         velocidad2_x, velocidad2_y;
    int         pelota2_activa;
    int         puntos;
    int         vidas;
    int         restantes;               // ladrillos vivos
    int         cuenta;                  // numero visible en JUEGO_CUENTA
    TipoPowerup powerup_tipo;
    int         powerup_x, powerup_y;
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
