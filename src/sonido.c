#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include "sonido.h"
#include "configuracion.h"

// El PWM cuenta de 0 a WRAP y vuelve a empezar; cada vuelta es un ciclo de la
// onda cuadrada. Con 4095 pasos hay resolucion de sobra para afinar las notas.
#define WRAP        4095

// Ciclo de trabajo: que fraccion de cada ciclo esta el pin en alto. El maximo
// volumen es el 50 %; bajarlo hace la onda mas estrecha y el pitido mas suave.
#define VOLUMEN     ((WRAP + 1) / 8)

static uint slice;                  // el RP2040 agrupa los pines de PWM en
                                    // "slices"; hay que saber cual toca
static absolute_time_t fin_nota;    // cuando hay que callar
static bool sonando = false;

void sonido_iniciar(void) {
    gpio_set_function(PIN_BUZZER, GPIO_FUNC_PWM);
    slice = pwm_gpio_to_slice_num(PIN_BUZZER);
    pwm_set_wrap(slice, WRAP);
    pwm_set_gpio_level(PIN_BUZZER, 0);
    pwm_set_enabled(slice, true);
    fin_nota = get_absolute_time();
}

void sonido_silencio(void) {
    pwm_set_gpio_level(PIN_BUZZER, 0);   // duty 0 = pin siempre abajo
    sonando = false;
}

void sonido_tono(unsigned hz, unsigned ms) {
    if (hz == 0) { sonido_silencio(); return; }

    // La frecuencia de salida es:  f = reloj / (divisor * (WRAP + 1))
    // Despejamos el divisor, que es lo unico que podemos ajustar por nota.
    float divisor = (float)clock_get_hz(clk_sys) / (float)(hz * (WRAP + 1));
    if (divisor < 1.0f)   divisor = 1.0f;      // limites del hardware:
    if (divisor > 255.0f) divisor = 255.0f;    // el divisor va de 1 a 255

    pwm_set_clkdiv(slice, divisor);
    pwm_set_gpio_level(PIN_BUZZER, VOLUMEN);

    fin_nota = make_timeout_time_ms(ms);
    sonando = true;
}

void sonido_actualizar(void) {
    if (sonando && time_reached(fin_nota)) sonido_silencio();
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
