//#include "spi.h"





//void SPI1PinsInit(void)
//{

//	//enable clock for GPIOA
//	RCC->AHB1ENR|=RCC_AHB1ENR_GPIOAEN;

//	//set PA5, PA6 and PA7 to alternate function mode
//	GPIOA->MODER|=GPIO_MODER_MODER5_1|GPIO_MODER_MODER6_1|GPIO_MODER_MODER7_1;

//	GPIOA->MODER&=~(GPIO_MODER_MODER5_0|GPIO_MODER_MODER6_0|GPIO_MODER_MODER7_0);

//	#define AF05 0x05

//	GPIOA->AFR[0]|=(AF05<<GPIO_AFRL_AFRL5_Pos)|(AF05<<GPIO_AFRL_AFRL6_Pos)|(AF05<<GPIO_AFRL_AFRL7_Pos);


//}


//void SPI1Init(void)
//{
//	//enable clock access to SPI1
//	RCC->APB2ENR|=RCC_APB2ENR_SPI1EN;
//	SPI1->CR1|=SPI_CR1_SSM|SPI_CR1_SSI;

//	SPI1->CR1|=SPI_CR1_MSTR;
//	SPI1->CR1 |=SPI_CR1_CPOL;
//	SPI1->CR1 |=SPI_CR1_CPHA;
//	SPI1->CR1 |=SPI_CR1_BR_1 |SPI_CR1_BR_2 ;
//	/*Set data size to 8-bit*/
//	SPI1->CR2&=~(SPI_CR2_DS_Msk);
//	SPI1->CR2|=(0x07<<SPI_CR2_DS_Pos);

//	SPI1->CR2|=SPI_CR2_FRXTH;


//	/*Enable SPI peripheral*/
//	SPI1->CR1|=SPI_CR1_SPE;
//}
//			


//void SPI1_TX(uint8_t *data,uint16_t len)
//{
//	uint32_t i=0;
//	while(i<len)
//	{
//		/*Wait until TXE is set*/
//		while(!(SPI1->SR & (SPI_SR_TXE)))
//		{}

//		/*Write the data to the data register*/
//		*((volatile uint8_t *)&SPI1->DR) = data[i];
//		i++;
//	}
//	/*Wait until TXE is set*/
//	while(!(SPI1->SR & (SPI_SR_TXE))){}

//	/*Wait for BUSY flag to reset*/
//	while((SPI1->SR & (SPI_SR_BSY))){}

//	/*Clear OVR flag*/
//	(void)SPI1->DR;
//	(void)SPI1->SR;
//}

//void SPI1_RX (uint8_t * data, uint8_t len)
//{

//	while(len)
//	{
//		/*Send dummy data*/
//		*((volatile uint8_t *)&SPI1->DR) =0x00;

//		/*Wait for RXNE flag to be set*/
//		while(!(SPI1->SR & (SPI_SR_RXNE))){}

//		/*Read data from data register*/
//		*data++ =SPI1->DR;
//		len--;
//	}

//}