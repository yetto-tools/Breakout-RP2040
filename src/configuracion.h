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
#define SPI_HZ          (50 * 1000 * 1000) // si se ven artefactos, baja a 30 MHz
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
//  Pantalla TFT 4.0" 480x320 (ST7796S) - modulo alterno, ver CONTEXT.md.
//
//  En el diseno final cada panel deberia tener su propio CS/DC/RST/BL,
//  compartiendo solo SCK/MOSI, tal como exige tener varios dispositivos en
//  el mismo bus. Por ahora, en el banco de pruebas, se reutilizan los 6
//  cables del ST7789 (ver bloque de pines mas abajo) porque solo hay un
//  panel fisico conectado. Este bloque solo define pines y geometria; el
//  driver de acceso esta en st7796s.c/.h y todavia NO esta enganchado a
//  pantalla.c/lienzo.c del juego.
//
//  IMPORTANTE - presupuesto de RAM: 480x320 RGB565 = 307200 bytes, mas que
//  los ~264 KB de SRAM totales del RP2040. El framebuffer estatico de
//  lienzo.c (dimensionado con ANCHO/ALTO) NO puede crecer a este tamano; para
//  usar este panel en el juego hace falta actualizar por bandas parciales
//  (como ya hace pantalla_volcar_banda), nunca un buffer completo de 480x320.
//
//  CABLEADO ACTUAL DE BANCO (temporal): en la mesa de pruebas solo hay un
//  panel conectado a la vez y se reutilizan los 6 cables del ST7789 (mismo
//  CS/DC/RST/BL, no solo SCK/MOSI). Por eso estas macros son alias directos
//  de las del ST7789. Cuando se cablee un segundo panel de verdad en
//  paralelo, cambiar SOLO estas cuatro lineas a pines GPIO libres propios
//  (por ejemplo CS=13, DC=14, RST=12, BL=11) sin tocar nada mas.
// ============================================================================
#define ST7796S_SPI_PUERTO  SPI_PUERTO           // mismo bus spi0 que el ST7789
#define ST7796S_SPI_HZ      (40 * 1000 * 1000)   // panel mas grande: empezar mas conservador
#define ST7796S_PIN_SCK     PIN_SCK              // compartido
#define ST7796S_PIN_MOSI    PIN_MOSI             // compartido
#define ST7796S_PIN_CS      PIN_CS               // TEMPORAL: mismo cable que el ST7789
#define ST7796S_PIN_DC      PIN_DC               // TEMPORAL: mismo cable que el ST7789
#define ST7796S_PIN_RST     PIN_RST              // TEMPORAL: mismo cable que el ST7789
#define ST7796S_PIN_BL      PIN_BL               // TEMPORAL: mismo cable que el ST7789

// --- Geometria del panel TFT (ST7796S, 480x320 RGB565, orientacion paisaje) ---
#define ANCHO_ST7796S       480
#define ALTO_ST7796S        320

#endif // CONFIGURACION_H
