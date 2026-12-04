/*
 * uart.c
 */

#include <msp430.h>
#include "uart.h"

const char *mensaje;                    // mensaje que se esta mandando
volatile unsigned int indice = 0;       // letra del mensaje que toca mandar
volatile unsigned char tx_completo = 1; // 1 = libre para mandar otro mensaje

static char buffer[48];                 // aqui se arma el mensaje con los datos
static unsigned int pos;                // posicion dentro del buffer

// configuracion de la UART
void uart_init(void){
    P1SEL  |= BIT1 | BIT2;                // P1.1 = RX y P1.2 = TX
    P1SEL2 |= BIT1 | BIT2;

    UCA0CTL1 |= UCSWRST;                  // reset de la UART para poder configurarla
    UCA0CTL1 = UCSWRST | UCSSEL_2;        // reloj SMCLK (8 MHz)

    // 9600 baudios con 8 MHz: 8000000 / 9600 = 833 = 0x0341
    UCA0BR0 = 0x41;
    UCA0BR1 = 0x03;
    UCA0MCTL = UCBRS_2;                   // ajuste fino recomendado por TI

    UCA0CTL1 &= ~UCSWRST;                 // activar la UART
}

// empieza a mandar un texto (lo termina de mandar la interrupcion)
void uart_send_texto(const char *texto){
    mensaje = texto;
    indice = 0;
    tx_completo = 0;
    IE2 |= UCA0TXIE;                      // al activarla entra la interrupcion y manda la primera letra
}

// ---------- funciones para armar el mensaje ----------

// convierte un digito (0 a 9) en su caracter
char convertir_numeros(int numero){
    return '0' + numero;
}

// agrega un texto al buffer
void agregar_texto(const char *t){
    while(*t){
        buffer[pos] = *t;
        pos++;
        t++;
    }
}

// agrega un numero entero con signo (ejemplo: -90)
void agregar_entero(long n){
    char digitos[6];
    int i = 0;

    if(n < 0){
        buffer[pos] = '-';
        pos++;
        n = -n;
    }

    // separar los digitos (quedan al reves)
    do {
        digitos[i] = convertir_numeros(n % 10);
        i++;
        n = n / 10;
    } while(n > 0);

    // ponerlos en el orden correcto
    while(i > 0){
        i--;
        buffer[pos] = digitos[i];
        pos++;
    }
}

// agrega la temperatura con 2 decimales (viene en centesimas de grado, ejemplo 2537 -> 25.37)
void agregar_temp(long centesimas){
    if(centesimas < 0){
        buffer[pos] = '-';
        pos++;
        centesimas = -centesimas;
    }
    agregar_entero(centesimas / 100);                  // parte entera
    buffer[pos] = '.';
    pos++;
    buffer[pos] = convertir_numeros((centesimas % 100) / 10);
    pos++;
    buffer[pos] = convertir_numeros(centesimas % 10);
    pos++;
}

// arma y manda el mensaje: X=...,Y=...,Z=...,T=...
// x, y, z en mili-g y temp en centesimas de grado
void uart_send_datos(int x, int y, int z, long temp){
    pos = 0;
    agregar_texto("X=");  agregar_entero(x);
    agregar_texto(",Y="); agregar_entero(y);
    agregar_texto(",Z="); agregar_entero(z);
    agregar_texto(",T=");
    if(temp == TEMP_ERROR){
        agregar_texto("ERROR");                        // el sensor no respondio
    } else {
        agregar_temp(temp);
    }
    agregar_texto("\r\n");
    buffer[pos] = '\0';                                // fin del mensaje

    uart_send_texto(buffer);
}

// ---------- interrupcion de transmision ----------
// entra cada vez que la UART termina de mandar una letra
#pragma vector = USCIAB0TX_VECTOR
__interrupt void USCI_TX_ISR(void){
    if(mensaje[indice] != '\0'){
        UCA0TXBUF = mensaje[indice];      // manda la siguiente letra
        indice++;
    } else {
        IE2 &= ~UCA0TXIE;                 // termino el mensaje: apaga la interrupcion
        tx_completo = 1;                  // avisa que ya se puede mandar otro
    }
}
