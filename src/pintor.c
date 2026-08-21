#include "pico/multicore.h"
#include "pico/util/queue.h"
#include "pico/flash.h"
#include "pintor.h"
#include "render.h"
#include "pantalla.h"
#include "lienzo.h"

// Cuantos frames caben esperando. Con dos basta: el nucleo 0 produce uno cada
// 28 ms y el nucleo 1 tarda lo mismo en volcarlo. Una cola mas larga solo
// serviria para pintar frames viejos, que es peor que saltarselos.
#define CUADROS_EN_COLA   2

// Lo que viaja de un nucleo al otro: una COPIA del estado, no un puntero. Si
// pasaramos el puntero, el nucleo 0 seguiria moviendo la pelota mientras el 1
// la dibuja, y saldrian frames con la mitad de la jugada vieja y la mitad
// nueva. Copiar 60 y pico bytes cuesta menos que cualquier cerrojo.
typedef struct {
    Juego juego;
    int   record;
    bool  vida_perdida;
} Cuadro;

static queue_t cola;
static volatile uint32_t latidos = 0;

// El programa del segundo nucleo, entero. No sale nunca de aqui.
static void nucleo1_principal(void) {
    // Sin esto, cuando el nucleo 0 grabe el record se colgaria la placa: para
    // escribir en flash hay que dejarla inaccesible un momento, y este nucleo
    // esta ejecutando codigo desde ahi. Esta llamada lo apunta como "victima"
    // del bloqueo: el SDK lo aparcara y lo despertara al terminar.
    flash_safe_execute_core_init();

    while (true) {
        Cuadro c;
        queue_remove_blocking(&cola, &c);   // duerme hasta que haya trabajo

        if (c.vida_perdida) render_vida_perdida(&c.juego);
        else                render_dibujar(&c.juego, c.record);

        pantalla_volcar_async(lienzo_buffer());
        latidos++;                          // "he pintado un frame mas"
    }
}

void pintor_iniciar(void) {
    pantalla_iniciar();
    lienzo_limpiar();
    pantalla_volcar(lienzo_buffer());       // arranca con el panel en negro

    // La cola se prepara ANTES de lanzar el nucleo, o lo primero que hara al
    // arrancar sera usar una cola a medio construir.
    queue_init(&cola, sizeof(Cuadro), CUADROS_EN_COLA);
    multicore_launch_core1(nucleo1_principal);
}

bool pintor_dibujar(const Juego *j, int record, bool vida_perdida) {
    Cuadro c;
    c.juego        = *j;                    // la copia, aqui
    c.record       = record;
    c.vida_perdida = vida_perdida;

    // try_add y no add_blocking: si el nucleo 1 va retrasado preferimos perder
    // un frame antes que frenar la simulacion esperandolo.
    return queue_try_add(&cola, &c);
}

uint32_t pintor_latidos(void) {
    return latidos;
}
