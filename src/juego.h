// ============================================================================
//  juego.h - Las REGLAS de este Asteroids simplificado. Nace del Breakout de
//  este mismo repositorio: la nave conserva la idea de "un eje mueve, un
//  boton dispara" pero ahora usa los DOS ejes del joystick (uno gira, el
//  otro empuja) porque la nave tiene inercia real, no un carril fijo.
//
//  Como en el resto de la familia (Breakout, Invaders), este modulo no
//  incluye ni una sola cabecera del Pico SDK: no sabe que existe un OLED, ni
//  un joystick, ni el RP2040. Solo recibe numeros y actualiza el estado. Se
//  puede leer, razonar y hasta probar en un PC sin tener la placa delante.
//  El aspecto (los sprites) vive en render.c + sprites.h, no aqui.
//
//  SUBPIXELES: posiciones y velocidades se guardan multiplicadas por 8 (1
//  unidad = 1/8 de pixel), igual que la pelota del Breakout: con enteros no
//  hay decimales, y sin esta escala la nave solo podria acelerar a saltos
//  bastos. Para dibujar se divide entre 8.
//
//  ANGULO FINO: la nave gira en 32 pasos (11.25 grados cada uno), no en los
//  8 que tiene el sprite. La fisica (hacia donde empuja) usa el angulo fino;
//  el dibujo solo redondea a la sprite mas cercana con angulo >> 2. Asi el
//  vuelo se siente continuo aunque el arte sea de 8 direcciones.
//
//  SIN PAUSA, por lo mismo que en Invaders: un solo boton fisico y aqui hace
//  falta entero para disparar.
// ============================================================================
#ifndef JUEGO_H
#define JUEGO_H

#include <stdint.h>
#include <stdbool.h>

#define SUBPIXEL   8

// --- Angulo ---
#define ANGULO_PASOS        32     // 360 / 32 = 11.25 grados por paso
#define ANGULO_SPRITE_DIV    4     // angulo_fino >> 2 = indice 0..7 en SPRITES_NAVE

// --- Nave ---
#define NAVE_RADIO            4     // para colisiones: el sprite es 8x8
#define NAVE_ACELERACION      3     // subpixeles/frame^2 al empujar
#define NAVE_FRICCION_1024   12     // freno suave por frame, en /1024 (no es fisica real,
                                     // ayuda a que la nave no derive sin control eternamente)
#define NAVE_VELOCIDAD_MAX  (5 * SUBPIXEL)
#define NAVE_GIRO_ZONA_MUERTA  300  // el joystick nunca reposa exacto en el centro
#define NAVE_GIRO_PASO_MAX       3  // pasos de ANGULO_PASOS por frame a maxima inclinacion
#define NAVE_INVULNERABLE_FRAMES  40  // tras respawn, no choca con nada

// --- Disparo del jugador ---
#define BALA_JUGADOR_MAX        4
#define BALA_JUGADOR_RADIO      1
#define BALA_JUGADOR_VELOCIDAD (6 * SUBPIXEL)
#define BALA_JUGADOR_VIDA_FRAMES  26   // se apaga sola, como en el arcade
#define DISPARO_COOLDOWN_FRAMES    6   // frames minimos entre disparos

// --- Asteroides ---
typedef enum { ASTEROIDE_GRANDE, ASTEROIDE_MEDIANO, ASTEROIDE_PEQUENO } TamanoAsteroide;

#define ASTEROIDES_MAX          18   // 4 grandes iniciales + sus divisiones en vuelo, con margen
#define ASTEROIDES_INICIALES     4
#define ASTEROIDE_HIJOS          2   // en cuantos se parte uno al ser destruido

// Radios de colision, la mitad del lado del sprite (ver sprites.h).
#define ASTEROIDE_RADIO_GRANDE    8
#define ASTEROIDE_RADIO_MEDIANO   5
#define ASTEROIDE_RADIO_PEQUENO   3

#define ASTEROIDE_VELOCIDAD_MIN     (1 * SUBPIXEL / 2)
#define ASTEROIDE_VELOCIDAD_MAX     (2 * SUBPIXEL)

#define VIDAS_INICIALES        3
#define PUNTOS_ASTEROIDE_GRANDE   20
#define PUNTOS_ASTEROIDE_MEDIANO  50
#define PUNTOS_ASTEROIDE_PEQUENO 100

// Cuenta atras del principio. Va de menos a mas: 1, 2, 3 y arranca.
#define CUENTA_PRIMERO      1
#define CUENTA_ULTIMO       3

// Estados por los que pasa la partida.
typedef enum {
    JUEGO_MENU,        // pantalla de titulo, esperando el boton
    JUEGO_CUENTA,      // 1, 2, 3 antes de que la nave pueda moverse
    JUEGO_JUGANDO,     // partida en curso
    JUEGO_PERDIDO,     // se acabaron las vidas
    JUEGO_GANADO       // no quedan asteroides
} EstadoJuego;

// Lo que ha ocurrido en el ultimo paso. Son BANDERAS que se combinan con OR:
// en un mismo frame pueden pasar varias cosas (el jugador dispara justo
// cuando un asteroide revienta). El juego solo dice QUE paso; quien decide
// si eso hace ruido lo elige main.
typedef enum {
    EVENTO_NADA          = 0,
    EVENTO_DISPARO       = 1 << 0,   // el jugador acaba de disparar
    EVENTO_ASTEROIDE     = 1 << 1,   // un asteroide (de cualquier tamano) reventó
    EVENTO_VIDA_PERDIDA  = 1 << 2    // la nave choco con un asteroide
} EventoJuego;

typedef struct {
    bool activa;
    int  x, y;       // subpixeles
} BalaJugador;

typedef struct {
    bool activo;
    int  x, y;               // subpixeles, con envoltura en los bordes
    int  vx, vy;              // subpixeles/frame
    TamanoAsteroide tamano;
} Asteroide;

// Todo el estado de la partida en una sola estructura: no hay variables
// globales sueltas y se ve de un vistazo que compone el juego.
typedef struct {
    int  nave_x, nave_y;       // subpixeles, con envoltura en los bordes
    int  nave_vx, nave_vy;     // subpixeles/frame
    int  nave_angulo;          // 0..ANGULO_PASOS-1
    int  nave_invulnerable;    // frames restantes de invulnerabilidad
    bool nave_empujando;       // para dibujar la llama del propulsor

    BalaJugador balas[BALA_JUGADOR_MAX];
    int  balas_vida[BALA_JUGADOR_MAX];  // frames restantes de cada bala activa
    int  disparo_cooldown;

    Asteroide asteroides[ASTEROIDES_MAX];
    int  restantes;             // asteroides vivos

    int  puntos;
    int  vidas;
    int  cuenta;                // numero visible en JUEGO_CUENTA
    EstadoJuego estado;
} Juego;

// Deja el juego listo en la pantalla de menu.
void juego_iniciar(Juego *j);

// Arranca una partida nueva: marcador a cero, vidas llenas, campo de
// asteroides puesto.
void juego_nueva_partida(Juego *j);

// Pasa al siguiente numero de la cuenta atras. Al pasarse del ultimo, empieza
// la partida. Cuanto dura cada numero lo decide main: medir tiempo es
// hardware, y aqui no hay hardware.
void juego_avanzar_cuenta(Juego *j);

// Avanza un frame. 'eje_giro' inclina la nave (-2048..2047, negativo gira a
// un lado), 'eje_empuje' aplica propulsion cuando se pasa de la zona muerta
// hacia el lado positivo, y 'disparo' es el flanco de pulsacion del boton.
// Devuelve el evento ocurrido para que quien llama decida que sonido hacer.
EventoJuego juego_actualizar(Juego *j, int eje_giro, int eje_empuje, bool disparo);

#endif // JUEGO_H
