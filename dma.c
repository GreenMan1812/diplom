#include "dma.h"
void DmaStart(DMA_Stream_TypeDef *stream, uint8_t *data, uint16_t buffSize){
		DMA_DISABLE(stream);
    stream->M0AR = (uint32_t)data;
    stream->NDTR = buffSize;
    stream->CR |= DMA_SxCR_EN;
}