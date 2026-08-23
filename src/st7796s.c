#include "st7796s.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "hardware/dma.h"

// La GRAM del ST7796S (320x480 nativo) coincide con el panel una vez
// aplicado el intercambio de filas/columnas (MADCTL, modo paisaje): no hace
// falta el offset que si necesita el ST7789 240x280.
#define X_OFFSET 0
#define Y_OFFSET 0

// Comandos ST7796S
#define ST7796S_SWRESET      0x01
#define ST7796S_SLPOUT       0x11
#define ST7796S_DISPON       0x29
#define ST7796S_CASET        0x2A
#define ST7796S_RASET        0x2B
#define ST7796S_RAMWR        0x2C
#define ST7796S_MADCTL       0x36
#define ST7796S_COLMOD       0x3A
#define ST7796S_DIC          0xB4   // Display Inversion Control
#define ST7796S_DFC          0xB6   // Display Function Control
#define ST7796S_PWR2         0xC1
#define ST7796S_PWR3         0xC2
#define ST7796S_VCMPCTL      0xC5
#define ST7796S_DOCA         0xE8   // Display Output Ctrl Adjust
#define ST7796S_PVGAMCTRL    0xE0
#define ST7796S_NVGAMCTRL    0xE1
#define ST7796S_CSCON        0xF0   // Command Set Control (desbloquea registros extendidos)

// MADCTL: MX=0, MV=1 (paisaje), BGR=1 -> 0x28. Panel 480 ancho x 320 alto.
#define ST7796S_MADCTL_VALOR 0x28

static spi_inst_t *SPI(ST7796S *d) {
    return (d->config.spi_port == 0) ? spi0 : spi1;
}

static void st7796s_reset(ST7796S *display) {
    gpio_put(display->config.pin_rst, 1);
    sleep_ms(50);
    gpio_put(display->config.pin_rst, 0);
    sleep_ms(50);
    gpio_put(display->config.pin_rst, 1);
    sleep_ms(150);
}

void st7796s_write_cmd(ST7796S *display, uint8_t cmd) {
    gpio_put(display->config.pin_dc, 0);   // Comando
    gpio_put(display->config.pin_cs, 0);
    spi_write_blocking(SPI(display), &cmd, 1);
    gpio_put(display->config.pin_cs, 1);
}

void st7796s_write_data(ST7796S *display, const uint8_t *data, uint32_t len) {
    gpio_put(display->config.pin_dc, 1);   // Datos
    gpio_put(display->config.pin_cs, 0);
    spi_write_blocking(SPI(display), data, len);
    gpio_put(display->config.pin_cs, 1);
}

static void st7796s_data1(ST7796S *display, uint8_t d) {
    st7796s_write_data(display, &d, 1);
}

void st7796s_set_window(ST7796S *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    x0 += X_OFFSET; x1 += X_OFFSET;
    y0 += Y_OFFSET; y1 += Y_OFFSET;

    st7796s_write_cmd(display, ST7796S_CASET);
    uint8_t col[] = {x0 >> 8, x0 & 0xFF, x1 >> 8, x1 & 0xFF};
    st7796s_write_data(display, col, 4);

    st7796s_write_cmd(display, ST7796S_RASET);
    uint8_t row[] = {y0 >> 8, y0 & 0xFF, y1 >> 8, y1 & 0xFF};
    st7796s_write_data(display, row, 4);
}

// Secuencia de arranque tomada del driver de referencia TFT_eSPI para
// ST7796 (probada en modulos 4.0" 480x320 reales): desbloquea el banco de
// registros extendido con CSCON, configura color/orientacion, ajusta gamma
// y vuelve a bloquear el banco antes de encender el panel.
void st7796s_init(ST7796S *display, ST7796S_Config config) {
    display->config = config;
    display->dma_tx = dma_claim_unused_channel(true);

    spi_init(SPI(display), config.baudrate ? config.baudrate : 10 * 1000 * 1000);
    spi_set_format(SPI(display), 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_set_function(config.pin_sck,  GPIO_FUNC_SPI);
    gpio_set_function(config.pin_mosi, GPIO_FUNC_SPI);

    gpio_init(config.pin_dc);   gpio_set_dir(config.pin_dc,  GPIO_OUT);
    gpio_init(config.pin_cs);   gpio_set_dir(config.pin_cs,  GPIO_OUT);
    gpio_init(config.pin_rst);  gpio_set_dir(config.pin_rst, GPIO_OUT);
    gpio_init(config.pin_bl);   gpio_set_dir(config.pin_bl,  GPIO_OUT);

    gpio_put(config.pin_cs, 1);

    st7796s_reset(display);

    st7796s_write_cmd(display, ST7796S_SWRESET);
    sleep_ms(120);

    st7796s_write_cmd(display, ST7796S_SLPOUT);
    sleep_ms(120);

    st7796s_write_cmd(display, ST7796S_CSCON);
    st7796s_data1(display, 0xC3);              // desbloqueo nivel 2
    st7796s_write_cmd(display, ST7796S_CSCON);
    st7796s_data1(display, 0x96);              // desbloqueo nivel 3

    st7796s_write_cmd(display, ST7796S_MADCTL);
    st7796s_data1(display, ST7796S_MADCTL_VALOR);

    st7796s_write_cmd(display, ST7796S_COLMOD);
    st7796s_data1(display, 0x55);               // 16 bits RGB565

    st7796s_write_cmd(display, ST7796S_DIC);
    st7796s_data1(display, 0x01);

    st7796s_write_cmd(display, ST7796S_DFC);
    st7796s_write_data(display, (uint8_t[]){0x80, 0x02, 0x3B}, 3);

    st7796s_write_cmd(display, ST7796S_DOCA);
    st7796s_write_data(display, (uint8_t[]){0x40, 0x8A, 0x00, 0x00, 0x29,
                                             0x19, 0xA5, 0x33}, 8);

    st7796s_write_cmd(display, ST7796S_PWR2);
    st7796s_data1(display, 0x06);

    st7796s_write_cmd(display, ST7796S_PWR3);
    st7796s_data1(display, 0xA7);

    st7796s_write_cmd(display, ST7796S_VCMPCTL);
    st7796s_data1(display, 0x18);
    sleep_ms(120);

    st7796s_write_cmd(display, ST7796S_PVGAMCTRL);
    st7796s_write_data(display, (uint8_t[]){0xF0, 0x09, 0x0B, 0x06, 0x04,
                                             0x15, 0x2F, 0x54, 0x42, 0x3C,
                                             0x17, 0x14, 0x18, 0x1B}, 14);

    st7796s_write_cmd(display, ST7796S_NVGAMCTRL);
    st7796s_write_data(display, (uint8_t[]){0xE0, 0x09, 0x0B, 0x06, 0x04,
                                             0x03, 0x2B, 0x43, 0x42, 0x3B,
                                             0x16, 0x14, 0x17, 0x1B}, 14);
    sleep_ms(120);

    st7796s_write_cmd(display, ST7796S_CSCON);
    st7796s_data1(display, 0x3C);              // rebloqueo nivel 2
    st7796s_write_cmd(display, ST7796S_CSCON);
    st7796s_data1(display, 0x69);              // rebloqueo nivel 3
    sleep_ms(120);

    st7796s_write_cmd(display, ST7796S_DISPON);
    sleep_ms(120);

    gpio_put(config.pin_bl, 1);
}

void st7796s_rellenar_rectangulo(ST7796S *display, uint16_t x, uint16_t y,
                                  uint16_t ancho, uint16_t alto, uint16_t color) {
    st7796s_set_window(display, x, y, x + ancho - 1, y + alto - 1);
    st7796s_write_cmd(display, ST7796S_RAMWR);

    uint8_t data[2] = {(uint8_t)(color >> 8), (uint8_t)(color & 0xFF)};
    gpio_put(display->config.pin_dc, 1);
    gpio_put(display->config.pin_cs, 0);
    for (uint32_t i = 0; i < (uint32_t)ancho * alto; i++)
        spi_write_blocking(SPI(display), data, 2);
    gpio_put(display->config.pin_cs, 1);
}

void st7796s_fill(ST7796S *display, uint16_t ancho, uint16_t alto, uint16_t color) {
    st7796s_rellenar_rectangulo(display, 0, 0, ancho, alto, color);
}

void st7796s_dibujar_buffer(ST7796S *display, uint16_t x, uint16_t y,
                             uint16_t ancho, uint16_t alto,
                             const uint16_t *pixeles) {
    st7796s_set_window(display, x, y, x + ancho - 1, y + alto - 1);
    st7796s_write_cmd(display, ST7796S_RAMWR);

    // Igual que en st7789: DMA lee directamente el buffer, sin copia ni
    // intercambio manual de bytes.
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

    dma_channel_wait_for_finish_blocking(display->dma_tx);
    while (spi_is_busy(SPI(display))) tight_loop_contents();
    gpio_put(display->config.pin_cs, 1);

    // Los comandos y parametros del controlador siguen siendo de 8 bits.
    spi_set_format(SPI(display), 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
}
