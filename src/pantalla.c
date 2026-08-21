#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/dma.h"
#include "pantalla.h"
#include "lienzo.h"
#include "configuracion.h"

// El DMA no copia bytes al bus: escribe en el registro DATA_CMD del I2C, que
// es de 16 bits (byte + banderas). Por eso el paquete no es el lienzo tal
// cual, sino una version ensanchada a uint16_t con la cabecera 0x40 delante y
// el bit STOP marcado en el ultimo dato.
static uint16_t paquete[LIENZO_TAM + 1];
static int canal_dma = -1;
static bool volcando = false;

// Un comando se envia como dos bytes: 0x00 (marca "esto es comando") + valor.
static void comando(uint8_t valor) {
    uint8_t bytes[2] = {0x00, valor};
    i2c_write_blocking(I2C_PUERTO, PANTALLA_DIR, bytes, 2, false);
}

// El DMA termina de llenar el FIFO mucho antes de que el bus acabe de sacar
// los bits: hay que esperar tambien a que el FIFO se vacie y el maestro deje
// de estar activo, o el siguiente comando se mezclaria con los datos.
static bool bus_ocupado(void) {
    i2c_hw_t *hw = i2c_get_hw(I2C_PUERTO);
    return !(hw->status & I2C_IC_STATUS_TFE_BITS) ||
            (hw->status & I2C_IC_STATUS_MST_ACTIVITY_BITS);
}

bool pantalla_ocupada(void) {
    if (!volcando) return false;
    if (dma_channel_is_busy(canal_dma) || bus_ocupado()) return true;
    volcando = false;
    return false;
}

void pantalla_esperar(void) {
    // Con tope: si el panel no contesta (cable suelto, direccion mal), el
    // FIFO se queda atascado y sin este limite el juego se colgaria aqui.
    absolute_time_t limite = make_timeout_time_ms(200);
    while (pantalla_ocupada() && !time_reached(limite)) tight_loop_contents();

    if (volcando) {                       // se agoto el plazo: se aborta
        dma_channel_abort(canal_dma);
        i2c_get_hw(I2C_PUERTO)->clr_tx_abrt;
        volcando = false;
    }
}

void pantalla_iniciar(void) {
    i2c_init(I2C_PUERTO, I2C_HZ);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);              // ademas de las que trae el modulo
    gpio_pull_up(I2C_SCL);

    canal_dma = dma_claim_unused_channel(true);
    paquete[0] = 0x40;                  // "lo que sigue son datos", fijo

    sleep_ms(100);                      // el panel necesita estabilizarse

    static const uint8_t ARRANQUE[] = {
        0xAE,              // display off
        0x20, 0x00,        // modo de direccionamiento: horizontal
        0x40,              // linea de inicio 0
        0xA1,              // segment remap (voltea horizontal)
        0xA8, 0x3F,        // multiplex ratio = 64 filas
        0xC8,              // COM scan remap (voltea vertical)
        0xD3, 0x00,        // display offset
        0xDA, 0x12,        // COM pins alternativo (obligatorio en 128x64)
        0xD5, 0x80,        // divisor de reloj
        0xD9, 0xF1,        // precarga
        0xDB, 0x40,        // nivel VCOM
        0x81, 0xCF,        // contraste
        0xA4,              // la salida sigue a la RAM
        0xA6,              // normal (no invertido)
        0x8D, 0x14,        // charge pump ON
        0xAF               // display on
    };
    for (unsigned i = 0; i < sizeof(ARRANQUE); i++) comando(ARRANQUE[i]);
}

void pantalla_volcar_async(const uint8_t *buffer) {
    pantalla_esperar();   // no se puede tocar el paquete mientras se envia

    comando(0x21); comando(0); comando(ANCHO - 1);   // rango de columnas
    comando(0x22); comando(0); comando(7);           // rango de paginas

    // Ensanchar a 16 bits cuesta unos microsegundos; lo que costaba de verdad
    // (los ~23 ms del bus a 400 kHz) es lo que ahora se lleva el DMA.
    for (int i = 0; i < LIENZO_TAM; i++) paquete[i + 1] = buffer[i];
    paquete[LIENZO_TAM] |= I2C_IC_DATA_CMD_STOP_BITS;   // cierra la trama

    dma_channel_config cfg = dma_channel_get_default_config(canal_dma);
    channel_config_set_transfer_data_size(&cfg, DMA_SIZE_16);
    channel_config_set_read_increment(&cfg, true);
    channel_config_set_write_increment(&cfg, false);
    channel_config_set_dreq(&cfg, i2c_get_dreq(I2C_PUERTO, true));

    volcando = true;
    dma_channel_configure(canal_dma, &cfg,
                          &i2c_get_hw(I2C_PUERTO)->data_cmd,   // destino fijo
                          paquete,                             // origen
                          LIENZO_TAM + 1,
                          true);                               // arranca ya
}

void pantalla_volcar(const uint8_t *buffer) {
    pantalla_volcar_async(buffer);
    pantalla_esperar();
}
