#include "st7789.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "hardware/dma.h"

// Offset del panel 240x280 (imagen centrada en la GRAM de 240x320).
#define X_OFFSET 0
#define Y_OFFSET 20

// Comandos ST7789
#define ST7789_SWRESET      0x01
#define ST7789_SLPOUT       0x11
#define ST7789_NORON        0x13
#define ST7789_INVON        0x21
#define ST7789_DISPON       0x29
#define ST7789_CASET        0x2A
#define ST7789_RASET        0x2B
#define ST7789_RAMWR        0x2C
#define ST7789_MADCTL       0x36
#define ST7789_COLMOD       0x3A
#define ST7789_PORCTRL      0xB2
#define ST7789_GCTRL        0xB7
#define ST7789_VCOMS        0xBB
#define ST7789_LCMCTRL      0xC0
#define ST7789_VDVVRHEN     0xC2
#define ST7789_VRHS         0xC3
#define ST7789_VDVS         0xC4
#define ST7789_FRCTRL2      0xC6
#define ST7789_PWCTRL1      0xD0
#define ST7789_PVGAMCTRL    0xE0
#define ST7789_NVGAMCTRL    0xE1

static spi_inst_t *SPI(ST7789 *d) {
    return (d->config.spi_port == 0) ? spi0 : spi1;
}

static void st7789_reset(ST7789 *display) {
    gpio_put(display->config.pin_rst, 1);
    sleep_ms(50);
    gpio_put(display->config.pin_rst, 0);
    sleep_ms(50);
    gpio_put(display->config.pin_rst, 1);
    sleep_ms(150);
}

void st7789_write_cmd(ST7789 *display, uint8_t cmd) {
    gpio_put(display->config.pin_dc, 0);   // Comando
    gpio_put(display->config.pin_cs, 0);
    spi_write_blocking(SPI(display), &cmd, 1);
    gpio_put(display->config.pin_cs, 1);
}

void st7789_write_data(ST7789 *display, const uint8_t *data, uint32_t len) {
    gpio_put(display->config.pin_dc, 1);   // Datos
    gpio_put(display->config.pin_cs, 0);
    spi_write_blocking(SPI(display), data, len);
    gpio_put(display->config.pin_cs, 1);
}

static void st7789_data1(ST7789 *display, uint8_t d) {
    st7789_write_data(display, &d, 1);
}

void st7789_set_window(ST7789 *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    x0 += X_OFFSET; x1 += X_OFFSET;
    y0 += Y_OFFSET; y1 += Y_OFFSET;

    st7789_write_cmd(display, ST7789_CASET);
    uint8_t col[] = {x0 >> 8, x0 & 0xFF, x1 >> 8, x1 & 0xFF};
    st7789_write_data(display, col, 4);

    st7789_write_cmd(display, ST7789_RASET);
    uint8_t row[] = {y0 >> 8, y0 & 0xFF, y1 >> 8, y1 & 0xFF};
    st7789_write_data(display, row, 4);
}

void st7789_init(ST7789 *display, ST7789_Config config) {
    display->config = config;
    display->dma_tx = dma_claim_unused_channel(true);
    display->dma_ok = 1;

    spi_init(SPI(display), config.baudrate ? config.baudrate : 10 * 1000 * 1000);
    spi_set_format(SPI(display), 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_set_function(config.pin_sck,  GPIO_FUNC_SPI);
    gpio_set_function(config.pin_mosi, GPIO_FUNC_SPI);

    gpio_init(config.pin_dc);   gpio_set_dir(config.pin_dc,  GPIO_OUT);
    gpio_init(config.pin_cs);   gpio_set_dir(config.pin_cs,  GPIO_OUT);
    gpio_init(config.pin_rst);  gpio_set_dir(config.pin_rst, GPIO_OUT);
    gpio_init(config.pin_bl);   gpio_set_dir(config.pin_bl,  GPIO_OUT);

    gpio_put(config.pin_cs, 1);

    st7789_reset(display);

    st7789_write_cmd(display, ST7789_SWRESET);
    sleep_ms(150);

    st7789_write_cmd(display, ST7789_SLPOUT);
    sleep_ms(120);

    st7789_write_cmd(display, ST7789_COLMOD);
    st7789_data1(display, 0x55);                // 16 bits RGB565

    st7789_write_cmd(display, ST7789_MADCTL);
    st7789_data1(display, 0x00);

    st7789_write_cmd(display, ST7789_PORCTRL);
    st7789_write_data(display, (uint8_t[]){0x0C,0x0C,0x00,0x33,0x33}, 5);

    st7789_write_cmd(display, ST7789_GCTRL);
    st7789_data1(display, 0x35);

    st7789_write_cmd(display, ST7789_VCOMS);
    st7789_data1(display, 0x19);

    st7789_write_cmd(display, ST7789_LCMCTRL);
    st7789_data1(display, 0x2C);

    st7789_write_cmd(display, ST7789_VDVVRHEN);
    st7789_data1(display, 0x01);

    st7789_write_cmd(display, ST7789_VRHS);
    st7789_data1(display, 0x12);

    st7789_write_cmd(display, ST7789_VDVS);
    st7789_data1(display, 0x20);

    st7789_write_cmd(display, ST7789_FRCTRL2);
    st7789_data1(display, 0x0F);

    st7789_write_cmd(display, ST7789_PWCTRL1);
    st7789_write_data(display, (uint8_t[]){0xA4,0xA1}, 2);

    st7789_write_cmd(display, ST7789_PVGAMCTRL);
    st7789_write_data(display, (uint8_t[]){0xD0,0x04,0x0D,0x11,0x13,0x2B,0x3F,
                                           0x54,0x4C,0x18,0x0D,0x0B,0x1F,0x23}, 14);

    st7789_write_cmd(display, ST7789_NVGAMCTRL);
    st7789_write_data(display, (uint8_t[]){0xD0,0x04,0x0C,0x11,0x13,0x2C,0x3F,
                                           0x44,0x51,0x2F,0x1F,0x1F,0x20,0x23}, 14);

    st7789_write_cmd(display, ST7789_INVON);    // IPS: colores correctos
    sleep_ms(10);
    st7789_write_cmd(display, ST7789_NORON);
    sleep_ms(10);
    st7789_write_cmd(display, ST7789_DISPON);
    sleep_ms(120);

    gpio_put(config.pin_bl, 1);
}

void st7789_fill(ST7789 *display, uint16_t ancho, uint16_t alto, uint16_t color) {
    st7789_set_window(display, 0, 0, ancho - 1, alto - 1);
    st7789_write_cmd(display, ST7789_RAMWR);

    uint8_t data[2] = {(uint8_t)(color >> 8), (uint8_t)(color & 0xFF)};
    gpio_put(display->config.pin_dc, 1);
    gpio_put(display->config.pin_cs, 0);
    for (uint32_t i = 0; i < (uint32_t)ancho * alto; i++)
        spi_write_blocking(SPI(display), data, 2);
    gpio_put(display->config.pin_cs, 1);
}

void st7789_dibujar_buffer(ST7789 *display, uint16_t x, uint16_t y,
                            uint16_t ancho, uint16_t alto,
                            const uint16_t *pixeles) {
    st7789_set_window(display, x, y, x + ancho - 1, y + alto - 1);
    st7789_write_cmd(display, ST7789_RAMWR);

    if (!display->dma_ok) {
        gpio_put(display->config.pin_dc, 1);
        gpio_put(display->config.pin_cs, 0);
        static uint8_t bloque[1024];
        uint32_t total = (uint32_t)ancho * alto;
        uint32_t hecho = 0;
        while (hecho < total) {
            uint32_t n = total - hecho;
            if (n > sizeof(bloque) / 2) n = sizeof(bloque) / 2;
            for (uint32_t i = 0; i < n; i++) {
                uint16_t color = pixeles[hecho + i];
                bloque[i * 2] = (uint8_t)(color >> 8);
                bloque[i * 2 + 1] = (uint8_t)color;
            }
            spi_write_blocking(SPI(display), bloque, n * 2);
            hecho += n;
        }
        gpio_put(display->config.pin_cs, 1);
        return;
    }

    // En modo SPI de 16 bits, cada uint16_t RGB565 sale MSB primero tal como
    // lo espera el ST7789. DMA lee directamente el framebuffer: no hay copia,
    // intercambio manual de bytes ni buffer auxiliar.
    spi_set_format(SPI(display), 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    dma_channel_config dma_cfg = dma_channel_get_default_config(display->dma_tx);
    channel_config_set_transfer_data_size(&dma_cfg, DMA_SIZE_16);
    channel_config_set_read_increment(&dma_cfg, true);
    channel_config_set_write_increment(&dma_cfg, false);
    channel_config_set_dreq(&dma_cfg, spi_get_dreq(SPI(display), true));

    gpio_put(display->config.pin_dc, 1);
    gpio_put(display->config.pin_cs, 0);
    dma_channel_configure(
        display->dma_tx,
        &dma_cfg,
        &spi_get_hw(SPI(display))->dr,
        pixeles,
        (uint32_t)ancho * alto,
        true);

    absolute_time_t limite = make_timeout_time_ms(100);
    while (dma_channel_is_busy(display->dma_tx) && !time_reached(limite))
        tight_loop_contents();
    if (dma_channel_is_busy(display->dma_tx)) {
        dma_channel_abort(display->dma_tx);
        display->dma_ok = 0;
    }
    while (spi_is_busy(SPI(display))) tight_loop_contents();
    gpio_put(display->config.pin_cs, 1);

    // Los comandos y parametros del controlador siguen siendo de 8 bits.
    spi_set_format(SPI(display), 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    // Si DMA fallo, reintenta inmediatamente por el camino bloqueante. La
    // siguiente llamada entrara directamente en ese camino seguro.
    if (!display->dma_ok)
        st7789_dibujar_buffer(display, x, y, ancho, alto, pixeles);
}
