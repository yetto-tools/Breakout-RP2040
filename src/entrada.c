#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/dma.h"
#include "hardware/sync.h"
#include "entrada.h"
#include "configuracion.h"

#define ADC_CANAL_X   0        // GP26 = ADC0
#define ADC_CANAL_Y   1        // GP27 = ADC1
#define ADC_CENTRO    2048     // mitad de la escala de 12 bits
#define MUESTRAS      8        // lecturas que se promedian por eje
#define REPOSO_FRAMES 2        // frames seguidos en reposo para rearmar

// Escritas dentro de la interrupcion, leidas en el bucle principal: 'volatile'
// evita que el compilador se guarde el valor en un registro y no vuelva a
// mirar la memoria.
static volatile bool flanco = false;
static volatile bool esperando_suelta = false;

// El pulsador es mecanico y rebota DOS veces por gesto: al cerrarse y al
// abrirse. Los dos rebotes generan rafagas de flancos de bajada, que es lo
// que mira esta interrupcion.
//
// Antes esto se filtraba con una ventana de tiempo desde el primer flanco.
// Eso tapaba el rebote de cierre, pero no el de APERTURA: al soltar habian
// pasado de sobra los 40 ms de la ventana, asi que el rebote colaba como una
// segunda pulsacion. En la pausa se veia clarisimo: entraba y salia en el
// mismo gesto, y parecia que se desactivaba sola.
//
// Ahora no se cuenta tiempo: aceptada una pulsacion, no se admite otra hasta
// que el pin vuelve a reposo de forma estable (ver entrada_boton_pulsado).
// Asi da igual cuanto se mantenga pulsado el boton.
static void al_pulsar(uint gpio, uint32_t eventos) {
    (void)gpio; (void)eventos;
    if (esperando_suelta) return;   // rebote, de cierre o de apertura
    esperando_suelta = true;
    flanco = true;
}

// --- ADC en modo round-robin, volcado a RAM por DMA ---
//
// adc_read() bloquea: pide una conversion y se queda esperando a que el ADC
// termine, unos microsegundos por lectura. Promediar 8 muestras "a mano" son
// 8 esperas seguidas. Aqui el ADC se deja corriendo SOLO, alternando entre
// los dos canales del joystick, y el DMA va sacando cada resultado de su FIFO
// sin que la CPU intervenga. entrada_eje_x/y() nunca esperan: leen el ultimo
// promedio ya calculado y, de paso, comprueban si hay una tanda nueva lista.
//
// Las muestras llegan intercaladas X,Y,X,Y,... porque el round-robin arranca
// en el canal que se seleccione antes de encenderlo (ver lanzar_captura), y
// visita los canales activos en orden.
static uint16_t muestras[MUESTRAS * 2];
static int canal_dma;
static int promedio_x = 0;
static int promedio_y = 0;

// Vacia el FIFO de conversiones viejas, arranca el DMA para la proxima tanda
// y pone el ADC a convertir solo, sin que nadie tenga que pedirle nada.
static void lanzar_captura(void) {
    adc_fifo_drain();
    adc_select_input(ADC_CANAL_X);   // el round-robin empieza aqui

    dma_channel_config cfg = dma_channel_get_default_config(canal_dma);
    channel_config_set_transfer_data_size(&cfg, DMA_SIZE_16);
    channel_config_set_read_increment(&cfg, false);   // siempre el mismo FIFO
    channel_config_set_write_increment(&cfg, true);
    channel_config_set_dreq(&cfg, DREQ_ADC);          // el ADC marca el ritmo

    dma_channel_configure(canal_dma, &cfg, muestras, &adc_hw->fifo,
                          MUESTRAS * 2, true);
    adc_run(true);
}

// Si la tanda en curso ya esta completa, la promedia y lanza la siguiente.
// Si no, no hace nada: entrada_eje_x/y() siguen devolviendo el promedio
// anterior mientras tanto, que es un frame de retraso como mucho.
static void recoger_si_lista(void) {
    if (dma_channel_is_busy(canal_dma)) return;

    adc_run(false);   // para las conversiones mientras se hace la media

    uint32_t suma_x = 0, suma_y = 0;
    for (int i = 0; i < MUESTRAS; i++) {
        suma_x += muestras[2 * i];       // pares: canal X
        suma_y += muestras[2 * i + 1];   // impares: canal Y
    }
    promedio_x = (int)(suma_x / MUESTRAS) - ADC_CENTRO;
    promedio_y = (int)(suma_y / MUESTRAS) - ADC_CENTRO;

    lanzar_captura();
}

void entrada_iniciar(void) {
    // El boton se instala PRIMERO y sin depender de nada mas. Si el ADC de
    // mas abajo fallara por lo que sea, el juego se jugaria con la paleta
    // quieta, pero el boton (empezar, pausar) seguiria respondiendo. Antes
    // el boton se instalaba al final, detras de una espera del ADC sin
    // limite: si esa espera no terminaba nunca, el programa se colgaba ahi
    // y el boton no llegaba a existir. Con esto ya no puede pasar.
    gpio_init(PIN_SW);
    gpio_set_dir(PIN_SW, GPIO_IN);
    gpio_pull_up(PIN_SW);      // sin pulsar lee 1, pulsado lee 0

    // Flanco de BAJADA porque con la pull-up el pin cae a 0 al pulsar. El
    // juego ya no tiene que sondear el pin: si se pulsa mientras la CPU esta
    // ocupada, la interrupcion lo apunta igual y no se pierde.
    gpio_set_irq_enabled_with_callback(PIN_SW, GPIO_IRQ_EDGE_FALL, true,
                                       al_pulsar);

    adc_init();
    adc_gpio_init(PIN_VRX);
    adc_gpio_init(PIN_VRY);

    // Bits 0 y 1: los dos canales del joystick (ver ADC_CANAL_X/Y). El ADC
    // los visita uno tras otro sin que nadie se lo pida cada vez.
    adc_set_round_robin(0x3);
    adc_fifo_setup(true,    // activa el FIFO
                   true,    // pide DREQ: asi el DMA sabe cuando hay dato
                   1,       // umbral: un dato ya dispara el DREQ
                   false,   // no hace falta el bit de error en el FIFO
                   false);  // sin desplazar: se quieren los 12 bits enteros

    canal_dma = dma_claim_unused_channel(true);
    lanzar_captura();

    // Solo aqui, una vez, se espera a la primera tanda: sin esto la paleta
    // arrancaria centrada en un dato basura el primer instante. Con un tope,
    // igual que pantalla_esperar(): si el ADC no completa a tiempo (algo
    // fuera de lo normal), se sigue con promedio_x/y en 0 (joystick centrado,
    // paleta quieta) en vez de dejar el programa entero colgado aqui.
    absolute_time_t limite = make_timeout_time_ms(50);
    while (dma_channel_is_busy(canal_dma) && !time_reached(limite))
        tight_loop_contents();
    if (!dma_channel_is_busy(canal_dma)) recoger_si_lista();
}

int entrada_eje_x(void) { recoger_si_lista(); return promedio_x; }
int entrada_eje_y(void) { recoger_si_lista(); return promedio_y; }

bool entrada_boton_pulsado(void) {
    // Se llama una vez por frame, asi que sirve tambien para vigilar cuando el
    // boton vuelve a reposo. Con la pull-up, en reposo el pin lee 1.
    //
    // Se exigen REPOSO_FRAMES lecturas altas SEGUIDAS, no una: el rebote de
    // apertura dura unos pocos milisegundos y una sola lectura podria caer
    // justo en un pico alto de ese rebote y rearmar demasiado pronto. Dos
    // frames son ~56 ms de pin quieto, de sobra para cualquier pulsador y muy
    // por debajo de lo que tarda nadie en pulsar dos veces a proposito.
    static int lecturas_altas = 0;

    // Mirar la bandera y borrarla son dos operaciones: si la interrupcion cae
    // justo en medio, esa pulsacion se perderia. Apagar las interrupciones el
    // par de instrucciones que dura la comprobacion lo hace indivisible.
    uint32_t estado = save_and_disable_interrupts();
    bool hubo = flanco;
    flanco = false;

    if (esperando_suelta) {
        if (gpio_get(PIN_SW)) {
            if (++lecturas_altas >= REPOSO_FRAMES) {
                esperando_suelta = false;
                lecturas_altas = 0;
            }
        } else {
            lecturas_altas = 0;    // sigue pulsado: se empieza a contar de cero
        }
    }

    restore_interrupts(estado);
    return hubo;
}
