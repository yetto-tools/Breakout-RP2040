#include "fondo_st7796s.h"
#include "lienzo_st7796s.h"
#include "fuente_st7796s.h"
#include "configuracion.h"

// Colores RGB565 (mismos valores que lienzo.h, pero este modulo no depende
// de esa cabecera para no atarse a la resolucion del otro panel).
#define COLOR_NEGRO     0x0000
#define COLOR_BLANCO    0xFFFF
#define COLOR_ROJO      0xF800
#define COLOR_NARANJA   0xFC00
#define COLOR_VERDE     0x07E0
#define COLOR_AMARILLO  0xFFE0
#define COLOR_CIAN      0x07FF

// ============================================================================
//  Escena tipo pantalla de juego del Breakout arcade original: no el gabinete
//  completo (eso necesitaria arte bitmap que no tenemos), sino el contenido
//  del tubo -- marcador arriba, franjas de ladrillos de colores, y debajo un
//  area de juego alta y vacia con la paleta cerca del fondo. Se dibuja como
//  un "monitor" portrait centrado dentro del panel landscape 480x320.
// ============================================================================

// --- Rectangulo del "monitor", centrado en el panel ---
#define MONITOR_ANCHO   260
#define MONITOR_ALTO    300
#define MONITOR_X0      ((ANCHO_ST7796S - MONITOR_ANCHO) / 2)
#define MONITOR_Y0      ((ALTO_ST7796S - MONITOR_ALTO) / 2)
#define MONITOR_X1      (MONITOR_X0 + MONITOR_ANCHO)
#define MONITOR_Y1      (MONITOR_Y0 + MONITOR_ALTO)
#define MONITOR_BORDE   2

// --- Marcador (dos lineas de texto arriba) ---
#define TEXTO_MARGEN    (MONITOR_X0 + 8)
#define TEXTO_LINEA1_Y  (MONITOR_Y0 + 8)
#define TEXTO_LINEA2_Y  (TEXTO_LINEA1_Y + FUENTE_ST7796S_ALTO + 3)

// --- Ladrillos: igual que el overlay original, arriba amarillo (vale menos)
// y abajo rojo (vale mas, mas cerca de la paleta) ---
#define LADRILLO_FILAS      6
#define LADRILLO_COLUMNAS   12
#define LADRILLO_SEPARACION 2
#define LADRILLO_ALTO       10

static const uint16_t COLOR_POR_FILA[LADRILLO_FILAS] = {
    COLOR_AMARILLO, COLOR_AMARILLO, COLOR_VERDE, COLOR_VERDE, COLOR_NARANJA, COLOR_ROJO
};

#define LADRILLOS_X0        (MONITOR_X0 + 6)
#define LADRILLOS_ANCHO     (MONITOR_ANCHO - 12)
#define LADRILLO_PASO_X     (LADRILLOS_ANCHO / LADRILLO_COLUMNAS)
#define LADRILLO_ANCHO_PX   (LADRILLO_PASO_X - LADRILLO_SEPARACION)
#define LADRILLO_PASO_Y     (LADRILLO_ALTO + LADRILLO_SEPARACION)
#define LADRILLOS_Y0        (TEXTO_LINEA2_Y + FUENTE_ST7796S_ALTO + 10)

// --- Area de juego vacia debajo de los ladrillos, con la paleta cerca del
// borde inferior del monitor: es la marca registrada del Breakout original,
// mucho mas alto que ancho de tablero vacio. ---
#define PALETA_ANCHO        50
#define PALETA_ALTO         6
#define PALETA_X             (MONITOR_X0 + (MONITOR_ANCHO - PALETA_ANCHO) / 2)
#define PALETA_Y             (MONITOR_Y1 - 20)

#define PELOTA_TAM           6
#define PELOTA_X              (MONITOR_X0 + MONITOR_ANCHO / 2 - PELOTA_TAM / 2)
#define PELOTA_Y              (PALETA_Y - 70)

// Dibuja la escena completa. Se llama una vez por franja abierta: lo que cae
// fuera de esa franja se recorta solo dentro de lienzo_st7796s_punto().
static void dibujar_escena(void) {
    // Borde del "monitor" (el resto del panel se queda negro: no hay arte de
    // gabinete, solo el contenido de la pantalla de juego).
    lienzo_st7796s_color(COLOR_BLANCO);
    lienzo_st7796s_rectangulo(MONITOR_X0, MONITOR_Y0, MONITOR_ANCHO, MONITOR_BORDE);
    lienzo_st7796s_rectangulo(MONITOR_X0, MONITOR_Y1 - MONITOR_BORDE, MONITOR_ANCHO, MONITOR_BORDE);
    lienzo_st7796s_rectangulo(MONITOR_X0, MONITOR_Y0, MONITOR_BORDE, MONITOR_ALTO);
    lienzo_st7796s_rectangulo(MONITOR_X1 - MONITOR_BORDE, MONITOR_Y0, MONITOR_BORDE, MONITOR_ALTO);

    // Marcador.
    fuente_st7796s_texto(TEXTO_MARGEN, TEXTO_LINEA1_Y, "PLAYER1        3");
    fuente_st7796s_texto(TEXTO_MARGEN, TEXTO_LINEA2_Y, "SCORE0012 BALL000");

    // Ladrillos.
    for (int fila = 0; fila < LADRILLO_FILAS; fila++) {
        lienzo_st7796s_color(COLOR_POR_FILA[fila]);
        int y = LADRILLOS_Y0 + fila * LADRILLO_PASO_Y;
        for (int columna = 0; columna < LADRILLO_COLUMNAS; columna++) {
            int x = LADRILLOS_X0 + columna * LADRILLO_PASO_X;
            lienzo_st7796s_rectangulo(x, y, LADRILLO_ANCHO_PX, LADRILLO_ALTO);
        }
    }

    // Paleta y pelota, en el area de juego vacia.
    lienzo_st7796s_color(COLOR_CIAN);
    lienzo_st7796s_rectangulo(PALETA_X, PALETA_Y, PALETA_ANCHO, PALETA_ALTO);
    lienzo_st7796s_color(COLOR_BLANCO);
    lienzo_st7796s_rectangulo(PELOTA_X, PELOTA_Y, PELOTA_TAM, PELOTA_TAM);
}

void fondo_st7796s_dibujar(void) {
    for (int y = 0; y < ALTO_ST7796S; y += ALTURA_BANDA_ST7796S) {
        lienzo_st7796s_iniciar_banda(y);
        dibujar_escena();
        lienzo_st7796s_enviar_banda();
    }
}
