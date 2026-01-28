#ifndef SPI1_H_
#define SPI1_H_


#include "main.h"

void SPI1Pins_Init(void);
void SPI1Init(void);
void SPI1_TX (uint8_t *data,uint16_t len);
void SPI1_RX (uint8_t *data, uint8_t len);

#endif /* SPI1_H_ */