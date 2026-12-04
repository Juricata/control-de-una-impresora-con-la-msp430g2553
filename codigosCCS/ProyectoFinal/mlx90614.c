/*
 * mlx90614.c
 */

#include "mlx90614.h"
#include "i2c.h"

#define MLX_DIRECCION 0x5A       // direccion I2C del sensor

// lee un registro de 16 bits del sensor
// regresa MLX_ERROR si el sensor no responde
unsigned int mlx_leer(unsigned char comando){
    unsigned char lsb;
    unsigned char msb;

    // direccion del sensor en modo escritura
    i2c_inicio();
    if(!i2c_escribir(MLX_DIRECCION << 1)){
        i2c_parar();
        return MLX_ERROR;            // sensor no responde
    }

    // indicar que registro queremos leer
    i2c_escribir(comando);

    // START repetido, ahora en modo lectura
    i2c_inicio();
    i2c_escribir((MLX_DIRECCION << 1) | 1);

    // el sensor manda: byte bajo, byte alto y PEC
    lsb = i2c_leer(1);
    msb = i2c_leer(1);
    i2c_leer(0);                     // PEC (se ignora)

    i2c_parar();

    return (msb << 8) | lsb;
}
