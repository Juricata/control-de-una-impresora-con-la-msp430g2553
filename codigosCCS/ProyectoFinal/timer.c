/*
 * timer.c
 */

#include <msp430.h>
#include "timer.h"

#define TICKS_MUESTREO 5000              // 5000 ticks de 1 us = 5 ms (200 muestras por segundo)

// configura el Timer0_A para interrumpir cada 5 ms
void timer_init(void){
    TA0CCR0 = TICKS_MUESTREO - 1;            // cuenta de 0 a 4999
    TA0CCTL0 = CCIE;                         // habilita la interrupcion del CCR0
    TA0CTL = TASSEL_2 | ID_3 | MC_1 | TACLR; // SMCLK (8 MHz) entre 8 = 1 MHz -> 1 cuenta = 1 us, modo UP
}

// retardo con el Timer1_A por polling (no usa interrupcion)
// se usa el Timer1 para no chocar con el Timer0 que marca el muestreo
void espera_us(unsigned int us){
    if(us < 2){
        us = 2;                              // minimo 2 cuentas
    }
    TA1CCR0 = us - 1;                        // SMCLK (8 MHz) entre 8 = 1 MHz -> 1 cuenta = 1 us
    TA1CCTL0 &= ~CCIFG;                      // baja la bandera por si estaba arriba
    TA1CTL = TASSEL_2 | ID_3 | MC_1 | TACLR; // reloj SMCLK, divisor entre 8, modo UP, reinicia y arranca

    while(!(TA1CCTL0 & CCIFG)){
        // espera a que el timer llegue a TA1CCR0
    }

    TA1CCTL0 &= ~CCIFG;                      // baja la bandera
    TA1CTL = MC_0;                           // detiene el Timer1
}
