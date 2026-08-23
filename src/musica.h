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

// --- Efectos cortos (frecuencia y duracion en ms) ---
// Duran poco a proposito: suenan mientras el juego sigue corriendo, asi que
// no deben taparse unos a otros ni notarse en la fluidez.
#define EFECTO_ALETEO_HZ     LA4
#define EFECTO_ALETEO_MS     30
#define EFECTO_PUNTO_HZ      DO6
#define EFECTO_PUNTO_MS      60
#define EFECTO_CHOQUE_HZ     SI3
#define EFECTO_CHOQUE_MS     150

// --- Melodias (bloquean mientras suenan) ---
extern const Nota MELODIA_INICIO[];
extern const int  MELODIA_INICIO_N;

extern const Nota MELODIA_DERROTA[];
extern const int  MELODIA_DERROTA_N;

#endif // MUSICA_H
