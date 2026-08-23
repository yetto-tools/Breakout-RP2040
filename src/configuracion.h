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
#define SPI_HZ          (30 * 1000 * 1000) // estable con cables de protoboard
#define PANTALLA_USAR_DMA 1                // fallback automatico si DMA falla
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
#define ANCHO           240
#define ALTO            280

// El cristal frontal de la pantalla tiene mascara negra y esquinas curvas.
// El framebuffer sigue siendo de 240x280, pero esta zona interior evita que
// los elementos importantes queden ocultos debajo de esa mascara.
#define MARGEN_SEGURO_X 12
#define MARGEN_SEGURO_Y 12
#define CAMPO_X_MIN     MARGEN_SEGURO_X
#define CAMPO_X_MAX     (ANCHO - MARGEN_SEGURO_X)
#define CAMPO_ANCHO     (CAMPO_X_MAX - CAMPO_X_MIN)

// ============================================================================
//  Pantalla TFT 4.0" 480x320 (ST7796S) - panel fisico real conectado.
//
//  En el banco de pruebas solo hay un panel a la vez y se reutilizan los 6
//  cables del ST7789 (mismo CS/DC/RST/BL, no solo SCK/MOSI). El juego sigue
//  diseñado para el lienzo de 240x280 (ANCHO/ALTO) sin cambios: pantalla.c
//  centra ese buffer dentro del panel mas grande (ver src/pantalla.c).
// ============================================================================
#define ST7796S_SPI_PUERTO  SPI_PUERTO
// El ST7789 de arriba ya esta a 30 MHz "estable con cables de protoboard":
// pantalla_volcar_region() (usada al caer cada pieza) manda muchas
// transferencias SPI pequenas y frecuentes, y a 40 MHz se ven piezas que no
// se borran o se borran tarde (bytes de CASET/RASET/RAMWR corruptos por la
// calidad del cableado). 20 MHz es mas conservador; si sigue fallando, bajar
// mas.
#define ST7796S_SPI_HZ      (20 * 1000 * 1000)
#define ST7796S_PIN_SCK     PIN_SCK
#define ST7796S_PIN_MOSI    PIN_MOSI
#define ST7796S_PIN_CS      PIN_CS
#define ST7796S_PIN_DC      PIN_DC
#define ST7796S_PIN_RST     PIN_RST
#define ST7796S_PIN_BL      PIN_BL

#define ANCHO_ST7796S       480
#define ALTO_ST7796S        320

#endif // CONFIGURACION_H
