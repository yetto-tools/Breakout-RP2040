// ============================================================================
//  TETRIS - RP2040 + OLED SSD1306 128x64 (I2C) + joystick analogico
//  C puro, Pico SDK 2.3.0
//
//  Nace del Breakout de este mismo repositorio, en su version de dos nucleos:
//  el CAMPO ocupa el lugar de los ladrillos, la PIEZA que cae se mueve con el
//  mismo tipo de lectura de joystick que la paleta, y sigue habiendo un solo
//  nucleo dedicado a la simulacion mientras el otro dibuja y vuelca por DMA
//  (ver src/pintor.c). Es justo el reparto de trabajo que le sienta bien a
//  Tetris: el nucleo 0 no tiene que esperar nunca a que el OLED termine de
//  refrescarse para decidir si una pieza ya toco fondo.
//
//  Este archivo es la RAIZ DE COMPOSICION: enciende el hardware y ejecuta el
//  bucle del NUCLEO 0. No contiene reglas del juego ni codigo de dibujo; solo
//  coordina los modulos.
//
//  MAPA DE MODULOS (de abajo hacia arriba)
//
//    src/configuracion.h  pines y medidas del hardware
//    src/lienzo.*         framebuffer en RAM + pixeles y rectangulos
//    src/fuente.*         fuente 5x7, escribe texto en el lienzo
//    src/pantalla.*       driver SSD1306: vuelca el lienzo por I2C con DMA
//    src/entrada.*        joystick: ejes por ADC y boton por interrupcion
//    src/almacen.*        record en flash, para que sobreviva al apagon
//    src/juego.*          las reglas. NO incluye nada del Pico SDK
//    src/render.*         convierte el estado del juego en pixeles
//    src/pintor.*         nucleo 1: dibuja y vuelca, en paralelo al nucleo 0
//    src/sonido.*         buzzer pasivo por PWM, sin bloquear
//    src/musica.*         notas y melodias. Son datos: tampoco usa el SDK
//
//  DOS NUCLEOS
//    NUCLEO 0 (este archivo)  joystick, boton, reglas del juego, sonido,
//                             record en flash, watchdog.
//    NUCLEO 1 (src/pintor.c)  convertir el estado en pixeles y mandarlo al
//                             OLED por DMA.
//
//    Se comunican por una queue_t: este nucleo mete una COPIA del estado en
//    cada frame y sigue; nunca espera al otro. Por eso el lienzo (la memoria
//    donde se dibuja) lo toca un solo nucleo, el 1, y no hace falta ningun
//    cerrojo sobre el framebuffer. Detalle completo en src/pintor.h.
//
//  La dependencia entre modulos de "reglas" va siempre en una direccion:
//  este archivo -> juego, y juego no conoce a nadie. El hardware esta
//  confinado en pantalla.c, entrada.c, sonido.c, almacen.c, pintor.c y este
//  archivo.
//
//  NADA BLOQUEA. Ni el volcado a la pantalla (nucleo 1, por DMA), ni las
//  melodias (se encadenan solas), ni las esperas del juego: la cuenta atras y
//  la pausa al completar una linea son estados con hora de caducidad, ver el
//  tipo Espera mas abajo. El nucleo 0 da una vuelta cada MS_FRAME milisegundos.
//
//  CONTROLES
//    joystick eje X   mueve la pieza a los lados
//    joystick eje Y   arriba gira la pieza, abajo acelera la caida
//    boton SW         empieza la partida / pausa y reanuda
//
//  UN FRAME (nucleo 0)
//    1. leer el joystick            (entrada)
//    2. avanzar la simulacion       (juego)
//    3. pedirle el dibujo al pintor (pintor -> nucleo 1: render + pantalla)
//    4. esperar al siguiente frame, sacando notas mientras
//
//  CONEXIONES: ver src/configuracion.h
// ============================================================================

#include <stdio.h>              // puts
#include <stdlib.h>             // srand
#include "pico/stdlib.h"
#include "pico/rand.h"
#include "hardware/clocks.h"
#include "hardware/watchdog.h"
#include "juego.h"
#include "entrada.h"
#include "sonido.h"
#include "musica.h"
#include "almacen.h"
#include "pintor.h"
#include "configuracion.h"

// Frecuencia del sistema: la de fabrica, 125 MHz.
//
// NO SUBIR A LA LIGERA. Aqui hubo 200 MHz y la placa no arrancaba: ni panel,
// ni sonido, ni USB. El motivo no es el nucleo (el RP2040 aguanta 200 MHz de
// sobra) sino la FLASH: el reloj del bus QSPI sale de dividir el reloj de
// sistema por PICO_FLASH_SPI_CLKDIV, que vale 2 y lo fija el boot2 al
// arrancar. set_sys_clock_khz() no lo reajusta. A 125 MHz el bus va a 62 MHz;
// a 200 MHz se plantaba en 100 MHz, por encima de lo que admite el chip de
// flash, y el micro dejaba de poder leer su propio codigo. De ahi el cuelgue
// total desde la primera instruccion.
//
// Para subirlo de verdad hay que compensar el divisor (y por encima de
// 133 MHz, ademas, subir Vcore con vreg_set_voltage antes de tocar el PLL):
//   target_compile_definitions(Breakout-RP2040 PRIVATE PICO_FLASH_SPI_CLKDIV=4)
#define RELOJ_KHZ       125000

// El nucleo 0 da una vuelta cada MS_FRAME. Son los mismos ~28 ms que tardaba
// antes una vuelta entera (23 de volcado bloqueante + 5 de sleep). El juego
// se mueve igual de rapido que en la version de un solo nucleo: lo que cambia
// es que ahora ese tiempo lo reparten dos CPUs en vez de que una espere a la
// otra, y que el ritmo es constante en vez de depender de lo que tarde dibujar.
#define MS_FRAME            28
#define MS_PAUSA_LINEA     700    // tiempo para leer "LINEA"
#define MS_CUENTA          600    // cuanto se ve cada numero de la cuenta

// Si el bucle se cuelga mas de este tiempo sin dar senales de vida, el
// watchdog reinicia la placa sola.
#define MS_WATCHDOG       2000

// Lo unico que el bucle "espera" sin que el jugador toque nada. En vez de
// dormir dentro de un sleep_ms (que congelaba el sonido y el boton), se apunta
// que se esta esperando y hasta cuando; el bucle sigue girando normal.
typedef enum {
    ESPERA_NADA,
    ESPERA_CUENTA,      // se esta viendo un numero de la cuenta atras
    ESPERA_LINEA        // se esta viendo el cartel de "LINEA"
} Espera;

static absolute_time_t siguiente_frame;

// Deja pasar el tiempo que falte hasta el siguiente frame. No usa sleep_ms:
// aprovecha la espera para ir sacando las notas de la melodia, que si no
// quedarian cuantizadas al frame y sonarian a destiempo.
static void esperar_frame(void) {
    siguiente_frame = delayed_by_ms(siguiente_frame, MS_FRAME);

    // Si un frame se paso de tiempo (grabar el record en flash, por ejemplo),
    // se resincroniza en vez de intentar recuperar los frames perdidos.
    if (absolute_time_diff_us(get_absolute_time(), siguiente_frame) < 0)
        siguiente_frame = make_timeout_time_ms(MS_FRAME);

    while (!time_reached(siguiente_frame)) {
        sonido_actualizar();
        tight_loop_contents();
    }
}

// Traduce lo que ha pasado en el juego a lo que se oye. Vive aqui, en la
// raiz de composicion, porque es el unico sitio que conoce a la vez las
// reglas (juego.h) y el altavoz (sonido.h). Si algun dia quitas el buzzer,
// se borra esta funcion y no hay que tocar juego.c.
static void sonar_eventos(EventoJuego evento) {
    // Solo un efecto por frame, del mas importante al menos: si en el mismo
    // paso una pieza gira y se asienta, se oye que se asento.
    if      (evento & EVENTO_ASIENTO) sonido_tono(EFECTO_ASIENTO_HZ, EFECTO_ASIENTO_MS);
    else if (evento & EVENTO_GIRO)    sonido_tono(EFECTO_GIRO_HZ,    EFECTO_GIRO_MS);
}

// La musica de cada pantalla, solo al ENTRAR en ella.
static void sonar_estado(EstadoJuego estado) {
    switch (estado) {
        case JUEGO_GANADO:  sonido_melodia(MELODIA_VICTORIA, MELODIA_VICTORIA_N); break;
        case JUEGO_PERDIDO: sonido_melodia(MELODIA_DERROTA,  MELODIA_DERROTA_N);  break;
        case JUEGO_PAUSADO: sonido_tono(EFECTO_PAUSA_HZ, EFECTO_PAUSA_MS);        break;
        default: break;
    }
}

int main(void) {
    // Antes que nada: cambiar el reloj reconfigura los perifericos que
    // dependen de el (UART, I2C, PWM), asi que va delante de todo lo demas.
    // Y tiene que pasar en el nucleo 0 ANTES de lanzar el nucleo 1: los dos
    // nucleos comparten el mismo reloj de sistema.
    set_sys_clock_khz(RELOJ_KHZ, false);

    stdio_init_all();

    // Deja constancia por USB de que binario esta corriendo. Si el terminal
    // aun no estaba abierto se pierde: la version tambien se ve en el menu.
    puts("TETRIS RP2040 " VERSION_ETIQUETA);

    // rand() sin semilla da SIEMPRE la misma secuencia: siempre saldrian las
    // mismas piezas en el mismo orden. get_rand_32() saca entropia de verdad
    // del oscilador en anillo del chip. Se siembra aqui, no en juego.c, para
    // que las reglas del juego sigan sin incluir el SDK.
    srand(get_rand_32());

    // pintor_iniciar() enciende la pantalla y lanza el nucleo 1. Va antes que
    // nada que pueda tardar (como leer la flash), para que el panel deje de
    // estar en blanco cuanto antes.
    pintor_iniciar();
    entrada_iniciar();
    sonido_iniciar();
    almacen_iniciar();

    Juego juego;
    juego_iniciar(&juego);

    int record = almacen_record();

    sonido_melodia(MELODIA_INICIO, MELODIA_INICIO_N);

    EstadoJuego estado_anterior = juego.estado;
    Espera espera = ESPERA_NADA;
    absolute_time_t espera_hasta = get_absolute_time();

    watchdog_enable(MS_WATCHDOG, true);
    siguiente_frame = get_absolute_time();

    // El watchdog es UNO SOLO para todo el chip, y solo el nucleo 0 lo
    // refresca. Si se limitara a llamar watchdog_update() cada vuelta, un
    // nucleo 1 colgado (el I2C trabado, por ejemplo) no lo notaria nunca: el
    // nucleo 0 seguiria "vivo" y la pantalla se quedaria congelada para
    // siempre sin que nada reiniciara la placa. Por eso el nucleo 0 vigila
    // tambien que el nucleo 1 siga produciendo frames.
    uint32_t ultimo_latido = pintor_latidos();
    absolute_time_t visto_hace = get_absolute_time();

    while (true) {
        uint32_t latido = pintor_latidos();
        if (latido != ultimo_latido) {
            ultimo_latido = latido;
            visto_hace = get_absolute_time();
        }
        // Un frame deberia llegar cada MS_FRAME (28 ms); un segundo entero
        // sin ninguno es una racha muchisimo mas larga que perder alguno por
        // la cola llena (ver pintor_dibujar). Pasado ese margen se deja de
        // refrescar, y el propio MS_WATCHDOG (2 s) reinicia la placa solo.
        if (absolute_time_diff_us(visto_hace, get_absolute_time()) < 1000 * 1000)
            watchdog_update();    // "los dos nucleos siguen vivos"

        sonido_actualizar();

        // --- Esperas con hora: la imagen ya esta pedida, solo pasa el tiempo ---
        if (espera != ESPERA_NADA) {
            if (!time_reached(espera_hasta)) { esperar_frame(); continue; }
            if (espera == ESPERA_CUENTA) juego_avanzar_cuenta(&juego);
            else                         juego_siguiente_pieza(&juego);
            espera = ESPERA_NADA;
            esperar_frame();
            continue;
        }

        bool pulsado = entrada_boton_pulsado();

        // --- Pausa: el mismo boton congela y reanuda la partida ---
        if (pulsado && (juego.estado == JUEGO_JUGANDO ||
                        juego.estado == JUEGO_PAUSADO)) {
            juego_alternar_pausa(&juego);
            pulsado = false;   // el flanco se consume aqui: esta pulsacion no
                               // debe contar ademas como "empezar partida"
        }

        // --- Musica al cambiar de pantalla, una sola vez ---
        if (juego.estado != estado_anterior) {
            // Al acabar la partida se guarda el record. Es lo unico que puede
            // pasarse del presupuesto de un frame (borrar un sector de flash,
            // que ademas aparca al nucleo 1 mientras dura), y por eso se hace
            // justo aqui: una vez, con el juego parado.
            if (juego.estado == JUEGO_PERDIDO || juego.estado == JUEGO_GANADO) {
                almacen_guardar_record(juego.puntos);
                record = almacen_record();
            }
            sonar_estado(juego.estado);
            estado_anterior = juego.estado;
        }

        // --- Cuenta atras: 1, 2, 3 y a jugar ---
        if (juego.estado == JUEGO_CUENTA) {
            pintor_dibujar(&juego, record, false);
            if (juego.cuenta < CUENTA_ULTIMO)
                sonido_tono(EFECTO_CUENTA_HZ, EFECTO_CUENTA_MS);
            else
                sonido_tono(EFECTO_ARRANQUE_HZ, EFECTO_ARRANQUE_MS);
            espera_hasta = make_timeout_time_ms(MS_CUENTA);
            espera = ESPERA_CUENTA;
            esperar_frame();
            continue;
        }

        // --- Fuera de partida: menu, pausa, derrota o victoria ---
        if (juego.estado != JUEGO_JUGANDO) {
            pintor_dibujar(&juego, record, false);
            if (pulsado) juego_nueva_partida(&juego);
            esperar_frame();
            continue;
        }

        // --- Partida en curso: un paso de simulacion por vuelta ---
        // El joystick esta montado fisicamente rotado 90 grados: lo que el
        // firmware lee como eje Y (VRY) es el eje horizontal real del
        // joystick, y lo que lee como eje X (VRX) es el vertical. Por eso se
        // intercambian aqui en vez de recablear el modulo. Si tras esto
        // quedara al reves (p.ej. "arriba" acelera la caida en vez de girar
        // la pieza), es cuestion de anteponer un menos al eje que corresponda.
        // El eje horizontal salio invertido tras el intercambio (izquierda
        // movia a la derecha): de ahi el menos.
        EventoJuego evento = juego_actualizar(&juego, -entrada_eje_y(), entrada_eje_x());

        if (evento & EVENTO_LINEA) {
            pintor_dibujar(&juego, record, true);
            sonido_melodia(MELODIA_LINEA, MELODIA_LINEA_N);
            espera_hasta = make_timeout_time_ms(MS_PAUSA_LINEA);
            espera = ESPERA_LINEA;  // la espera es cosa del hardware, por eso
            esperar_frame();        // no vive dentro de juego.c
            continue;
        }

        sonar_eventos(evento);

        pintor_dibujar(&juego, record, false);
        esperar_frame();
    }
}
