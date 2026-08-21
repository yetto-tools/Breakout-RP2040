#include <string.h>
#include "pico/stdlib.h"
#include "pico/flash.h"
#include "hardware/flash.h"
#include "almacen.h"

// Ultimo sector de la flash, en offset desde el principio del chip.
#define SECTOR_OFFSET   (PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE)

// Para LEER, la flash esta mapeada en memoria a partir de XIP_BASE: se lee
// como si fuera un array normal. Para ESCRIBIR hay que usar las funciones de
// abajo, con offsets desde el principio del chip. Son dos direcciones
// distintas de la misma cosa y es el error clasico al usar flash.
#define SECTOR_LECTURA  ((const uint8_t *)(XIP_BASE + SECTOR_OFFSET))

// La flash virgen esta toda a 0xFF, asi que hay que poder distinguir "no hay
// nada guardado" de "hay un record". Esa es la marca: si no aparece tal cual,
// lo que hay son bytes sin sentido y el record se toma como 0.
#define MARCA   0x42524B54u    // "BRKT"

typedef struct {
    uint32_t marca;
    uint32_t record;
} Guardado;

static int record = 0;

void almacen_iniciar(void) {
    Guardado leido;
    memcpy(&leido, SECTOR_LECTURA, sizeof(leido));
    record = (leido.marca == MARCA) ? (int)leido.record : 0;
}

int almacen_record(void) {
    return record;
}

// La escritura va por paginas de 256 bytes aunque solo usemos 8: se prepara
// la pagina entera en RAM y se manda de una vez.
static uint8_t pagina[FLASH_PAGE_SIZE];

// Esto es lo unico que se ejecuta con la flash inaccesible. Va aparte porque
// se lo pasamos a flash_safe_execute() para que lo llame en el momento seguro.
static void grabar(void *sin_usar) {
    (void)sin_usar;
    flash_range_erase(SECTOR_OFFSET, FLASH_SECTOR_SIZE);
    flash_range_program(SECTOR_OFFSET, pagina, FLASH_PAGE_SIZE);
}

bool almacen_guardar_record(int puntos) {
    if (puntos <= record) return false;

    memset(pagina, 0xFF, sizeof(pagina));
    Guardado nuevo = { MARCA, (uint32_t)puntos };
    memcpy(pagina, &nuevo, sizeof(nuevo));

    // Mientras se borra o programa, la flash NO se puede leer, y los dos
    // nucleos ejecutan codigo justo desde ahi. Hay que dejarla quieta: sin
    // interrupciones (cualquiera saltaria a codigo en flash) y con el otro
    // nucleo aparcado. Eso es exactamente lo que hace flash_safe_execute(),
    // apoyandose en el flash_safe_execute_core_init() del nucleo 1.
    //
    // Con un solo nucleo bastaba con save_and_disable_interrupts(). En cuanto
    // hay dos, esa version se cuelga: el nucleo 1 sigue corriendo y en la
    // primera instruccion que tenga que leer de flash se queda muerto.
    if (flash_safe_execute(grabar, NULL, 1000) != PICO_OK) return false;

    record = puntos;
    return true;
}
