#define SLAVE_ADDRESS 0x5A // direccion del MLX90614

void i2c_init(void){
    // configuracion e pines P1.6 (SCL) y P1.7(SDA)
    P1SEL |= BIT6 + BIT7;
    P1SEL2 |= BIT6 + BIT7;

    // Configuracion
    UCB0CTL1 |= UCSWRST; // RESET
    UCB0CTL0 = UCMST + UCMODE_3 + UCSYNC; // modo maestro, I2C, sincrono

    UCB0I2CSA = SLAVE_ADDRESS; // asignar direccion esclavo

    // Baud rate de 100kHz especificado por MLX90614
    UCB0BR0 = 10;
    UCB0BR1 = 0;

    // seleccionar reloj e iniciar protocolo
     UCB0CTL1 = |UCSSEL_2;

     IE2 |= UCB0RXIE;

     UCB0CTL1 &= ~UCSWRST;

}



