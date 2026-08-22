#ifndef ASTEROIDES_H
#define ASTEROIDES_H

#include <stdint.h>

#define AST_MAXIMOS       8
#define BALAS_MAXIMAS     7
#define AST_ANGULOS       32
#define AST_HUD_ALTO      30
#define AST_VIDAS         3

typedef enum {
    AST_MENU,
    AST_JUGANDO,
    AST_PERDIDO
} EstadoAsteroides;

typedef enum {
    AST_EVENTO_NADA       = 0,
    AST_EVENTO_DISPARO    = 1 << 0,
    AST_EVENTO_IMPACTO    = 1 << 1,
    AST_EVENTO_NAVE       = 1 << 2,
    AST_EVENTO_NIVEL      = 1 << 3
} EventoAsteroides;

typedef struct {
    int x, y;             // posicion Q8: pixeles * 256
    int vx, vy;           // velocidad Q8 por frame
    uint8_t angulo;       // 0..31
    uint8_t giro_tick;
    uint8_t impulsando;
    int invulnerable;
    int recarga;
} Nave;

typedef struct {
    int x, y;
    int vx, vy;
    uint8_t tamano;       // 3 grande, 2 mediano, 1 pequeno
    uint8_t forma;
    uint8_t activo;
} Asteroide;

typedef struct {
    int x, y;
    int vx, vy;
    uint8_t vida;
    uint8_t activa;
} Bala;

typedef struct {
    Nave nave;
    Asteroide asteroides[AST_MAXIMOS];
    Bala balas[BALAS_MAXIMAS];
    int puntos;
    int vidas;
    int nivel;
    EstadoAsteroides estado;
} JuegoAsteroides;

void asteroides_iniciar(JuegoAsteroides *j);
void asteroides_nueva_partida(JuegoAsteroides *j);
EventoAsteroides asteroides_actualizar(JuegoAsteroides *j, int eje_x,
                                        int eje_y, int disparar);
int asteroide_radio(uint8_t tamano);

#endif
