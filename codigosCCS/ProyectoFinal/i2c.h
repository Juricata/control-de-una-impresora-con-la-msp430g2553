/*
 * i2c.h
 *
 * Libreria de I2C por software (bit-banging) en el puerto 1
 * SCL -> P1.6
 * SDA -> P1.7
 */

#ifndef I2C_H_
#define I2C_H_

void i2c_init(void);
void i2c_modo_smbus(void);
void i2c_inicio(void);
void i2c_parar(void);
int  i2c_escribir(unsigned char dato);
unsigned char i2c_leer(int dar_ack);

#endif /* I2C_H_ */
