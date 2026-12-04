/*
 * adc.c
 */

#include <msp430.h>
#include "adc.h"

// pines del acelerometro (entradas analogicas)
#define ACC_X BIT3 // P1.3 = A3
#define ACC_Y BIT4 // P1.4 = A4
#define ACC_Z BIT5 // P1.5 = A5

// calibracion
// CERO_G: la PCB centra la senal en 1.65 V -> 1.65 / 3.3 * 1023 = 512
// CUENTAS_POR_G: sensibilidad 0.322 V/g x ganancia 2.62 / 3.3 V x 1023 = 262
// (si cambian la ganancia con los potenciometros, hay que volver a calcularlo)
#define CERO_G 512
#define CUENTAS_POR_G 262

const unsigned int canal[3] = {INCH_3, INCH_4, INCH_5}; // canal de cada eje: x=[0] y=[1] z=[2]

// configura el ADC10
void adc_init(void){
    ADC10CTL0 = SREF_0 | ADC10SHT_3 | ADC10ON | ADC10IE; // mide entre Vcc y tierra, muestreo de 64 ciclos,
                                                         // enciende el modulo y habilita su interrupcion
    ADC10CTL1 = INCH_3 | SHS_0 | ADC10DIV_0 | ADC10SSEL_0 | CONSEQ_0; // empieza en el eje X, conversion por software,
                                                                     // reloj sin dividir, oscilador interno ADC10OSC,
                                                                     // un canal una conversion
    ADC10AE0 = ACC_X | ACC_Y | ACC_Z; // habilita P1.3, P1.4 y P1.5 como entradas analogicas
    ADC10CTL0 |= ENC;                 // habilita las conversiones
}

// cambia el canal del ADC al eje n
void adc_cambiar_canal(unsigned char n){
    ADC10CTL0 &= ~ENC;                               // el canal solo se puede cambiar con ENC en 0
    ADC10CTL1 = (ADC10CTL1 & ~INCH_15) | canal[n];   // borra el canal anterior y pone el nuevo
    ADC10CTL0 |= ENC;                                // vuelve a habilitar las conversiones
}

// convierte la lectura del ADC a mili-g
int adc_a_mg(unsigned int adc_val){
    // (lectura - cero) / cuentas por g, multiplicado por 1000 para no usar decimales
    return (int)(((long)((int)adc_val - CERO_G) * 1000) / CUENTAS_POR_G);
}
