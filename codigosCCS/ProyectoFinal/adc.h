/*
 * adc.h
 *
 * Lectura del acelerometro ADXL335 (ya amplificado y filtrado en la PCB)
 * X -> P1.3 (A3)   Y -> P1.4 (A4)   Z -> P1.5 (A5)
 */

#ifndef ADC_H_
#define ADC_H_

void adc_init(void);
void adc_cambiar_canal(unsigned char n);
int  adc_a_mg(unsigned int adc_val);

#endif /* ADC_H_ */
