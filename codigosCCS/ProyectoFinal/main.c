/*
 * main.c
 *
 * Tarjeta adquisitora de datos para una impresora 3D (MSP430G2553)
 *  - Acelerometro ADXL335 por el ADC10 (muestreo cada 5 ms con el Timer0_A)
 *  - Sensor de temperatura MLX90614 por I2C (P1.6 = SCL, P1.7 = SDA), cada 250 ms
 *  - Envio de los datos por UART al bluetooth HC-05 (P1.1 = RX, P1.2 = TX), cada 50 ms
 *
 * Reloj del sistema: 8 MHz
 *
 * Mensaje que llega a la computadora:  X=123,Y=-45,Z=998,T=25.37
 *   X, Y, Z en mili-g y T en grados Celsius
 */

#include <msp430.h>
#include "timer.h"
#include "adc.h"
#include "i2c.h"
#include "mlx90614.h"
#include "uart.h"

#define COMANDO_TEMP_OBJETO 0x07   // registro de la temperatura del objeto en el MLX90614
#define TICKS_ENVIO 10             // 10 x 5 ms = 50 ms entre cada envio
#define TICKS_TEMP 50              // 50 x 5 ms = 250 ms entre cada lectura de temperatura

// globales que usan las ISR
volatile unsigned int lectura[3];          // lectura del ADC: x=[0] y=[1] z=[2] (0 a 1023)
volatile unsigned char eje = 0;            // eje que se esta convirtiendo en ese momento
volatile unsigned char muestra_lista = 0;  // 1 = ya se leyeron los 3 ejes
volatile unsigned char leer_temp = 0;      // 1 = toca leer la temperatura
volatile unsigned char enviar = 0;         // 1 = toca mandar los datos

int acc_mg[3];               // aceleracion de cada eje en mili-g
long temp_c = TEMP_ERROR;    // temperatura del objeto en centesimas de grado

// reloj a 8 MHz con la calibracion de fabrica
// (a 8 MHz el I2C por software tiene los tiempos que pide el MLX90614,
//  igual que en el codigo de prueba del sensor que si funcionaba)
void reloj_init(void){
    if (CALBC1_8MHZ != 0xFF){
        DCOCTL = 0;
        BCSCTL1 = CALBC1_8MHZ;
        DCOCTL = CALDCO_8MHZ;
    }
}

// lee el MLX90614 y guarda la temperatura en centesimas de grado
void leer_temperatura(void){
    unsigned int raw;

    // se apagan las interrupciones mientras se habla con el sensor:
    // si una interrupcion entra a la mitad, el reloj SCL se alarga
    // y el MLX90614 (SMBus) se pierde y deja de contestar
    __bic_SR_register(GIE);
    raw = mlx_leer(COMANDO_TEMP_OBJETO);
    __bis_SR_register(GIE);

    if(raw == MLX_ERROR){
        temp_c = TEMP_ERROR;                 // el sensor no respondio
    } else {
        // el sensor entrega 0.02 K por cuenta:
        // raw * 2 = centesimas de Kelvin, se restan 27315 para pasar a Celsius
        temp_c = (long)raw * 2 - 27315;
    }
}

int main(void)
{
    unsigned int copia[3];
    int i;

    WDTCTL = WDTPW | WDTHOLD;   // apaga el watchdog

    reloj_init();               // reloj a 8 MHz
    uart_init();                // UART para el bluetooth
    i2c_init();                 // P1.6 y P1.7 para el I2C
    i2c_modo_smbus();           // pone al MLX90614 en modo SMBus (usa el Timer1)
    adc_init();                 // ADC para el acelerometro
    timer_init();               // Timer0: interrupcion cada 5 ms

    __bis_SR_register(GIE);     // habilita las interrupciones globales

    while(1){

        // 1) hay una muestra nueva del acelerometro
        if(muestra_lista){
            muestra_lista = 0;

            ADC10CTL0 &= ~ADC10IE;           // pausa la interrupcion del ADC para copiar sin que cambie
            for(i = 0; i < 3; i++){
                copia[i] = lectura[i];
            }
            ADC10CTL0 |= ADC10IE;            // la vuelve a activar

            for(i = 0; i < 3; i++){
                acc_mg[i] = adc_a_mg(copia[i]);   // convierte cada eje a mili-g
            }
        }

        // 2) toca leer la temperatura (cada 250 ms)
        if(leer_temp){
            leer_temp = 0;
            leer_temperatura();
        }

        // 3) toca mandar los datos (cada 50 ms) y la UART ya termino el mensaje anterior
        if(enviar && tx_completo){
            enviar = 0;
            uart_send_datos(acc_mg[0], acc_mg[1], acc_mg[2], temp_c);
        }
    }
}

// ---------- Interrupciones ----------

// Timer0_A: se ejecuta cada 5 ms
#pragma vector = TIMER0_A0_VECTOR
__interrupt void TIMER0_ISR(void)
{
    static unsigned char cuenta_envio = 0;
    static unsigned char cuenta_temp = 0;

    // arranca la lectura del acelerometro
    eje = 0;                   // empieza por el eje X
    adc_cambiar_canal(0);      // pone el canal del eje X
    ADC10CTL0 |= ADC10SC;      // arranca la conversion

    // cuenta el tiempo para mandar datos y leer la temperatura
    cuenta_envio++;
    if(cuenta_envio >= TICKS_ENVIO){
        cuenta_envio = 0;
        enviar = 1;
    }

    cuenta_temp++;
    if(cuenta_temp >= TICKS_TEMP){
        cuenta_temp = 0;
        leer_temp = 1;
    }
}

// ADC10: se ejecuta cada vez que termina una conversion
#pragma vector = ADC10_VECTOR
__interrupt void ADC10_ISR(void)
{
    lectura[eje] = ADC10MEM; // guarda el resultado del eje actual (leer ADC10MEM baja la bandera)
    eje++;                   // pasa al siguiente eje

    if(eje < 3){                  // todavia faltan ejes
        adc_cambiar_canal(eje);   // cambia al canal del siguiente eje
        ADC10CTL0 |= ADC10SC;     // y arranca su conversion
    } else {                      // ya se leyeron los 3 ejes
        muestra_lista = 1;        // avisa al main
    }
}
