// ============================================================================
//  TETRIS - RP2040 + TFT ST7789U3 240x280 (SPI) + joystick analogico
//
//  Hereda la arquitectura de Pac-Man/Asteroides en esta misma rama: un
//  lienzo en RAM (src/lienzo.*), un driver de pantalla que lo vuelca por
//  SPI+DMA (src/pantalla.*, src/st7789.*), reglas de juego sin nada del SDK
//  (src/tetris.*) y un traductor de estado a pixeles (src/render_tetris.*).
//
//  UNA NOVEDAD respecto a los demas juegos de la rama: el boton del joystick
//  no se sondea cada frame (ver entrada_boton_pulsado en Pac-Man), sino que
//  dispara una INTERRUPCION de GPIO (ver boton_callback mas abajo). El resto
//  de hardware sigue igual: SPI a 30 MHz con DMA (fallback automatico si
//  falla), ADC para el joystick y PWM para el buzzer.
// ============================================================================
#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "tetris.h"
#include "render_tetris.h"
#include "lienzo.h"
#include "pantalla.h"
#include "entrada.h"
#include "sonido.h"
#include "musica.h"
#include "configuracion.h"

#define FPS_OBJETIVO     60
#define US_FRAME         (1000000 / FPS_OBJETIVO)
#define MS_PAUSA_LINEA   700     // tiempo para leer "lineas completadas"
#define MS_CUENTA        600     // cuanto se ve cada numero de la cuenta atras
#define US_DEBOUNCE_BOTON 150000 // 150 ms: filtra el rebote mecanico del pulsador

// ----------------------------------------------------------------------
//  BOTON POR INTERRUPCION
//
//  Pac-Man y Asteroides preguntan el pin del boton una vez por frame
//  (entrada_boton_pulsado). Aqui en cambio PIN_SW dispara una IRQ de GPIO en
//  el flanco de bajada (pulsador con pull-up: en reposo lee 1, al pulsar
//  lee 0). El callback corre en contexto de interrupcion, asi que hace lo
//  minimo posible: descarta rebotes por tiempo y levanta una bandera
//  "volatile"; el bucle principal la consume una vez por vuelta con
//  boton_consumir(). Con esto un clic nunca se pierde por que el frame
//  estuviera ocupado dibujando, y no se gastan ciclos sondeando el pin 60
//  veces por segundo solo para detectar un flanco.
// ----------------------------------------------------------------------
static volatile bool boton_pedido = false;
static volatile uint64_t boton_ultimo_us = 0;

static void boton_callback(uint gpio, uint32_t eventos) {
    if (gpio != PIN_SW || !(eventos & GPIO_IRQ_EDGE_FALL)) return;
    uint64_t ahora = time_us_64();
    if (ahora - boton_ultimo_us < US_DEBOUNCE_BOTON) return;   // rebote: se ignora
    boton_ultimo_us = ahora;
    boton_pedido = true;
}

static bool boton_consumir(void) {
    if (!boton_pedido) return false;
    boton_pedido = false;
    return true;
}

static void sonar_eventos(EventoTetris evento) {
    // Un solo efecto por frame, del mas importante al menos.
    if (evento & TET_EVENTO_ASIENTO)
        sonido_tono(EFECTO_TET_ASIENTO_HZ, EFECTO_TET_ASIENTO_MS);
    else if (evento & TET_EVENTO_GIRO)
        sonido_tono(EFECTO_TET_GIRO_HZ, EFECTO_TET_GIRO_MS);
}

static void sonar_estado(EstadoTetris estado) {
    switch (estado) {
        case TET_GANADO:  sonido_melodia(MELODIA_VICTORIA, MELODIA_VICTORIA_N); break;
        case TET_PERDIDO: sonido_melodia(MELODIA_DERROTA, MELODIA_DERROTA_N);   break;
        case TET_PAUSADO: sonido_tono(EFECTO_PAUSA_HZ, EFECTO_PAUSA_MS);        break;
        default: break;
    }
}

// Bloquea sonando la melodia/notas mientras pasa el tiempo indicado, sin
// congelar el buzzer (igual que hacia esperar_frame() en la rama tetris
// original, pero sin segundo nucleo: aqui basta porque el juego esta
// parado durante la cuenta atras y la pausa de "linea").
static void esperar_sonando(uint32_t ms) {
    absolute_time_t hasta = make_timeout_time_ms(ms);
    while (!time_reached(hasta)) {
        sonido_actualizar();
        tight_loop_contents();
    }
}

typedef struct { int x0, y0, x1, y1; } Region;

// Caja 4x4 de la pieza activa en pixeles, sin recortar a las celdas
// realmente ocupadas: es mas simple y sigue siendo pequeno (48x48 px como
// mucho), justo lo que cabe en el buffer de trabajo de pantalla_volcar_region.
static Region region_pieza(int fila, int columna) {
    Region r = {
        TET_ORIGEN_X + columna * TET_CELDA,
        TET_ORIGEN_Y + fila * TET_CELDA,
        TET_ORIGEN_X + (columna + TET_CAJA) * TET_CELDA,
        TET_ORIGEN_Y + (fila + TET_CAJA) * TET_CELDA
    };
    return r;
}

// Vuelca solo el rectangulo que cubre la posicion anterior y la nueva de la
// pieza que cae: en un descenso normal es una franja de 48x60 px, no los
// 240x280 enteros. El resto del framebuffer (campo fijado, panel lateral)
// no cambio este frame, asi que no hace falta reenviarlo por SPI.
static void volcar_pieza(const JuegoTetris *antes, const JuegoTetris *ahora) {
    Region a = region_pieza(antes->pieza_fila, antes->pieza_columna);
    Region b = region_pieza(ahora->pieza_fila, ahora->pieza_columna);
    Region u = {
        a.x0 < b.x0 ? a.x0 : b.x0,
        a.y0 < b.y0 ? a.y0 : b.y0,
        a.x1 > b.x1 ? a.x1 : b.x1,
        a.y1 > b.y1 ? a.y1 : b.y1
    };
    pantalla_volcar_region(lienzo_buffer(), u.x0, u.y0, u.x1 - u.x0, u.y1 - u.y0);
}

int main(void) {
    stdio_init_all();
    entrada_iniciar();       // ADC de los ejes + pull-up del pin del boton
    sonido_iniciar();
    pantalla_iniciar();

    // El pull-up y la direccion del pin ya los deja listos entrada_iniciar();
    // aqui solo se anade la IRQ sobre ese mismo pin.
    gpio_set_irq_enabled_with_callback(PIN_SW, GPIO_IRQ_EDGE_FALL, true,
                                       &boton_callback);

    srand(time_us_32() ^ (uint32_t)entrada_eje_x() ^
          ((uint32_t)entrada_eje_y() << 12));

    JuegoTetris juego;
    tetris_iniciar(&juego);
    render_tetris_dibujar(&juego);
    pantalla_volcar(lienzo_buffer());
    sonido_melodia(MELODIA_INICIO, MELODIA_INICIO_N);

    EstadoTetris estado_anterior = juego.estado;

    while (true) {
        sonido_actualizar();
        bool pulsado = boton_consumir();

        if (juego.estado != estado_anterior) {
            sonar_estado(juego.estado);
            estado_anterior = juego.estado;
        }

        // --- Pausa: el mismo boton congela y reanuda la partida ---
        if (pulsado && (juego.estado == TET_JUGANDO ||
                        juego.estado == TET_PAUSADO)) {
            tetris_alternar_pausa(&juego);
            render_tetris_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            continue;
        }

        // --- Cuenta atras: 1, 2, 3 y a jugar ---
        if (juego.estado == TET_CUENTA) {
            render_tetris_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            bool ultimo = juego.cuenta >= TET_CUENTA_ULTIMO;
            sonido_tono(ultimo ? EFECTO_ARRANQUE_HZ : EFECTO_CUENTA_HZ,
                       ultimo ? EFECTO_ARRANQUE_MS : EFECTO_CUENTA_MS);
            esperar_sonando(MS_CUENTA);
            tetris_avanzar_cuenta(&juego);
            continue;
        }

        // --- Fuera de partida: menu, pausa, derrota o victoria ---
        if (juego.estado != TET_JUGANDO) {
            if (pulsado) tetris_nueva_partida(&juego);
            render_tetris_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            sleep_ms(30);
            continue;
        }

        // --- Partida en curso: un paso de simulacion por vuelta ---
        absolute_time_t inicio = get_absolute_time();
        JuegoTetris anterior = juego;
        // Mismo mapeo de ejes que Pac-Man en esta rama: el joystick esta
        // montado rotado, VRy hace de horizontal (invertido) y VRx de
        // vertical.
        EventoTetris evento = tetris_actualizar(&juego, -entrada_eje_y(),
                                                entrada_eje_x());

        if (evento & TET_EVENTO_LINEA) {
            render_tetris_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            sonido_melodia(MELODIA_TET_LINEA, MELODIA_TET_LINEA_N);
            esperar_sonando(MS_PAUSA_LINEA);
            tetris_siguiente_pieza(&juego);
            continue;
        }

        sonar_eventos(evento);
        render_tetris_dibujar(&juego);

        // Redibujo completo cuando cambia de pantalla o cuando una pieza se
        // acaba de fijar (el campo entero pudo cambiar); en cualquier otro
        // frame solo se vuelca la franja donde se movio la pieza.
        if (juego.estado != anterior.estado || (evento & TET_EVENTO_ASIENTO))
            pantalla_volcar(lienzo_buffer());
        else
            volcar_pieza(&anterior, &juego);

        int64_t usados = absolute_time_diff_us(inicio, get_absolute_time());
        if (usados < US_FRAME) sleep_us((uint64_t)(US_FRAME - usados));
    }
}
