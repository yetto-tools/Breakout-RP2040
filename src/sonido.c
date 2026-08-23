#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "sonido.h"
#include "sonido.pio.h"
#include "configuracion.h"

// El programa de PIO fija el ciclo de trabajo en 4/32 (ver sonido.pio); la
// frecuencia depende solo del divisor de reloj de la maquina de estados:
//   f = reloj_sistema / (divisor * CICLOS_POR_PERIODO)
#define CICLOS_POR_PERIODO   32

static PIO pio_sonido;
static uint sm_sonido;
static uint offset_sonido;

// Cuando una nota cumple su tiempo, la calla una alarma de hardware: no hace
// falta que el bucle principal este preguntando por ella en cada vuelta.
static alarm_id_t alarma_actual = 0;

static int64_t alarma_apagar(alarm_id_t id, void *contexto) {
    (void)id; (void)contexto;
    sonido_silencio();
    return 0;   // no repetir
}

void sonido_iniciar(void) {
    pio_sonido = pio0;
    offset_sonido = pio_add_program(pio_sonido, &squarewave_program);
    sm_sonido = pio_claim_unused_sm(pio_sonido, true);
    squarewave_program_init(pio_sonido, sm_sonido, offset_sonido, PIN_BUZZER);
    sonido_silencio();
}

void sonido_silencio(void) {
    pio_sm_set_enabled(pio_sonido, sm_sonido, false);
    pio_sm_exec(pio_sonido, sm_sonido, pio_encode_set(pio_pins, 0));   // deja el pin abajo

    if (alarma_actual > 0) {
        cancel_alarm(alarma_actual);
        alarma_actual = 0;
    }
}

void sonido_tono(unsigned hz, unsigned ms) {
    if (hz == 0) { sonido_silencio(); return; }

    if (alarma_actual > 0) {
        cancel_alarm(alarma_actual);
        alarma_actual = 0;
    }

    // Despejamos el divisor de la formula de arriba. Limites del hardware:
    // el divisor de PIO va de 1 a 65536 (16 bits enteros + 8 fraccionarios).
    float divisor = (float)clock_get_hz(clk_sys) / ((float)hz * CICLOS_POR_PERIODO);
    if (divisor < 1.0f)     divisor = 1.0f;
    if (divisor > 65536.0f) divisor = 65536.0f;

    pio_sm_set_enabled(pio_sonido, sm_sonido, false);
    pio_sm_set_clkdiv(pio_sonido, sm_sonido, divisor);
    pio_sm_exec(pio_sonido, sm_sonido, pio_encode_jmp(offset_sonido));   // vuelve al principio del programa
    pio_sm_restart(pio_sonido, sm_sonido);        // limpia el estado interno (no el PC ni el divisor)
    pio_sm_clkdiv_restart(pio_sonido, sm_sonido); // arranca el divisor en fase 0: cada nota empieza igual
    pio_sm_set_enabled(pio_sonido, sm_sonido, true);

    alarma_actual = add_alarm_in_ms(ms, alarma_apagar, NULL, false);
}

void sonido_melodia(const Nota *notas, int cantidad) {
    for (int i = 0; i < cantidad; i++) {
        // Se corta la nota un poco antes de que acabe su hueco: ese silencio
        // minimo es lo que hace que dos notas iguales seguidas se distingan.
        unsigned suena = notas[i].ms * 85 / 100;

        sonido_tono(notas[i].hz, notas[i].ms);
        sleep_ms(suena);
        sonido_silencio();
        sleep_ms(notas[i].ms - suena);
    }
}
