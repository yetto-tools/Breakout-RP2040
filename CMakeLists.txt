# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.0)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(Breakout-RP2040 C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

# Cada fuente nueva hay que anadirla aqui a mano: no hay globbing.
add_executable(Breakout-RP2040
    Breakout-RP2040.c
    src/lienzo.c
    src/fuente.c
    src/sprites.c
    src/st7789.c
    src/pantalla.c
    src/entrada.c
    src/juego.c
    src/render.c
    src/sonido.c
    src/musica.c
)

pico_set_program_name(Breakout-RP2040 "Breakout-RP2040")
pico_set_program_version(Breakout-RP2040 "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(Breakout-RP2040 0)
pico_enable_stdio_usb(Breakout-RP2040 1)

# El buzzer suena por PIO (src/sonido.pio), no por PWM: genera el .h con el
# programa ensamblado en build/.
pico_generate_pio_header(Breakout-RP2040 ${CMAKE_CURRENT_LIST_DIR}/src/sonido.pio)

# Add the standard library to the build
target_link_libraries(Breakout-RP2040
    pico_stdlib
    pico_multicore
    hardware_spi
    hardware_adc
    hardware_dma
    hardware_pio
    hardware_timer
)

# Add the standard include files to the build
# Al apuntar a src/, los #include se escriben sin prefijo: #include "juego.h"
target_include_directories(Breakout-RP2040 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/src
)

pico_add_extra_outputs(Breakout-RP2040)

