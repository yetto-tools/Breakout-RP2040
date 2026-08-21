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
//   V1   un nucleo, volcado I2C bloqueante        (Breakout)
//   V2   dos nucleos, volcado por DMA, record en flash, watchdog
//   V2A  reloj de vuelta a 125 MHz y antirrebote del boton por reposo
//   S1   Snake sobre la misma infraestructura     (rama snake)
#define VERSION_ETIQUETA   "SNAKE S1"

// --- Bus I2C de la pantalla ---
#define I2C_PUERTO      i2c0
#define I2C_SDA         8
#define I2C_SCL         9
#define I2C_HZ          (400 * 1000)   // si va lento, prueba 1000 * 1000
#define PANTALLA_DIR    0x3C           // algunos modulos usan 0x3D pantalla Pantalla Oled 128×64 0.96″ SSD1306 I2C DST-015-D LCD

// --- Joystick ---
#define PIN_VRX         26             // ADC0
#define PIN_VRY         27             // ADC1
#define PIN_SW          22             // pulsador del joystick

// --- Orientacion del joystick ---
//
// El modulo puede ir montado girado o con los ejes al reves, y eso NO es un
// problema del juego: son tres banderas de cableado, y por eso viven aqui.
//
// La pista de como esta montado este estaba ya en el Breakout: movia la paleta
// en HORIZONTAL con -entrada_eje_y(), o sea que quien manda en el eje
// horizontal es VRy, no VRx. El modulo esta girado 90 grados.
//
// Como ajustarlo si una direccion sale mal, de una en una:
//   - Si al mover en horizontal la serpiente va en vertical (y al reves),
//     cambia JOY_INTERCAMBIAR.
//   - Si va a la izquierda cuando empujas a la derecha, cambia JOY_INVERTIR_H.
//   - Si sube cuando empujas hacia abajo, cambia JOY_INVERTIR_V.
#define JOY_INTERCAMBIAR   1           // 1 = VRy manda en horizontal
#define JOY_INVERTIR_H     1           // 1 = intercambia izquierda y derecha
#define JOY_INVERTIR_V     1           // 1 = intercambia arriba y abajo

// --- Buzzer PASIVO (el activo no puede cambiar de tono) ---
// Cualquier GPIO libre sirve: el PWM del RP2040 esta disponible en todos.
#define PIN_BUZZER      15

// --- Geometria del panel OLED ---
#define ANCHO           128
#define ALTO            64

#endif // CONFIGURACION_H
