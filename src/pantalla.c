#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "pantalla.h"
#include "lienzo.h"
#include "configuracion.h"

// Un comando se envia como dos bytes: 0x00 (marca "esto es comando") + valor.
static void comando(uint8_t valor) {
    uint8_t paquete[2] = {0x00, valor};
    i2c_write_blocking(I2C_PUERTO, PANTALLA_DIR, paquete, 2, false);
}

void pantalla_iniciar(void) {
    i2c_init(I2C_PUERTO, I2C_HZ);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);              // ademas de las que trae el modulo
    gpio_pull_up(I2C_SCL);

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

void pantalla_volcar(const uint8_t *buffer) {
    comando(0x21); comando(0); comando(ANCHO - 1);   // rango de columnas
    comando(0x22); comando(0); comando(7);           // rango de paginas

    // Un byte de cabecera (0x40 = "lo que sigue son datos") + el buffer.
    static uint8_t paquete[LIENZO_TAM + 1];
    paquete[0] = 0x40;
    memcpy(paquete + 1, buffer, LIENZO_TAM);
    i2c_write_blocking(I2C_PUERTO, PANTALLA_DIR, paquete, LIENZO_TAM + 1, false);
}
