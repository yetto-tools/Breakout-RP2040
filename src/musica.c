#include "musica.h"

// Arpegio de DO mayor subiendo: suena a "empieza algo".
const Nota MELODIA_INICIO[] = {
    {DO5, 90}, {MI5, 90}, {SOL5, 90}, {DO6, 180}
};
const int MELODIA_INICIO_N = sizeof(MELODIA_INICIO) / sizeof(Nota);

// Fanfarria: el mismo arpegio pero rematado con un salto y una nota larga.
const Nota MELODIA_VICTORIA[] = {
    {DO5, 100}, {MI5, 100}, {SOL5, 100}, {DO6, 100},
    {SOL5, 100}, {DO6, 400}
};
const int MELODIA_VICTORIA_N = sizeof(MELODIA_VICTORIA) / sizeof(Nota);

// Bajando y frenando: cada nota dura mas que la anterior, como si se apagara.
const Nota MELODIA_DERROTA[] = {
    {SOL4, 150}, {MI4, 150}, {DO4, 200}, {SOL3, 450}
};
const int MELODIA_DERROTA_N = sizeof(MELODIA_DERROTA) / sizeof(Nota);

// Dos notas cayendo. Muy corta: se toca durante la pausa de 700 ms, asi que
// tiene que caber sin alargar el juego.
const Nota MELODIA_VIDA_PERDIDA[] = {
    {SOL4, 120}, {DO4, 200}
};
const int MELODIA_VIDA_PERDIDA_N = sizeof(MELODIA_VIDA_PERDIDA) / sizeof(Nota);

// Dos notas subiendo: corta, para no alargar la pausa de "LINEA".
const Nota MELODIA_TET_LINEA[] = {
    {MI5, 80}, {SOL5, 140}
};
const int MELODIA_TET_LINEA_N = sizeof(MELODIA_TET_LINEA) / sizeof(Nota);
