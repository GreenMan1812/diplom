#ifndef USART_H_
#define USART_H_
#include "main.h"
void usartInit();
void DmaTxInitUsart();
void DmaRxInitUsart();
void enableUsartDma();
void DMA1_Stream3_IRQHandler(void);
void initFifoUsart(uint8_t __sizeFifo);
void addElement(uint8_t *data, uint16_t buffSize);
void startTransmitter();
extern uint8_t isDmaLock;
#define ENABLE_USART SET_BIT(USART3->CR1, USART_CR1_UE)
#endif