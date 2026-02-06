#ifndef DMA_H_
#define DMA_H_
#include "main.h"
#include "stdint.h"

#define RX_DMA_USART3 DMA1_Stream1
#define TX_DMA_USART3 DMA1_Stream3
#define TX_DMA_SPI1 	DMA2_Stream3
#define RX_DMA_SPI1 	DMA2_Stream2

// START DISABLE MACROSS
#define DMA_DISABLE(stream) do {\
stream->CR &= ~DMA_SxCR_EN; \
while((stream->CR & DMA_SxCR_EN));} while(0)
// END DISABLE MACROSS

#define DMA_CHSEL(channel) (((uint32_t)(channel)) << DMA_SxCR_CHSEL_Pos)

void DmaStart(DMA_Stream_TypeDef *stream, uint8_t *data, uint16_t buffSize);

#endif