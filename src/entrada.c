#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/gpio.h"
#include "entrada.h"
#include "configuracion.h"

#define ADC_CANAL_X   0        // GP26 = ADC0
#define ADC_CANAL_Y   1        // GP27 = ADC1
#define ADC_CENTRO    2048     // mitad de la escala de 12 bits
#define REBOTE_US     30000    // ignora flancos mas seguidos que esto: rebote mecanico

static volatile bool pulsacion_pendiente = false;
static absolute_time_t ultimo_flanco;

// Se ejecuta en interrupcion, en el instante exacto en que el pin cae a 0
// (pulsado, por el pull-up). Antes el flanco se detectaba a mano comparando
// el nivel entre una vuelta del bucle y la siguiente; con la pantalla
// enviandose ahora por DMA en segundo plano, cada vuelta del bucle tarda un
// tiempo distinto, y una interrupcion no depende de cuando se pregunte: no
// se pierde una pulsacion corta aunque el bucle este ocupado.
static void boton_callback(uint gpio, uint32_t eventos) {
    if (gpio != PIN_SW) return;

    absolute_time_t ahora = get_absolute_time();
    if (absolute_time_diff_us(ultimo_flanco, ahora) < REBOTE_US) return;
    ultimo_flanco = ahora;

    pulsacion_pendiente = true;
}

void entrada_iniciar(void) {
    adc_init();
    adc_gpio_init(PIN_VRX);
    adc_gpio_init(PIN_VRY);

    gpio_init(PIN_SW);
    gpio_set_dir(PIN_SW, GPIO_IN);
    gpio_pull_up(PIN_SW);      // sin pulsar lee 1, pulsado lee 0

    ultimo_flanco = get_absolute_time();
    gpio_set_irq_enabled_with_callback(PIN_SW, GPIO_IRQ_EDGE_FALL, true, &boton_callback);
}

// El ADC es de 12 bits: adc_read() da 0..4095 y en reposo ronda 2048.
// Restando el centro la escala queda con signo, que es mas comodo de usar.
static int leer_eje(unsigned canal) {
    adc_select_input(canal);
    return (int)adc_read() - ADC_CENTRO;
}

int entrada_eje_x(void) { return leer_eje(ADC_CANAL_X); }
int entrada_eje_y(void) { return leer_eje(ADC_CANAL_Y); }

bool entrada_boton_pulsado(void) {
    if (!pulsacion_pendiente) return false;
    pulsacion_pendiente = false;
    return true;
}
