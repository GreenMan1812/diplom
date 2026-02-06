#include "usart.h"
uint8_t isDmaLock = 0;
void usartInit(){
		// usart3 init
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
  RCC->APB1ENR |= RCC_APB1ENR_USART3EN;

	GPIOD->MODER &= ~(GPIO_MODER_MODER8 | GPIO_MODER_MODER9);
  GPIOD->MODER |= (GPIO_MODER_MODER8_1) | (GPIO_MODER_MODER9_1);
  GPIOD->AFR[1] &= ~(0xFFUL << (4*0)); // PD8, PD9
  GPIOD->AFR[1] |= (7UL << GPIO_AFRH_AFRH1_Pos) | (7UL << GPIO_AFRH_AFRH0_Pos); // AF7
	// ------------------------------------------------------
	RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
	(void)(RCC->AHB1ENR); // Барьер


	USART3->CR1 &= ~USART_CR1_UE;

	USART3->BRR  = 0x0341;
	USART3->CR1 |= USART_CR1_RE   | USART_CR1_TE
							| USART_CR1_OVER8 | USART_CR1_IDLEIE;  // Приём, передача, USART вкл.

	USART3->CR2  = 0;                                  // 1 стоп-бит

	USART3->CR3  = USART_CR3_DMAT;// | USART_CR3_DMAT;
	DMA_DISABLE(DMA1_Stream3);
	DMA1->LIFCR |= DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 | DMA_LIFCR_CTEIF3 |
									DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3;
	DMA1_Stream3->CR = 0;
  DMA1_Stream3->CR |= (4 << DMA_SxCR_CHSEL_Pos)|
														DMA_SxCR_PL_0			 |
														DMA_SxCR_MINC 		 |        // Memory increment
														DMA_SxCR_TCIE			 |
														DMA_SxCR_DIR_0;
											//			DMA_SxCR_CIRC;

	DMA1_Stream3->PAR = (uint32_t)&(USART3->TDR); // TX
	//USART3->CR1 |= USART_CR1_UE;
	enableUsartDma();
}
void DmaTxInitUsart(){
	DMA_DISABLE(DMA1_Stream3);
	DMA1->LIFCR |= DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 | DMA_LIFCR_CTEIF3 |
									DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3;
	DMA1_Stream3->CR = 0;
  DMA1_Stream3->CR |= (4 << DMA_SxCR_CHSEL_Pos)|
														DMA_SxCR_PL_0			 |
														DMA_SxCR_MINC 		 |        // Memory increment
														DMA_SxCR_TCIE			 |
														DMA_SxCR_DIR_0;
											//			DMA_SxCR_CIRC;

	DMA1_Stream3->PAR = (uint32_t)&(USART3->TDR); // TX
}
void enableUsartDma(){
	ENABLE_USART;
	NVIC_EnableIRQ(DMA1_Stream3_IRQn);
}
typedef struct{
	uint8_t *data;
	uint16_t buffSize;
}fifoUsart_t;
//static uint8_t start = 0;

#define FIFO_SIZE 8
static uint8_t it = 0;
static uint8_t tail = 0;
static fifoUsart_t fifoBuff[FIFO_SIZE];
static uint8_t sizeFifo;
static uint8_t lockUsartDma = 0;
void initFifoUsart(uint8_t _sizeFifo){
	sizeFifo = _sizeFifo;
}
void addElement(uint8_t *data, uint16_t buffSize){
	fifoBuff[tail % sizeFifo].buffSize = buffSize;
	fifoBuff[tail % sizeFifo].data = data;
	tail+=1;
	if(lockUsartDma == 0) {
		lockUsartDma = 1;
    DmaStart(DMA1_Stream3,fifoBuff[it % sizeFifo].data, fifoBuff[it % sizeFifo].buffSize);
	}
}

void DMA1_Stream3_IRQHandler(void) {
    if (DMA1->LISR & DMA_LISR_TCIF3) {        // Transfer Complete
        DMA1->LIFCR |= DMA_LIFCR_CTCIF3;
				if(it != tail){
					DmaStart(DMA1_Stream3,fifoBuff[it % sizeFifo].data, fifoBuff[it % sizeFifo].buffSize);
					it+=1;
				}
				else{
					lockUsartDma = 0;
				}
    }
}
