// ============================================================================
//  BREAKOUT - RP2040 + TFT ST7789U3 240x280 RGB565 (SPI) + joystick analogico
//  C puro, Pico SDK 2.3.0
//
//  Este archivo es la RAIZ DE COMPOSICION: enciende el hardware y reparte el
//  trabajo entre los DOS nucleos del RP2040. No contiene reglas del juego ni
//  codigo de dibujo; solo coordina los modulos.
//
//  MAPA DE MODULOS (de abajo hacia arriba)
//
//    src/configuracion.h  pines y medidas del hardware
//    src/st7789.*         driver generico del controlador ST7789 (SPI + DMA)
//    src/lienzo.*         framebuffer RGB565 en RAM + pixeles y rectangulos
//    src/fuente.*         fuente 5x7, escribe texto en el lienzo
//    src/sprites.*        bitmaps RGB565 dibujados a mano (pelota)
//    src/pantalla.*       adaptador: vuelca el lienzo (entero o por rects) al ST7789
//    src/entrada.*        joystick: eje X por ADC, boton por GPIO+IRQ
//    src/juego.*          las reglas. NO incluye nada del Pico SDK
//    src/render.*         convierte el estado del juego en pixeles (completo o incremental)
//    src/sonido.*         buzzer pasivo, onda cuadrada generada por PIO
//    src/musica.*         notas y melodias. Son datos: tampoco usa el SDK
//
//  REPARTO ENTRE NUCLEOS
//
//    NUCLEO 1 (nucleo1_entrada): entrada + juego + sonido. Lee el joystick y
//    el boton, avanza la maquina de estados y la simulacion a un RITMO FIJO
//    (MS_TICK_JUEGO), y decide que suena. Nunca toca el lienzo ni la
//    pantalla. Es el UNICO nucleo que llama a entrada_* y sonido_*.
//
//    NUCLEO 0 (main): pantalla + render. Espera una senal del nucleo 1 por la
//    FIFO entre nucleos, copia el estado del juego (protegido por una
//    seccion critica) y lo dibuja: completo para las pantallas que no son
//    criticas en fps (menu/cuenta/pausa/fin), o SOLO LO QUE CAMBIO -por
//    rectangulos, via DMA- durante la partida. Es el UNICO nucleo que llama
//    a pantalla_* y render_*.
//
//    El struct Juego compartido vive aqui (g_juego) y se protege con
//    critical_section_t: es pequeno (un centenar de bytes), asi que cada
//    lado simplemente copia el que necesita en vez de andar con locks finos.
//
//  POR QUE UN RITMO FIJO EN EL NUCLEO 1
//
//    Antes, un "paso" de la simulacion ocurria una vez por frame ENVIADO, y
//    el frame tardaba ~36 ms en salir por SPI: eso fijaba sin querer la
//    velocidad de la pelota. Ahora que el nucleo 0 puede mandar un frame
//    incremental en microsegundos, si el nucleo 1 simulara "tan rapido como
//    pueda" la pelota volaria. MS_TICK_JUEGO fija el ritmo de juego aparte
//    del ritmo de pantalla, muy cerca del de antes para no cambiar la
//    dificultad.
//
//  CONTROLES
//    joystick eje Y  mueve la paleta (ver nucleo1_entrada: se elige el eje ahi)
//    boton SW        empieza la partida / pausa y reanuda
//
//  CONEXIONES: ver src/configuracion.h
// ============================================================================

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/critical_section.h"
#include "juego.h"
#include "render.h"
#include "lienzo.h"
#include "pantalla.h"
#include "entrada.h"
#include "sonido.h"
#include "musica.h"

// Ritmo fijo de la simulacion: ~60 Hz. Con los rects sucios un frame tipico
// tarda microsegundos en salir por SPI (ya no ~36 ms como con el volcado
// completo de antes), asi que el nucleo 0 sobra de tiempo de sobra para
// seguirle el paso a este ritmo sin esfuerzo. VELOCIDAD y PASO_PALETA
// (juego.h/juego.c) se redujeron a la mitad junto con este numero para que
// la pelota y la paleta se muevan a la misma velocidad REAL que antes
// (px/segundo), solo que en pasos mas pequenos y frecuentes -mas fluido,
// no mas rapido-.
#define MS_TICK_JUEGO       16
#define MS_PAUSA_VIDA      700    // tiempo para leer "VIDA MENOS"
#define MS_MELODIA_VIDA    320    // lo que dura MELODIA_VIDA_PERDIDA
#define MS_CUENTA          600    // cuanto se ve cada numero de la cuenta

// Lo que manda el nucleo 1 al nucleo 0 por la FIFO entre nucleos.
#define SENAL_NORMAL        0     // "el estado cambio, redibuja segun toque"
#define SENAL_VIDA_PERDIDA  1     // "pinta YA el cartel de vida perdida"
#define SENAL_REBASE        2     // "vuelve a JUGANDO limpio, redibuja TODO"
                                  // aunque el estado siga siendo el mismo

// --- Estado compartido -----------------------------------------------------
// Solo el nucleo 1 lo escribe; el nucleo 0 solo lo lee (una copia entera,
// bajo seccion critica, nunca campo a campo) para dibujar.
static Juego g_juego;
static critical_section_t g_cs_juego;

static Juego copiar_juego(void) {
    critical_section_enter_blocking(&g_cs_juego);
    Juego copia = g_juego;
    critical_section_exit(&g_cs_juego);
    return copia;
}

// ============================================================================
//  NUCLEO 1 - entrada, reglas del juego, sonido
// ============================================================================

// Traduce lo que ha pasado en el juego a lo que se oye. Vive aqui, en la
// raiz de composicion, porque es el unico sitio que conoce a la vez las
// reglas (juego.h) y el altavoz (sonido.h). Si algun dia quitas el buzzer,
// se borra esta funcion y no hay que tocar juego.c.
static void sonar_eventos(EventoJuego evento) {
    // Solo un efecto por frame, del mas importante al menos: si en el mismo
    // paso rompes un ladrillo y tocas un muro, se oye el ladrillo.
    if      (evento & EVENTO_LADRILLO) sonido_tono(EFECTO_LADRILLO_HZ, EFECTO_LADRILLO_MS);
    else if (evento & EVENTO_PALETA)   sonido_tono(EFECTO_PALETA_HZ,   EFECTO_PALETA_MS);
    else if (evento & EVENTO_MURO)     sonido_tono(EFECTO_MURO_HZ,     EFECTO_MURO_MS);
}

// La musica de cada pantalla, solo al ENTRAR en ella.
static void sonar_estado(EstadoJuego estado) {
    switch (estado) {
        case JUEGO_GANADO:  sonido_melodia(MELODIA_VICTORIA, MELODIA_VICTORIA_N); break;
        case JUEGO_PERDIDO: sonido_melodia(MELODIA_DERROTA,  MELODIA_DERROTA_N);  break;
        case JUEGO_PAUSADO: sonido_tono(EFECTO_PAUSA_HZ, EFECTO_PAUSA_MS);        break;
        default: break;
    }
}

static void nucleo1_entrada(void) {
    entrada_iniciar();
    sonido_iniciar();
    sonido_melodia(MELODIA_INICIO, MELODIA_INICIO_N);

    EstadoJuego estado_anterior = JUEGO_MENU;   // g_juego ya arranco en MENU
    absolute_time_t siguiente_tick = get_absolute_time();

    multicore_fifo_push_blocking(SENAL_NORMAL);   // pinta el menu la primera vez

    while (true) {
        bool pulsado = entrada_boton_pulsado();

        critical_section_enter_blocking(&g_cs_juego);
        EstadoJuego estado = g_juego.estado;
        critical_section_exit(&g_cs_juego);

        // --- Pausa: el mismo boton congela y reanuda la partida ---
        if (pulsado && (estado == JUEGO_JUGANDO || estado == JUEGO_PAUSADO)) {
            critical_section_enter_blocking(&g_cs_juego);
            juego_alternar_pausa(&g_juego);
            estado = g_juego.estado;
            critical_section_exit(&g_cs_juego);
            pulsado = false;   // el flanco se consume aqui: esta pulsacion no
                               // debe contar ademas como "empezar partida"
        }

        // --- Musica al cambiar de pantalla, una sola vez ---
        bool cambio_estado = false;
        if (estado != estado_anterior) {
            sonar_estado(estado);
            estado_anterior = estado;
            cambio_estado = true;
            if (estado == JUEGO_JUGANDO) siguiente_tick = get_absolute_time();
        }

        // --- Cuenta atras: 1, 2, 3 y a jugar ---
        if (estado == JUEGO_CUENTA) {
            int numero;
            critical_section_enter_blocking(&g_cs_juego);
            numero = g_juego.cuenta;
            critical_section_exit(&g_cs_juego);

            if (numero < CUENTA_ULTIMO) sonido_tono(EFECTO_CUENTA_HZ, EFECTO_CUENTA_MS);
            else                        sonido_tono(EFECTO_ARRANQUE_HZ, EFECTO_ARRANQUE_MS);

            multicore_fifo_push_blocking(SENAL_NORMAL);
            sleep_ms(MS_CUENTA);

            critical_section_enter_blocking(&g_cs_juego);
            juego_avanzar_cuenta(&g_juego);
            critical_section_exit(&g_cs_juego);
            continue;
        }

        // --- Fuera de partida: menu, pausa, derrota o victoria ---
        // Ninguna de estas pantallas cambia sola: solo hace falta avisar al
        // nucleo 0 cuando ALGO cambio (el estado, o se arranca partida nueva).
        if (estado != JUEGO_JUGANDO) {
            if (cambio_estado) multicore_fifo_push_blocking(SENAL_NORMAL);
            if (pulsado) {
                critical_section_enter_blocking(&g_cs_juego);
                juego_nueva_partida(&g_juego);
                critical_section_exit(&g_cs_juego);
                multicore_fifo_push_blocking(SENAL_NORMAL);
            }
            sleep_ms(10);   // nada que redibujar: solo esperamos al boton
            continue;
        }

        // --- Partida en curso: un paso de simulacion, a ritmo fijo ---
        // Que eje mueve la paleta depende de como este montado el joystick.
        // El menos invierte el sentido: en este montaje, VRy crece hacia el
        // lado contrario al que esperamos, y sin el la paleta va al reves.
        EventoJuego evento;
        critical_section_enter_blocking(&g_cs_juego);
        evento = juego_actualizar(&g_juego, -entrada_eje_y());
        critical_section_exit(&g_cs_juego);

        if (evento & EVENTO_VIDA_PERDIDA) {
            multicore_fifo_push_blocking(SENAL_VIDA_PERDIDA);
            multicore_fifo_pop_blocking();   // espera a que el nucleo 0 pinte el cartel
            // La melodia ya ocupa parte de la pausa; se espera solo el resto.
            sonido_melodia(MELODIA_VIDA_PERDIDA, MELODIA_VIDA_PERDIDA_N);
            sleep_ms(MS_PAUSA_VIDA - MS_MELODIA_VIDA);
            critical_section_enter_blocking(&g_cs_juego);
            juego_sacar_pelota(&g_juego);
            critical_section_exit(&g_cs_juego);
            // SENAL_REBASE, no SENAL_NORMAL: el estado sigue siendo JUGANDO
            // (no hubo transicion), pero la pantalla todavia muestra el
            // cartel "VIDA MENOS" y la base de comparacion del render
            // incremental (la posicion vieja de la pelota, cerca del fondo)
            // ya no vale para nada -saldria un rect enorme, quiza fuera del
            // lienzo-. Hace falta un redibujado completo que reestablezca las
            // dos cosas a la vez.
            multicore_fifo_push_blocking(SENAL_REBASE);
            siguiente_tick = get_absolute_time();          // la pausa no cuenta como "tick perdido"
            continue;
        }

        sonar_eventos(evento);
        multicore_fifo_push_blocking(SENAL_NORMAL);

        siguiente_tick = delayed_by_ms(siguiente_tick, MS_TICK_JUEGO);
        sleep_until(siguiente_tick);
    }
}

// ============================================================================
//  NUCLEO 0 - pantalla y render
// ============================================================================

int main(void) {
    stdio_init_all();

    critical_section_init(&g_cs_juego);
    juego_iniciar(&g_juego);   // estado = MENU; aun no hay nucleo 1 corriendo

    pantalla_iniciar();
    lienzo_limpiar();
    pantalla_volcar(lienzo_buffer());   // arranca con la pantalla en negro

    multicore_launch_core1(nucleo1_entrada);

    EstadoJuego estado_anterior = JUEGO_MENU;

    while (true) {
        uint32_t senal = multicore_fifo_pop_blocking();
        Juego juego = copiar_juego();

        // Cualquiera de las ramas de abajo escribe en el lienzo (completo o
        // por rects): antes de tocarlo hay que asegurarse de que el envio
        // anterior -si lo hay- ya termino de leerlo.
        pantalla_esperar();

        // --- Aviso de vida perdida: cartel fijo y confirmacion al nucleo 1 ---
        if (senal == SENAL_VIDA_PERDIDA) {
            render_vida_perdida(&juego);
            pantalla_volcar(lienzo_buffer());
            multicore_fifo_push_blocking(0);   // "ya se ve, puedes seguir"
            continue;
        }

        // --- Se entra en una pantalla nueva, o el nucleo 1 pide rebase
        // explicito (tras "vida perdida"): redibujo completo obligatorio.
        // Para JUEGO_JUGANDO establece ademas la base de comparacion del
        // render incremental (borra cualquier cartel que hubiera encima:
        // pausa, vida perdida, cuenta...). ---
        if (senal == SENAL_REBASE || juego.estado != estado_anterior) {
            estado_anterior = juego.estado;
            if (juego.estado == JUEGO_JUGANDO) render_iniciar_partida(&juego);
            else                               render_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            continue;
        }

        // --- Pantallas que no son criticas en fps: redibujo completo ---
        if (juego.estado != JUEGO_JUGANDO) {
            render_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            continue;
        }

        // --- Partida en curso: SOLO lo que cambio, por DMA ---
        RectSucio rects[RECTS_SUCIOS_MAX];
        int n = render_dibujar_incremental(&juego, rects);
        for (int i = 0; i < n; i++)
            pantalla_enviar_rect(rects[i].x, rects[i].y, rects[i].ancho, rects[i].alto);
    }
}
