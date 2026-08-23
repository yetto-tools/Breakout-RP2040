// ============================================================================
//  configuracion.h - Todo lo que depende del cableado fisico, en un solo sitio.
//
//  Si cambias un cable de sitio, este es el UNICO archivo que tocas.
//
//  CONEXIONES
//    TFT GND  -> GND        Joystick GND -> GND
//    TFT VCC  -> 3V3(OUT)   Joystick +5V -> 3V3(OUT)   <-- NO usar VBUS/5V
//    TFT SCK  -> GP18       Joystick VRx -> GP26 (ADC0)
//    TFT MOSI -> GP19       Joystick VRy -> GP27 (ADC1)
//    TFT CS   -> GP17       Joystick SW  -> GP22
//    TFT DC   -> GP16
//    TFT RST  -> GP20       Buzzer pasivo: + -> GP15, - -> GND
//    TFT BL   -> GP21
// ============================================================================
#ifndef CONFIGURACION_H
#define CONFIGURACION_H

// --- Bus SPI de la pantalla TFT ST7789 ---
#define SPI_PUERTO      0                  // 0 = spi0, 1 = spi1
#define SPI_HZ          (30 * 1000 * 1000) // si se ven artefactos, baja a 10 MHz
#define PIN_SCK         18
#define PIN_MOSI        19
#define PIN_CS          17
#define PIN_DC          16
#define PIN_RST         20
#define PIN_BL          21

// --- Joystick ---
#define PIN_VRX         26             // ADC0 - eje horizontal
#define PIN_VRY         27             // ADC1 - eje vertical (sin usar aun)
#define PIN_SW          22             // pulsador del joystick

// --- Buzzer PASIVO (el activo no puede cambiar de tono) ---
// Cualquier GPIO libre sirve: el PWM del RP2040 esta disponible en todos.
#define PIN_BUZZER      15

// --- Geometria del panel TFT (ST7789U3, 240x280 RGB565) ---
// ANCHO/ALTO es lo que se manda por SPI/DMA tal cual: no tocar esto para
// centrar el juego (ver CAMPO_* mas abajo). Esto es lo unico que le importa
// a pantalla.c/st7789.c.
#define ANCHO           240
#define ALTO            280

// --- Campo de juego: margen general, centrado dentro del lienzo ---
// Decision de composicion visual, no una correccion de hardware: dibuja
// TODO (marcador + campo) mas chico y centrado dentro del mismo lienzo de
// siempre, con un borde negro alrededor. No cambia nada de lo que se envia
// por SPI/DMA ni la geometria/offset del panel -eso sigue intacto en
// st7789.c-. Si MARGEN_JUEGO cambia, CAMPO_ANCHO debe seguir siendo
// divisible entre LADRILLO_COLUMNAS (10, en juego.h) para que los ladrillos
// llenen el campo exacto.
#define MARGEN_JUEGO    20
#define CAMPO_X         MARGEN_JUEGO
#define CAMPO_Y         MARGEN_JUEGO
#define CAMPO_ANCHO     (ANCHO - 2 * MARGEN_JUEGO)
#define CAMPO_ALTO      (ALTO  - 2 * MARGEN_JUEGO)

#endif // CONFIGURACION_H
