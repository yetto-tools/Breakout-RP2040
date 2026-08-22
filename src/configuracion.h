// ============================================================================
//  configuracion.h - Todo lo que depende del cableado fisico, en un solo sitio.
//
//  Si cambias un cable de sitio, este es el UNICO archivo que tocas.
//
//  CONEXIONES
//    OLED GND -> GND        Joystick GND -> GND
//    OLED VCC -> 3V3(OUT)   Joystick +5V -> 3V3(OUT)   <-- NO usar VBUS/5V
//    OLED SCL -> GP9        Joystick VRx -> GP26 (ADC0)
//    OLED SDA -> GP8        Joystick VRy -> GP27 (ADC1)
//                           Joystick SW  -> GP22
//
//    Buzzer pasivo: + -> GP15,  - -> GND
// ============================================================================
#ifndef CONFIGURACION_H
#define CONFIGURACION_H

// --- Version del firmware ---
// Sirve para saber de un vistazo que binario esta cargado en la placa: se
// dibuja en el menu y se manda por el puerto serie al arrancar. La fuente 5x7
// solo tiene digitos y mayusculas, asi que nada de puntos ni minusculas.
//   V1   un nucleo, volcado I2C bloqueante
//   V2   dos nucleos, volcado por DMA, record en flash, watchdog
//   V2A  reloj de vuelta a 125 MHz y antirrebote del boton por reposo
#define VERSION_ETIQUETA   "V2A 2CPU DMA"

// --- Bus I2C de la pantalla ---
#define I2C_PUERTO      i2c0
#define I2C_SDA         8
#define I2C_SCL         9
#define I2C_HZ          (400 * 1000)   // si va lento, prueba 1000 * 1000
#define PANTALLA_DIR    0x3C           // algunos modulos usan 0x3D pantalla Pantalla Oled 128×64 0.96″ SSD1306 I2C DST-015-D LCD

// --- Joystick ---
// El modulo esta montado fisicamente rotado 90 grados: VRX (ADC0) entrega el
// eje vertical real del joystick y VRY (ADC1) el horizontal, al reves de lo
// que sugieren sus nombres. En vez de recablear, el intercambio se resuelve
// en software al leer los ejes (ver Breakout-RP2040.c, junto a
// juego_actualizar): se pasa -entrada_eje_y() como horizontal y
// entrada_eje_x() como vertical.
#define PIN_VRX         26             // ADC0 - eje vertical real del joystick
#define PIN_VRY         27             // ADC1 - eje horizontal real del joystick
#define PIN_SW          22             // pulsador del joystick

// --- Buzzer PASIVO (el activo no puede cambiar de tono) ---
// Cualquier GPIO libre sirve: el PWM del RP2040 esta disponible en todos.
#define PIN_BUZZER      15

// --- Geometria del panel OLED ---
#define ANCHO           128
#define ALTO            64

#endif // CONFIGURACION_H
