#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "entrada.h"
#include "configuracion.h"

#define ADC_CANAL_X   0        // GP26 = ADC0
#define ADC_CANAL_Y   1        // GP27 = ADC1
#define ADC_CENTRO    2048     // mitad de la escala de 12 bits

void entrada_iniciar(void) {
    adc_init();
    adc_gpio_init(PIN_VRX);
    adc_gpio_init(PIN_VRY);

    gpio_init(PIN_SW);
    gpio_set_dir(PIN_SW, GPIO_IN);
    gpio_pull_up(PIN_SW);      // sin pulsar lee 1, pulsado lee 0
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
    static bool anterior = false;
    bool ahora = !gpio_get(PIN_SW);          // logica invertida por el pull-up
    bool flanco = (ahora && !anterior);
    anterior = ahora;
    return flanco;
}

bool entrada_boton_activo(void) {
    return !gpio_get(PIN_SW);
}
