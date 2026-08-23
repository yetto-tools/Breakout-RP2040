// ============================================================================
//  BREAKOUT - RP2040 + TFT ST7789U3 240x280 RGB565 (SPI) + joystick analogico
//  C puro, Pico SDK 2.3.0
//
//  Este archivo es la RAIZ DE COMPOSICION: enciende el hardware y ejecuta el
//  bucle principal. No contiene reglas del juego ni codigo de dibujo; solo
//  coordina los modulos. Deberia caber entero en una pantalla.
//
//  MAPA DE MODULOS (de abajo hacia arriba)
//
//    src/configuracion.h  pines y medidas del hardware
//    src/st7789.*         driver generico del controlador ST7789 (SPI)
//    src/lienzo.*         framebuffer RGB565 en RAM + pixeles y rectangulos
//    src/fuente.*         fuente 5x7, escribe texto en el lienzo
//    src/sprites.*        bitmaps RGB565 dibujados a mano (pelota)
//    src/pantalla.*       adaptador: vuelca el lienzo al ST7789 por SPI
//    src/entrada.*        joystick: eje X por ADC y boton por GPIO
//    src/juego.*          las reglas. NO incluye nada del Pico SDK
//    src/render.*         convierte el estado del juego en pixeles
//    src/sonido.*         buzzer pasivo por PWM
//    src/musica.*         notas y melodias. Son datos: tampoco usa el SDK
//
//  La dependencia va siempre en una direccion: main -> render -> juego, y
//  juego no conoce a nadie. El hardware esta confinado en pantalla.c,
//  entrada.c y este archivo.
//
//  Al empezar una partida hay una cuenta de 1 a 3 (estado JUEGO_CUENTA).
//
//  CONTROLES
//    joystick eje Y  mueve la paleta (ver main: se elige el eje ahi)
//    boton SW        empieza la partida / pausa y reanuda
//
//  UN FRAME
//    1. leer el joystick            (entrada)
//    2. avanzar la simulacion       (juego)
//    3. pintar el estado en RAM     (render -> lienzo)
//    4. volcar el lienzo al TFT     (pantalla)
//
//  CONEXIONES: ver src/configuracion.h
// ============================================================================

#include "pico/stdlib.h"
#include <stdlib.h>
#include "juego.h"
#include "render.h"
#include "lienzo.h"
#include "pantalla.h"
#include "entrada.h"
#include "sonido.h"
#include "musica.h"

#define MS_MENU             30    // menu y pausa no necesitan ir rapido
#define MS_PAUSA_VIDA      700    // tiempo para leer "VIDA MENOS"
#define MS_MELODIA_VIDA    320    // lo que dura MELODIA_VIDA_PERDIDA
#define MS_CUENTA          600    // cuanto se ve cada numero de la cuenta
#define FPS_OBJETIVO        60
#define US_FRAME            (1000000 / FPS_OBJETIVO)

// Una actualizacion parcial se expresa como franjas horizontales. Al ocupar
// todo el ancho, cada franja es contigua en el framebuffer y sale por DMA sin
// copiarla. Cuatro alcanzan para pelota, paleta, ladrillos y marcador.
typedef struct {
    int y0;                 // inclusivo
    int y1;                 // exclusivo
} BandaSucia;

static void agregar_banda(BandaSucia *bandas, int *cantidad, int y0, int y1) {
    if (y0 < 0) y0 = 0;
    if (y1 > ALTO) y1 = ALTO;
    if (y0 >= y1) return;

    // Une bandas solapadas o contiguas para no repetir ventanas SPI.
    for (int i = 0; i < *cantidad; i++) {
        if (y1 < bandas[i].y0 || y0 > bandas[i].y1) continue;
        if (y0 < bandas[i].y0) bandas[i].y0 = y0;
        if (y1 > bandas[i].y1) bandas[i].y1 = y1;

        // La ampliacion puede alcanzar otra banda que antes estaba separada.
        for (int j = i + 1; j < *cantidad; ) {
            if (bandas[i].y1 < bandas[j].y0 ||
                bandas[i].y0 > bandas[j].y1) {
                j++;
                continue;
            }
            if (bandas[j].y0 < bandas[i].y0) bandas[i].y0 = bandas[j].y0;
            if (bandas[j].y1 > bandas[i].y1) bandas[i].y1 = bandas[j].y1;
            bandas[j] = bandas[--(*cantidad)];
        }
        return;
    }

    bandas[*cantidad].y0 = y0;
    bandas[*cantidad].y1 = y1;
    (*cantidad)++;
}

static void volcar_cambios(const Juego *antes, const Juego *ahora,
                           EventoJuego evento) {
    BandaSucia bandas[7];
    int cantidad = 0;

    int pelota_antes = antes->pelota_y / 8;
    int pelota_ahora = ahora->pelota_y / 8;
    int pelota_y0 = pelota_antes < pelota_ahora ? pelota_antes : pelota_ahora;
    int pelota_y1 = pelota_antes > pelota_ahora ? pelota_antes : pelota_ahora;
    agregar_banda(bandas, &cantidad, pelota_y0, pelota_y1 + PELOTA_TAM);

    if (antes->pelota2_activa)
        agregar_banda(bandas, &cantidad, antes->pelota2_y / 8,
                      antes->pelota2_y / 8 + PELOTA_TAM);
    if (ahora->pelota2_activa)
        agregar_banda(bandas, &cantidad, ahora->pelota2_y / 8,
                      ahora->pelota2_y / 8 + PELOTA_TAM);

    if (antes->paleta_x != ahora->paleta_x ||
        antes->paleta_ancho != ahora->paleta_ancho)
        agregar_banda(bandas, &cantidad, PALETA_Y, PALETA_Y + PALETA_ALTO);

    if (antes->powerup_tipo != POWERUP_NINGUNO)
        agregar_banda(bandas, &cantidad, antes->powerup_y,
                      antes->powerup_y + POWERUP_TAM);
    if (ahora->powerup_tipo != POWERUP_NINGUNO)
        agregar_banda(bandas, &cantidad, ahora->powerup_y,
                      ahora->powerup_y + POWERUP_TAM);

    if (evento & EVENTO_LADRILLO) {
        int ladrillos_alto = LADRILLO_FILAS * LADRILLO_ALTO +
                             (LADRILLO_FILAS - 1) * LADRILLO_SEPARACION;
        agregar_banda(bandas, &cantidad, LADRILLO_Y,
                      LADRILLO_Y + ladrillos_alto);
        agregar_banda(bandas, &cantidad, MARGEN_SEGURO_Y, MURO_SUPERIOR);
    }


    if (evento & (EVENTO_POWERUP | EVENTO_POWERUP_MALO))
        agregar_banda(bandas, &cantidad, MARGEN_SEGURO_Y, MURO_SUPERIOR);

    const uint16_t *buffer = lienzo_buffer();
    for (int i = 0; i < cantidad; i++)
        pantalla_volcar_banda(buffer, bandas[i].y0,
                              bandas[i].y1 - bandas[i].y0);
}

// Traduce lo que ha pasado en el juego a lo que se oye. Vive aqui, en la
// raiz de composicion, porque es el unico sitio que conoce a la vez las
// reglas (juego.h) y el altavoz (sonido.h). Si algun dia quitas el buzzer,
// se borra esta funcion y no hay que tocar juego.c.
static void sonar_eventos(EventoJuego evento) {
    // Solo un efecto por frame, del mas importante al menos: si en el mismo
    // paso rompes un ladrillo y tocas un muro, se oye el ladrillo.
    if      (evento & EVENTO_POWERUP_MALO)
        sonido_tono(EFECTO_POWERUP_MALO_HZ, EFECTO_POWERUP_MALO_MS);
    else if (evento & EVENTO_POWERUP)  sonido_tono(EFECTO_POWERUP_HZ,  EFECTO_POWERUP_MS);
    else if (evento & EVENTO_LADRILLO) sonido_tono(EFECTO_LADRILLO_HZ, EFECTO_LADRILLO_MS);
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

// El marco del campo (ver pantalla_dibujar_borde) solo tiene sentido con la
// partida en pantalla: jugando o pausada a media partida. En menu, cuenta
// atras, derrota o victoria se apaga.
static bool es_modo_juego(EstadoJuego estado) {
    return estado == JUEGO_JUGANDO || estado == JUEGO_PAUSADO;
}

int main(void) {
    stdio_init_all();

    // pantalla_iniciar() habla ahora con el ST7796S 480x320 (unico panel
    // fisico conectado) y centra el lienzo de 240x280 dentro de el; ver
    // src/pantalla.c.
    pantalla_iniciar();
    entrada_iniciar();
    sonido_iniciar();

    // El ruido de los ADC y el instante de arranque evitan la misma secuencia
    // de power-ups en cada encendido.
    srand(time_us_32() ^ (uint32_t)entrada_eje_x() ^
          ((uint32_t)entrada_eje_y() << 12));

    lienzo_limpiar();
    pantalla_volcar(lienzo_buffer());   // arranca con la pantalla en negro

    Juego juego;
    juego_iniciar(&juego);

    sonido_melodia(MELODIA_INICIO, MELODIA_INICIO_N);

    EstadoJuego estado_anterior = juego.estado;

    while (true) {
        sonido_actualizar();      // calla la nota que ya cumplio su tiempo

        bool pulsado = entrada_boton_pulsado();

        // --- Pausa: el mismo boton congela y reanuda la partida ---
        if (pulsado && (juego.estado == JUEGO_JUGANDO ||
                        juego.estado == JUEGO_PAUSADO)) {
            juego_alternar_pausa(&juego);
            pulsado = false;   // el flanco se consume aqui: esta pulsacion no
                               // debe contar ademas como "empezar partida"
        }

        // --- Musica y marco del campo al cambiar de pantalla, una sola vez ---
        if (juego.estado != estado_anterior) {
            sonar_estado(juego.estado);
            if (es_modo_juego(juego.estado) != es_modo_juego(estado_anterior))
                pantalla_dibujar_borde(es_modo_juego(juego.estado));
            estado_anterior = juego.estado;
        }

        // --- Cuenta atras: 1, 2, 3 y a jugar ---
        // Va antes del bloque de menu porque tiene su propio ritmo: cada
        // numero se ve un tiempo fijo y no espera a que pulses nada.
        if (juego.estado == JUEGO_CUENTA) {
            render_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            if (juego.cuenta < CUENTA_ULTIMO)
                sonido_tono(EFECTO_CUENTA_HZ, EFECTO_CUENTA_MS);
            else
                sonido_tono(EFECTO_ARRANQUE_HZ, EFECTO_ARRANQUE_MS);
            sleep_ms(MS_CUENTA);
            juego_avanzar_cuenta(&juego);
            continue;
        }

        // --- Fuera de partida: menu, pausa, derrota o victoria ---
        if (juego.estado != JUEGO_JUGANDO) {
            render_dibujar(&juego);
            pantalla_volcar(lienzo_buffer());
            if (pulsado) juego_nueva_partida(&juego);
            sleep_ms(MS_MENU);
            continue;
        }

        // --- Partida en curso: un paso de simulacion por vuelta ---
        // Que eje mueve la paleta depende de como este montado el joystick.
        // El menos invierte el sentido: en este montaje, VRy crece hacia el
        // lado contrario al que esperamos, y sin el la paleta va al reves.
        absolute_time_t inicio_frame = get_absolute_time();
        Juego juego_anterior = juego;
        EventoJuego evento = juego_actualizar(&juego, -entrada_eje_y());

        if (evento & EVENTO_VIDA_PERDIDA) {
            render_vida_perdida(&juego);
            pantalla_volcar(lienzo_buffer());
            // La melodia ya ocupa parte de la pausa; se espera solo el resto.
            sonido_melodia(MELODIA_VIDA_PERDIDA, MELODIA_VIDA_PERDIDA_N);
            sleep_ms(MS_PAUSA_VIDA - MS_MELODIA_VIDA);
            juego_sacar_pelota(&juego);   // la espera es cosa del hardware,
            continue;                     // por eso no vive dentro de juego.c
        }

        sonar_eventos(evento);

        render_dibujar(&juego);
        if (juego.estado != JUEGO_JUGANDO)
            pantalla_volcar(lienzo_buffer());
        else
            volcar_cambios(&juego_anterior, &juego, evento);

        // Mantiene constantes tanto los FPS como la velocidad de la pelota.
        int64_t usados = absolute_time_diff_us(inicio_frame, get_absolute_time());
        if (usados < US_FRAME) sleep_us((uint64_t)(US_FRAME - usados));
    }
}
