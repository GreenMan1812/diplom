//#include <math.h>
#include "mpu9250.h"
#define TX_DMA_SPI DMA2_Stream3
#define RX_DMA_SPI DMA2_Stream2
#define READ_FLAG   0x80
#define CS_LOW()		GPIOA->BSRR=GPIO_BSRR_BR3;
#define CS_HIGH()		GPIOA->BSRR=GPIO_BSRR_BS3;
#define Led_On() 		GPIOB->BSRR |= GPIO_BSRR_BS14;
#define Led_Off() 	GPIOB->BSRR |= GPIO_BSRR_BR14;

//void SPI1_RX (uint8_t * data, uint8_t len);
uint32_t txCount = 0;
void SPI_Transfer(uint8_t *tx_buf, uint8_t *rx_buf, uint16_t size);
__attribute__((aligned(4))) uint8_t mpu9250_tx_buffer[400];
__attribute__((aligned(4))) uint8_t mpu9250_rx_buffer[400];
uint8_t data_get = 0;
uint8_t data_put = 0;
uint8_t lockSpi = 0;
uint8_t x;

mpuData_t raw_data;
/*--------------- PRIVATE FUNCTION -----------------------*/
	uint8_t SPI1_ReceiveData();
	uint8_t  SPI1_SendByte(uint8_t byte);
	void SPI1_SendData(uint16_t Data);
	uint8_t  SPI1_Write(uint8_t addr, uint8_t reg_addr, uint8_t data);
	uint8_t  SPI1_Read(uint8_t reg_addr);
	
/*--------------------------------------------------------*/
// настройка spi


// Функция активации пина. CS
void MPU9250Init(void)
{
	// CS_CONFIG
	data_get = 0;
	data_put = 0;
	RCC->AHB1ENR|=RCC_AHB1ENR_GPIOAEN;
	GPIOA->MODER|=GPIO_MODER_MODER3_0;
	GPIOA->MODER&=~GPIO_MODER_MODER3_1;
	GPIOA->BSRR=GPIO_BSRR_BR3;
	// MOSI CONFIG // MISO CONFIG	// Clock  CONFIG
	CS_HIGH();
	GPIOA->MODER|=	GPIO_MODER_MODER5_1|GPIO_MODER_MODER6_1|GPIO_MODER_MODER7_1;
	GPIOA->MODER&=~(GPIO_MODER_MODER5_0|GPIO_MODER_MODER6_0|GPIO_MODER_MODER7_0);
	#define AF05 0x05
	GPIOA->AFR[0]|=(AF05<<GPIO_AFRL_AFRL5_Pos)|(AF05<<GPIO_AFRL_AFRL6_Pos)|(AF05<<GPIO_AFRL_AFRL7_Pos);
	// SPI INIT
	//enable clock access to SPI1
//	RCC->APB2ENR|=RCC_APB2ENR_SPI1EN;
//	
//	SPI1->CR1 = SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_MSTR |
//							//SPI_CR1_CPOL| SPI_CR1_CPHA| 
//							SPI_CR1_BR_1 | 
//							SPI_CR1_BR_0| SPI_CR1_BR_2;//| SPI_CR1_BR_1;

//	SPI1->CR2&=~(SPI_CR2_DS_Msk);
//	SPI1->CR2 |= 0x07<<SPI_CR2_DS_Pos | SPI_CR2_FRXTH;
// ВКЛЮЧИТЬ ТАКТИРОВАНИЕ (обязательно!)
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    
    // 1. СБРОС НАСТРОЕК (рекомендуется)
    SPI1->CR1 = 0;
    SPI1->CR2 = 0;
    
    // 2. ОБЯЗАТЕЛЬНЫЕ НАСТРОЙКИ:
    SPI1->CR1 |= SPI_CR1_MSTR;       // 1. Master режим
    SPI1->CR1 |= SPI_CR1_SSM;        // 2. ⬅ ПРОГРАММНОЕ управление CS
    SPI1->CR1 |= SPI_CR1_SSI;        // 3. ⬅ Внутренний SS = 1 (при программном)
    
    // 3. Настройки передачи данных:
    SPI1->CR1 |= SPI_CR1_BR_2|SPI_CR1_BR_0;       // Предделитель 32
    SPI1->CR1 |= SPI_CR1_CPOL;       // CPOL = High
    SPI1->CR1 |= SPI_CR1_CPHA;       // CPHA = 2Edge
    
    // 4. Настройка размера данных (CR2):
    SPI1->CR2 |= SPI_CR2_DS_0 | SPI_CR2_DS_1 | SPI_CR2_DS_2; // 8 бит
    SPI1->CR2 |= SPI_CR2_FRXTH;// | SPI_CR2_;      // FIFO threshold для 8-bit
    
    // 5. ВКЛЮЧИТЬ SPI (обязательно в конце!)
    SPI1->CR1 |= SPI_CR1_SPE;
		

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
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	RCC->AHB1ENR|=RCC_AHB1ENR_GPIOBEN;
	GPIOB->MODER|=GPIO_MODER_MODER14_0;
	GPIOB->MODER&=~GPIO_MODER_MODER14_1;
	/*Enable SPI peripheral*/
	//TIMER INIT
	data_get = 0;
	RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
  TIM2->PSC = 95;           					// Делитель 96: 96 MHz / 96 => 1 тик 1e-6 s. =>
  TIM2->ARR = 999;          					// 1e3 тиков: 1e-6 * 1e3 = 1e-3 c
	TIM2->SR = ~TIM_SR_UIF;             // Сброс флага обновления
  TIM2->DIER |= TIM_DIER_UIE;         // Разрешить прерывание по переполнению
	// CONFIG MPU AND CONFIG MAG
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	/*Enable SPI peripheral*/
}

uint8_t SPI1_SendByte(uint8_t byte)
{
    while (!(SPI1->SR & SPI_SR_TXE));
    SPI1->DR = byte;
    while (!(SPI1->SR & SPI_SR_RXNE));
    return SPI1->DR;  // Возвращаем принятый байт
}

uint8_t SPI1_Write(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    CS_LOW();
    SPI1_SendByte(reg_addr);      // Адрес записи
    SPI1_SendByte(data);          // Данные
    CS_HIGH();
    return 1;  // Успех
}

uint8_t SPI1_Read(uint8_t reg_addr)
{
    uint8_t data;
    CS_LOW();
    SPI1_SendByte(0x80 | reg_addr);  // Команда чтения
    data = SPI1_SendByte(0xFF);      // Передаём dummy, получаем данные
    CS_HIGH();
    return data;
}

//uint8_t SPI1_ReceiveData()			 
//{
//	return SPI1->DR;
//}
//void SPI1_SendData(uint16_t Data)
//{
//	SPI1->DR = Data;
//}
uint8_t report[131];
void MPU9250Start(){
	lockSpi = 1;
	CS_HIGH();
	mpu9250_tx_buffer[0] = 0x80 | ACCEL_XOUT_H;
	NVIC_EnableIRQ(DMA2_Stream2_IRQn);
  NVIC_EnableIRQ(DMA2_Stream3_IRQn);
  NVIC_SetPriority(DMA2_Stream2_IRQn, 0);
  NVIC_SetPriority(DMA2_Stream3_IRQn, 0);  
	NVIC_EnableIRQ(TIM2_IRQn);
//	for(uint8_t i =0 ; i < 5; i++){
//		Led_Off();
//		delay_ms(500);
//		Led_On();
//		delay_ms(500);
//	}
	SPI1->CR1|=SPI_CR1_SPE;
	SPI1_Write(0x0, PWR_MGMT_1, 0x80);
	delay_ms(100);
	SPI1_Write(0x0, PWR_MGMT_1, 0x01);
	delay_ms(100);
	for(uint8_t i = 0; i < 131; i++){
		report[i] = SPI1_Read(i);
		//addElement(report, 7);
		//while(isDmaLock){};
		//isDmaLock = 1;
		
		if(i % 2) {Led_Off();}
		else{Led_On();}
		delay_ms(10);
	}
	DmaStart(TX_DMA_USART3, report, 131);
	//TIM2->CR1 |= TIM_CR1_CEN;
//	CS_LOW();
//				mpu9250_tx_buffer[0]= 0x00|0x80;
//			
//				DmaStart(RX_DMA_SPI, mpu9250_rx_buffer, 400);
//				DmaStart(TX_DMA_SPI, mpu9250_tx_buffer, 400);
//					SPI1->CR2|=(SPI_CR2_TXDMAEN | SPI_CR2_RXDMAEN);
				
}
void TIM2_IRQHandler(void) {
    if (TIM2->SR & TIM_SR_UIF) {
        TIM2->SR = ~TIM_SR_UIF;
				CS_LOW();
				DmaStart(RX_DMA_SPI, mpu9250_rx_buffer, 30);
        DmaStart(TX_DMA_SPI, mpu9250_tx_buffer, 30);
				SPI1->CR2|=(SPI_CR2_TXDMAEN | SPI_CR2_RXDMAEN);
				txCount+=1;
			//
    }
}
uint8_t flagStart[] = {'s', 't', 'u'};
void DMA2_Stream2_IRQHandler(void) {
    if (DMA2->LISR & DMA_LISR_TCIF2) {        // Transfer Complete
        DMA2->LIFCR |= DMA_LIFCR_CTCIF2;
				CS_HIGH();
				
				data_put=1;
				int16_t ax = (int16_t)(mpu9250_rx_buffer[1]  << 8 | mpu9250_rx_buffer[2]);
				int16_t ay = (int16_t)(mpu9250_rx_buffer[3]  << 8 | mpu9250_rx_buffer[4]);
				int16_t az = (int16_t)(mpu9250_rx_buffer[5]  << 8 | mpu9250_rx_buffer[6]);
				int16_t t  = (int16_t)(mpu9250_rx_buffer[7]  << 8 | mpu9250_rx_buffer[8]);
				int16_t gx = (int16_t)(mpu9250_rx_buffer[9]  << 8 | mpu9250_rx_buffer[10]);
				int16_t gy = (int16_t)(mpu9250_rx_buffer[11] << 8 | mpu9250_rx_buffer[12]);
				int16_t gz =  (int16_t)(mpu9250_rx_buffer[13] << 8 | mpu9250_rx_buffer[14]);
				int16_t mx = (int16_t)(mpu9250_rx_buffer[15] << 8 | mpu9250_rx_buffer[16]);
				int16_t my = (int16_t)(mpu9250_rx_buffer[17] << 8 | mpu9250_rx_buffer[18]);
				int16_t mz = (int16_t)(mpu9250_rx_buffer[19] << 8 | mpu9250_rx_buffer[20]);
				raw_data.__mpuData_t.ax = ax /16384.0f;
				raw_data.__mpuData_t.ay = ay /16384.0f;
				raw_data.__mpuData_t.az = az /16384.0f;
				raw_data.__mpuData_t.gx = gx * 250.0f/32768.0f;
				raw_data.__mpuData_t.gy = gy * 250.0f/32768.0f;
				raw_data.__mpuData_t.gz = gz * 250.0f/32768.0f;
				raw_data.__mpuData_t.t  = t * 1.0f;
				raw_data.__mpuData_t.mx = mx * 4912.0f/8190.0f;
				raw_data.__mpuData_t.my = my * 4912.0f/8190.0f;
				raw_data.__mpuData_t.mz = mz * 4912.0f/8190.0f;
				//addElement(mpu9250_rx_buffer, 256);
				DmaStart(TX_DMA_USART3, mpu9250_rx_buffer, 400); 
				if(txCount == 1000){
					addElement(raw_data.byte_data, 0xFF);
					txCount = 0;
				}
    }
}
void DMA2_Stream3_IRQHandler(void) {
    if (DMA2->LISR & DMA_LISR_TCIF3) {        // Transfer Complete
        DMA2->LIFCR |= DMA_LIFCR_CTCIF3;
				data_get = 1;
    }
}

