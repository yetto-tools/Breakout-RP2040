#include <stdlib.h>
#include "pico/stdlib.h"
#include "pacman.h"
#include "render_pacman.h"
#include "lienzo.h"
#include "pantalla.h"
#include "entrada.h"
#include "sonido.h"
#include "musica.h"
#include "configuracion.h"

#define FPS_OBJETIVO 60
#define US_FRAME     (1000000 / FPS_OBJETIVO)
#define Q            256

typedef struct { int x0, y0, x1, y1; } Region;

static Region region_personaje(int x, int y) {
    Region r = {x / Q - 8, y / Q - 8, x / Q + 9, y / Q + 9};
    return r;
}

static void enviar_region(const uint16_t *buffer, Region r) {
    pantalla_volcar_region(buffer, r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0);
}

static void enviar_par(const uint16_t *buffer, Region antes, Region ahora) {
    Region u = {
        antes.x0 < ahora.x0 ? antes.x0 : ahora.x0,
        antes.y0 < ahora.y0 ? antes.y0 : ahora.y0,
        antes.x1 > ahora.x1 ? antes.x1 : ahora.x1,
        antes.y1 > ahora.y1 ? antes.y1 : ahora.y1
    };
    if (u.x1 - u.x0 <= 32 && u.y1 - u.y0 <= 32)
        enviar_region(buffer, u);
    else {
        enviar_region(buffer, antes);
        enviar_region(buffer, ahora);
    }
}

static void volcar_cambios(const JuegoPac *antes, const JuegoPac *ahora) {
    const uint16_t *buffer = lienzo_buffer();
    enviar_par(buffer, region_personaje(antes->pacman.x, antes->pacman.y),
                region_personaje(ahora->pacman.x, ahora->pacman.y));
    for (int i = 0; i < PAC_FANTASMAS; i++)
        enviar_par(buffer,
                   region_personaje(antes->fantasmas[i].x,
                                    antes->fantasmas[i].y),
                   region_personaje(ahora->fantasmas[i].x,
                                    ahora->fantasmas[i].y));

    if (antes->puntos != ahora->puntos || antes->vidas != ahora->vidas)
        pantalla_volcar_banda(buffer, MARGEN_SEGURO_Y,
                              PAC_HUD_ALTO - MARGEN_SEGURO_Y);
}

static void sonar_eventos(EventoPac evento) {
    if (evento & PAC_EVENTO_VIDA)
        sonido_tono(EFECTO_PAC_VIDA_HZ, EFECTO_PAC_VIDA_MS);
    else if (evento & PAC_EVENTO_GANAR)
        sonido_tono(EFECTO_PAC_GANAR_HZ, EFECTO_PAC_GANAR_MS);
    else if (evento & PAC_EVENTO_FANTASMA)
        sonido_tono(EFECTO_PAC_FANTASMA_HZ, EFECTO_PAC_FANTASMA_MS);
    else if (evento & PAC_EVENTO_PODER)
        sonido_tono(EFECTO_PAC_PODER_HZ, EFECTO_PAC_PODER_MS);
    else if (evento & PAC_EVENTO_PUNTO)
        sonido_tono(EFECTO_PAC_PUNTO_HZ, EFECTO_PAC_PUNTO_MS);
}

int main(void) {
    stdio_init_all();
    entrada_iniciar();
    sonido_iniciar();
    pantalla_iniciar();
    srand(time_us_32() ^ (uint32_t)entrada_eje_x() ^
          ((uint32_t)entrada_eje_y() << 12));

    JuegoPac juego;
    pacman_iniciar(&juego);
    render_pacman_dibujar(&juego);
    pantalla_volcar(lienzo_buffer());
    sonido_melodia(MELODIA_INICIO, MELODIA_INICIO_N);

    while (true) {
        sonido_actualizar();
        bool pulsado = entrada_boton_pulsado();

        if (pulsado && (juego.estado == PAC_JUGANDO ||
                        juego.estado == PAC_PAUSADO)) {
            pacman_alternar_pausa(&juego);
            render_pacman_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            sleep_ms(120);
            continue;
        }

        if (juego.estado != PAC_JUGANDO) {
            if (pulsado && juego.estado != PAC_PAUSADO) {
                pacman_nueva_partida(&juego);
                render_pacman_dibujar(&juego);
                pantalla_volcar(lienzo_buffer());
            }
            sleep_ms(30);
            continue;
        }

        absolute_time_t inicio = get_absolute_time();
        JuegoPac anterior = juego;
        EventoPac evento = pacman_actualizar(
            &juego, -entrada_eje_y(), -entrada_eje_x());
        sonar_eventos(evento);
        render_pacman_dibujar(&juego);

        if (juego.estado != anterior.estado)
            pantalla_volcar(lienzo_buffer());
        else
            volcar_cambios(&anterior, &juego);

        int64_t usados = absolute_time_diff_us(inicio, get_absolute_time());
        if (usados < US_FRAME) sleep_us((uint64_t)(US_FRAME - usados));
    }
}
