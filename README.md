# Breakout - RP2040

Breakout para Raspberry Pi Pico con pantalla OLED SSD1306 128×64 por I2C y
joystick analógico. C puro sobre el Pico SDK 2.3.0, sin bibliotecas externas:
el driver de la pantalla, la fuente de letras y el juego están escritos desde
cero.

**Índice**

1. [Montaje](#1-montaje) · [la pantalla en detalle](#12-la-pantalla-en-detalle)
2. [Compilar y cargar](#2-compilar-y-cargar)
3. [Cómo está organizado el código](#3-cómo-está-organizado-el-código)
4. [Recorrido módulo por módulo](#4-recorrido-módulo-por-módulo)
5. [Los seis conceptos que hay que entender](#5-los-seis-conceptos-que-hay-que-entender)
6. [El bucle principal, línea por línea](#6-el-bucle-principal-línea-por-línea)
7. [Máquina de estados](#7-máquina-de-estados)
8. [Guía de cambios](#8-guía-de-cambios)
9. [Problemas frecuentes](#9-problemas-frecuentes)
10. [Anexo: entorno de VS Code](#10-anexo-entorno-de-vs-code)

---

## 1. Montaje

### 1.1. Pinout y conexiones

| OLED SSD1306 | RP2040 | | Joystick | RP2040 |
|---|---|---|---|---|
| GND | GND (`G`) | | GND | AGND (`AG`) |
| VCC | **3V3** | | +5V | **3V3** |
| SCL | GP9 (`9`) | | VRx | GP26 (`A0`) |
| SDA | GP8 (`8`) | | VRy | GP27 (`A1`) |
| | | | SW | GP22 (`22`) |

| Buzzer **pasivo** | RP2040 |
|---|---|
| + | GP15 (`15`) |
| − | GND |

Entre paréntesis, la marca serigrafiada en la placa.

> **Alimentar los módulos desde el pin `3V3`, nunca desde `5V`/`VBUS`.** El OLED y
> el joystick llevan resistencias *pull-up* internas. Si los alimentas a 5 V,
> esas pull-up quedan referenciadas a 5 V e inyectan esa tensión en GP8/GP9,
> que **no son tolerantes a 5 V**. La placa se puede dañar.

Los pines están todos en `src/configuracion.h`. Si mueves un cable de sitio,
ese es el único archivo que hay que tocar.

#### La placa: un clon de RP2040 con USB-C

**La placa de este proyecto no es un Raspberry Pi Pico oficial.** Es un clon
con el mismo chip RP2040 pero distinta disposición de pines. Se distingue a
simple vista:

| | Pico oficial | Nuestra placa |
|---|---|---|
| Conector | micro-USB | **USB-C** |
| Serigrafía | nombres (`GP8`, `3V3`) | **número de GPIO** (`8`, `9`, `22`) |
| GP18-GP25 | no salen al conector | **sí salen** |
| GND del lado izq. | 4 pines intercalados | 2 pines (`G`) |

Esto importa **solo para el cableado**. Para el programa es exactamente el
mismo chip: `GP8` es `GP8` esté en la patita que esté, así que
`configuracion.h`, el driver I2C y todo el resto del código valen igual en
una placa y en la otra sin tocar una línea.

**Y hay una ventaja: aquí no hay que contar patitas.** La serigrafía lleva
directamente el número de GPIO, así que para conectar SDA a `GP8` basta con
buscar el pin que pone `8`. Toda la confusión clásica entre «pin físico» y
«número de GPIO» desaparece.

#### Pinout de la placa

Vista **desde arriba** (el lado de los componentes), con el USB-C hacia
arriba. Los pines que usa este proyecto van marcados con `<<<`:

```
                        ___________
                       |   USB-C   |
     +-----------------+-----------+-----------------+
     |  (O) 0                                 (O)    | \
     |  (O) 1                                 (O)    |  |  sin serigrafía
     |  (O) 2      [BOOTSEL]                  (O)    |  |  por esta cara:
     |  (O) 3                                 (O)    |  |  son los pines de
     |  (O) 4                                 (O)    |  |  alimentación
     |  (O) G   <-- GND                       (O)    | /
     |  (O) 5                             RUN (O)    |
     |  (O) 6                              A3 (O)    |   A3 = GP29
     |  (O) 7                              A2 (O)    |   A2 = GP28
     |  (O) 8   <<< SDA                    A1 (O)    |   A1 = GP27  <<< VRy
     |  (O) 9   <<< SCL                    A0 (O)    |   A0 = GP26  <<< VRx
     |  (O) 10                             AG (O)    |   AG = AGND  <<< GND joy
     |  (O) 11                             25 (O)    |
     |  (O) 12                             24 (O)    |
     |  (O) G   <<< GND OLED               23 (O)    |
     |  (O) 13                             22 (O)    |   <<< SW
     |  (O) 14                             21 (O)    |
     |  (O) 15  <<< BUZZER +               20 (O)    |
     |  (O) 16                             19 (O)    |
     |  (O) 17                             18 (O)    |
     |                                               |
     |     (O)    (O)     (O)      (O)               |
     |     3V3    GND    SWCLK    SWDIO              |
     +-----------------------------------------------+
              ^      ^
              |      +-- GND para todo
              +-- alimentación de los dos módulos
```

> El dibujo está hecho a partir de la foto de la placa. **La serigrafía manda:
> antes de enchufar nada, comprueba cada etiqueta en tu placa.** En concreto,
> los dos pines `G` del lado izquierdo se leen mal en la foto; si tienes un
> multímetro, confírmalos buscando continuidad con el `GND` del borde
> inferior.

#### Los cuatro pines del borde inferior

Es la particularidad más útil de esta placa. Abajo, separados de las dos
filas, hay cuatro pines rotulados:

| Pin | Para qué |
|---|---|
| **`3V3`** | salida de 3,3 V — **alimenta aquí los dos módulos** |
| **`GND`** | tierra |
| `SWCLK` | depuración por SWD (no lo usamos) |
| `SWDIO` | depuración por SWD (no lo usamos) |

Como `3V3` y `GND` están juntos y bien etiquetados, la alimentación se
resuelve ahí sin tocar los pines sin serigrafía de arriba a la derecha.

Los pines de arriba a la derecha (los seis o siete entre el USB-C y `RUN`) no
llevan etiqueta por la cara de arriba. En estas placas suelen ir impresos
**en el reverso**, y normalmente son `5V`/`VBUS`, `VSYS`, `GND`, `3V3_EN` y
`3V3`. **No conectes nada ahí sin darle la vuelta a la placa y leerlos**: uno
de ellos son 5 V y freiría el OLED.

#### Resumen: los cables

| Señal | GPIO | Busca esta marca | Dónde | Va a |
|---|---|---|---|---|
| SDA | `GP8` | **`8`** | izquierda | OLED SDA |
| SCL | `GP9` | **`9`** | izquierda | OLED SCL |
| GND | — | **`G`** | izquierda (el 2.º) | OLED GND |
| 3,3 V | — | **`3V3`** | borde inferior | OLED VCC **y** joystick +5V |
| VRx | `GP26` | **`A0`** | derecha | joystick VRx |
| VRy | `GP27` | **`A1`** | derecha | joystick VRy |
| SW | `GP22` | **`22`** | derecha | joystick SW |
| GND | AGND | **`AG`** | derecha | joystick GND |
| Audio | `GP15` | **`15`** | izquierda | buzzer + |
| GND | — | **`G`** | izquierda (el 1.º) | buzzer − |

Para la tierra del joystick conviene `AG` (AGND): es la tierra analógica, la
que usa el ADC como referencia, y da lecturas algo más estables. Cualquier
`GND` también funciona.

#### Los pines del OLED y del joystick

```
   Módulo OLED (4 pines)          Módulo joystick (5 pines)
   +---------------------+        +----------------------------+
   | GND VCC SCL SDA     |        | GND  +5V  VRx  VRy  SW     |
   +--|---|---|---|------+        +--|----|----|----|----|-----+
      |   |   |   |                  |    |    |    |    |
      G  3V3  9   8                 AG  3V3   A0   A1   22
                                          ^
                                     3V3, no 5 V

                                (marcas serigrafiadas en la placa)
```

El orden de los pines **varía entre fabricantes**: hay módulos OLED con el
orden `VCC GND SCL SDA` en vez de `GND VCC SCL SDA`. Mira siempre la
serigrafía impresa en tu placa, no este dibujo. Cambiar VCC y GND de sitio
suele destruir el módulo.

El pin del joystick rotulado **`+5V` se conecta a 3,3 V**, pese al nombre. El
módulo es solo dos potenciómetros y un pulsador, así que funciona igual, y
alimentarlo a 3,3 V es imprescindible: la salida de los potenciómetros va
directa al ADC del RP2040, que **no admite más de 3,3 V**. Con 5 V ahí, se
daña la entrada analógica.

#### Por qué esos pines y no otros

No son intercambiables por cualquiera. En el RP2040 cada función está
disponible solo en ciertos pines:

**I2C** — el periférico `i2c0` que usamos solo sale por estos:

| | Pines posibles |
|---|---|
| `i2c0` SDA | GP0, GP4, **GP8**, GP12, GP16, GP20 |
| `i2c0` SCL | GP1, GP5, **GP9**, GP13, GP17, GP21 |
| `i2c1` SDA | GP2, GP6, GP10, GP14, GP18, GP26 |
| `i2c1` SCL | GP3, GP7, GP11, GP15, GP19, GP27 |

Si mueves el OLED a un pin que no esté en esa lista, `gpio_set_function(...,
GPIO_FUNC_I2C)` no falla ni avisa: simplemente no habrá señal. Y si lo mueves
a un pin de `i2c1`, hay que cambiar también `I2C_PUERTO` en
`src/configuracion.h`.

**ADC** — aquí hay mucha menos elección. El RP2040 solo tiene **tres** entradas
analógicas accesibles:

| Canal | GPIO | Marca en la placa |
|---|---|---|
| ADC0 | GP26 | `A0` |
| ADC1 | GP27 | `A1` |
| ADC2 | GP28 | `A2` |

(ADC3 está cableado a VSYS y ADC4 al sensor de temperatura interno del chip;
ninguno de los dos sale al conector.) Como el joystick necesita dos, ya
gastamos ADC0 y ADC1. Solo queda GP28 libre para cualquier cosa analógica que
quieras añadir.

**El pulsador**, en cambio, puede ir en cualquier GPIO: es entrada digital
normal. `GP22` se eligió solo por quedar cerca de los pines del ADC.

#### Qué queda libre

Después de este montaje sobran **19 GPIO**: GP0-GP7, GP10-GP21 y GP28. Esta
placa además saca GP23, GP24, GP25 y GP29 (`A3`), que el Pico oficial no
expone.

Suficiente para añadir, por ejemplo, un zumbador para los rebotes (cualquier
GPIO), botones extra (cualquier GPIO) o un segundo joystick para dos
jugadores — aunque de este último solo cabría un eje, porque ya solo queda
GP28 como entrada analógica.

#### Cómo conectarlo, paso a paso

Todo va sobre protoboard, sin soldar y sin componentes externos: el OLED ya
lleva sus resistencias de *pull-up* y el joystick sus potenciómetros.

```
                       placa RP2040
                     +-----------------+
                     |                 |
   OLED              |  marca  = GPIO  |              JOYSTICK
  +--------+         |                 |         +---------------+
  | GND  --|---------|  G      GND     |         |               |
  | VCC  --|----+----|  3V3    3,3 V   |----+----|-- +5V         |
  | SCL  --|----|----|  9      GP9     |    |    |               |
  | SDA  --|----|----|  8      GP8     |    |    |               |
  +--------+    |    |                 |    |    |               |
                |    |  A0     GP26    |---------|-- VRx         |
                |    |  A1     GP27    |---------|-- VRy         |
                |    |  22     GP22    |---------|-- SW          |
                |    |  AG     AGND    |---------|-- GND         |
                |    +-----------------+    |    +---------------+
                |                           |
                +---- ambos módulos comparten ----+
                       la misma linea de 3V3
```

**Orden recomendado.** Con la placa **desconectada del USB**:

1. Lleva primero las dos líneas de alimentación a los raíles de la protoboard:
   `3V3` y `GND` del **borde inferior** de la placa, al raíl rojo y al azul.
2. Conecta el OLED: GND y VCC a los raíles, después SCL a `9` y SDA a `8`.
3. Conecta el joystick: GND a `AG` y +5V al raíl rojo (recuerda: ese pin va a
   3,3 V), después VRx a `A0`, VRy a `A1` y SW a `22`.
4. **Repasa VCC y GND de los dos módulos antes de enchufar el USB.** Es el
   único error que rompe cosas; los demás solo hacen que no funcione.
5. Enchufa el USB. El OLED debe encenderse en cuanto el programa arranca.

**Comprobaciones si algo va mal:**

| Síntoma | Qué mirar |
|---|---|
| El OLED no enciende nada | VCC y GND; luego la dirección `0x3C` / `0x3D` |
| Se enciende pero muestra basura | SDA y SCL cruzados (`8` y `9`) |
| Funciona a ratos, parpadea | mal contacto en la protoboard; recoloca los cables |
| El OLED calienta | **desconecta ya**: VCC y GND están invertidos |
| La paleta se mueve sola | GND del joystick suelto, o zona muerta corta |
| La paleta no responde | VRx/VRy cambiados de sitio, o eje equivocado en `main` |

**Sobre las pull-up.** Un bus I2C necesita dos resistencias que mantengan las
líneas en alto cuando nadie habla. El módulo OLED ya las trae (normalmente de
4,7 kΩ), y además `pantalla_iniciar()` activa las internas del RP2040 con
`gpio_pull_up()`. Tener las dos a la vez no es un problema: quedan en
paralelo y el bus funciona igual. Es un cinturón y tirantes deliberado, para
que la cosa arranque aunque el módulo que compres no las lleve.

**Longitud de los cables.** El I2C es sensible a la capacidad del cable. Con
los cables cortos de protoboard (10-20 cm) no hay problema a 400 kHz; si
necesitas alargarlos mucho y empiezas a ver basura en pantalla, baja `I2C_HZ`
a `100*1000` antes de sospechar de nada más.

### 1.2. La pantalla en detalle

El módulo es el que se vende como **«Pantalla OLED 128×64 0.96" SSD1306 I2C
DST-015-D»**. `DST-015-D` es la referencia del vendedor, no una designación
del fabricante del chip: por dentro es el módulo genérico de 4 pines con
controlador **SSD1306**, que es el que importa a efectos de programarlo.

| Característica | Valor |
|---|---|
| Controlador | SSD1306 |
| Diagonal | 0,96" |
| Resolución | 128 × 64 píxeles, monocromo |
| Área activa | ≈ 21,7 × 10,9 mm |
| Tamaño de píxel | ≈ 0,17 mm |
| Interfaz | I2C (4 pines: GND, VCC, SCL, SDA) |
| Dirección I2C | `0x3C` (algunos módulos, `0x3D`) |
| Alimentación | 3,3 V — aquí desde el pin **`3V3`** del borde inferior |
| Consumo | ~10-20 mA según cuántos píxeles estén encendidos |
| Ángulo de visión | > 160° |
| Retroiluminación | ninguna |

#### Se vende como «LCD», pero es OLED

Muchas tiendas lo listan como LCD y no lo es, y la diferencia es real:

- **Un LCD no emite luz.** Tiene cristales que bloquean o dejan pasar la luz
  de una retroiluminación que está siempre encendida detrás. Por eso un LCD
  apagado se ve gris, y por eso consume casi lo mismo esté como esté.
- **Un OLED emite luz por píxel.** No hay retroiluminación: el píxel negro
  está literalmente apagado. De ahí el contraste altísimo, el negro real, el
  ángulo de visión enorme… y que el consumo **dependa de lo que dibujes**.

Eso último se nota en este juego: la pantalla de menú, con cuatro palabras,
consume bastante menos que la partida con los 24 ladrillos encendidos.

#### Cuidado con el «burn-in»

Los OLED se desgastan con el uso, y un píxel que lleva horas encendido pierde
brillo respecto a sus vecinos. Si dejas una imagen fija mucho tiempo, se
queda marcada de forma permanente.

En este proyecto el candidato es la **línea separadora del marcador**, que
está encendida en cada frame de cada partida. No es un problema para uso de
clase, pero si vas a dejarlo funcionando horas seguidas, conviene apagar la
pantalla cuando no se está jugando (comando `0xAE`) o mover el HUD de vez en
cuando.

#### La dirección I2C: `0x3C` y `0x78` son la misma

Una confusión clásica al leer el datasheet. La dirección I2C tiene **7 bits**,
y al enviarla por el bus se desplaza un bit a la izquierda para dejar hueco al
bit de lectura/escritura:

```
0x3C = 0111100      (7 bits, lo que espera el Pico SDK)
0x78 = 01111000     (8 bits, 0x3C << 1, lo que suele poner el datasheet)
```

El Pico SDK trabaja con la de 7 bits, así que en `configuracion.h` va `0x3C`.
Si ves `0x78` en la documentación del módulo, **no es otra dirección**: es la
misma escrita de la otra forma.

Algunos módulos vienen configurados en `0x3D` (`0x7A` en 8 bits). Suele haber
una resistencia de cero ohmios en la parte de atrás, marcada como
`0x78 / 0x7A`, que se puede mover para cambiarla. Si tu pantalla no responde,
prueba a cambiar `PANTALLA_DIR` antes de sospechar del cableado.

#### 4 pines es I2C, 7 pines es SPI

Si compras otro módulo, cuenta los pines. El de 4 (GND, VCC, SCL, SDA) es
I2C, que es el que usa este proyecto. El de 7 es el mismo SSD1306 pero
cableado para SPI: más rápido, pero gasta más pines del Pico y necesitaría
otro driver. **No son intercambiables sin tocar `pantalla.c`.**

#### Si el tuyo es de dos colores

Muchos módulos de 0,96" son «bicolor»: las primeras **16 filas** del panel
son amarillas y las 48 restantes azules. No es software, es el propio panel:
esos píxeles se fabricaron con otro material y no hay comando que lo cambie.

Si el tuyo es de esos, en este juego el marcador y la línea separadora (que
ocupan las filas 0-8) saldrán en amarillo y el campo de juego en azul, lo
cual queda bastante bien por casualidad. Ten en cuenta que en el punto de
cambio de color hay una franja de un par de píxeles sin iluminar.

#### Por qué 1024 bytes exactos

El chip tiene su propia memoria de vídeo interna (la *GDDRAM*), de
128 × 64 / 8 = **1024 bytes**, que es exactamente el tamaño de nuestro
lienzo. Volcar la pantalla es copiar nuestro buffer sobre el suyo tal cual,
sin conversión ninguna — por eso el framebuffer está organizado por columnas
y no por filas (ver [§5.1](#51-el-framebuffer-no-va-por-filas-va-por-columnas)).

El SSD1306 también genera internamente los ~7 V que necesitan los píxeles
OLED, a partir de los 3,3 V de entrada. Eso lo hace la *charge pump*, y hay
que encenderla por software: es el comando `0x8D, 0x14` de la secuencia de
arranque en `src/pantalla.c`. **Si se olvida, la pantalla responde por I2C
pero no se ve nada** — un fallo clásico y desconcertante.

### 1.3. Controles

| Entrada | Efecto |
|---|---|
| Joystick eje Y | mueve la paleta |
| Botón SW | empieza la partida / pausa y reanuda |

Al empezar una partida hay una **cuenta de 1 a 3** antes de que salga la
pelota, con el campo ya visible detrás.

Y suena: un tono agudo al romper un ladrillo, uno medio al rebotar en la
paleta, uno grave en los muros, un pitido por cada número de la cuenta, y
melodías al empezar, ganar y perder.

La paleta va en el eje **Y** y no en el X porque en nuestro montaje el
joystick quedó girado 90°. Eso se decide en una sola línea del `main`
(ver [§8](#8-guía-de-cambios)), no dentro del juego.

---

## 2. Compilar y cargar

```powershell
cmake -G Ninja -B build      # solo la primera vez
ninja -C build
```

Para cargarlo, mantén pulsado el botón **BOOTSEL** del Pico mientras lo
conectas por USB, y después:

```powershell
picotool load build/Breakout-RP2040.uf2 -fx
```

El `-fx` reinicia la placa al terminar, así que el juego arranca solo.

Desde VS Code es más cómodo: las tareas **Compile Project** y **Run Project**
hacen lo mismo inyectando el entorno del toolchain (ver [§10](#10-anexo-entorno-de-vs-code)).

> El `-G Ninja` no es opcional en Windows. Sin él, CMake elige Visual Studio
> como generador y configura el proyecto contra el compilador equivocado. Si
> te pasa, no se arregla reconfigurando: hay que **borrar `build/` entero**,
> porque el generador queda grabado en `CMakeCache.txt`.

Al añadir un archivo `.c` nuevo hay que sumarlo al `add_executable(...)` del
`CMakeLists.txt`. No hay globbing: es a mano y a propósito, para que la lista
de fuentes esté siempre a la vista.

---

## 3. Cómo está organizado el código

```
Breakout-RP2040.c      raíz de composición: enciende el hardware y corre el bucle
src/
  configuracion.h      pines y medidas del hardware
  lienzo.h/.c          framebuffer en RAM + píxeles y rectángulos
  fuente.h/.c          fuente 5×7, escribe texto sobre el lienzo
  pantalla.h/.c        driver SSD1306: vuelca el lienzo por I2C
  entrada.h/.c         joystick: ejes por ADC y botón por GPIO
  juego.h/.c           las REGLAS del juego (sin SDK del Pico)
  render.h/.c          convierte el estado del juego en píxeles
  sonido.h/.c          buzzer pasivo por PWM
  musica.h/.c          notas y melodías (datos, sin SDK)
```

Cada módulo es un par `.h` / `.c`. El `.h` dice **qué** ofrece (es lo único
que necesitas leer para usarlo) y el `.c` **cómo** lo hace (nadie más lo ve).
Todo lo que no aparece en el `.h` va marcado `static` en el `.c`: es privado
del módulo y ningún otro archivo puede llamarlo.

### Cómo encajan las piezas

Los siete módulos están en **cuatro niveles**. Cada uno solo puede llamar
hacia abajo, nunca hacia arriba ni en horizontal:

```
             ┌───────────────────────────────────────────────────────┐
  NIVEL 3    │           Breakout-RP2040.c   ·   main()              │
  coordina   │   enciende el hardware · elige el eje · marca el ritmo │
             └───┬─────────────┬──────────────┬─────────────┬────────┘
                 │             │              │             │
     entrada_eje_y()   juego_actualizar()  render_dibujar()  pantalla_volcar()
                 │             │              │             │
             ┌───▼────┐   ┌────▼─────┐   ┌────▼─────┐   ┌───▼──────┐
  NIVEL 2    │entrada │   │  juego   │◀──│  render  │   │ pantalla │
  deciden    │ADC/GPIO│   │  reglas  │   │estado→px │   │  SSD1306 │
             └────────┘   └──────────┘   └────┬─────┘   └───┬──────┘
                                              │             │
                                         ┌────▼───┐         │
  NIVEL 1                                │ fuente │         │
  dibujan                                └────┬───┘         │
                                              │             │
                                         ┌────▼─────────────▼──┐
                                         │       lienzo        │
                                         │   framebuffer RAM   │
                                         └─────────────────────┘

             ┌───────────────────────────────────────────────────────┐
  NIVEL 0    │  configuracion.h  — solo #define, lo lee quien quiera  │
             └───────────────────────────────────────────────────────┘
```

`render` es el único módulo que cruza en horizontal, y en un solo sentido:
**lee** el estado del juego para dibujarlo. `juego` no sabe que `render`
existe.

#### El grafo real, sacado de los `#include`

Esto no es un dibujo idealizado: es lo que dicen los archivos. Cada fila son
los `#include` propios del proyecto que tiene ese `.c`.

| Archivo | Incluye del proyecto | ¿Incluye el Pico SDK? |
|---|---|---|
| `Breakout-RP2040.c` | juego, render, lienzo, pantalla, entrada | **sí** — `pico/stdlib.h` |
| `entrada.c` | entrada, configuracion | **sí** — `pico/stdlib.h`, `hardware/adc.h` |
| `pantalla.c` | pantalla, lienzo, configuracion | **sí** — `pico/stdlib.h`, `hardware/i2c.h` |
| `juego.c` | juego, configuracion | **no** |
| `render.c` | render, lienzo, fuente, configuracion | **no** |
| `fuente.c` | fuente, lienzo | **no** |
| `lienzo.c` | lienzo | **no** |
| `musica.c` | musica | **no** |
| `sonido.c` | sonido, configuracion | **sí** — `hardware/pwm.h`, `hardware/clocks.h` |

**Solo cuatro archivos de nueve tocan el SDK del Pico**, y son justo los que
tienen que tocarlo: el que enciende la placa y los tres drivers. Se puede
comprobar delante de la clase en un segundo:

```powershell
Select-String -Path *.c, src\*.c -Pattern 'pico/|hardware/' -List
```

Salen cuatro archivos. Ese comando es la demostración de que la arquitectura
es real y no solo un diagrama bonito en el README.

#### Las dos reglas que lo sostienen

**Regla 1 — `juego.c` no incluye ni una cabecera del Pico SDK.**
No sabe que existe un OLED, ni un joystick, ni el RP2040. Recibe un número
(la lectura del mando) y actualiza una estructura. Se puede leer y razonar
sin tener la placa delante, y si mañana lo llevas a un PC compila tal cual.

**Regla 2 — solo `pantalla.c`, `entrada.c` y `main` tocan el hardware.**
Si cambias de pantalla, tocas un archivo. Si cambias el mando, tocas otro.
El juego no se entera de ninguno de los dos cambios.

#### La prueba de que funciona

Cada cambio que hicimos durante el desarrollo tocó exactamente un nivel:

| Cambio | Archivos tocados | Niveles afectados |
|---|---|---|
| Añadir la pausa | `juego` + `render` + `main` | 3, 2 |
| Cambiar del eje X al Y | `entrada` + `main` (1 línea) | 3, 2 |
| Corregir el sentido invertido | `main` (1 carácter) | 3 |
| Cartel legible sobre el campo | `lienzo` + `render` | 2, 1 |

Ninguno obligó a tocar los cuatro niveles, y ninguno de los tres primeros
cambió una sola línea de cómo se dibuja o de cómo se habla con la pantalla.

### ¿Por qué molestarse, si cabía en un archivo?

Cabía: el proyecto empezó siendo un solo `.c` de 335 líneas y funcionaba. La
diferencia no está en que funcione, sino en **cuánto hay que entender para
cambiar algo**. Con todo junto, tocar el rebote de la pelota obliga a tener
delante el driver I2C, la fuente y el bucle principal. Separado, el rebote
son 20 líneas en `juego.c` que no dependen de nada más.

Un ejemplo real de este proyecto: cuando descubrimos que la paleta se movía
al revés, la corrección fue **un signo menos en el `main`** y `juego.c` no se
tocó. Con todo en un archivo, lo natural habría sido meter ese menos dentro
de la función que mueve la paleta, y a partir de ahí las reglas del juego
quedarían atadas para siempre a cómo estaba puesto un cable.

---

## 4. Recorrido módulo por módulo

### `configuracion.h` — el mapa de cables

Solo `#define`. Pines del I2C, dirección del display (`0x3C`), pines del
joystick y el tamaño del panel (128×64). No tiene `.c` porque no hace nada:
solo da nombre a números que si no aparecerían sueltos por todo el código.

### `lienzo.h/.c` — el papel donde se dibuja

Un `uint8_t buffer[1024]` estático y cuatro funciones: limpiar, encender un
píxel, rectángulo relleno y rectángulo borrado. **No sabe nada de I2C ni de
la pantalla**: es memoria y nada más.

Es el módulo más pequeño y el más usado. `lienzo_punto()` recorta solo las
coordenadas fuera de pantalla, así que el resto del código puede dibujar sin
comprobar límites nunca.

### `fuente.h/.c` — las letras

Una tabla de 36 glifos dibujados a mano (`0-9` y `A-Z`), 5 bytes cada uno.
Cualquier carácter que no esté en la tabla —incluido el espacio— simplemente
no se dibuja, que es justo lo que queremos.

No hay minúsculas ni acentos: por eso todos los textos del juego están en
mayúsculas (`PULSA SW`, `GAME OVER`, `VIDA MENOS`).

`fuente_caracter_grande()` amplía un carácter dibujando cada píxel del glifo
como un cuadrado de N×N. No hace falta guardar una segunda fuente más grande:
el número de la cuenta regresiva sale de la misma tabla de 5×7, a escala 5.

### `pantalla.h/.c` — el driver del SSD1306

El único módulo que habla con el chip del display. Ofrece dos funciones:
`pantalla_iniciar()` (configura el I2C y envía la secuencia de arranque) y
`pantalla_volcar()` (manda los 1024 bytes del lienzo).

La secuencia de arranque son 25 comandos que configuran multiplexado,
contraste, orientación y la *charge pump* (la bomba de carga que genera los
~7 V que necesitan los píxeles OLED). Están comentados uno a uno en el `.c`.

En I2C, cada mensaje lleva delante un byte que dice de qué tipo es: `0x00`
para comandos, `0x40` para datos. Por eso el volcado copia el lienzo a un
buffer de 1025 bytes con el `0x40` al principio, en vez de enviarlo directo.

### `entrada.h/.c` — el joystick

`adc_read()` devuelve **0..4095** (12 bits) y en reposo ronda 2048. Restando
ese centro, la lectura queda con signo: **−2048 .. +2047**, mucho más cómoda.

Ofrece los dos ejes (`entrada_eje_x`, `entrada_eje_y`) y no decide cuál se
usa: eso depende de cómo esté montado el joystick, no de cómo funcione el
ADC, así que lo decide el `main`.

### `juego.h/.c` — las reglas

El corazón del proyecto y el archivo que hay que leer primero. Todo el estado
de la partida vive en una única `struct Juego`: ladrillos, paleta, pelota,
puntos, vidas y estado. No hay variables globales sueltas.

Su función principal es:

```c
EventoJuego juego_actualizar(Juego *j, int eje_x);
```

Le das el estado y la lectura del mando; avanza la simulación un paso. Esa
firma es el contrato que aísla el juego del hardware.

### `render.h/.c` — el aspecto

Traduce la `struct Juego` a píxeles. Es la frontera entre *qué está pasando*
y *cómo se ve*: `juego.c` no dibuja nada y `render.c` no decide nada. Si
quisieras rehacer por completo el aspecto del juego, este es el único archivo
que tocarías.

### `sonido.h/.c` y `musica.h/.c` — el audio

`sonido.c` es el tercer driver: genera notas moviendo un pin con **PWM**, y es
el único que sabe que hay un buzzer. `musica.c` son solo tablas de notas, así
que —como `juego.c`— no incluye el SDK.

Los efectos no bloquean: se explica en [§5.6](#56-el-sonido-por-qué-el-juego-no-sabe-que-hay-un-buzzer).

---

## 5. Los seis conceptos que hay que entender

Si tienes que explicar el proyecto, estos son los puntos que no son obvios.

### 5.1. El framebuffer no va por filas, va por columnas

Es lo que más sorprende. El buffer son 1024 bytes = **128 columnas × 8
páginas**, y cada byte es una *columna vertical de 8 píxeles*, no una fila.

```
           x=0    x=1    x=2   ...  x=127
         +------+------+------+---+------+
página 0 | y0-7 | y0-7 | y0-7 |   | y0-7 |   bit 0 = y=0 (arriba)
         +------+------+------+---+------+   bit 7 = y=7 (abajo)
página 1 | y8-15 ...                     |
         +-------------------------------+
   ...   |                               |
página 7 | y56-63 ...                    |
         +-------------------------------+
```

El píxel (x, y) vive en el byte `x + (y / 8) * 128`, bit `y % 8`. Toda esa
cuenta está encerrada en `lienzo_punto()` (`src/lienzo.c:11`) y **nadie más
en el proyecto necesita saberla**.

No es un capricho: es cómo el chip SSD1306 tiene organizada su memoria
interna, así que enviarlo en ese formato permite volcar el buffer entero de
un tirón sin reordenar nada.

### 5.2. Se dibuja en RAM y se vuelca de golpe

Nunca se escribe directamente en la pantalla. Cada frame se pinta completo en
el lienzo (que es RAM del Pico) y solo al final se envía por I2C en **una
sola transferencia**. Si dibujáramos elemento por elemento sobre el display,
se vería el trazado en marcha: parpadeo y desgarros.

El volcado cuesta unos **23 ms** a 400 kHz, y es lo que marca el ritmo real
del juego: unos 35 fps. Por eso el `sleep_ms(MS_FRAME)` del bucle es de solo
5 ms — el trabajo pesado ya lo hizo el I2C.

### 5.3. La pelota se mueve en subpíxeles

Las coordenadas de la pelota se guardan **multiplicadas por 8**: una unidad
es 1/8 de píxel. Para dibujar se divide entre 8.

¿Por qué? Porque no usamos números decimales (en un microcontrolador sin FPU
son lentos y no hacen falta). Con enteros normales, la velocidad más lenta
posible sería 1 píxel por frame y la siguiente 2: el doble. No habría forma
de hacer un ángulo suave. Con la escala ×8 podemos representar velocidades
como 1,25 px/frame guardando simplemente un 10.

Se ve en el rebote de la paleta (`src/juego.c:82`): el punto de impacto
decide el ángulo de salida, y ese cálculo necesita esa resolución fina.

### 5.4. Las colisiones se resuelven un eje cada vez

En `juego_actualizar()` la pelota se mueve primero en X, se comprueba el
choque, y **después** en Y y se vuelve a comprobar:

```c
int anterior = j->pelota_x;
j->pelota_x += j->velocidad_x;
if (romper_ladrillo(...)) { j->pelota_x = anterior; j->velocidad_x = -j->velocidad_x; }

anterior = j->pelota_y;
j->pelota_y += j->velocidad_y;
if (romper_ladrillo(...)) { j->pelota_y = anterior; j->velocidad_y = -j->velocidad_y; }
```

Si movieras los dos ejes a la vez y luego comprobaras, sabrías *que* chocó
pero no *por dónde*, y no podrías decidir qué componente invertir. Separando
los ejes, el que provocó el choque es el que se invierte: la pelota que llega
por un lado rebota de lado, y la que llega por abajo rebota hacia abajo.

Guardar `anterior` y restaurarlo es lo que evita que la pelota se quede
incrustada dentro del ladrillo.

### 5.5. El botón se lee por flanco, no por nivel

```c
bool ahora = !gpio_get(PIN_SW);       // pull-up: pulsado = 0
bool flanco = (ahora && !anterior);   // solo el instante de bajada
anterior = ahora;
```

El bucle da unas 30 vueltas por segundo. Si preguntáramos "¿está pulsado?",
una pulsación normal de medio segundo contaría como quince pulsaciones y el
juego se pausaría y despausaría sin control. Detectando el **flanco** (el
instante en que pasa de suelto a pulsado), una pulsación es un evento.

Ese `static bool anterior` es memoria entre llamadas: la función recuerda
cómo estaba el botón la vuelta anterior.

---

### 5.6. El sonido: por qué el juego no sabe que hay un buzzer

Añadir sonido es el mejor ejemplo de por qué el proyecto está separado en
capas, porque tocaba resolver un problema incómodo: **el buzzer es hardware y
`juego.c` no puede tocar hardware**, pero es el juego el que sabe cuándo la
pelota rompe un ladrillo.

La solución es que el juego **no toca nada, solo informa**. `juego_actualizar()`
devuelve un resumen de lo que ha pasado, y `main` decide si eso hace ruido:

```c
typedef enum {
    EVENTO_NADA         = 0,
    EVENTO_MURO         = 1 << 0,   // rebote en pared o techo
    EVENTO_LADRILLO     = 1 << 1,   // ladrillo roto
    EVENTO_PALETA       = 1 << 2,   // rebote en la paleta
    EVENTO_VIDA_PERDIDA = 1 << 3
} EventoJuego;
```

Son **banderas**, una por bit, porque en un mismo frame pueden pasar varias
cosas a la vez. Se combinan con `|` y se consultan con `&`:

```c
eventos |= EVENTO_LADRILLO;              // en juego.c: apuntar que pasó
if (evento & EVENTO_LADRILLO) ...        // en main: reaccionar
```

Y la traducción de «qué pasó» a «qué se oye» vive en `main`, que es el único
sitio que conoce a la vez las reglas y el altavoz:

```c
static void sonar_eventos(EventoJuego evento) {
    if      (evento & EVENTO_LADRILLO) sonido_tono(LA5,  30);
    else if (evento & EVENTO_PALETA)   sonido_tono(MI5,  25);
    else if (evento & EVENTO_MURO)     sonido_tono(DO4,  20);
}
```

**Si mañana quitas el buzzer, borras esa función y ya está.** `juego.c` no
cambia: seguiría informando de sus eventos, y simplemente nadie los
escucharía. Eso es lo que se gana teniendo las capas separadas.

#### Buzzer pasivo, no activo

No son lo mismo y solo uno sirve para música:

| | Buzzer **activo** | Buzzer **pasivo** |
|---|---|---|
| Lleva oscilador dentro | sí | no |
| Le das corriente y… | pita en su tono fijo | no suena |
| Para que suene hay que… | encenderlo | darle una onda cuadrada |
| Puede tocar melodías | **no** | **sí** |

Necesitamos el **pasivo**. Si conectas uno activo, oirás pitidos del mismo
tono en vez de notas: el juego funciona, pero la música no.

Se distinguen porque el activo suele ser algo más alto y llevar la parte de
abajo sellada con una pegatina; el pasivo tiene la placa de circuito a la
vista. Si dudas, tócalo con 3,3 V un instante: si pita solo, es activo.

#### Cómo se genera una nota con PWM

El RP2040 no tiene salida de audio: lo que hace `sonido.c` es encender y
apagar el pin muy rápido con el **PWM**, y esa onda cuadrada mueve la
membrana del buzzer. La frecuencia con la que enciende y apaga *es* la nota.

El PWM cuenta de 0 a `WRAP` y vuelve a empezar; cada vuelta es un ciclo de la
onda. La frecuencia que sale es:

```
        frecuencia del reloj (125 MHz)
  f = ----------------------------------
           divisor  ×  (WRAP + 1)
```

`WRAP` se deja fijo en 4095 y se despeja el **divisor**, que es lo único que
cambia de una nota a otra:

```c
float divisor = (float)clock_get_hz(clk_sys) / (float)(hz * (WRAP + 1));
```

El divisor solo puede ir de 1 a 255, lo que acota el rango a unos **120 Hz -
30 kHz**. De sobra: la nota más grave que usamos es SOL3 (196 Hz).

El **ciclo de trabajo** (cuánto tiempo de cada vuelta está el pin en alto)
controla el volumen. Al 50 % suena a tope; el proyecto usa 1/8 para que no
sea insoportable en clase. Se cambia en `VOLUMEN`, en `src/sonido.c`.

#### Los efectos no pueden bloquear

Un pitido de 30 ms hecho con `sleep_ms(30)` costaría casi un frame entero: el
juego daría tirones cada vez que la pelota tocara algo.

Por eso `sonido_tono()` **arranca la nota y vuelve enseguida**. Se apunta en
una variable cuándo hay que callar, y el bucle principal llama cada vuelta a
`sonido_actualizar()`, que apaga el pin si ya venció el plazo:

```c
void sonido_actualizar(void) {
    if (sonando && time_reached(fin_nota)) sonido_silencio();
}
```

Es el mismo truco que usa cualquier motor de juego: en vez de esperar, se
apunta la hora del final y se comprueba en cada vuelta.

Las **melodías** sí bloquean (`sonido_melodia()` usa `sleep_ms`), pero solo
suenan en el menú, la victoria y la derrota, donde el juego está parado y no
hay nada que frenar.

#### Las melodías son datos, no código

`src/musica.c` es una lista de notas y nada más:

```c
const Nota MELODIA_VICTORIA[] = {
    {DO5, 100}, {MI5, 100}, {SOL5, 100}, {DO6, 100}, {SOL5, 100}, {DO6, 400}
};
```

Igual que `juego.c`, **no incluye el Pico SDK**: describe qué tocar, no cómo
sonarlo. Para cambiar la música se editan esos números y no se toca ni una
línea del resto del proyecto.

Las frecuencias son las del temperamento igual con LA4 = 440 Hz, y están
como `#define` en `src/musica.h`. Cada octava dobla la frecuencia: DO5 (523)
es exactamente el doble de agudo que DO4 (262).

---

## 6. El bucle principal, línea por línea

`Breakout-RP2040.c` no contiene reglas del juego ni código de dibujo. Solo
coordina, y cabe entero en una pantalla. Un frame son cuatro pasos:

| Paso | Módulo | Qué hace |
|---|---|---|
| 1 | `entrada` | leer el joystick |
| 2 | `juego` | avanzar la simulación un paso |
| 3 | `render` → `lienzo` | pintar el estado en RAM |
| 4 | `pantalla` | volcar el lienzo al OLED por I2C |

### 6.1. Diagrama de flujo

Todo el programa es esto. Desde que se enchufa el USB hasta que se desenchufa:

```
                        ┌──────────────────┐
                        │     ARRANQUE     │
                        └────────┬─────────┘
                                 ▼
                    ┌────────────────────────┐
                    │ stdio_init_all()       │
                    │ pantalla_iniciar()     │  I2C + secuencia SSD1306
                    │ entrada_iniciar()      │  ADC + pull-up del botón
                    │ juego_iniciar()        │  estado = MENU
                    └────────────┬───────────┘
                                 ▼
   ╔═════════════════════════════════════════════════════════╗
   ║              BUCLE PRINCIPAL   while (true)             ║
   ╚═════════════════════════════════════════════════════════╝
                                 ▼
                   ┌─────────────────────────┐
                   │ leer botón (por flanco) │
                   └────────────┬────────────┘
                                ▼
                    ╱ ¿pulsación Y estamos ╲
                   ╱  jugando o pausados?   ╲──── no ───┐
                   ╲                        ╱           │
                    ╲______________________╱            │
                                │ sí                    │
                                ▼                       │
                    ┌───────────────────────┐           │
                    │ alternar pausa        │           │
                    │ consumir el flanco    │           │
                    └───────────┬───────────┘           │
                                ▼                       │
                                └───────────┬───────────┘
                                            ▼
                                  ╱ ¿estado == CUENTA? ╲──── sí ──► pintar número,
                     ╲____________________╱            pitido, 600 ms,
                                │ no                   siguiente número
                                ▼
                    ╱ ¿estado == JUGANDO? ╲
                    ┌──── no ───╱                       ╲─── sí ────┐
                    ▼           ╲_______________________╱           ▼
      ┌──────────────────────────┐                    ┌──────────────────────┐
      │ MENU / PAUSA / FIN       │                    │ PARTIDA              │
      ├──────────────────────────┤                    ├──────────────────────┤
      │ render_dibujar()         │                    │ juego_actualizar(    │
      │ pantalla_volcar()        │                    │   -entrada_eje_y() ) │
      │                          │                    └──────────┬───────────┘
      │ ¿pulsación?              │                               ▼
      │   └─► juego_nueva_       │                    ╱ ¿evento == VIDA   ╲
      │        partida()         │              ┌─sí─╱     PERDIDA?       ╲─no─┐
      │                          │              │    ╲___________________╱     │
      │ sleep_ms(30)             │              ▼                              ▼
      └────────────┬─────────────┘  ┌───────────────────────┐   ┌──────────────────────┐
                   │                │ render_vida_perdida() │   │ render_dibujar()     │
                   │                │ pantalla_volcar()     │   │ pantalla_volcar()    │
                   │                │ sleep_ms(700)         │   │ sleep_ms(5)          │
                   │                │ juego_sacar_pelota()  │   └──────────┬───────────┘
                   │                └───────────┬───────────┘              │
                   │                            │                          │
                   └────────────────────────────┴──────────────────────────┘
                                            │
                                            └──► vuelve al inicio del bucle
```

Fíjate en que **los tres caminos terminan igual**: dibujan, vuelcan y
duermen. Lo único que cambia es qué se dibuja y cuánto se espera. El bucle no
tiene salida: un microcontrolador no «termina», se queda dando vueltas hasta
que le quitas la corriente.

#### Y dentro de `juego_actualizar()`

El paso «avanzar la simulación» del diagrama de arriba, por dentro:

```
   juego_actualizar(juego, eje)
            │
            ▼
   ┌────────────────────┐
   │ mover_paleta()     │  zona muerta, y recortar a los bordes
   └─────────┬──────────┘
             ▼
   ┌────────────────────┐
   │ pelota += vel_x    │  ── ¿choca con muro izq/der? ──► invertir vel_x
   │                    │  ── ¿choca con ladrillo?     ──► deshacer + invertir
   └─────────┬──────────┘
             ▼
   ┌────────────────────┐
   │ pelota += vel_y    │  ── ¿choca con el techo?     ──► invertir vel_y
   │                    │  ── ¿choca con ladrillo?     ──► deshacer + invertir
   └─────────┬──────────┘
             ▼
   ┌────────────────────┐
   │ rebotar_en_paleta()│  el punto de impacto decide el ángulo de salida
   └─────────┬──────────┘
             ▼
      ╱ ¿pelota por  ╲            ┌─────────────────────────────┐
     ╱  debajo de la  ╲─── sí ───►│ vidas--                     │
     ╲    pantalla?   ╱           │ ¿quedan? → EVENTO_VIDA_...  │
      ╲______________╱            │ ¿no?     → estado = PERDIDO │
             │ no                 └─────────────────────────────┘
             ▼
      ╱ ¿quedan       ╲
     ╱   ladrillos?    ╲─── no ───► estado = GANADO
     ╲________________╱
             │ sí
             ▼
        EVENTO_NADA
```

Los dos ejes se resuelven por separado y **en ese orden**: es lo que permite
saber qué componente de la velocidad hay que invertir cuando choca (ver
[§5.4](#54-las-colisiones-se-resuelven-un-eje-cada-vez)).

### 6.2. Los tres caminos del bucle

El bucle tiene tres caminos, y sale por el primero que corresponda:

```c
bool pulsado = entrada_boton_pulsado();

// (a) Pausa: el mismo botón congela y reanuda
if (pulsado && (estado == JUGANDO || estado == PAUSADO)) {
    juego_alternar_pausa(&juego);
    pulsado = false;          // <- el flanco se consume aquí
}

// (b) Fuera de partida: menú, pausa, derrota o victoria
if (estado != JUGANDO) {
    render_dibujar(&juego);   // dibuja lo que toque según el estado
    pantalla_volcar(lienzo_buffer());
    if (pulsado) juego_nueva_partida(&juego);
    sleep_ms(30);
    continue;
}

// (c) Partida en curso
EventoJuego evento = juego_actualizar(&juego, -entrada_eje_y());
if (evento == EVENTO_VIDA_PERDIDA) { /* aviso, pausa 700 ms, sacar pelota */ }
render_dibujar(&juego);
pantalla_volcar(lienzo_buffer());
sleep_ms(5);
```

Dos detalles que parecen menores y no lo son:

**El `pulsado = false` de la línea 66.** Sin él, la misma pulsación pausaría
la partida (bloque a) y acto seguido el bloque (b) la leería otra vez como
"empezar partida", reiniciando el marcador a cero. Marcar el flanco como
consumido evita que un evento se procese dos veces.

**El `sleep_ms(700)` está en el `main`, no en `juego.c`.** Cuando pierdes una
vida hay que mostrar el aviso y esperar. Esperar es medir tiempo, y medir
tiempo es hardware. Por eso `juego_actualizar()` no espera: devuelve un
`EVENTO_VIDA_PERDIDA` y deja que quien llama decida qué hacer con él. Esa
decisión es exactamente lo que permite que `juego.c` no incluya el SDK.

---

## 7. Máquina de estados

```
                     boton
        +--------------------------------+
        |                                |
        v          boton                 |
    +--------+  ----------->  +---------+|
    |  MENU  |                | JUGANDO ||
    +--------+                +---------+|
                               ^  |   |  |
                        boton  |  |   |  | se acaban las vidas
                               |  v   |  |
                            +---------+| |          boton
                            | PAUSADO || +---> +---------+
                            +---------+|       | PERDIDO |----+
                                       |       +---------+    |
                     no quedan         |                      |
                     ladrillos         v       +---------+    |
                                    -------->  | GANADO  |----+
                                               +---------+  boton
```

Seis estados, un `enum` en `src/juego.h`. Entre `MENU` y `JUGANDO` está
`CUENTA`: la cuenta de **1 a 3** que da tiempo a colocar la mano antes de que
salga la pelota. Es un estado normal y corriente, no un caso especial, y por
eso encajó sin tocar nada de lo que ya había: `render_dibujar()` ganó un
`case` y el bucle un bloque.

Cada número se ve `MS_CUENTA` (600 ms) y suena un pitido; el **3** suena más
agudo, que es la señal de salida. Para invertirla a 3-2-1 se cambian
`CUENTA_PRIMERO` y `CUENTA_ULTIMO` en `src/juego.h` y el `++` por `--` en
`juego_avanzar_cuenta()`. El `main` solo pregunta "¿estamos
jugando?" y `render_dibujar()` tiene un `switch` que decide qué pintar.

**La pausa es el ejemplo más limpio del diseño.** Congelar el juego es
literalmente *no llamar a `juego_actualizar()`*. No hay que guardar la
posición de la pelota, ni el estado de los ladrillos, ni restaurar nada al
volver: como toda la partida vive dentro de la struct `Juego` y nadie más la
toca, dejar de actualizarla ya **es** la pausa.

Es el pago directo de haber agrupado el estado en una estructura. Por ese
mismo motivo sería fácil añadir "guardar partida" o un modo de dos jugadores:
hay un único sitio donde está todo.

---

## 8. Guía de cambios

Qué archivo tocar para cada cosa. Casi todos son de una línea.

| Quiero... | Archivo | Cómo |
|---|---|---|
| Mover un cable de pin | `src/configuracion.h` | cambiar el `#define` |
| Pantalla que no responde a `0x3C` | `src/configuracion.h` | `PANTALLA_DIR` a `0x3D` |
| Más velocidad de refresco | `src/configuracion.h` | `I2C_HZ` a `1000*1000` |
| Que la paleta vaya en el otro eje | `Breakout-RP2040.c:83` | `entrada_eje_x()` / `entrada_eje_y()` |
| Que la paleta vaya al revés | `Breakout-RP2040.c:83` | poner o quitar el `-` |
| Más o menos vidas | `src/juego.h` | `VIDAS_INICIALES` |
| Más filas de ladrillos | `src/juego.h` | `LADRILLO_FILAS` |
| Paleta más ancha (más fácil) | `src/juego.h` | `PALETA_ANCHO` |
| Pelota más rápida | `src/juego.h` | `VELOCIDAD` (en subpíxeles) |
| Joystick más o menos sensible | `src/juego.c:5` | `ZONA_MUERTA` y `PASO_PALETA` |
| Cambiar los textos | `src/render.c` | solo mayúsculas y dígitos |
| Cambiar las melodías | `src/musica.c` | editar las tablas de notas |
| Cuenta más larga o corta | `Breakout-RP2040.c` | `MS_CUENTA` |
| Cuenta al revés (3-2-1) | `src/juego.h` + `juego.c` | invertir `CUENTA_*` y el `++` |
| Número de la cuenta más grande | `src/render.c` | `CUENTA_ESCALA` |
| Subir o bajar el volumen | `src/sonido.c` | `VOLUMEN` (máximo: `(WRAP+1)/2`) |
| Quitar el sonido | `Breakout-RP2040.c` | borrar `sonar_eventos()` y sus llamadas |
| Mover el buzzer de pin | `src/configuracion.h` | `PIN_BUZZER` |
| Rehacer el aspecto del juego | `src/render.c` | y nada más |

Fíjate en que **`juego.c` casi nunca aparece**: solo cuando cambias una regla
de verdad. Eso es la señal de que las capas están bien puestas.

### Añadir un módulo nuevo

1. Crea `src/loquesea.h` y `src/loquesea.c`.
2. Añade `src/loquesea.c` al `add_executable(...)` del `CMakeLists.txt`.
3. `#include "loquesea.h"` donde lo necesites (sin prefijo: `src/` ya está en
   los include).

---

## 9. Problemas frecuentes

**La pantalla no enciende.** Comprueba la dirección I2C. La mayoría de los
módulos son `0x3C`, pero algunos son `0x3D`; está en `PANTALLA_DIR`. Revisa
también que SDA y SCL no estén cruzados: SDA es GP8 y SCL es GP9.

**La pantalla se ve pero con basura o cortada.** Casi siempre es el ancho de
banda: baja `I2C_HZ` a `100*1000` para descartarlo, o revisa que los cables
no sean demasiado largos.

**La paleta se mueve sola.** La zona muerta se te quedó corta para tu
joystick. Sube `ZONA_MUERTA` en `src/juego.c:5`.

**La paleta va al revés.** El sentido del eje depende de cómo esté montado el
módulo. Pon o quita el signo menos en `Breakout-RP2040.c:83`.

**El buzzer no suena, o suena siempre igual.** Si pita pero todas las notas
son idénticas, es un buzzer **activo** y necesitas uno **pasivo** (ver
[§5.6](#56-el-sonido-por-qué-el-juego-no-sabe-que-hay-un-buzzer)). Si no suena
nada, comprueba la polaridad: el `+` va a `15` y el `−` a GND.

**El buzzer suena demasiado fuerte.** Baja `VOLUMEN` en `src/sonido.c`.

**`printf` no muestra nada.** La salida va por **USB CDC**, no por UART
(`pico_enable_stdio_usb 1` en el `CMakeLists.txt`). El puerto serie aparece
al conectar el Pico *ya programado*. Además, Windows tarda un momento en
enumerarlo: los primeros `printf` justo después del arranque se pierden.

**CMake se queja de `Does not match the generator used previously`.** Alguien
configuró el `build/` sin `-G Ninja`. No se arregla reconfigurando: borra
`build/` entero y vuelve a empezar.

**El binario crece de golpe sin motivo.** Si has borrado archivos `.obj` a
mano, el enlazado puede quedar inconsistente. Borra `build/` y reconfigura;
el tamaño normal de este proyecto ronda los **31 KB** de código.

---

## 10. Anexo: entorno de VS Code

Esta sección es para montar el proyecto desde cero en otra máquina. Si ya te
compila, puedes saltártela.

### 10.1. Instalación

**1. Visual Studio Code.** Desde [code.visualstudio.com](https://code.visualstudio.com).

**2. La extensión Raspberry Pi Pico.** En el panel de extensiones busca
`raspberry-pi.raspberry-pi-pico` (autor: Raspberry Pi) e instálala. Es la
pieza clave: **descarga ella sola todo el toolchain**, así que no hay que
instalar a mano ni el compilador ARM, ni CMake, ni Ninja, ni OpenOCD.

Al abrir el proyecto, VS Code te recomendará las cinco extensiones que usa
—están declaradas en `.vscode/extensions.json`—:

| Extensión | Para qué |
|---|---|
| `raspberry-pi.raspberry-pi-pico` | el SDK, el toolchain y los comandos del Pico |
| `ms-vscode.cpptools` | IntelliSense de C/C++ |
| `ms-vscode.cpptools-extension-pack` | CMake Tools y complementos |
| `marus25.cortex-debug` | depuración paso a paso por SWD |
| `ms-vscode.vscode-serial-monitor` | leer la salida `printf` por USB |

**3. Deja que descargue el SDK.** La primera vez que abras un proyecto Pico,
la extensión se baja todo a `~/.pico-sdk/` (en Windows,
`C:\Users\<tu-usuario>\.pico-sdk\`). Tarda un rato y ocupa un par de GB. Las
versiones que usa este proyecto:

| Componente | Versión |
|---|---|
| Pico SDK | 2.3.0 |
| Toolchain `arm-none-eabi` | 15.2.Rel1 (GCC 15.2.1) |
| picotool | 2.3.0 |
| CMake | 4.3.4 |
| Ninja | 1.13.2 |
| OpenOCD | 0.12.0+dev |

> Esas versiones están escritas **a mano en los cinco archivos de
> `.vscode/`** y también en el `CMakeLists.txt`. Si actualizas el SDK, hay
> que cambiarlas en todos los sitios o las rutas dejan de resolver.

**4. Abre la carpeta del proyecto**, no la carpeta padre. VS Code debe ver el
`CMakeLists.txt` en la raíz.

### 10.2. Compilar y ejecutar desde VS Code

En la barra inferior y en la paleta de comandos (`Ctrl+Shift+P` → *Tasks: Run
Task*) tienes las tareas definidas en `.vscode/tasks.json`:

| Tarea | Qué hace | Necesita |
|---|---|---|
| **Compile Project** | `ninja -C build` | nada |
| **Run Project** | carga el `.uf2` con picotool | Pico en modo BOOTSEL |
| **Flash** | graba el `.elf` con OpenOCD | sonda SWD |
| **Rescue Reset** | despierta un Pico bloqueado | sonda SWD |
| **RISC-V Reset (RP2350)** | solo para Pico 2 | sonda SWD, no aplica aquí |

Usar las tareas es preferible a la terminal a pelo, porque **inyectan el
entorno del toolchain**: si escribes `ninja` en una terminal recién abierta y
no tienes las variables de entorno puestas, no lo encuentra.

Para leer los `printf`: conecta el Pico ya programado, abre el **Serial
Monitor** y elige el puerto COM que aparece, a **115200** baudios.

### 10.3. Qué hace cada JSON

Los cinco archivos de `.vscode/` los genera la extensión. Vale la pena saber
qué hay dentro, porque casi todos los problemas de entorno se explican ahí.

**`settings.json` — el entorno del toolchain.**
La parte importante es `terminal.integrated.env.windows`, que define para
cada terminal que abras dentro de VS Code:

```json
"PICO_SDK_PATH":       "${env:USERPROFILE}/.pico-sdk/sdk/2.3.0",
"PICO_TOOLCHAIN_PATH": "${env:USERPROFILE}/.pico-sdk/toolchain/15_2_Rel1",
"Path": ".../toolchain/15_2_Rel1/bin;.../picotool/2.3.0/picotool;.../cmake/v4.3.4/bin;.../ninja/v1.13.2;${env:PATH}"
```

Es decir: **el toolchain no se instala en el sistema, se añade al `PATH` solo
dentro de VS Code**. Por eso `arm-none-eabi-gcc` funciona en la terminal
integrada y puede no funcionar en una terminal normal de Windows (a menos que
hayas añadido esas rutas a tus variables de usuario, que es lo que tenemos
hecho en esta máquina).

Aquí está también `"cmake.generator": "Ninja"`, que es lo que evita que CMake
elija Visual Studio.

**`cmake-kits.json` — el "kit" de compilación.**
Le dice a la extensión CMake Tools qué compilador usar. No pone rutas fijas,
sino que se las pregunta a la extensión del Pico:

```json
"C": "${command:raspberry-pi-pico.getCompilerPath}"
```

Ese `${command:...}` es una llamada a la extensión: se resuelve en el momento
de compilar. Por eso el kit se llama simplemente **Pico** y hay que tenerlo
seleccionado en la barra de estado.

**`c_cpp_properties.json` — IntelliSense.**
Solo afecta al editor: el subrayado rojo, el autocompletado y el "ir a
definición". **No influye en la compilación.** Apunta al
`build/compile_commands.json` que genera CMake, que es donde están los flags
reales de cada archivo.

De aquí viene un despiste clásico: si `build/` no existe todavía, IntelliSense
subraya en rojo medio proyecto aunque el código esté perfecto. **Compila una
vez y el rojo desaparece.**

**`tasks.json` — los botones.**
Las cinco tareas de la tabla de arriba. Cada una llama al ejecutable
correspondiente con su ruta completa dentro de `~/.pico-sdk/`, y las que
necesitan saber qué binario cargar usan `${command:raspberry-pi-pico.launchTargetPath}`,
otra consulta a la extensión.

**`launch.json` — depuración.**
Define *Pico Debug (Cortex-Debug)*, que arranca un OpenOCD embebido, y una
variante para OpenOCD externo. Permite breakpoints y ver variables en vivo,
pero **necesita una sonda SWD**: otro Pico con el firmware *debugprobe*, o
cualquier adaptador CMSIS-DAP. Con solo el cable USB no se puede depurar así;
ahí la herramienta es `printf`.

Un detalle heredado: usa `monitor reset init` en vez del habitual
`monitor reset halt`. Viene de cuando el binario se ejecutaba desde RAM
(`no_flash`). Funciona igual con binarios en flash, que es la configuración
actual, así que se dejó como estaba.

### 10.4. Sin VS Code

No hace falta el editor para compilar. Basta con tener el toolchain en el
`PATH` y estas variables de entorno:

```powershell
$env:PICO_SDK_PATH       = "$env:USERPROFILE\.pico-sdk\sdk\2.3.0"
$env:PICO_TOOLCHAIN_PATH = "$env:USERPROFILE\.pico-sdk\toolchain\15_2_Rel1"
$env:CMAKE_GENERATOR     = "Ninja"
```

Para comprobar que un `build/` quedó bien configurado:

```powershell
Select-String -Path build\CMakeCache.txt -Pattern '^CMAKE_GENERATOR:|^CMAKE_C_COMPILER:'
```

Debe decir **Ninja** y apuntar a
`.../toolchain/15_2_Rel1/bin/arm-none-eabi-gcc.exe`. Si dice *Visual Studio*,
borra `build/` y vuelve a configurar con `-G Ninja`.
