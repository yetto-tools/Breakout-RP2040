# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Qué es este proyecto

Breakout para Raspberry Pi Pico (RP2040), C puro sobre el Pico SDK 2.3.0, sin
bibliotecas externas. Pantalla, fuente de letras y lógica del juego están
escritos desde cero. Es un trabajo del curso Arquitectura II (UMG); el
repositorio padre (`..\CLAUDE.md`) documenta el toolchain compartido con otros
proyectos Pico del curso — léelo primero para cmake/ninja/picotool/openocd y
las variables de entorno del SDK.

**El `README.md` de este directorio describe una versión ANTERIOR del
hardware** (OLED SSD1306 128×64 monocromo por I2C). El commit `ffc214c`
("portar Breakout a TFT ST7789U3 240x280 RGB565 por SPI") migró la pantalla a
un TFT en color por SPI y el README no se actualizó. Todo el análisis de
arquitectura por capas, subpíxeles, máquina de estados y el patrón de eventos
de audio del README sigue siendo válido — es el `pantalla.h/.c` y el
`lienzo.h/.c` los que cambiaron de raíz (ver más abajo). No confíes en las
secciones 1 (montaje/pinout I2C) y en las referencias a SSD1306/OLED del
README; usa `src/configuracion.h` como fuente de verdad del cableado actual.
También existe `Breakout-RP2040 copy.c` en la raíz: es un resto sin usar de
antes del port a TFT (no está en `add_executable`, no se compila) — no lo
edites pensando que es el `main` activo.

**El panel de este montaje tiene las esquinas redondeadas y recorta algo de
la imagen (puntaje, vidas, paleta cerca de los bordes).** Se intentó
corregirlo dos veces sin poder ver el hardware (márgenes sueltos en
`render.c`/`juego.c`, y luego reducir `ANCHO` + `X_OFFSET` en
`configuracion.h`/`st7789.c`) y las dos veces salió peor — **todo quedó
revertido a como estaba antes de tocar esto**: `ANCHO=240`/`ALTO=280` sin
recorte, `X_OFFSET=0`, `LADRILLO_ANCHO=24`. No hay ningún ajuste de
geometría de pantalla pendiente ni parcialmente aplicado. Si se retoma este
problema, no adivinar un número más: hace falta ver el panel encendido o
tener datos concretos de cuánto y en qué dirección se recorta antes de
cambiar `ANCHO`/`ALTO`/`X_OFFSET`/`Y_OFFSET`.

**Tampoco te fíes de lo que el README cuenta sobre el buzzer (PWM) ni del
volcado de pantalla (bloqueante).** Una pasada posterior de optimización
cambió ambos: el buzzer ahora suena por **PIO** (`src/sonido.pio` +
`src/sonido.c`, ya no usa `hardware_pwm`) y el volcado a la TFT va por
**DMA** asíncrono con intercambio de bytes en hardware (`st7789_dibujar_buffer_async`
+ `st7789_esperar_transferencia`), señalizado por una **interrupción** de
DMA (`DMA_IRQ_0`). El botón también dejó de sondearse por nivel: ahora lo
detecta una interrupción de GPIO (`entrada.c`, flanco de bajada con
antirrebote software). Ver la sección de abajo para el detalle.

## Comandos

Desde este directorio (`Breakout-RP2040/`):

```powershell
cmake -G Ninja -B build      # solo la primera vez, o si build/ no existe
ninja -C build

# Cargar por USB (mantén BOOTSEL al conectar el Pico)
picotool load build/Breakout-RP2040.uf2 -fx
```

El `-G Ninja` no es opcional en Windows (ver `..\CLAUDE.md`): sin él, CMake
configura contra MSVC y hay que borrar `build/` entero para corregirlo.

Preferible usar las tareas de VS Code — **Compile Project**, **Run Project**,
**Flash**, **Rescue Reset** — que inyectan el entorno del toolchain
automáticamente (`.vscode/tasks.json`).

No hay framework de pruebas: la verificación es empírica sobre hardware real,
leyendo `printf` por USB CDC (115200 baudios, vía Serial Monitor o cualquier
terminal serie) o mirando el propio display.

Al añadir un `.c` nuevo hay que sumarlo a mano a `add_executable(...)` en
`CMakeLists.txt` — no hay globbing, es deliberado.

## Arquitectura (hexagonal por niveles)

```
Breakout-RP2040.c   raíz de composición: reparte el trabajo en 2 núcleos (ver abajo)
src/
  configuracion.h   pines, geometría del panel — ÚNICO archivo que se toca al recablear
  lienzo.h/.c       framebuffer RGB565 en RAM: puntos, rectángulos, sprites
  fuente.h/.c       fuente 5×7 dibujada a mano (0-9, A-Z, solo mayúsculas)
  sprites.h/.c      bitmaps RGB565 a mano (por ahora solo la pelota)
  st7789.h/.c       driver genérico del controlador ST7789 por SPI + DMA        [núcleo 0]
  pantalla.h/.c     adaptador: vuelca el lienzo completo o por rects (DMA)      [núcleo 0]
  entrada.h/.c      joystick: eje por ADC, botón por GPIO con IRQ (flanco)      [núcleo 1]
  juego.h/.c        REGLAS del juego — sin ninguna cabecera del Pico SDK
  render.h/.c       traduce el estado del juego a píxeles, completo o incremental
  sonido.h/.c       buzzer pasivo, onda cuadrada por PIO, no bloqueante         [núcleo 1]
  sonido.pio        programa PIO que genera esa onda (duty fijo 12.5%)
  musica.h/.c       tablas de notas/melodías — solo datos, tampoco usa el SDK
```

### Pantalla: SPI + DMA + interrupción, sin doble buffer

`st7789_dibujar_buffer_async()` arranca una transferencia DMA y vuelve sin
esperar; `pantalla_esperar()` bloquea (con `__wfi()`, bajo consumo) hasta que
una interrupción de `DMA_IRQ_0` (`st7789_dma_irq_handler` en `st7789.c`)
avisa de que terminó. El truco para que el DMA haga también el intercambio
de bytes (el host es little-endian, el chip espera cada píxel en
big-endian) sin gastar CPU: la pantalla pasa a **marco SPI de 16 bits**
justo antes de la transferencia de píxeles (`spi_set_format(..., 16, ...)`)
y el canal usa `DMA_SIZE_16` + `channel_config_set_bswap(&c, true)`, que
intercambia los dos bytes de cada palabra de 16 bits. Los comandos
(`CASET`/`RASET`/`RAMWR`) se siguen mandando en marcos de 8 bits antes de
ese cambio.

**No hay doble framebuffer**: a 240×280×2 bytes, dos lienzos (~262 KB) no
caben en los ~264 KB de SRAM del RP2040. Todo lo demás (rects sucios, reparto
entre núcleos) está diseñado alrededor de esa restricción, no ignorándola.

### FPS: rects sucios + los dos núcleos (`Breakout-RP2040.c`)

El cuello de botella real nunca fue la CPU: son los bytes que hay que sacar
por el cable SPI (240×280×16 bits ÷ `SPI_HZ` ≈ 36 ms si se manda la pantalla
entera, la tuviera o no un DMA detrás). Dos cambios atacan eso de verdad:

**1. Rects sucios durante `JUEGO_JUGANDO`** (`render_dibujar_incremental()`
en `render.c`, `pantalla_enviar_rect()` en `pantalla.c`). En vez de
`lienzo_limpiar()` + redibujar los 240×280 píxeles cada frame,
`render_dibujar_incremental()` compara contra una copia `static Juego
anterior` guardada en `render.c` y solo toca (borra la posición vieja, dibuja
la nueva) lo que de verdad cambió: el marcador si cambiaron puntos/vidas, los
ladrillos rotos este paso, la paleta si se movió y la pelota (esta última
SIEMPRE, para que no la deje borrada un rect de paleta o ladrillo que la
solape). Cada zona se manda por DMA aparte, copiándola antes a un buffer de
paso pequeño (`rect_scratch` en `pantalla.c`, no hay sitio para un segundo
framebuffer completo) porque un rect no es contiguo en el lienzo (cada fila
está separada por `ANCHO` píxeles). Resultado: un frame típico (solo la
pelota se movió) manda unas decenas de bytes en vez de 134 KB.

Esto exige una regla estricta: **antes de tocar el lienzo hace falta que el
envío anterior haya terminado** (`pantalla_esperar()`), y cualquier pantalla
que se dibuje ENCIMA del campo (pausa, "VIDA MENOS", cuenta atrás) invalida
la base de comparación (`anterior`) y el propio contenido en pantalla: hay
que rehacer un `render_iniciar_partida()` completo (borra+redibuja todo, fija
`anterior` de nuevo) antes de volver al modo incremental. Ver la señal
`SENAL_REBASE` más abajo — es la parte más delicada de todo este diseño y la
primera sospechosa si aparece basura en pantalla o un rect fuera de sitio.

**2. Los dos núcleos, con la lógica separada del render** (`main()` = núcleo
0, `nucleo1_entrada()` = núcleo 1, lanzado con `multicore_launch_core1()`).
El núcleo 1 posee `entrada.*`, `sonido.*` y `juego.*`: lee el mando, avanza
la simulación y decide qué suena, a un **ritmo fijo** (`MS_TICK_JUEGO`,
~30 Hz, elegido para no cambiar la sensación de juego respecto a la versión
de un solo núcleo). El núcleo 0 posee `pantalla.*` y `render.*`: espera una
señal por la FIFO entre núcleos, copia el `Juego` compartido (protegido por
`critical_section_t g_cs_juego` — es pequeño, se copia entero en vez de usar
locks finos) y dibuja/envía. Ninguno de los dos toca lo del otro: no hay
`entrada_*`/`sonido_*` fuera de `nucleo1_entrada`, ni `pantalla_*`/`render_*`
fuera de `main`.

Por qué el ritmo fijo importa: antes, un paso de simulación ocurría una vez
por frame ENVIADO (~36 ms), así que la velocidad de la pelota dependía sin
querer de `SPI_HZ`. Con rects sucios, un frame típico se manda en
microsegundos — si el núcleo 1 simulara "tan rápido como pueda" la partida
sería injugable. `MS_TICK_JUEGO` desacopla las dos cosas a propósito.

Señales que manda el núcleo 1 por la FIFO (`multicore_fifo_push_blocking`):
- `SENAL_NORMAL`: "algo cambió, redibuja según el estado" (el núcleo 0 mira
  si el estado cambió para decidir entre redibujado completo o incremental).
- `SENAL_VIDA_PERDIDA`: pinta YA el cartel y confirma por la FIFO de vuelta
  (`multicore_fifo_pop_blocking()` en el núcleo 1) — es un rendezvous, no solo
  un aviso: el núcleo 1 no sigue (ni empieza a contar la pausa) hasta que el
  núcleo 0 confirma que el cartel ya se envió.
- `SENAL_REBASE`: "el estado NO cambió pero hace falta un redibujado
  completo igualmente" — el único caso hoy es justo después de "vida
  perdida" (el campo bajo el cartel sigue limpio, pero `anterior` en
  render.c todavía apunta a la pelota cerca del fondo; sin este rebase el
  siguiente rect incremental saldría con un tamaño disparatado).

**Qué NO hace esto**: no reduce el tiempo de transferencia de un frame
COMPLETO (sigue limitado por `SPI_HZ`); lo que gana es que los frames típicos
ya no son completos. Tampoco se probó en hardware real — es la parte más
propensa a bugs sutiles (condiciones de carrera, un rect que se cuela fuera
del lienzo) de todo el proyecto; conviene vigilar primero cualquier resto
visual que quede pegado en pantalla tras pausar/perder una vida.

### Sonido: PIO en vez de PWM, apagado por alarma (interrupción)

`sonido.pio` define un programa de dos instrucciones (`set pins,1 [3]` /
`set pins,0 [27]`, periodo de 32 ciclos, duty fijo 12.5%) que genera la onda
cuadrada del buzzer. La frecuencia depende solo del divisor de reloj de la
máquina de estados (`pio_sm_set_clkdiv`), igual que antes dependía del
divisor del PWM — mismo cálculo, denominador distinto
(`CICLOS_POR_PERIODO = 32` en vez de `WRAP + 1 = 4096`). Cada nota se apaga
sola vía `add_alarm_in_ms()` (interrupción de hardware): ya no existe
`sonido_actualizar()` ni hace falta sondear nada en el bucle principal para
callar una nota a tiempo.

### Botón: interrupción de GPIO, no sondeo por nivel

`entrada.c` usa `gpio_set_irq_enabled_with_callback(PIN_SW, GPIO_IRQ_EDGE_FALL, ...)`
en vez de comparar el nivel del pin entre una vuelta del bucle y la
siguiente. La callback filtra rebotes mecánicos con una ventana de 30 ms
(`REBOTE_US`) y deja una bandera que `entrada_boton_pulsado()` solo
consulta. Importante si se añade otra interrupción de GPIO en el futuro:
`gpio_set_irq_enabled_with_callback` registra un único callback compartido
por núcleo — habría que pasar a `gpio_set_irq_callback` + un despachador
manual por pin.

**Invariante de dependencias** (verificable con
`Select-String -Path *.c, src\*.c -Pattern 'pico/|hardware/' -List`): solo
`Breakout-RP2040.c`, `entrada.c`, `pantalla.c`/`st7789.c` y `sonido.c` tocan
el SDK del Pico. `juego.c`, `render.c`, `fuente.c`, `lienzo.c`, `sprites.c` y
`musica.c` no incluyen nada de `pico/` ni `hardware/`: son razonables y
compilables fuera de la placa.

- `juego.c` no sabe que existe una pantalla ni un joystick: recibe un entero
  (lectura del mando) por llamada a `juego_actualizar()` y devuelve un
  `EventoJuego` (banderas de bits: muro, ladrillo, paleta, vida perdida) para
  que `main` decida si eso hace ruido o dispara una pausa. El juego nunca
  espera (`sleep_ms`) ni toca el buzzer directamente — eso es responsabilidad
  de quien llama.
- `render.c` es el único módulo que cruza capas en horizontal: lee `struct
  Juego` para dibujar, pero `juego.c` no sabe que `render` existe. Si se
  rehace el aspecto visual del juego, `render.c` es el único archivo a tocar.
- El lienzo es RGB565 (`uint16_t` por píxel, orden de fila:
  `buffer[x + y*ANCHO]`). El negro (`0x0000`) se trata como transparente en
  `lienzo_sprite()`, aprovechando que el fondo siempre es negro.
- La pelota se mueve en subpíxeles (posición × 8) para permitir ángulos de
  rebote finos con aritmética entera — ver `src/juego.c` y `VELOCIDAD` en
  `src/juego.h`.
- Colisiones: la pelota se mueve y comprueba primero en X, luego en Y, cada
  una por separado — así se sabe qué componente de velocidad invertir.
- El botón se detecta por flanco de bajada mediante interrupción de GPIO
  (ver más abajo), no sondeando su nivel cada vuelta del bucle.

## Convenciones de código

- Código, comentarios e identificadores en **español**. Cada módulo es un par
  `.h`/`.c`: el `.h` es la interfaz pública, todo lo no declarado ahí es
  `static` en el `.c`.
- `target_include_directories` apunta a la raíz y a `src/`, así que los
  `#include` internos se escriben sin prefijo (`#include "juego.h"`).
- Constantes de hardware (pines, geometría del panel) van como `#define` en
  `src/configuracion.h`, nunca hardcodeadas en otros módulos.
