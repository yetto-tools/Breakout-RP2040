#include <stdlib.h>
#include "pico/stdlib.h"
#include "asteroides.h"
#include "render_asteroides.h"
#include "lienzo.h"
#include "pantalla.h"
#include "entrada.h"
#include "sonido.h"
#include "musica.h"
#include "configuracion.h"

#define FPS_OBJETIVO 60
#define US_FRAME     (1000000 / FPS_OBJETIVO)
#define Q 256

typedef struct {
    int x0, y0, x1, y1;
} Region;

static Region region_centro(int x, int y, int radio) {
    Region r = {x / Q - radio, y / Q - radio,
                x / Q + radio + 1, y / Q + radio + 1};
    return r;
}

static void volcar_region(const uint16_t *buffer, Region r) {
    pantalla_volcar_region(buffer, r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0);
}

static void volcar_par(const uint16_t *buffer, Region antes, int habia,
                       Region ahora, int hay) {
    if (!habia && !hay) return;
    if (!habia) { volcar_region(buffer, ahora); return; }
    if (!hay) { volcar_region(buffer, antes); return; }

    Region union_r = {
        antes.x0 < ahora.x0 ? antes.x0 : ahora.x0,
        antes.y0 < ahora.y0 ? antes.y0 : ahora.y0,
        antes.x1 > ahora.x1 ? antes.x1 : ahora.x1,
        antes.y1 > ahora.y1 ? antes.y1 : ahora.y1
    };
    // Al envolver un borde, la union seria casi toda la pantalla. En ese
    // caso conviene enviar los dos rectangulos pequenos por separado.
    if (union_r.x1 - union_r.x0 <= 52 && union_r.y1 - union_r.y0 <= 52)
        volcar_region(buffer, union_r);
    else {
        volcar_region(buffer, antes);
        volcar_region(buffer, ahora);
    }
}

static void volcar_cambios(const JuegoAsteroides *antes,
                           const JuegoAsteroides *ahora) {
    const uint16_t *buffer = lienzo_buffer();
    volcar_par(buffer, region_centro(antes->nave.x, antes->nave.y, 13), 1,
               region_centro(ahora->nave.x, ahora->nave.y, 13), 1);

    for (int i = 0; i < AST_MAXIMOS; i++) {
        int radio_antes = antes->asteroides[i].activo
                              ? asteroide_radio(antes->asteroides[i].tamano) + 3 : 0;
        int radio_ahora = ahora->asteroides[i].activo
                              ? asteroide_radio(ahora->asteroides[i].tamano) + 3 : 0;
        volcar_par(buffer,
                   region_centro(antes->asteroides[i].x,
                                 antes->asteroides[i].y, radio_antes),
                   antes->asteroides[i].activo,
                   region_centro(ahora->asteroides[i].x,
                                 ahora->asteroides[i].y, radio_ahora),
                   ahora->asteroides[i].activo);
    }
    for (int i = 0; i < BALAS_MAXIMAS; i++)
        volcar_par(buffer,
                   region_centro(antes->balas[i].x, antes->balas[i].y, 2),
                   antes->balas[i].activa,
                   region_centro(ahora->balas[i].x, ahora->balas[i].y, 2),
                   ahora->balas[i].activa);

    if (antes->puntos != ahora->puntos || antes->vidas != ahora->vidas ||
        antes->nivel != ahora->nivel)
        pantalla_volcar_banda(buffer, MARGEN_SEGURO_Y,
                              AST_HUD_ALTO - MARGEN_SEGURO_Y);
}

static void sonar_eventos(EventoAsteroides evento) {
    if (evento & AST_EVENTO_NAVE)
        sonido_tono(EFECTO_AST_NAVE_HZ, EFECTO_AST_NAVE_MS);
    else if (evento & AST_EVENTO_NIVEL)
        sonido_tono(EFECTO_AST_NIVEL_HZ, EFECTO_AST_NIVEL_MS);
    else if (evento & AST_EVENTO_IMPACTO)
        sonido_tono(EFECTO_AST_IMPACTO_HZ, EFECTO_AST_IMPACTO_MS);
    else if (evento & AST_EVENTO_DISPARO)
        sonido_tono(EFECTO_AST_DISPARO_HZ, EFECTO_AST_DISPARO_MS);
}

int main(void) {
    stdio_init_all();
    entrada_iniciar();
    sonido_iniciar();

    // Confirmacion audible de que el firmware arranco, independiente del TFT.
    sonido_tono(EFECTO_AST_NIVEL_HZ, 100);
    sleep_ms(100);
    sonido_silencio();

    pantalla_iniciar();
    pantalla_color(COLOR_AZUL);
    sleep_ms(350);
    srand(time_us_32() ^ (uint32_t)entrada_eje_x() ^
          ((uint32_t)entrada_eje_y() << 12));

    JuegoAsteroides juego;
    asteroides_iniciar(&juego);
    render_asteroides_dibujar(&juego);
    pantalla_volcar(lienzo_buffer());
    sonido_melodia(MELODIA_INICIO, MELODIA_INICIO_N);

    while (true) {
        sonido_actualizar();
        bool pulsado = entrada_boton_pulsado();

        if (juego.estado != AST_JUGANDO) {
            if (pulsado) {
                asteroides_nueva_partida(&juego);
                render_asteroides_dibujar(&juego);
                pantalla_volcar(lienzo_buffer());
            }
            sleep_ms(30);
            continue;
        }

        absolute_time_t inicio = get_absolute_time();
        JuegoAsteroides anterior = juego;
        EventoAsteroides evento = asteroides_actualizar(
            // El joystick esta girado fisicamente en este montaje: VRy es
            // izquierda/derecha (igual que la paleta de Breakout) y VRx es
            // arriba/abajo.
            &juego, -entrada_eje_y(), -entrada_eje_x(),
            entrada_boton_activo());
        sonar_eventos(evento);
        render_asteroides_dibujar(&juego);

        if (juego.estado != anterior.estado)
            pantalla_volcar(lienzo_buffer());
        else
            volcar_cambios(&anterior, &juego);

        int64_t usados = absolute_time_diff_us(inicio, get_absolute_time());
        if (usados < US_FRAME) sleep_us((uint64_t)(US_FRAME - usados));
    }
}
