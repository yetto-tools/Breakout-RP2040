#ifndef PACMAN_H
#define PACMAN_H

#include <stdint.h>

#define PAC_COLUMNAS       15
#define PAC_FILAS          17
#define PAC_CELDA          13
#define PAC_ORIGEN_X       22
#define PAC_ORIGEN_Y       36
#define PAC_FANTASMAS      4
#define PAC_VIDAS_INICIALES 3
#define PAC_HUD_ALTO       32

typedef enum {
    PAC_DIR_NINGUNA,
    PAC_DIR_IZQUIERDA,
    PAC_DIR_DERECHA,
    PAC_DIR_ARRIBA,
    PAC_DIR_ABAJO
} DireccionPac;

typedef enum {
    PAC_MENU,
    PAC_JUGANDO,
    PAC_PAUSADO,
    PAC_GANADO,
    PAC_PERDIDO
} EstadoPac;

typedef enum {
    PAC_EVENTO_NADA       = 0,
    PAC_EVENTO_PUNTO      = 1 << 0,
    PAC_EVENTO_PODER      = 1 << 1,
    PAC_EVENTO_FANTASMA   = 1 << 2,
    PAC_EVENTO_VIDA       = 1 << 3,
    PAC_EVENTO_GANAR      = 1 << 4
} EventoPac;

typedef struct {
    int x, y;                 // posicion Q8
    DireccionPac direccion;
    DireccionPac pedida;
} Pacman;

typedef struct {
    int x, y;
    int inicio_col, inicio_fila;
    DireccionPac direccion;
} Fantasma;

typedef struct {
    char mapa[PAC_FILAS][PAC_COLUMNAS];
    Pacman pacman;
    Fantasma fantasmas[PAC_FANTASMAS];
    int puntos;
    int vidas;
    int pellets;
    int poder_frames;
    int invulnerable;
    uint32_t tick;
    EstadoPac estado;
} JuegoPac;

void pacman_iniciar(JuegoPac *j);
void pacman_nueva_partida(JuegoPac *j);
void pacman_alternar_pausa(JuegoPac *j);
EventoPac pacman_actualizar(JuegoPac *j, int eje_horizontal, int eje_vertical);

#endif
