// ============================================================================
//  bandas_sucias.h - Acumulador generico de "bandas sucias" (rangos [y0, y1)
//  que cambiaron y hay que reenviar). Fusiona rangos solapados o contiguos
//  para no repetir ventanas SPI, igual que hacia agregar_banda() en
//  Breakout-RP2040.c pero sin atarse a un juego ni a una resolucion concreta,
//  para que cualquier pantalla (ST7789, ST7796S, la que sea) pueda usarlo.
// ============================================================================
#ifndef BANDAS_SUCIAS_H
#define BANDAS_SUCIAS_H

// Cuantos rangos separados puede recordar el acumulador antes de fusionar.
// 7-8 alcanza de sobra para el numero de elementos que se mueven en un frame
// (pelota, paleta, powerup, marcador...).
#define BANDAS_SUCIAS_MAX 8

typedef struct {
    int y0, y1;   // [y0, y1) en coordenadas absolutas de pantalla
} BandaSucia;

typedef struct {
    BandaSucia bandas[BANDAS_SUCIAS_MAX];
    int cantidad;
} AcumuladorBandas;

// Vacia el acumulador. Se llama una vez al empezar a recolectar los cambios
// de un frame.
void bandas_sucias_reiniciar(AcumuladorBandas *acumulador);

// Agrega el rango [y0, y1). Si se solapa o toca algun rango ya guardado, los
// fusiona (y esa fusion puede a su vez alcanzar a otros rangos, por eso se
// repite hasta que ya no queda nada por unir). Si el acumulador se llena,
// el rango nuevo se fusiona con el mas cercano para no perderlo.
void bandas_sucias_agregar(AcumuladorBandas *acumulador, int y0, int y1);

#endif // BANDAS_SUCIAS_H
