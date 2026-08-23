#include "bandas_sucias.h"

void bandas_sucias_reiniciar(AcumuladorBandas *acumulador) {
    acumulador->cantidad = 0;
}

void bandas_sucias_agregar(AcumuladorBandas *acumulador, int y0, int y1) {
    if (y0 >= y1) return;

    // Une bandas solapadas o contiguas para no repetir ventanas SPI.
    for (int i = 0; i < acumulador->cantidad; i++) {
        BandaSucia *b = &acumulador->bandas[i];
        if (y1 < b->y0 || y0 > b->y1) continue;
        if (y0 < b->y0) b->y0 = y0;
        if (y1 > b->y1) b->y1 = y1;

        // La ampliacion puede alcanzar otra banda que antes estaba separada.
        for (int j = i + 1; j < acumulador->cantidad; ) {
            BandaSucia *c = &acumulador->bandas[j];
            if (b->y1 < c->y0 || b->y0 > c->y1) {
                j++;
                continue;
            }
            if (c->y0 < b->y0) b->y0 = c->y0;
            if (c->y1 > b->y1) b->y1 = c->y1;
            acumulador->bandas[j] = acumulador->bandas[--acumulador->cantidad];
        }
        return;
    }

    if (acumulador->cantidad < BANDAS_SUCIAS_MAX) {
        acumulador->bandas[acumulador->cantidad].y0 = y0;
        acumulador->bandas[acumulador->cantidad].y1 = y1;
        acumulador->cantidad++;
        return;
    }

    // Acumulador lleno: en vez de perder el rango, se funde con la banda mas
    // cercana. Envia algo de mas por SPI, pero nunca deja pixeles sin refrescar.
    int mejor = 0;
    int mejor_distancia = -1;
    for (int i = 0; i < acumulador->cantidad; i++) {
        BandaSucia *b = &acumulador->bandas[i];
        int distancia = (y0 > b->y1) ? (y0 - b->y1) : (b->y0 - y1);
        if (mejor_distancia < 0 || distancia < mejor_distancia) {
            mejor_distancia = distancia;
            mejor = i;
        }
    }
    BandaSucia *b = &acumulador->bandas[mejor];
    if (y0 < b->y0) b->y0 = y0;
    if (y1 > b->y1) b->y1 = y1;
}
