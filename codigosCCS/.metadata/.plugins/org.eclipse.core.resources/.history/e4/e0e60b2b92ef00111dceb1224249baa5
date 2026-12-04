/*
 * i2c.c
 *
 * I2C por software. Las lineas son "open-drain":
 *  - Para poner la linea en BAJO  -> el pin se pone como salida (P1OUT = 0)
 *  - Para poner la linea en ALTO  -> el pin se pone como entrada (la pull-up del modulo la sube)
 */

#include <msp430.h>
#include "i2c.h"
#include "timer.h"

// pines del I2C
#define SCL BIT6                 // P1.6
#define SDA BIT7                 // P1.7

#define MEDIO_BIT 5              // medio periodo de reloj en microsegundos
#define TIEMPO_MAX_SCL 1000      // intentos maximos esperando que el sensor suelte SCL

// ---------- Control de las lineas ----------

// SCL en alto (espera si el sensor la mantiene en bajo)
void scl_alto(void){
    unsigned int intentos = TIEMPO_MAX_SCL;

    P1DIR &= ~SCL;                                  // soltar la linea

    while(!(P1IN & SCL) && intentos > 0){
        intentos--;
    }
}

// SCL en bajo
void scl_bajo(void){
    P1DIR |= SCL;
}

// SDA en alto
void sda_alto(void){
    P1DIR &= ~SDA;
}

// SDA en bajo
void sda_bajo(void){
    P1DIR |= SDA;
}

// leer el estado de SDA (1 o 0)
int sda_leer(void){
    if(P1IN & SDA){
        return 1;
    }
    return 0;
}

// ---------- Inicializacion ----------

// P1.6 y P1.7 sueltas (quedan en alto por las pull-ups del modulo)
void i2c_init(void){
    P1SEL  &= ~(SCL | SDA);     // funcion de pin normal (GPIO)
    P1SEL2 &= ~(SCL | SDA);
    P1REN  &= ~(SCL | SDA);     // sin resistencias internas
    P1OUT  &= ~(SCL | SDA);     // al poner salida, la linea baja
    P1DIR  &= ~(SCL | SDA);     // entradas = lineas sueltas
}

// Forzar modo SMBus en el sensor: SCL en bajo por mas de 1.44 ms
void i2c_modo_smbus(void){
    scl_bajo();
    espera_us(3000);            // 3 ms en bajo
    scl_alto();
    espera_us(10000);           // 10 ms para que el sensor se estabilice
}

// ---------- Condiciones de inicio y paro ----------

// START: SDA baja mientras SCL esta en alto
void i2c_inicio(void){
    sda_alto();
    scl_alto();
    espera_us(MEDIO_BIT);

    sda_bajo();
    espera_us(MEDIO_BIT);

    scl_bajo();
}

// STOP: SDA sube mientras SCL esta en alto
void i2c_parar(void){
    sda_bajo();
    espera_us(MEDIO_BIT);

    scl_alto();
    espera_us(MEDIO_BIT);

    sda_alto();
    espera_us(MEDIO_BIT);
}

// ---------- Escritura y lectura de bytes ----------

// envia un byte, regresa 1 si el sensor contesto con ACK
int i2c_escribir(unsigned char dato){
    int i;
    int ack;

    // enviar los 8 bits, empezando por el mas significativo
    for(i = 0; i < 8; i++){
        if(dato & 0x80){
            sda_alto();
        } else {
            sda_bajo();
        }

        espera_us(MEDIO_BIT);
        scl_alto();                 // pulso de reloj
        espera_us(MEDIO_BIT);
        scl_bajo();

        dato <<= 1;                 // siguiente bit
    }

    // noveno pulso: leer el ACK del sensor
    sda_alto();
    espera_us(MEDIO_BIT);
    scl_alto();
    espera_us(MEDIO_BIT);

    ack = !sda_leer();              // el sensor responde con SDA en bajo
    scl_bajo();

    return ack;
}

// lee un byte, dar_ack = 1 -> manda ACK, 0 -> manda NACK
unsigned char i2c_leer(int dar_ack){
    unsigned char dato = 0;
    int i;

    sda_alto();                     // soltar SDA para que el sensor la controle

    // leer los 8 bits, empezando por el mas significativo
    for(i = 0; i < 8; i++){
        espera_us(MEDIO_BIT);
        scl_alto();
        espera_us(MEDIO_BIT);

        dato = (dato << 1) | sda_leer();
        scl_bajo();
    }

    // noveno pulso: enviar ACK o NACK
    if(dar_ack){
        sda_bajo();
    } else {
        sda_alto();
    }

    espera_us(MEDIO_BIT);
    scl_alto();
    espera_us(MEDIO_BIT);
    scl_bajo();
    sda_alto();

    return dato;
}
