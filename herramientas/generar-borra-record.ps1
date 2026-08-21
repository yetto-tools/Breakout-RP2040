# ============================================================================
#  generar-borra-record.ps1 - Fabrica borra-record.uf2
#
#  El juego guarda el record en el ULTIMO sector de la flash (4 KB en
#  0x101FF000). Ese dato sobrevive a cargar otro programa, porque el bootrom
#  solo escribe los sectores que el .uf2 trae dentro y ningun firmware normal
#  llega hasta ahi.
#
#  Este script genera un .uf2 que contiene EXACTAMENTE ese sector, relleno de
#  0xFF. Al cargarlo, el bootrom borra el sector antes de programarlo y lo deja
#  virgen: el record desaparece y el programa que hubiera cargado NO se toca,
#  porque el archivo no incluye ningun otro bloque.
#
#  Uso:
#    .\generar-borra-record.ps1
#    # Pico en BOOTSEL, y luego:
#    Copy-Item .\borra-record.uf2 F:\
#
#  Para una placa con otra flash, cambiar $FLASH_BYTES.
# ============================================================================

$XIP_BASE    = 0x10000000
$FLASH_BYTES = 2MB          # placa 'pico' -> PICO_FLASH_SIZE_BYTES
$SECTOR      = 4KB          # FLASH_SECTOR_SIZE
$CARGA       = 256          # bytes de datos por bloque UF2

# Constantes del formato UF2 (ver https://github.com/microsoft/uf2).
# El sufijo L es obligatorio en las que tienen el bit 31 a 1: sin el,
# PowerShell las parsea como Int32 y salen negativas.
$MAGIC_0   = [uint32]0x0A324655      # "UF2\n"
$MAGIC_1   = [uint32]0x9E5D5157L
$MAGIC_FIN = [uint32]0x0AB16F30
$FLAG_FAMILIA = [uint32]0x00002000   # el bloque lleva familyID
$FAMILIA_RP2040 = [uint32]0xE48BFF56L

$destino = Join-Path $PSScriptRoot 'borra-record.uf2'
$inicio  = $XIP_BASE + $FLASH_BYTES - $SECTOR
$bloques = $SECTOR / $CARGA

$flujo = [IO.File]::Create($destino)
try {
    for ($i = 0; $i -lt $bloques; $i++) {
        $bloque = New-Object byte[] 512

        # Cabecera: 8 enteros de 32 bits, little-endian.
        [uint32[]]$cabecera = @(
            $MAGIC_0, $MAGIC_1, $FLAG_FAMILIA,
            ($inicio + $i * $CARGA),        # direccion destino
            $CARGA,                          # bytes utiles del bloque
            $i, $bloques,                    # numero de bloque y total
            $FAMILIA_RP2040
        )
        for ($j = 0; $j -lt 8; $j++) {
            [BitConverter]::GetBytes($cabecera[$j]).CopyTo($bloque, $j * 4)
        }

        # Datos: 0xFF, que es como queda una celda de flash recien borrada.
        # El resto del bloque (hasta el byte 507) se deja a cero: el formato
        # ignora lo que haya mas alla de payloadSize.
        for ($j = 0; $j -lt $CARGA; $j++) { $bloque[32 + $j] = 0xFF }

        [BitConverter]::GetBytes([uint32]$MAGIC_FIN).CopyTo($bloque, 508)

        $flujo.Write($bloque, 0, 512)
    }
}
finally { $flujo.Close() }

$kb = (Get-Item $destino).Length / 1KB
"Generado: $destino"
"  sector      : 0x{0:X8} - 0x{1:X8}" -f $inicio, ($inicio + $SECTOR - 1)
"  bloques UF2 : $bloques  ({0:N1} KB de archivo)" -f $kb
""
"Con el Pico en BOOTSEL:  Copy-Item `"$destino`" F:\"
