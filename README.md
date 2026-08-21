# Snake - RP2040

> **Rama `snake`.** Este es el Snake. La rama `optimized` tiene el Breakout,
> del que salió todo esto. Ver [§11](#11-la-rama-snake) para qué cambia
> exactamente entre uno y otro — que es menos de lo que parece.

Snake para Raspberry Pi Pico con pantalla OLED SSD1306 128×64 por I2C y
joystick analógico. C puro sobre el Pico SDK 2.3.0, sin bibliotecas externas:
el driver de la pantalla, la fuente de letras y el juego están escritos desde
cero.

**Índice**

1. [Montaje](#1-montaje) · [la pantalla en detalle](#12-la-pantalla-en-detalle)
2. [Compilar y cargar](#2-compilar-y-cargar)
3. [Cómo está organizado el código](#3-cómo-está-organizado-el-código)
4. [Recorrido módulo por módulo](#4-recorrido-módulo-por-módulo)
5. [Los diez conceptos que hay que entender](#5-los-diez-conceptos-que-hay-que-entender)
6. [El bucle principal, línea por línea](#6-el-bucle-principal-línea-por-línea)
7. [Máquina de estados](#7-máquina-de-estados)
8. [Guía de cambios](#8-guía-de-cambios)
9. [Problemas frecuentes](#9-problemas-frecuentes)
10. [Anexo: entorno de VS Code](#10-anexo-entorno-de-vs-code)
11. [La rama `snake`](#11-la-rama-snake)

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
| Joystick | gira la serpiente; gana el eje más desplazado |
| Botón SW | empieza la partida / pausa y reanuda |

La media vuelta se ignora: no puedes comerte el cuello girando 180°.

Al empezar una partida hay una **cuenta de 1 a 3** antes de que la serpiente
eche a andar, con el tablero ya visible detrás.

Y suena: un tono agudo al comer, uno más agudo y largo cada vez que sube la
velocidad, un pitido por cada número de la cuenta, y melodías al empezar,
ganar y perder.

En nuestro montaje el joystick quedó **girado 90°**, así que el eje horizontal
lo manda `VRy`. Eso se corrige con tres banderas en `src/configuracion.h`, no
dentro del juego (ver [§11](#la-orientación-del-joystick)).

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
Breakout-RP2040.c      NÚCLEO 0: enciende el hardware y corre el bucle de simulación
src/
  configuracion.h      pines y medidas del hardware
  lienzo.h/.c          framebuffer en RAM + píxeles y rectángulos
  fuente.h/.c          fuente 5×7, escribe texto sobre el lienzo
  pantalla.h/.c        driver SSD1306: vuelca el lienzo por I2C con DMA
  entrada.h/.c         joystick: ejes por ADC+DMA y botón por interrupción
  almacen.h/.c         récord guardado en la flash
  juego.h/.c           las REGLAS del juego (sin SDK del Pico)
  render.h/.c          convierte el estado del juego en píxeles
  pintor.h/.c          NÚCLEO 1: dibuja y vuelca, en paralelo al núcleo 0
  sonido.h/.c          buzzer pasivo por PWM (nunca bloquea)
  musica.h/.c          notas y melodías (datos, sin SDK)
```

Cada módulo es un par `.h` / `.c`. El `.h` dice **qué** ofrece (es lo único
que necesitas leer para usarlo) y el `.c` **cómo** lo hace (nadie más lo ve).
Todo lo que no aparece en el `.h` va marcado `static` en el `.c`: es privado
del módulo y ningún otro archivo puede llamarlo.

### Cómo encajan las piezas

Los módulos están en **cuatro niveles**, y desde que hay dos núcleos, en dos
mitades: todo lo de la izquierda corre en el núcleo 0, todo lo de la derecha
en el núcleo 1. Cada nivel solo puede llamar hacia abajo, nunca hacia arriba
ni en horizontal — con una única excepción marcada abajo:

```
   NÚCLEO 0                                   │   NÚCLEO 1
                                              │
  ┌────────────────────────────────┐          │        ┌──────────────────────┐
  │   Breakout-RP2040.c · main()   │          │        │  pintor.c · nucleo1_ │
  │  hardware · joystick · reglas  │──cola────┼───────►│      principal()      │
  └───┬─────────────┬──────────────┘  (queue_t)│        └──────┬───────┬───────┘
      │             │                          │               │       │
entrada_eje_y() juego_actualizar()              │      render_dibujar() pantalla_volcar_async()
      │             │                          │               │       │
  ┌───▼────┐   ┌────▼─────┐                    │          ┌────▼─────┐┌───▼──────┐
  │entrada │   │  juego   │                    │          │  render  ││ pantalla │
  │ADC/GPIO│   │  reglas  │                    │          │estado→px ││  SSD1306 │
  └────────┘   └──────────┘                    │          └────┬─────┘└───┬──────┘
                                                │               │          │
                                                │          ┌────▼───┐      │
                                                │          │ fuente │      │
                                                │          └────┬───┘      │
                                                │               │          │
                                                │          ┌────▼──────────▼──┐
                                                │          │      lienzo      │
                                                │          │  framebuffer RAM │
                                                │          └──────────────────┘

             ┌───────────────────────────────────────────────────────┐
  NIVEL 0    │  configuracion.h  — solo #define, lo lee quien quiera  │
             └───────────────────────────────────────────────────────┘
```

`render` es el único módulo que cruza en horizontal dentro del núcleo 1, y en
un solo sentido: **lee** el estado del juego para dibujarlo. `juego` no sabe
que `render` existe, y **ninguno de los dos sabe que existe un segundo
núcleo**: la frontera la pone `pintor.c`, que es quien conoce a la vez
`juego.h` (para recibir el estado) y `render.h`/`pantalla.h` (para pintarlo).
La cola (`queue_t`) es la única cosa que cruza de un lado al otro del
dibujo — no hay ninguna flecha más entre las dos mitades. Detalle completo en
[§5.9](#59-el-segundo-núcleo-reparto-cola-y-el-lienzo-que-nadie-comparte).

#### El grafo real, sacado de los `#include`

Esto no es un dibujo idealizado: es lo que dicen los archivos. Cada fila son
los `#include` propios del proyecto que tiene ese `.c`.

| Archivo | Incluye del proyecto | ¿Incluye el Pico SDK? |
|---|---|---|
| `Breakout-RP2040.c` | juego, entrada, sonido, musica, almacen, pintor | **sí** — `pico/stdlib.h`, `pico/rand.h`, `hardware/clocks.h`, `hardware/watchdog.h` |
| `entrada.c` | entrada, configuracion | **sí** — `pico/stdlib.h`, `hardware/adc.h`, `hardware/dma.h`, `hardware/sync.h` |
| `pantalla.c` | pantalla, lienzo, configuracion | **sí** — `pico/stdlib.h`, `hardware/i2c.h`, `hardware/dma.h` |
| `almacen.c` | almacen | **sí** — `pico/flash.h`, `hardware/flash.h` |
| `pintor.c` | pintor, render, pantalla, lienzo | **sí** — `pico/multicore.h`, `pico/util/queue.h`, `pico/flash.h` |
| `juego.c` | juego, configuracion | **no** |
| `render.c` | render, lienzo, fuente, configuracion | **no** |
| `fuente.c` | fuente, lienzo | **no** |
| `lienzo.c` | lienzo | **no** |
| `musica.c` | musica | **no** |
| `sonido.c` | sonido, configuracion | **sí** — `hardware/pwm.h`, `hardware/clocks.h` |

**Solo seis archivos de once tocan el SDK del Pico**, y son justo los que
tienen que tocarlo: el que enciende la placa y los cinco drivers (`entrada`,
`pantalla`, `almacen`, `sonido` y `pintor`, que es el que conoce el segundo
núcleo). Se puede comprobar delante de la clase en un segundo:

```powershell
Select-String -Path *.c, src\*.c -Pattern 'pico/|hardware/' -List
```

Ese comando es la demostración de que la arquitectura es real y no solo un
diagrama bonito en el README. Fíjate en que `juego.c` y `render.c` siguen sin
aparecer: **ni siquiera se enteraron de que ahora hay dos núcleos.**

#### Las dos reglas que lo sostienen

**Regla 1 — `juego.c` no incluye ni una cabecera del Pico SDK.**
No sabe que existe un OLED, ni un joystick, ni el RP2040. Recibe un número
(la lectura del mando) y actualiza una estructura. Se puede leer y razonar
sin tener la placa delante, y si mañana lo llevas a un PC compila tal cual.

**Regla 2 — solo los drivers y `main` tocan el hardware.**
Si cambias de pantalla, tocas `pantalla.c`. Si cambias el mando, tocas
`entrada.c`. Si repartes el trabajo entre dos núcleos, tocas `pintor.c` y el
`main`. El juego no se entera de ninguno de esos cambios: `juego.c` es
idéntico, byte a byte, a como era con un solo núcleo.

#### La prueba de que funciona

Cada cambio que hicimos durante el desarrollo tocó exactamente un nivel:

| Cambio | Archivos tocados | Niveles afectados |
|---|---|---|
| Añadir la pausa | `juego` + `render` + `main` | 3, 2 |
| Cambiar del eje X al Y | `entrada` + `main` (1 línea) | 3, 2 |
| Corregir el sentido invertido | `main` (1 carácter) | 3 |
| Cartel legible sobre el campo | `lienzo` + `render` | 2, 1 |
| Pasar a dos núcleos | `pintor` (nuevo) + `main` | 3 — `juego`/`render` intactos |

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

El único módulo que habla con el chip del display. `pantalla_iniciar()`
configura el I2C, reserva un canal de DMA y envía la secuencia de arranque;
`pantalla_volcar_async()` programa el envío de los 1024 bytes del lienzo y
vuelve enseguida (ver [§5.7](#57-el-volcado-por-dma-la-cpu-deja-de-esperar-al-bus)).

La secuencia de arranque son 25 comandos que configuran multiplexado,
contraste, orientación y la *charge pump* (la bomba de carga que genera los
~7 V que necesitan los píxeles OLED). Están comentados uno a uno en el `.c`.

En I2C, cada mensaje lleva delante un byte que dice de qué tipo es: `0x00`
para comandos, `0x40` para datos. Por eso el volcado copia el lienzo a un
buffer de 1025 bytes con el `0x40` al principio, en vez de enviarlo directo.

### `entrada.h/.c` — el joystick

El ADC da **0..4095** (12 bits) y en reposo ronda 2048. Restando ese centro,
la lectura queda con signo: **−2048 .. +2047**, mucho más cómoda.

Cada eje promedia 8 muestras: una sola baila unas decenas de cuentas por
ruido y la paleta tiembla con el joystick quieto. Antes esas 8 lecturas las
pedía la CPU una por una con `adc_read()` (bloqueante); ahora las saca el
**DMA** de un ADC que corre solo en modo *round-robin*, así que
`entrada_eje_x()`/`entrada_eje_y()` nunca esperan a una conversión — ver
[§5.10](#510-el-joystick-por-dma-el-adc-corre-solo).

Ofrece los dos ejes y no decide cuál mueve la paleta: eso depende de cómo
esté montado el joystick en la protoboard, no de cómo funcione el ADC, así
que lo decide el `main`.

El botón no se sondea: lo apunta una **interrupción** (ver
[§5.5](#55-el-botón-se-lee-por-flanco-y-lo-apunta-una-interrupción)).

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

Ahora se ejecuta en el **núcleo 1**, llamado desde `pintor.c`, pero
`render.c` no lo sabe ni le importa: sigue siendo una función pura que recibe
un puntero y pinta. No incluye el SDK, así que no tiene forma de saber en qué
núcleo corre.

### `pintor.h/.c` — el segundo núcleo

El módulo más nuevo, y el único que sabe que el RP2040 tiene dos núcleos.
`pintor_iniciar()` enciende la pantalla y lanza `nucleo1_principal()` en el
núcleo 1; `pintor_dibujar()` la llama el núcleo 0 en cada frame y **no
dibuja nada**: copia el estado del juego a una cola y vuelve enseguida. El
dibujo (`render_dibujar()`) y el volcado (`pantalla_volcar_async()`) pasan
del otro lado, en el núcleo 1. Detalle completo en
[§5.9](#59-el-segundo-núcleo-reparto-cola-y-el-lienzo-que-nadie-comparte).

### `sonido.h/.c` y `musica.h/.c` — el audio

`sonido.c` es el tercer driver: genera notas moviendo un pin con **PWM**, y es
el único que sabe que hay un buzzer. `musica.c` son solo tablas de notas, así
que —como `juego.c`— no incluye el SDK.

Ni los efectos ni las melodías bloquean: se explica en
[§5.6](#56-el-sonido-por-qué-el-juego-no-sabe-que-hay-un-buzzer).

### `almacen.h/.c` — el récord

El cuarto driver. Guarda la mejor puntuación en el último sector de la flash
para que sobreviva a desenchufar la placa. El juego no sabe que existe: `main`
le pregunta el récord y se lo pasa a `render_dibujar()` como un dato más. Los
detalles, en [§5.8](#58-lo-que-aporta-el-resto-del-sdk).

#### El récord sobrevive a cargar otro programa

Conviene saberlo: **cargar otro firmware no borra el récord**. El bootrom solo
escribe los sectores que el `.uf2` trae dentro, y las distancias son enormes:

| | Dirección |
|---|---|
| El programa | `0x10000000` – `0x1000C800` (unos 50 KB) |
| El récord | `0x101FF000` – `0x101FFFFF` (último sector) |
| Separación | **1.95 MB de flash sin tocar** |

El binario tendría que crecer unas 40 veces para acercarse, así que se puede
recompilar y recargar sin perder la marca.

El riesgo no es el tamaño, es la **convención**: «el último sector» es justo
donde casi todos los ejemplos del Pico guardan sus datos, por ser el sitio
obvio. Si cargas otro programa que también persista algo ahí, se pisan. Para
eso está la marca `BRKT`: si el sector no empieza por ella, se asume que no hay
récord y se devuelve 0, en vez de mostrar un número sacado de bytes ajenos.
Cubre los tres casos — flash virgen (todo `0xFF`), datos de otro programa y
escritura a medias por un apagón. El peor caso nunca es corrupción: es que el
récord vuelva a cero.

**Para borrarlo a propósito** hay una herramienta en `herramientas/`:

```powershell
# Regenerar el .uf2 (ya viene generado)
.\herramientas\generar-borra-record.ps1

# Con el Pico en BOOTSEL
Copy-Item .\herramientas\borra-record.uf2 F:\
```

`borra-record.uf2` no es un programa: es un `.uf2` que contiene **solo** esos
4 KB rellenos de `0xFF`. El bootrom borra el sector antes de programarlo, así
que lo deja virgen — y como el archivo no incluye ningún otro bloque, **el
firmware cargado no se toca**. Frente a `flash_nuke.uf2`, que borra los 2 MB y
obliga a recargar el juego después, este limpia el dato y deja todo lo demás
como estaba. Útil para empezar una demostración con el marcador a cero.

La escritura no se desgasta: la flash aguanta unos 100 000 borrados por sector
y `almacen_guardar_record()` solo escribe al acabar la partida **y** si superas
el récord anterior.

---

## 5. Los diez conceptos que hay que entender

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
del juego: unos 35 fps. Pero esos 23 ms ya **no los pasa la CPU esperando**:
el envío lo hace el DMA mientras el programa sigue (ver
[§5.7](#57-el-volcado-por-dma-la-cpu-deja-de-esperar-al-bus)).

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

### 5.5. El botón se lee por flanco, y lo apunta una interrupción

El bucle da unas 35 vueltas por segundo. Si preguntáramos "¿está pulsado?",
una pulsación normal de medio segundo contaría como quince pulsaciones y el
juego se pausaría y despausaría sin control. Lo que interesa es el **flanco**:
el instante en que pasa de suelto a pulsado. Así una pulsación es un evento.

Ese flanco ya no se busca sondeando el pin cada vuelta, sino que lo apunta el
hardware. Con la pull-up el pin cae a 0 al pulsar, así que se pide una
interrupción por flanco de bajada:

```c
gpio_set_irq_enabled_with_callback(PIN_SW, GPIO_IRQ_EDGE_FALL, true, al_pulsar);
```

`al_pulsar()` se ejecuta *interrumpiendo* lo que estuviera haciendo la CPU,
deja una bandera puesta y vuelve. Dos cosas que ganamos:

**No se pierde ninguna pulsación.** Antes, si pulsabas justo mientras el
programa estaba ocupado (por ejemplo, en mitad de la pausa de vida perdida),
esa pulsación no existía. La interrupción salta igual.

**Se filtran los rebotes.** Un pulsador mecánico no cierra limpio: rebota y
genera una ráfaga de flancos en pocos milisegundos.

El primer intento fue una ventana de tiempo: aceptar un flanco e ignorar los
demás durante 40 ms. **Y estaba mal**, de una forma que costó encontrar. Un
pulsador rebota **dos veces por gesto**: al cerrarse *y al abrirse*. El rebote
de apertura también produce flancos de bajada — que es justo lo único que mira
esta interrupción — y para cuando sueltas el botón han pasado muchísimo más de
40 ms, así que colaba entero.

El síntoma era desconcertante: entrabas en pausa y se quitaba sola. No se
quitaba sola, se quitaba **al soltar**. Y no se notaba en el menú porque allí
el segundo flanco cae durante la cuenta atrás, donde el bucle hace `continue`
sin llegar a leer el botón.

La solución no cuenta tiempo. Aceptada una pulsación, no se admite otra hasta
que el pin vuelve a reposo:

```c
static void al_pulsar(uint gpio, uint32_t eventos) {
    if (esperando_suelta) return;   // rebote, de cierre o de apertura
    esperando_suelta = true;
    flanco = true;
}
```

El rearme vive en `entrada_boton_pulsado()`, que ya se llama una vez por frame.
Exige **dos** lecturas altas seguidas, no una: el rebote de apertura dura unos
pocos milisegundos y una sola lectura podría caer justo en un pico alto suyo y
rearmar demasiado pronto. Dos frames son unos 56 ms de pin quieto — de sobra
para cualquier pulsador, y muy por debajo de lo que tarda nadie en pulsar dos
veces a propósito. Así da igual cuánto mantengas el botón apretado.

La lección general: **un antirrebote por tiempo solo cubre el flanco de cierre.**
Si la interrupción es por un solo tipo de flanco, hay que cerrar el ciclo
comprobando el reposo, no esperando un plazo.

La bandera es `volatile` porque la escribe la interrupción y la lee el bucle:
sin eso, el compilador podría guardársela en un registro y no volver a mirar
la memoria nunca. Y leerla y borrarla se hace con las interrupciones
apagadas, porque son **dos** operaciones: si la interrupción cayera justo en
medio, esa pulsación se perdería.

```c
uint32_t estado = save_and_disable_interrupts();
bool hubo = flanco;
flanco = false;
restore_interrupts(estado);
```

Esto es una **sección crítica**, y es el problema clásico de cualquier código
que comparte datos con una interrupción.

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

El PWM cuenta de 0 a `wrap` y vuelve a empezar; cada vuelta es un ciclo de la
onda. La frecuencia que sale es:

```
        frecuencia del reloj (clk_sys)
  f = ----------------------------------
           divisor  ×  (wrap + 1)
```

Hay dos mandos para una sola ecuación. El divisor solo llega a 255 y el wrap a
65535, así que `afinar()` reparte: calcula cuántos ciclos de reloj dura un
periodo, saca el **divisor mínimo** que hace que quepan en el contador, y con
él despeja el wrap:

```c
uint32_t ciclos  = clock_get_hz(clk_sys) / hz;
uint32_t divisor = ciclos / 65536u + 1u;   // el mínimo que encaja
uint32_t wrap    = ciclos / divisor;
```

Antes el wrap estaba fijo en 4095 y solo se movía el divisor. Funcionaba a
125 MHz, pero al subir el reloj a 200 MHz la nota más grave (SOL3, 196 Hz)
habría necesitado un divisor de 249 — rozando el techo de 255 — y a 250 MHz
ya no habría cabido: las notas graves saldrían desafinadas. Calcular los dos
valores deja el audio correcto a cualquier frecuencia de reloj.

El **ciclo de trabajo** (cuánto tiempo de cada vuelta está el pin en alto)
controla el volumen. Al 50 % suena a tope; el proyecto usa 1/8 para que no
sea insoportable en clase. Se cambia en `VOLUMEN_DIVISOR`, en `src/sonido.c`.

#### Nada de esto puede bloquear

Un pitido de 30 ms hecho con `sleep_ms(30)` costaría casi un frame entero: el
juego daría tirones cada vez que la pelota tocara algo.

Por eso `sonido_tono()` **arranca la nota y vuelve enseguida**. Se apunta en
una variable cuándo hay que callar, y el bucle principal llama a
`sonido_actualizar()`, que apaga el pin si ya venció el plazo. Es el mismo
truco que usa cualquier motor de juego: en vez de esperar, se apunta la hora
del final y se comprueba en cada vuelta.

Las **melodías** siguen la misma idea, con dos plazos en vez de uno: cuándo
callar la nota actual (al 85 % de su hueco, ese silencio mínimo es lo que
hace que dos notas iguales seguidas se distingan) y cuándo empezar la
siguiente. `sonido_actualizar()` las va encadenando:

```c
void sonido_actualizar(void) {
    if (sonando && time_reached(fin_nota)) sonido_silencio();

    if (melodia && time_reached(fin_hueco)) {
        if (melodia_indice < melodia_total) arrancar_nota();
        else                                melodia = NULL;
    }
}
```

Antes `sonido_melodia()` tocaba la melodía entera con `sleep_ms` y el juego
se quedaba congelado mientras sonaba. Ahora la fanfarria de victoria suena
mientras la pantalla ya responde al botón. Un `sonido_tono()` corta la
melodía en curso: solo suena una cosa a la vez.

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

### 5.7. El volcado por DMA: la CPU deja de esperar al bus

Mandar el lienzo entero son 1025 bytes por un bus de 400 kHz: unos **23 ms**,
la mayor parte del tiempo de un frame. Con `i2c_write_blocking()` la CPU se
quedaba ahí parada, mirando cómo salían los bits de uno en uno. No estaba
haciendo nada útil: estaba esperando a un periférico lentísimo comparado con
ella.

El **DMA** (*Direct Memory Access*) es un motor de copia independiente de la
CPU. Le dices de dónde leer, a dónde escribir y cuántos datos, y lo hace por
su cuenta mientras el procesador sigue con otra cosa.

```c
channel_config_set_dreq(&cfg, i2c_get_dreq(I2C_PUERTO, true));
dma_channel_configure(canal, &cfg,
                      &i2c_get_hw(I2C_PUERTO)->data_cmd,  // destino: fijo
                      paquete,                            // origen: avanza
                      LIENZO_TAM + 1, true);
```

Tres detalles que hacen que esto funcione:

**El destino no avanza.** No copiamos memoria a memoria: escribimos una y
otra vez en el mismo registro del I2C. Por eso el origen incrementa y el
destino no.

**El DREQ marca el ritmo.** Si el DMA volcara los 1025 bytes a toda velocidad
desbordaría la cola del I2C y se perderían datos. El *data request* es una
señal del propio periférico que dice "ya puedo con otro": el DMA solo mueve
un dato cada vez que el I2C lo pide. El hardware se sincroniza solo.

**El paquete es de 16 bits, no de 8.** El registro `IC_DATA_CMD` no es solo el
byte a enviar: los bits de arriba son banderas de control. Por eso el lienzo
se ensancha a `uint16_t` antes de mandarlo, y en el último dato se marca el
bit de STOP para cerrar la trama:

```c
paquete[LIENZO_TAM] |= I2C_IC_DATA_CMD_STOP_BITS;
```

Ensanchar cuesta unos microsegundos; lo que costaba de verdad eran los 23 ms
del bus, y esos ya no los paga la CPU.

A cambio aparece una regla nueva: **entre volcado y volcado hay que dejar que
el anterior termine.** De eso se encarga `pantalla_esperar()`, y la propia
`pantalla_volcar_async()` la llama al principio. Y no basta con mirar si el
DMA acabó: el DMA solo llena la cola del I2C, que sigue sacando bits un buen
rato después. Hay que esperar también a que la cola se vacíe y el bus quede
libre, o el siguiente comando se mezclaría con los datos.

```c
return !(hw->status & I2C_IC_STATUS_TFE_BITS) ||      // ¿queda algo en la cola?
        (hw->status & I2C_IC_STATUS_MST_ACTIVITY_BITS); // ¿sigue hablando?
```

Esa espera lleva un tope de 200 ms: si el panel no contesta (un cable suelto,
la dirección mal), la cola se atasca y sin ese límite el juego se colgaría ahí
para siempre.

> **¿Por qué no hace falta un segundo framebuffer?** Porque
> `pantalla_volcar_async()` **copia** el lienzo a su propio paquete antes de
> arrancar el DMA. En cuanto vuelve, el lienzo se puede volver a dibujar sin
> estropear el envío en marcha. Si el DMA leyera directamente del lienzo sí
> harían falta dos, y turnarlos.

### 5.8. Lo que aporta el resto del SDK

Cuatro cosas pequeñas, cada una de un rincón distinto del chip.

**El récord sobrevive al apagón (`hardware_flash`).** El programa vive en una
flash de 2 MB y sobra sitio: `src/almacen.c` usa el **último sector** para
guardar la mejor puntuación. Tres cosas que sorprenden la primera vez:

- Para *leer*, la flash está mapeada en memoria a partir de `XIP_BASE` y se
  lee como un array normal. Para *escribir* se usan funciones con offsets
  desde el principio del chip. Son dos direcciones de la misma cosa, y
  confundirlas es el error clásico.
- No se puede escribir un byte suelto: hay que **borrar un sector entero**
  (4 KB) y programar por páginas de 256, aunque solo guardemos 8 bytes.
- Mientras se borra, la flash **no se puede leer**, y el programa se ejecuta
  justo desde ahí. Por eso hay que apagar las interrupciones durante la
  operación: cualquiera que saltara llamaría a código en flash y colgaría la
  placa. Por eso también se graba una sola vez, al acabar la partida.

Como la flash virgen está toda a `0xFF`, hay que poder distinguir "no hay
nada guardado" de "hay un récord": eso es la marca `"BRKT"` del principio.

**El watchdog (`hardware_watchdog`).** Un contador del chip que reinicia la
placa si nadie lo refresca. El bucle llama a `watchdog_update()` cada vuelta;
si algo se colgara más de 2 segundos, el juego se reinicia solo en vez de
quedarse con la pantalla congelada.

**Aleatoriedad de verdad (`pico_rand`).** `rand()` sin sembrar da **siempre la
misma secuencia**: la pelota salía hacia el mismo lado en cada arranque, y
eso no se nota hasta que te fijas. `get_rand_32()` saca entropía del
oscilador en anillo del chip. La semilla se pone en `main` y no en `juego.c`,
para que las reglas del juego sigan sin incluir el SDK:

```c
srand(get_rand_32());
```

**200 MHz en vez de 125 (`hardware_clocks`).** `set_sys_clock_khz()` sube la
frecuencia del sistema. Va lo primero de todo, porque reconfigura los
periféricos que cuelgan de ese reloj. Aquí no hace falta la velocidad extra
—el cuello de botella es el bus I2C, no la CPU— pero enseña algo: subir el
reloj **rompió el sonido** hasta que se cambió el cálculo del PWM (ver
[§5.6](#cómo-se-genera-una-nota-con-pwm)). Tocar el reloj del sistema no es
gratis: todo lo que lo usa hay que revisarlo.

### 5.9. El segundo núcleo: reparto, cola, y el lienzo que nadie comparte

El RP2040 tiene **dos** Cortex-M0+ iguales, y hasta ahora el proyecto solo
encendía uno. `src/pintor.c` reparte el trabajo:

```
  NÚCLEO 0 (main)               NÚCLEO 1 (pintor.c)
  ────────────────               ────────────────────
  leer el joystick                render_dibujar()
  juego_actualizar()              pantalla_volcar_async()
  sonido, watchdog, flash         (dibuja y vuelca sin parar)
```

#### Por qué por cola, y no por un framebuffer compartido

La forma obvia de repartir "el núcleo 0 calcula, el núcleo 1 dibuja" sería
dejar que los dos toquen la misma `struct Juego` y el mismo lienzo. Es
también la forma que sale mal: mientras el núcleo 1 está a mitad de dibujar
la pelota, el núcleo 0 podría estar moviéndola para el frame siguiente, y
saldría un frame con la mitad vieja y la mitad nueva — *tearing*, el mismo
problema que ya resolvió [§5.2](#52-se-dibuja-en-ram-y-se-vuelca-de-golpe)
para la pantalla, pero ahora entre dos CPUs en vez de entre CPU y bus I2C.

La solución es la misma idea de siempre: **no compartir, copiar.**
`pintor_dibujar()` copia la `struct Juego` entera (unos 60 bytes) a una
`queue_t` y vuelve:

```c
bool pintor_dibujar(const Juego *j, int record, bool vida_perdida) {
    Cuadro c = { .juego = *j, .record = record, .vida_perdida = vida_perdida };
    return queue_try_add(&cola, &c);
}
```

El núcleo 1 saca copias de la cola, nunca el original. Puede tardar lo que
quiera dibujando una: el núcleo 0 ya sigue calculando el siguiente frame
sobre su propia copia, sin esperarlo. **La regla que se sostiene sola: el
lienzo (`lienzo.c`) lo toca un único núcleo, el 1.** Como nunca hay dos
escritores, no hace falta ningún mutex sobre el framebuffer — el problema
para el que serviría `pico_sync` sencillamente no existe con este reparto.

`queue_t` ya trae su propia sincronización por dentro (un spin lock), así que
los dos núcleos pueden usarla a la vez sin coordinarse ellos mismos. Por eso
es la única flecha que cruza entre las dos mitades del diagrama de
[§3](#cómo-encajan-las-piezas).

#### Qué pasa si el núcleo 1 se atrasa

`pintor_dibujar()` usa `queue_try_add()`, no `queue_add_blocking()`: si la
cola ya tiene los `CUADROS_EN_COLA` frames pendientes (el núcleo 1 va lento),
simplemente **no mete el nuevo y sigue**. Se pierde un frame de imagen, pero
la física nunca se frena esperando a la pantalla — al revés que en la versión
de un solo núcleo, donde un I2C lento retrasaba directamente el juego.

#### El watchdog con dos núcleos

El watchdog es **uno solo para todo el chip**, y solo puede refrescarlo el
núcleo que lo llama — aquí, el núcleo 0. Si el núcleo 0 se limitara a llamar
`watchdog_update()` cada vuelta sin mirar nada más, un núcleo 1 colgado (el
I2C trabado, por ejemplo) no lo notaría nunca: el núcleo 0 seguiría "vivo" y
la pantalla se quedaría congelada para siempre. Por eso el `main` cuenta
también los **latidos** del núcleo 1 (`pintor_latidos()`, un contador que se
incrementa cada vez que termina un volcado) y deja de refrescar el watchdog
si pasa más de un segundo sin que avance:

```c
if (absolute_time_diff_us(visto_hace, get_absolute_time()) < 1000 * 1000)
    watchdog_update();
```

Pasado ese margen, el propio `MS_WATCHDOG` (2 s) reinicia la placa sola.

#### Lanzar el núcleo 1 y el orden que importa

```c
queue_init(&cola, sizeof(Cuadro), CUADROS_EN_COLA);
multicore_launch_core1(nucleo1_principal);
```

La cola se prepara **antes** de lanzar el núcleo: si fuera al revés, el
núcleo 1 podría arrancar y leer una cola a medio construir. Y
`set_sys_clock_khz()` va en el núcleo 0, antes de todo — los dos núcleos
comparten el mismo reloj de sistema, así que cambiarlo después de lanzar el
núcleo 1 lo dejaría funcionando a una frecuencia que ninguno de los dos
periféricos tiene bien configurada.

#### La flash con dos núcleos ejecutando

`hardware_flash` cambió de sitio al pasar a multicore. Con un solo núcleo
bastaba apagar las interrupciones (`save_and_disable_interrupts()`) mientras
se borraba el sector del récord: nada más podía ejecutarse mientras tanto. Con
dos núcleos **eso ya no alcanza**: el núcleo 1 sigue corriendo su propio
código, que vive en la misma flash que se está borrando, y en la primera
instrucción que necesite leer de ahí se colgaría.

La solución es `pico_flash`: el núcleo 1 se registra como posible víctima con
`flash_safe_execute_core_init()` (en `pintor.c`, al arrancar), y el núcleo 0
envuelve el borrado en `flash_safe_execute()` (en `almacen.c`). El SDK se
encarga de aparcar al núcleo 1 en RAM, apagar sus interrupciones, dejar que el
núcleo 0 borre y programe, y despertarlo. Es la misma idea de "no tocar la
flash mientras alguien la lee", pero coordinada entre dos CPUs en vez de entre
una CPU y sus propias interrupciones.

### 5.10. El joystick por DMA: el ADC corre solo

La versión más simple de leer un ADC es `adc_read()`: pide una conversión y
se queda esperando a que termine, unos microsegundos. Promediar 8 muestras a
mano son 8 esperas seguidas — poco tiempo, pero tiempo que la CPU pasa parada
sin necesidad, igual que pasaba con el I2C antes del DMA
([§5.7](#57-el-volcado-por-dma-la-cpu-deja-de-esperar-al-bus)). Aquí se
aplica la misma idea: que el ADC trabaje solo y el DMA recoja el resultado.

#### Round-robin: un ADC, dos canales, sin que nadie se lo pida

```c
adc_set_round_robin(0x3);   // bits 0 y 1: los dos canales del joystick
adc_fifo_setup(true, true, 1, false, false);
```

El "round-robin" hace que el ADC, una vez arrancado, alterne él solo entre
los canales marcados en la máscara — aquí, VRx y VRy — y vaya empujando cada
resultado a su FIFO interno. Nadie tiene que decirle "convierte ahora": una
vez encendido con `adc_run(true)`, no para.

#### El DMA saca los datos del FIFO

```c
channel_config_set_dreq(&cfg, DREQ_ADC);
dma_channel_configure(canal_dma, &cfg, muestras, &adc_hw->fifo,
                      MUESTRAS * 2, true);
```

Es el mismo mecanismo que el volcado de pantalla, con los papeles
invertidos: allí el DMA **escribía** en un periférico (el I2C) a un ritmo que
marcaba el propio bus; aquí **lee** de un periférico (el FIFO del ADC) al
ritmo que marca `DREQ_ADC` — "hay un dato nuevo". El origen es fijo (el FIFO,
`read_increment = false`) y el destino avanza (`muestras[]`,
`write_increment = true`): exactamente al revés que en `pantalla.c`.

`MUESTRAS * 2` porque el array intercala los dos canales: al arrancar el
round-robin con `adc_select_input(ADC_CANAL_X)`, la primera conversión es de
X, la segunda de Y, y así se repite. Por eso `recoger_si_lista()` suma las
posiciones pares para un eje y las impares para el otro.

#### Nunca se espera: se pregunta y, si toca, se relanza

```c
static void recoger_si_lista(void) {
    if (dma_channel_is_busy(canal_dma)) return;
    // ... promediar la tanda que acaba de llegar ...
    lanzar_captura();   // pide la siguiente
}

int entrada_eje_x(void) { recoger_si_lista(); return promedio_x; }
```

`entrada_eje_x()`/`entrada_eje_y()` no disparan una conversión y esperan:
devuelven el **último promedio ya calculado**, y de paso miran si la próxima
tanda de 16 muestras ya está lista para promediarla y pedir la siguiente. En
el peor caso, el valor tiene un frame de retraso (28 ms) — imperceptible
para un joystick, que no cambia tan rápido — y a cambio la CPU nunca se
detiene a esperar al ADC. Es la misma filosofía non-blocking que
`pantalla_volcar_async()` y `sonido_actualizar()`: en vez de esperar un
resultado, se pregunta si ya está y se sigue.

La única espera bloqueante de todo el módulo son unos microsegundos en
`entrada_iniciar()`, para tener un valor válido desde la primera lectura en
vez de arrancar con la paleta centrada en un dato basura. Y esa espera lleva
**tope** (50 ms), con el mismo patrón que `pantalla_esperar()`
([§5.7](#57-el-volcado-por-dma-la-cpu-deja-de-esperar-al-bus)): nunca te
fíes de que un periférico externo termine a tiempo. Sin ese tope, un DMA que
por lo que sea no completara colgaría el `main` entero justo ahí, **antes**
de que el botón llegara a instalarse — por eso, además, `entrada_iniciar()`
configura el botón **primero** y el ADC después: si el ADC fallara, el botón
seguiría funcionando y el juego sería jugable con la paleta quieta, en vez de
quedar todo muerto.

---

## 6. El bucle principal, línea por línea

`Breakout-RP2040.c` no contiene reglas del juego ni código de dibujo. Solo
coordina, y cabe entero en una pantalla. Es el programa del **núcleo 0**; un
frame en ese núcleo son tres pasos, más uno que pasa en paralelo en el otro:

| Paso | Módulo | Núcleo | Qué hace |
|---|---|---|---|
| 1 | `entrada` | 0 | leer el joystick |
| 2 | `juego` | 0 | avanzar la simulación un paso |
| 3 | `pintor_dibujar()` | 0 → cola | copiar el estado y entregarlo, sin esperar |
| 4 | `render` → `lienzo` → `pantalla` | 1 | pintar y volcar el frame anterior |

### 6.1. Diagrama de flujo

Todo el programa es esto. Desde que se enchufa el USB hasta que se desenchufa:

```
                        ┌──────────────────┐
                        │     ARRANQUE     │
                        └────────┬─────────┘
                                 ▼
                    ┌────────────────────────┐
                    │ set_sys_clock_khz()    │  200 MHz, antes que nada
                    │ stdio_init_all()       │
                    │ srand(get_rand_32())   │  semilla de verdad
                    │ pintor_iniciar()       │  I2C + DMA + lanza el NÚCLEO 1
                    │ entrada_iniciar()      │  ADC + interrupción del botón
                    │ sonido_iniciar()       │  PWM del buzzer
                    │ almacen_iniciar()      │  lee el récord de la flash
                    │ juego_iniciar()        │  estado = MENU
                    │ watchdog_enable(2 s)   │
                    └────────────┬───────────┘
                                                    ╔══════════════════╗
                                                    ║   NÚCLEO 1, en   ║
                                                    ║ paralelo desde   ║
                                                    ║ pintor_iniciar() ║
                                                    ║  saca cuadros    ║
                                                    ║  de la cola y    ║
                                                    ║  los dibuja y    ║
                                                    ║  vuelca sin      ║
                                                    ║  parar nunca     ║
                                                    ╚══════════════════╝
                                 ▼
   ╔═════════════════════════════════════════════════════════╗
   ║              BUCLE PRINCIPAL   while (true)             ║
   ╚═════════════════════════════════════════════════════════╝
                                 ▼
                   ┌─────────────────────────┐
                   │ ¿avanzó pintor_latidos? │  vigila que el núcleo 1
                   │  si sí: watchdog_update │  siga vivo (ver §5.9)
                   │ sonido_actualizar()     │  encadena las notas
                   ├─────────────────────────┤
                   │ ¿hay una espera en      │
                   │  curso y aún no vence?  │──── sí ──► esperar_frame()
                   ├─────────────────────────┤            y vuelta al inicio
                   │ leer botón (lo apuntó   │
                   │  la interrupción)       │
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
      │ pintor_dibujar()         │                    │ juego_actualizar(    │
      │  (copia el estado a la  │                    │   -entrada_eje_y() ) │
      │   cola y vuelve; dibuja  │                    └──────────┬───────────┘
      │   y vuelca el núcleo 1)  │                               ▼
      │                          │                    ╱ ¿evento == VIDA   ╲
      │ ¿pulsación?              │              ┌─sí─╱     PERDIDA?       ╲─no─┐
      │   └─► juego_nueva_       │              │    ╲___________________╱     │
      │        partida()         │              ▼                              ▼
      │                          │  ┌───────────────────────┐   ┌──────────────────────┐
      │ esperar_frame()          │  │ pintor_dibujar(        │   │ pintor_dibujar(       │
      └────────────┬─────────────┘  │   vida_perdida=true)   │   │   vida_perdida=false) │
                   │                │ espera = VIDA, 700 ms  │   │ esperar_frame()       │
                   │                │ esperar_frame()        │   └──────────┬───────────┘
                   │                └───────────┬────────────┘              │
                   │                            │                          │
                   └────────────────────────────┴──────────────────────────┘
                                            │
                                            └──► vuelve al inicio del bucle
```

Fíjate en que **los tres caminos terminan igual**: le entregan el estado al
pintor (que no dibuja aquí, solo copia a la cola y vuelve) y esperan al
siguiente frame. Lo único que cambia es qué estado se entrega. El bucle no
tiene salida: un microcontrolador no «termina», se queda dando vueltas hasta
que le quitas la corriente. Y en paralelo, sin aparecer en este diagrama
porque nunca vuelve, el núcleo 1 va sacando esos estados de la cola y los
convierte en píxeles en el OLED.

Y fíjate en lo que **no** hay: ni un `sleep_ms`. Las esperas del juego (los
600 ms de cada número de la cuenta, los 700 del aviso de vida perdida) no
paran el bucle: se apunta *hasta cuándo* se está esperando y el bucle sigue
girando, sonando y atendiendo el botón mientras tanto. `esperar_frame()`
tampoco duerme: aprovecha el hueco hasta el siguiente frame para ir sacando
las notas de la melodía, que si no sonarían a destiempo.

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
    pintor_dibujar(&juego, record, false);  // el núcleo 1 dibuja y vuelca
    if (pulsado) juego_nueva_partida(&juego);
    esperar_frame();
    continue;
}

// (c) Partida en curso
EventoJuego evento = juego_actualizar(&juego, -entrada_eje_y());
if (evento & EVENTO_VIDA_PERDIDA) { /* aviso, espera = VIDA, sacar pelota */ }
pintor_dibujar(&juego, record, evento & EVENTO_VIDA_PERDIDA);
esperar_frame();
```

Fíjate en que ya no aparece `render_dibujar()` ni `pantalla_volcar_async()`:
esas dos llamadas se mudaron a `nucleo1_principal()`, dentro de `pintor.c`.
Aquí solo queda `pintor_dibujar()`, que ni dibuja ni vuelca — copia el estado
a la cola y vuelve al instante. Es la diferencia central entre esta versión y
la de un solo núcleo: antes este bloque se quedaba esperando 23 ms a que el
I2C terminara; ahora no espera nada, porque quien espera es el núcleo 1.

Dos detalles que parecen menores y no lo son:

**El `pulsado = false` de la línea 66.** Sin él, la misma pulsación pausaría
la partida (bloque a) y acto seguido el bloque (b) la leería otra vez como
"empezar partida", reiniciando el marcador a cero. Marcar el flanco como
consumido evita que un evento se procese dos veces.

**La espera de 700 ms está en el `main`, no en `juego.c`.** Cuando pierdes una
vida hay que mostrar el aviso y esperar. Esperar es medir tiempo, y medir
tiempo es hardware. Por eso `juego_actualizar()` no espera: devuelve un
`EVENTO_VIDA_PERDIDA` y deja que quien llama decida qué hacer con él. Esa
decisión es exactamente lo que permite que `juego.c` no incluya el SDK.

**Y esa espera ya no es un `sleep_ms`.** Es un estado del `main` con hora de
caducidad:

```c
typedef enum { ESPERA_NADA, ESPERA_CUENTA, ESPERA_VIDA } Espera;
```

Al principio de cada vuelta, si hay una espera en curso y todavía no vence,
el bucle no toca el juego y pasa al siguiente frame. Cuando vence, hace lo
que tenía pendiente (sacar la pelota, avanzar la cuenta) y sigue como
siempre. Es la misma idea que `sonido_actualizar()`: **en vez de esperar, se
apunta la hora del final y se comprueba en cada vuelta.**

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
| Que la paleta vaya en el otro eje | `Breakout-RP2040.c:257` | `entrada_eje_x()` / `entrada_eje_y()` |
| Que la paleta vaya al revés | `Breakout-RP2040.c:257` | poner o quitar el `-` |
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
| Subir o bajar el volumen | `src/sonido.c` | `VOLUMEN_DIVISOR` (mínimo 2 = a tope) |
| Cambiar el ritmo del juego | `Breakout-RP2040.c` | `MS_FRAME` (28 ms = ~35 fps) |
| Volver a 125 MHz | `Breakout-RP2040.c` | `RELOJ_KHZ` a `125000` |
| Borrar el récord guardado | — | cargar el `.uf2` con `picotool load -fx` no lo borra; usar `picotool erase` |
| Volver a un solo núcleo | `Breakout-RP2040.c` | cambiar `pintor_iniciar()` por `pantalla_iniciar()` y las tres llamadas a `pintor_dibujar()` por `render_dibujar()` + `pantalla_volcar_async()` (ver la versión anterior en el historial de git) |
| Más margen antes de que el watchdog reinicie por un núcleo 1 colgado | `Breakout-RP2040.c` | el `1000 * 1000` (microsegundos) junto a `pintor_latidos()` |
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

Si el módulo nuevo necesita correr en el núcleo 1 (algo que dibuja, por
ejemplo), no lo llames directo desde `main`: pásalo por `pintor.c`, igual que
`render` y `pantalla`. Si necesita tocar la flash, envuélvelo en
`flash_safe_execute()` como hace `almacen.c` — con dos núcleos, un
`save_and_disable_interrupts()` normal ya no es suficiente (ver
[§5.9](#59-el-segundo-núcleo-reparto-cola-y-el-lienzo-que-nadie-comparte)).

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
módulo. Pon o quita el signo menos en `Breakout-RP2040.c:257`.

**El buzzer no suena, o suena siempre igual.** Si pita pero todas las notas
son idénticas, es un buzzer **activo** y necesitas uno **pasivo** (ver
[§5.6](#56-el-sonido-por-qué-el-juego-no-sabe-que-hay-un-buzzer)). Si no suena
nada, comprueba la polaridad: el `+` va a `15` y el `−` a GND.

**El buzzer suena demasiado fuerte.** Sube `VOLUMEN_DIVISOR` en `src/sonido.c`.

**`printf` no muestra nada.** La salida va por **USB CDC**, no por UART
(`pico_enable_stdio_usb 1` en el `CMakeLists.txt`). El puerto serie aparece
al conectar el Pico *ya programado*. Además, Windows tarda un momento en
enumerarlo: los primeros `printf` justo después del arranque se pierden.

**CMake se queja de `Does not match the generator used previously`.** Alguien
configuró el `build/` sin `-G Ninja`. No se arregla reconfigurando: borra
`build/` entero y vuelve a empezar.

**La pantalla queda congelada y la placa se reinicia sola al rato de jugar.**
Es el comportamiento esperado si el núcleo 1 se cuelga: el watchdog lo
detecta (ver [§5.9](#el-watchdog-con-dos-núcleos)) y reinicia en 2-3 segundos
en vez de quedarse congelada para siempre. Si pasa a menudo, sospecha del bus
I2C (cable suelto, dirección mal) antes que del código.

**Nada responde: ni el joystick ni el botón, la placa parece muerta.**
Si esto pasa nada más arrancar (no después de un rato jugando), sospecha del
ADC: `entrada_iniciar()` termina con una espera de hasta 50 ms a la primera
tanda de muestras del joystick, y **el botón se configura antes que el ADC**
justo para que esto no pueda dejarte sin control ([§5.10](#510-el-joystick-por-dma-el-adc-corre-solo)).
Si aun así no responde nada, comprueba que `PIN_VRX`/`PIN_VRY` en
`src/configuracion.h` sean pines ADC de verdad (GP26-GP29): un pin que no sea
ADC-capaz no rompe la compilación, pero el DMA nunca recibe datos.

**El binario crece de golpe sin motivo.** Si has borrado archivos `.obj` a
mano, el enlazado puede quedar inconsistente. Borra `build/` y reconfigura;
el tamaño normal de este proyecto ronda los **44 KB** de código (subió desde
los 31 KB de la versión de un solo núcleo: `pico_multicore`, `pico_util` y
`pico_flash` añaden código propio).

**La placa no arranca en absoluto: ni panel, ni sonido, ni puerto USB.**
Los tres a la vez y desde el primer instante no son tres averías: son un fallo
**anterior al `main`**, antes de que se inicialice nada. El sospechoso número
uno es haber subido `RELOJ_KHZ`.

El problema no es el núcleo — el RP2040 aguanta 200 MHz de sobra — sino la
**flash**. El reloj del bus QSPI sale de dividir el reloj de sistema entre
`PICO_FLASH_SPI_CLKDIV`, que vale 2 y lo fija el boot2 al arrancar.
`set_sys_clock_khz()` **no lo reajusta**:

| Reloj de sistema | Bus QSPI | Resultado |
|---|---|---|
| 125 MHz (fábrica) | 62 MHz | dentro de especificación |
| 200 MHz | **100 MHz** | por encima de lo que admite el chip de flash |

A 100 MHz el micro deja de poder leer su propio código, y como el programa se
ejecuta desde flash (XIP), se planta en la primera instrucción.

Para subir el reloj de verdad hay que compensar el divisor, y por encima de
133 MHz subir además Vcore con `vreg_set_voltage` antes de tocar el PLL:

```cmake
target_compile_definitions(Breakout-RP2040 PRIVATE PICO_FLASH_SPI_CLKDIV=4)
```

Recuperar la placa es trivial y no hay riesgo de dejarla inservible: el bootrom
de BOOTSEL vive en ROM, no en flash. Conecta con el botón pulsado y carga un
`.uf2` sano.

**La pausa se quita sola.** Ya está corregido, pero si reaparece: no se quita
sola, se quita **al soltar el botón**, y es el rebote de apertura contando como
una segunda pulsación. Ver
[§5.5](#55-el-botón-se-lee-por-flanco-y-lo-apunta-una-interrupción).

**No sé qué versión tiene cargada la placa.** El menú muestra la etiqueta
(`V2A 2CPU DMA`) en la última línea, y el firmware la manda también por el
puerto serie al arrancar. Se define en `VERSION_ETIQUETA`
(`src/configuracion.h`). Si el menú no muestra lo que esperas, el `.uf2`
cargado está desfasado respecto al código: recompila y vuelve a cargar.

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

---

## 11. La rama `snake`

Esta rama sustituye el Breakout por un Snake **sin tocar un solo driver**. Es
la prueba práctica de que la separación en capas de la
[§3](#3-cómo-está-organizado-el-código) servía para algo: si el juego no sabe
que existe un OLED, cambiar de juego no debería obligar a reescribir el OLED.

### Qué cambia y qué no

| Módulo | Estado |
|---|---|
| `lienzo`, `fuente` | **sin tocar** |
| `pantalla`, `entrada`, `sonido`, `pintor`, `almacen` | **sin tocar** |
| `juego.h/.c` | reescrito — las reglas del Snake |
| `render.c` | reescrito — serpiente, comida, título |
| `musica.h` | dos efectos renombrados (`COMIDA`, `ACELERA`) |
| `Breakout-RP2040.c` | 4 líneas: los dos ejes, `juego_reaparecer()`, sonidos |
| `CMakeLists.txt` | **sin tocar** — mismos archivos, mismo target |

Los cinco drivers, que son la mitad del código y todo el trato con el
hardware, siguen exactamente igual. El `main` cambia en cuatro líneas porque
la interfaz de `juego.h` se mantuvo a propósito: mismos estados, mismos
eventos, mismas funciones.

> El ejecutable se sigue llamando `Breakout-RP2040` para no romper `build/`,
> las tareas de VS Code y `launch.json`. Renombrarlo obliga a tocar los cinco
> JSON de `.vscode/` y a borrar `build/` entero.

### La rejilla

El Snake no usa subpíxeles ni ángulos: se mueve de celda en celda sobre una
rejilla de **32 × 13** celdas de 4 × 4 px. El tablero empieza en `y = 10`,
justo bajo la barra del marcador, y ocupa hasta `y = 61`.

Trabajar en celdas y no en píxeles hace que las colisiones sean comparaciones
de enteros exactas: o dos celdas son la misma o no lo son, sin márgenes ni
redondeos. Es la diferencia más profunda con el Breakout, donde la pelota se
movía en octavos de píxel y las colisiones había que resolverlas un eje cada
vez ([§5.4](#54-las-colisiones-se-resuelven-un-eje-cada-vez)).

### El cuerpo es un anillo, no una lista

Es el único truco no obvio del módulo. Si el cuerpo fuera una lista que se
desplaza, cada paso habría que mover cientos de celdas una posición — trabajo
proporcional a lo larga que esté la serpiente, justo cuando el juego va más
rápido.

En vez de eso, el cuerpo vive en un array circular y solo se mueve el **índice
de la cabeza**:

```c
j->cabeza = indice(j->cabeza, -1);      // un hueco atrás en el anillo
j->cuerpo[j->cabeza].c = c;
j->cuerpo[j->cabeza].f = f;
```

La cola no se borra: deja de contar sola al quedar fuera de `largo`. Crecer es
sumar uno a `largo` y no hacer nada más. **Avanzar cuesta lo mismo con 3
celdas que con 400.**

### Tres detalles de las reglas

**El giro se apunta, no se aplica.** El joystick se lee todos los frames, pero
la serpiente solo avanza cada `pasos` frames. Si el giro se aplicara al
instante, un golpe rápido en diagonal podría meter dos giros entre dos pasos y
doblar la serpiente sobre su propio cuello. Guardando solo la última
intención (`pedida`), entre paso y paso hay un giro como mucho.

**La media vuelta se ignora**, comparando contra la dirección *real* y no
contra la pedida: es la que estará vigente cuando el giro llegue a aplicarse.

**La última celda del cuerpo no mata.** En el mismo paso en que la cabeza
entra en una casilla, la cola sale de la suya. Sin esa salvedad, ir pegado a
la propia cola mataría sin motivo aparente.

### La orientación del joystick

El Snake es el primer juego que usa **los dos ejes**, y ahí salió a la luz algo
que el Breakout tenía escondido: **el módulo está montado girado 90°**. Quien
manda en el eje horizontal es `VRy`, no `VRx`.

La pista estaba en el código anterior. El Breakout movía la paleta en
horizontal con `-entrada_eje_y()`, cosa que pasa desapercibida cuando solo
usas un eje: parece una elección arbitraria y funciona igual. Al añadir el
segundo eje deja de ser inocua, y las direcciones salen cruzadas.

No se arregla en el juego. Cómo esté montado el mando es **cableado**, así que
vive en `src/configuracion.h` como tres banderas:

```c
#define JOY_INTERCAMBIAR   1    // VRy manda en horizontal
#define JOY_INVERTIR_H     1    // intercambia izquierda y derecha
#define JOY_INVERTIR_V     1    // intercambia arriba y abajo
```

Las aplica `leer_mando()` en el `main`, que traduce las dos lecturas crudas del
ADC a «horizontal» y «vertical» tal y como los ve el jugador. `juego.c` recibe
siempre los ejes ya puestos del derecho y no sabe que existe un cableado.

Si cambias de módulo o lo montas de otra forma, se ajusta **una bandera cada
vez**, sin tocar lógica:

| Síntoma | Bandera |
|---|---|
| Muevo en horizontal y va en vertical | `JOY_INTERCAMBIAR` |
| Empujo a la derecha y va a la izquierda | `JOY_INVERTIR_H` |
| Empujo hacia abajo y sube | `JOY_INVERTIR_V` |

Los tres valores de arriba están confirmados contra el montaje real. Ojo con
`JOY_INVERTIR_V`: es el único que no se podía deducir del Breakout, porque
aquel juego nunca usó el eje vertical.

### Velocidad

Arranca a 6 frames por celda (~168 ms) y baja un frame cada 4 piezas, hasta un
tope de 2 frames (~56 ms). El escalón suena distinto de la comida, para que se
note el cambio de ritmo.

### Qué se conserva del Breakout

Vidas, cuenta atrás, pausa, récord en flash y la máquina de estados entera.
Chocar resta una vida y devuelve la serpiente al centro
(`juego_reaparecer()`); con la última se pasa a `JUEGO_PERDIDO`. Llenar el
tablero es `JUEGO_GANADO`, y el cartel dice `PERFECTO`.

El menú muestra `SNAKE S1` como etiqueta de versión, así que se distingue de un
vistazo de los binarios de la otra rama.
