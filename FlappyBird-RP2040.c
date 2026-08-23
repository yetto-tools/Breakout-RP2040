// ============================================================================
//  FLAPPY BIRD - RP2040 + TFT ST7796S 480x320 RGB565 (SPI) + boton
//  C puro, Pico SDK 2.3.0
//
//  Raiz de composicion: enciende el hardware y ejecuta el bucle principal.
//  No contiene reglas del juego ni codigo de dibujo, solo coordina modulos.
//
//  MAPA DE MODULOS
//
//    src/configuracion.h  pines y medidas del hardware
//    src/st7796s.*         driver generico del controlador ST7796S (SPI)
//    src/lienzo.*          framebuffer RGB565 de 240x280 en RAM
//    src/fuente.*          fuente 5x7, escribe texto en el lienzo
//    src/sprites.*         bitmaps del pajaro (dos frames de aleteo)
//    src/pantalla.*        adaptador: vuelca el lienzo al ST7796S, centrado
//                          en el panel 480x320 (ver src/pantalla.c)
//    src/entrada.*         boton por GPIO (el joystick no se usa aqui)
//    src/flappy.*          las reglas. NO incluye nada del Pico SDK
//    src/render_flappy.*   convierte el estado del juego en pixeles
//    src/sonido.*           buzzer pasivo por PWM
//    src/musica.*           notas y melodias. Son datos: tampoco usa el SDK
//
//  CONTROLES
//    boton SW   aletear (en el menu/fin de partida, empieza una partida)
// ============================================================================

#include "pico/stdlib.h"
#include <stdlib.h>
#include "flappy.h"
#include "render_flappy.h"
#include "lienzo.h"
#include "pantalla.h"
#include "entrada.h"
#include "sonido.h"
#include "musica.h"

#define FPS_OBJETIVO 60
#define US_FRAME     (1000000 / FPS_OBJETIVO)

int main(void) {
    stdio_init_all();

    pantalla_iniciar();
    entrada_iniciar();
    sonido_iniciar();

    srand(time_us_32() ^ (uint32_t)entrada_eje_x());

    lienzo_limpiar();
    pantalla_volcar(lienzo_buffer());   // arranca con la pantalla en negro

    JuegoFlappy juego;
    flappy_iniciar(&juego);
    render_flappy_dibujar(&juego);
    pantalla_volcar(lienzo_buffer());

    sonido_melodia(MELODIA_INICIO, MELODIA_INICIO_N);

    EstadoFlappy estado_anterior = juego.estado;

    while (true) {
        sonido_actualizar();
        bool pulsado = entrada_boton_pulsado();

        if (juego.estado != estado_anterior) {
            if (juego.estado == FLAPPY_PERDIDO)
                sonido_melodia(MELODIA_DERROTA, MELODIA_DERROTA_N);
            estado_anterior = juego.estado;
        }

        // --- Fuera de partida: menu o fin de partida ---
        if (juego.estado != FLAPPY_JUGANDO) {
            render_flappy_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            if (pulsado) flappy_nueva_partida(&juego);
            sleep_ms(20);
            continue;
        }

        // --- Partida en curso: un paso de simulacion por vuelta ---
        absolute_time_t inicio_frame = get_absolute_time();
        int puntos_antes = juego.puntos;
        int choque = flappy_actualizar(&juego, pulsado);

        if (choque)
            sonido_tono(EFECTO_CHOQUE_HZ, EFECTO_CHOQUE_MS);
        else if (juego.puntos > puntos_antes)
            sonido_tono(EFECTO_PUNTO_HZ, EFECTO_PUNTO_MS);
        else if (pulsado)
            sonido_tono(EFECTO_ALETEO_HZ, EFECTO_ALETEO_MS);

        render_flappy_dibujar(&juego);
        pantalla_volcar(lienzo_buffer());

        // Mantiene constantes tanto los FPS como la velocidad de caida.
        int64_t usados = absolute_time_diff_us(inicio_frame, get_absolute_time());
        if (usados < US_FRAME) sleep_us((uint64_t)(US_FRAME - usados));
    }
}
