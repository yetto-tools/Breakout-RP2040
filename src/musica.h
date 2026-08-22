// ============================================================================
//  musica.h - Las notas y las melodias del juego. Son DATOS, no hardware:
//  este modulo no toca el buzzer ni incluye el Pico SDK, solo describe que
//  hay que tocar. Quien lo suena es main, pasandoselo a sonido.c.
//
//  Las frecuencias son las del temperamento igual con LA4 = 440 Hz. El numero
//  es la octava: DO5 suena el doble de agudo que DO4.
// ============================================================================
#ifndef MUSICA_H
#define MUSICA_H

#include "sonido.h"     // solo por el tipo Nota

// --- Frecuencias en Hz ---
#define SOL3  196
#define SI3   247
#define DO4   262
#define RE4   294
#define MI4   330
#define FA4   349
#define SOL4  392
#define LA4   440
#define SI4   494
#define DO5   523
#define RE5   587
#define MI5   659
#define FA5   698
#define SOL5  784
#define LA5   880
#define SI5   988
#define DO6  1047
#define MI6  1319

// --- Efectos cortos (frecuencia y duracion en ms) ---
// Duran poco a proposito: suenan mientras el juego sigue corriendo, asi que
// no deben taparse unos a otros ni notarse en la fluidez.
#define EFECTO_LADRILLO_HZ   LA5
#define EFECTO_LADRILLO_MS   30
#define EFECTO_PALETA_HZ     MI5
#define EFECTO_PALETA_MS     25
#define EFECTO_MURO_HZ       DO4
#define EFECTO_MURO_MS       20
#define EFECTO_POWERUP_HZ    DO6
#define EFECTO_POWERUP_MS    90
#define EFECTO_POWERUP_MALO_HZ SI3
#define EFECTO_POWERUP_MALO_MS 120

// --- Efectos de Asteroides ---
#define EFECTO_AST_DISPARO_HZ  SI5
#define EFECTO_AST_DISPARO_MS  18
#define EFECTO_AST_IMPACTO_HZ  MI4
#define EFECTO_AST_IMPACTO_MS  35
#define EFECTO_AST_NAVE_HZ     SOL3
#define EFECTO_AST_NAVE_MS     180
#define EFECTO_AST_NIVEL_HZ    DO6
#define EFECTO_AST_NIVEL_MS    160

// --- Efectos de Pac-Man ---
#define EFECTO_PAC_PUNTO_HZ     MI5
#define EFECTO_PAC_PUNTO_MS     12
#define EFECTO_PAC_PODER_HZ     DO6
#define EFECTO_PAC_PODER_MS     90
#define EFECTO_PAC_FANTASMA_HZ  LA5
#define EFECTO_PAC_FANTASMA_MS  110
#define EFECTO_PAC_VIDA_HZ      SOL3
#define EFECTO_PAC_VIDA_MS      220
#define EFECTO_PAC_GANAR_HZ     DO6
#define EFECTO_PAC_GANAR_MS     260

// --- Efectos de Tetris ---
#define EFECTO_TET_GIRO_HZ      MI5      // la pieza roto
#define EFECTO_TET_GIRO_MS      20
#define EFECTO_TET_ASIENTO_HZ   DO4      // la pieza toco fondo y se fijo
#define EFECTO_TET_ASIENTO_MS   15
#define EFECTO_PAUSA_HZ      SOL4
#define EFECTO_PAUSA_MS      60
#define EFECTO_CUENTA_HZ     SOL4      // los numeros 1 y 2
#define EFECTO_CUENTA_MS     120
#define EFECTO_ARRANQUE_HZ   DO6       // el ultimo: mas agudo, es la salida
#define EFECTO_ARRANQUE_MS   220

// --- Melodias (bloquean mientras suenan) ---
extern const Nota MELODIA_INICIO[];
extern const int  MELODIA_INICIO_N;

extern const Nota MELODIA_VICTORIA[];
extern const int  MELODIA_VICTORIA_N;

extern const Nota MELODIA_DERROTA[];
extern const int  MELODIA_DERROTA_N;

extern const Nota MELODIA_VIDA_PERDIDA[];
extern const int  MELODIA_VIDA_PERDIDA_N;

// Se toca durante la pausa breve al completar una o mas lineas en Tetris.
extern const Nota MELODIA_TET_LINEA[];
extern const int  MELODIA_TET_LINEA_N;

#endif // MUSICA_H
