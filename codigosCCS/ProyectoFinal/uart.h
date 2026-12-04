/*
 * uart.h
 *
 * UART para el bluetooth HC-05, 9600 baudios con reloj de 8 MHz
 * RX -> P1.1 (va al TX del HC-05)
 * TX -> P1.2 (va al RX del HC-05)
 * La transmision se hace por interrupcion (USCIAB0TX_VECTOR)
 */

#ifndef UART_H_
#define UART_H_

#define TEMP_ERROR 32767L   // valor especial: el sensor de temperatura no respondio

extern volatile unsigned char tx_completo;   // 1 = ya termino de mandar el mensaje anterior

void uart_init(void);
void uart_send_texto(const char *texto);
void uart_send_datos(int x, int y, int z, long temp);

#endif /* UART_H_ */
