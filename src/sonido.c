#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include "sonido.h"
#include "configuracion.h"

// Ciclo de trabajo: que fraccion de cada periodo esta el pin en alto. El
// maximo volumen es el 50 %; una fraccion mas estrecha suena mas flojo.
#define VOLUMEN_DIVISOR   8

static uint slice;                  // el RP2040 agrupa los pines de PWM en
                                    // "slices"; hay que saber cual toca

static absolute_time_t fin_nota;    // cuando hay que callar la nota actual
static absolute_time_t fin_hueco;   // cuando arranca la siguiente
static bool sonando = false;

// Melodia en curso. Si 'melodia' es NULL no hay ninguna sonando: las melodias
// ya NO bloquean, avanzan nota a nota desde sonido_actualizar().
static const Nota *melodia = NULL;
static int melodia_total = 0;
static int melodia_indice = 0;

void sonido_iniciar(void) {
    gpio_set_function(PIN_BUZZER, GPIO_FUNC_PWM);
    slice = pwm_gpio_to_slice_num(PIN_BUZZER);
    pwm_set_gpio_level(PIN_BUZZER, 0);
    pwm_set_enabled(slice, true);
    fin_nota  = get_absolute_time();
    fin_hueco = get_absolute_time();
}

void sonido_silencio(void) {
    pwm_set_gpio_level(PIN_BUZZER, 0);   // duty 0 = pin siempre abajo
    sonando = false;
}

// Pone el PWM a la frecuencia pedida. El contador da una vuelta completa por
// cada ciclo de la onda cuadrada, asi que hay que repartir los ciclos de reloj
// de un periodo entre el divisor (1..255) y el wrap (hasta 65535):
//
//     ciclos = reloj / hz = divisor * (wrap + 1)
//
// Calcular el wrap en vez de fijarlo es lo que permite cambiar la frecuencia
// del sistema (ver set_sys_clock_khz en main) sin que las notas graves se
// salgan del rango del divisor.
static void afinar(unsigned hz) {
    uint32_t ciclos  = clock_get_hz(clk_sys) / hz;
    uint32_t divisor = ciclos / 65536u + 1u;          // el minimo que encaja
    if (divisor > 255u) divisor = 255u;               // limite del hardware

    uint32_t wrap = ciclos / divisor;
    if (wrap < 2u)     wrap = 2u;
    if (wrap > 65535u) wrap = 65535u;

    pwm_set_clkdiv_int_frac(slice, (uint8_t)divisor, 0);
    pwm_set_wrap(slice, (uint16_t)(wrap - 1));
    pwm_set_gpio_level(PIN_BUZZER, (uint16_t)(wrap / VOLUMEN_DIVISOR));
}

void sonido_tono(unsigned hz, unsigned ms) {
    melodia = NULL;      // un efecto corta la melodia: solo suena una cosa
    if (hz == 0) { sonido_silencio(); return; }

    afinar(hz);
    fin_nota  = make_timeout_time_ms(ms);
    fin_hueco = fin_nota;
    sonando   = true;
}

// Arranca la nota que toca de la melodia y deja programados los dos tiempos:
// cuando callar y cuando empezar la siguiente. El silencio entre medias es lo
// que hace que dos notas iguales seguidas se distingan.
static void arrancar_nota(void) {
    const Nota *n = &melodia[melodia_indice++];
    unsigned suena = n->ms * 85 / 100;

    if (n->hz == 0) sonido_silencio();
    else          { afinar(n->hz); sonando = true; }

    fin_nota  = make_timeout_time_ms(suena);
    fin_hueco = make_timeout_time_ms(n->ms);
}

void sonido_melodia(const Nota *notas, int cantidad) {
    if (cantidad <= 0) return;
    melodia        = notas;
    melodia_total  = cantidad;
    melodia_indice = 0;
    arrancar_nota();
}

bool sonido_ocupado(void) {
    return melodia != NULL;
}

void sonido_actualizar(void) {
    if (sonando && time_reached(fin_nota)) sonido_silencio();

    if (melodia && time_reached(fin_hueco)) {
        if (melodia_indice < melodia_total) arrancar_nota();
        else                                melodia = NULL;
    }
}
