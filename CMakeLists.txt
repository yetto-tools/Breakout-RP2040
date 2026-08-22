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

project(Asteroides-RP2040 C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

# Cada fuente nueva hay que anadirla aqui a mano: no hay globbing.
add_executable(Asteroides-RP2040
    Asteroides-RP2040.c
    src/lienzo.c
    src/fuente.c
    src/sprites.c
    src/st7789.c
    src/pantalla.c
    src/entrada.c
    src/asteroides.c
    src/render_asteroides.c
    src/sonido.c
    src/musica.c
)

pico_set_program_name(Asteroides-RP2040 "Asteroides-RP2040")
pico_set_program_version(Asteroides-RP2040 "1.0")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(Asteroides-RP2040 0)
pico_enable_stdio_usb(Asteroides-RP2040 1)

# Add the standard library to the build
target_link_libraries(Asteroides-RP2040
    pico_stdlib
    hardware_spi
    hardware_dma
    hardware_adc
    hardware_pwm
)

# Add the standard include files to the build
# Al apuntar a src/, los #include se escriben sin prefijo: #include "juego.h"
target_include_directories(Asteroides-RP2040 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/src
)

target_compile_options(Asteroides-RP2040 PRIVATE
    -Wall
    -Wextra
    -Wshadow
)

pico_add_extra_outputs(Asteroides-RP2040)

