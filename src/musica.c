#include "musica.h"

// Arpegio de DO mayor subiendo: suena a "empieza algo".
const Nota MELODIA_INICIO[] = {
    {DO5, 90}, {MI5, 90}, {SOL5, 90}, {DO6, 180}
};
const int MELODIA_INICIO_N = sizeof(MELODIA_INICIO) / sizeof(Nota);

// Bajando y frenando: cada nota dura mas que la anterior, como si se apagara.
const Nota MELODIA_DERROTA[] = {
    {SOL4, 150}, {MI4, 150}, {DO4, 200}, {SOL3, 450}
};
const int MELODIA_DERROTA_N = sizeof(MELODIA_DERROTA) / sizeof(Nota);
