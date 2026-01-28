//#include <math.h>
#include "mpu9250.h"
#define TX_DMA_SPI DMA2_Stream3
#define RX_DMA_SPI DMA2_Stream2
#define READ_FLAG   0x80
#define CS_LOW()		GPIOA->BSRR=GPIO_BSRR_BR3;
#define CS_HIGH()		GPIOA->BSRR=GPIO_BSRR_BS3;


uint8_t mpu9250_tx_buffer[100] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
uint8_t mpu9250_rx_buffer[100];
uint8_t data_get = 0;
uint8_t lockSpi = 0;



mpuData_t raw_data;

void byte2RawData(){
		int16_t ax = (int16_t)(mpu9250_rx_buffer[1] << 8 | mpu9250_rx_buffer[2]);
    int16_t ay = (int16_t)(mpu9250_rx_buffer[3] << 8 | mpu9250_rx_buffer[4]);
    int16_t az = (int16_t)(mpu9250_rx_buffer[5] << 8 | mpu9250_rx_buffer[6]);

    // Коэффициент масштабирования для ±2g: 16384 LSB/g
    const float accel_scale = 16384.0f;

    // Переводим в float (в g)
    raw_data.arr[0] = (float)ax / accel_scale;
    raw_data.arr[1] = (float)ay / accel_scale;
    raw_data.arr[2] = (float)az / accel_scale;
		
}
// настройка spi
// Функция активации пина. CS
void MPU9250Init(void)
{
	// CS_CONFIG
	RCC->AHB1ENR|=RCC_AHB1ENR_GPIOAEN;
	GPIOA->MODER|=GPIO_MODER_MODER3_0;
	GPIOA->MODER&=~GPIO_MODER_MODER3_1;
	GPIOA->BSRR=GPIO_BSRR_BR3;
	// MOSI CONFIG // MISO CONFIG	// Clock  CONFIG
	CS_HIGH();
	//set PA5, PA6 and PA7 to alternate function mode
	GPIOA->MODER|=	GPIO_MODER_MODER5_1|GPIO_MODER_MODER6_1|GPIO_MODER_MODER7_1;
	GPIOA->MODER&=~(GPIO_MODER_MODER5_0|GPIO_MODER_MODER6_0|GPIO_MODER_MODER7_0);
	#define AF05 0x05
	GPIOA->AFR[0]|=(AF05<<GPIO_AFRL_AFRL5_Pos)|(AF05<<GPIO_AFRL_AFRL6_Pos)|(AF05<<GPIO_AFRL_AFRL7_Pos);
	// SPI INIT
	//enable clock access to SPI1
	RCC->APB2ENR|=RCC_APB2ENR_SPI1EN;
	#define SPI_DIV_64 		SPI_CR1_BR_2 | SPI_CR1_BR_0
	#define SPI_DS_8			0x07<<SPI_CR2_DS_Pos
	
	
	SPI1->CR1 = SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_MSTR |
							SPI_CR1_CPOL| SPI_CR1_CPHA| SPI_DIV_64;

	//SPI1->CR1 |=SPI_CR1_MSTR;
	//SPI1->CR1 |=SPI_CR1_CPOL;
	//SPI1->CR1 |=SPI_CR1_CPHA;
	//SPI1->CR1 |=SPI_CR1_BR_2 | SPI_CR1_BR_1 | SPI_CR1_BR_0;
		
	//SPI1->CR1 |=SPI_CR1_BR_2 | SPI_CR1_BR_0; 
	/*Set data size to 8-bit*/
	SPI1->CR2&=~(SPI_CR2_DS_Msk);
	SPI1->CR2 |= SPI_DS_8 | SPI_CR2_FRXTH;

	//SPI1->CR2|=SPI_CR2_FRXTH;

	/*---------------------------------------------------*/
	/*---------------------------------------------------*/
	/*---------------------------------------------------*/
	/*---------------------------------------------------*/
	// TX_DMA_INIT Stream DMA2_Stream3
	RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;
	DMA_DISABLE(DMA2_Stream3);
	DMA2->LIFCR |= DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 | DMA_LIFCR_CTEIF3 | 
								DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3;
	DMA2_Stream3->CR = 0;
  DMA2_Stream3->CR |= (DMA_CHSEL(3)) | DMA_SxCR_PL_0 |
										 DMA_SxCR_MINC | DMA_SxCR_TCIE |
										 DMA_SxCR_DIR_0;
	DMA2_Stream3->PAR = (uint32_t)&(SPI1->DR); 
	// RX_DMA_INIT Stream DMA2_Stream2
	DMA_DISABLE(DMA2_Stream2);
	DMA2->LIFCR |= DMA_LIFCR_CTCIF2 | DMA_LIFCR_CHTIF2 | DMA_LIFCR_CTEIF2 | 
								DMA_LIFCR_CDMEIF2 | DMA_LIFCR_CFEIF2;
	DMA2_Stream2->CR = 0;
  DMA2_Stream2->CR |= (DMA_CHSEL(3)) | DMA_SxCR_PL_0 |
										 DMA_SxCR_MINC | DMA_SxCR_TCIE;
	DMA2_Stream2->PAR = (uint32_t)&(SPI1->DR); // rx	
	timerInit();
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	RCC->AHB1ENR|=RCC_AHB1ENR_GPIOBEN;
	GPIOB->MODER|=GPIO_MODER_MODER14_0;
	GPIOB->MODER&=~GPIO_MODER_MODER14_1;
//	GPIOB->BSRR=GPIO_BSRR_BS14;
/*Enable SPI peripheral*/
}
uint8_t led = 0;
void timerInit(){
	data_get = 0;
	RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
  TIM2->PSC = 95;           // Делитель 96: 96 MHz / 96 => 1 тик 1e-6 s. =>
  TIM2->ARR = 10000;          // 1e4 тиков: 1e-6 * 1e4 = 1e-2 c
	TIM2->SR = ~TIM_SR_UIF;             // Сброс флага обновления
  TIM2->DIER |= TIM_DIER_UIE;          // Разрешить прерывание по переполнению
   // TIM2->CR1 |= TIM_CR1_CEN;            // Запуск таймера (можно перенести в MPU9250Start)
}
void MPU9250Start(){
	lockSpi = 1;
	CS_HIGH();
	mpu9250_tx_buffer[0] = 0x80 | MPU9250_ADDR_ACCEL_XOUT_H;
//	SPI1->CR2 |= (SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN);
	NVIC_EnableIRQ(DMA2_Stream2_IRQn);
  NVIC_EnableIRQ(DMA2_Stream3_IRQn);
  NVIC_SetPriority(DMA2_Stream2_IRQn, 0);
  NVIC_SetPriority(DMA2_Stream3_IRQn, 0);  
	NVIC_EnableIRQ(TIM2_IRQn);
	TIM2->CR1 |= TIM_CR1_CEN;
	
	SPI1->CR1|=SPI_CR1_SPE;
	
	TIM2->CR1 |= TIM_CR1_CEN;
}
void TIM2_IRQHandler(void) {
    if (TIM2->SR & TIM_SR_UIF) {
        TIM2->SR = ~TIM_SR_UIF;
				CS_LOW();
				DmaStart(RX_DMA_SPI, mpu9250_rx_buffer, 7);
        DmaStart(TX_DMA_SPI, mpu9250_tx_buffer, 7);
				SPI1->CR2|=(SPI_CR2_TXDMAEN | SPI_CR2_RXDMAEN);
			//
    }
}
void DMA2_Stream2_IRQHandler(void) {
    if (DMA2->LISR & DMA_LISR_TCIF2) {        // Transfer Complete
        DMA2->LIFCR |= DMA_LIFCR_CTCIF2;
				CS_HIGH();
				data_get = 1;
    }
}
void DMA2_Stream3_IRQHandler(void) {
    if (DMA2->LISR & DMA_LISR_TCIF3) {        // Transfer Complete
        DMA2->LIFCR |= DMA_LIFCR_CTCIF3;
    }
}

//void MPU9250WakeUp(void) {
////    // Шаг 1: Выход из сна
////    uint8_t tx1[2] = {0x6B, 0x00};  // PWR_MGMT_1 = 0x00 (выход из сна)
////    CS_LOW();
////    SPI1_TX(tx1, 2);
////    CS_HIGH();
////    for(volatile int i=0; i<10000; i++);  // Задержка ~1 мс
////    
//    // Шаг 2: Проверка связи
//    uint8_t who = MPU9250Check();
//    if (who != 0x71) {
//        // Датчик не отвечает — мигайте светодиодом или что-то ещё
//        while(1) {
//            GPIOB->BSRR = GPIO_BSRR_BS14;
//            for(volatile int i=0; i<500000; i++);
//            GPIOB->BSRR = GPIO_BSRR_BR14;
//            for(volatile int i=0; i<500000; i++);
//        }
//    }
//}
//uint8_t MPU9250Check(void) {
//    uint8_t tx[2] = {0x75 | 0x80, 0xFF};  // WHO_AM_I register (0x75) + dummy
//    uint8_t rx[2] = {0, 0};
//    
//    CS_LOW();
//    SPI1_TX(tx, 2);
//    CS_HIGH();
//    
//    // rx[1] содержит ответ от датчика
//    return rx[1];  // Должно быть 0x71 для MPU9250
//}
//uint8_t read_reg(uint8_t reg) {
//    uint8_t tx[2] = {0x80 | reg, 0x00};  // Чтение регистра
//    uint8_t rx[2] = {0};

//    CS_LOW();
//    for(volatile int i = 0; i < 10; i++);

//    // Байт 1 — адрес
//    while(!(SPI1->SR & SPI_SR_TXE));
//    SPI1->DR = tx[0];
//    while(!(SPI1->SR & SPI_SR_RXNE));
//    rx[0] = SPI1->DR;

//    // Байт 2 — данные
//    while(!(SPI1->SR & SPI_SR_TXE));
//    SPI1->DR = tx[1];
//    while(!(SPI1->SR & SPI_SR_RXNE));
//    rx[1] = SPI1->DR;

//    while(SPI1->SR & SPI_SR_BSY);
//    CS_HIGH();

//    return rx[1];
//}