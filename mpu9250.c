//#include <math.h>
#include "mpu9250.h"
#define TX_DMA_SPI DMA2_Stream3
#define RX_DMA_SPI DMA2_Stream2
#define READ_FLAG   0x80
#define CS_LOW()		GPIOA->BSRR=GPIO_BSRR_BR3;
#define CS_HIGH()		GPIOA->BSRR=GPIO_BSRR_BS3;
//void SPI1_RX (uint8_t * data, uint8_t len);
uint32_t txCount = 0;
void SPI_Transfer(uint8_t *tx_buf, uint8_t *rx_buf, uint16_t size);
__attribute__((aligned(4))) uint8_t mpu9250_tx_buffer[100];
__attribute__((aligned(4))) uint8_t mpu9250_rx_buffer[100];
uint8_t data_get = 0;
uint8_t data_put = 0;
uint8_t lockSpi = 0;
uint8_t x;
void __writeReg(uint8_t addReg, uint8_t data);
uint8_t __readReg(uint8_t reg);
void __initContinuousAK8963Reading();
void delay_ms(uint8_t n);

mpuData_t raw_data;
void delay_ms(uint8_t n){
	for(uint32_t i = 0; i < 100000*n; i++){__NOP();}
}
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
	data_get = 0;
	data_put = 0;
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
//	#define SPI_DIV_64 		SPI_CR1_BR_2 | SPI_CR1_BR_0
//	#define SPI_DS_8			0x07<<SPI_CR2_DS_Pos
//	
	
	SPI1->CR1 = SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_MSTR |
							SPI_CR1_CPOL| SPI_CR1_CPHA| SPI_CR1_BR_1 | 
							SPI_CR1_BR_1;//| SPI_CR1_BR_1;

	//SPI1->CR1 |=SPI_CR1_MSTR;
	//SPI1->CR1 |=SPI_CR1_CPOL;
	//SPI1->CR1 |=SPI_CR1_CPHA;
	//SPI1->CR1 |=SPI_CR1_BR_2 | SPI_CR1_BR_1 | SPI_CR1_BR_0;
		
	//SPI1->CR1 |=SPI_CR1_BR_2 | SPI_CR1_BR_0; 
	/*Set data size to 8-bit*/
	SPI1->CR2&=~(SPI_CR2_DS_Msk);
	SPI1->CR2 |= 0x07<<SPI_CR2_DS_Pos | SPI_CR2_FRXTH;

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
//TIMER INIT
	data_get = 0;
	RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
  TIM2->PSC = 95;           // Делитель 96: 96 MHz / 96 => 1 тик 1e-6 s. =>
  TIM2->ARR = 100;          // 1e3 тиков: 1e-6 * 1e3 = 1e-3 c
	TIM2->SR = ~TIM_SR_UIF;             // Сброс флага обновления
  TIM2->DIER |= TIM_DIER_UIE;          // Разрешить прерывание по переполнению
	 // CONFIG MPU AND CONFIG MAG
	 //------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
	//------------------------------------------------------
/*Enable SPI peripheral*/
	//__initContinuousAK8963Reading();
	//AK8963_Debug();
}
uint8_t led = 0;

void MPU9250Start(){
	lockSpi = 1;
	CS_HIGH();
	mpu9250_tx_buffer[0] = 0x80 | ACCEL_XOUT_H;
//	SPI1->CR2 |= (SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN);
	NVIC_EnableIRQ(DMA2_Stream2_IRQn);
  NVIC_EnableIRQ(DMA2_Stream3_IRQn);
  NVIC_SetPriority(DMA2_Stream2_IRQn, 0);
  NVIC_SetPriority(DMA2_Stream3_IRQn, 0);  
	NVIC_EnableIRQ(TIM2_IRQn);
	SPI1->CR1|=SPI_CR1_SPE;
	//SPI1->CR1|=SPI_CR1_SPE;
	
	TIM2->CR1 |= TIM_CR1_CEN;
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
				if(txCount == 1000){
					
					//addElement(flagStart, 3);
					addElement(raw_data.byte_data, 28);
					txCount = 0;
				}
				//DmaStart()
    }
}
void DMA2_Stream3_IRQHandler(void) {
    if (DMA2->LISR & DMA_LISR_TCIF3) {        // Transfer Complete
        DMA2->LIFCR |= DMA_LIFCR_CTCIF3;
				data_get = 1;
    }
}
void __initContinuousAK8963Reading() {
      // 1. Пробуждение и включение I2C Master
    __writeReg(PWR_MGMT_1, 0x01);  // PLL clock, wake up
    delay_ms(10);
		__writeReg(USER_CTRL, 0x30);  // И ВКЛ I2C Master, И ВЫКЛ I2C Slave
    __writeReg(I2C_MST_CTRL, 0x0D); // 400 kHz
    delay_ms(10);

    // 2. Сброс магнитометра через CNTL2
    __writeReg(I2C_SLV0_ADDR, AK8963_ADDRESS);
    __writeReg(I2C_SLV0_REG, AK8963_CNTL);
    __writeReg(I2C_SLV0_DO, 0x01);  // сброс
    __writeReg(I2C_SLV0_CTRL, 0x81);
    delay_ms(10);

    // 3. Power down
    __writeReg(I2C_SLV0_ADDR, AK8963_ADDRESS);
    __writeReg(I2C_SLV0_REG, AK8963_CNTL);
    __writeReg(I2C_SLV0_DO, 0x00);
    __writeReg(I2C_SLV0_CTRL, 0x81);
    delay_ms(10);


    // 7. Continuous mode 100 Hz, 16-bit
    __writeReg(I2C_SLV0_ADDR, AK8963_ADDRESS);
    __writeReg(I2C_SLV0_REG, AK8963_CNTL);
    __writeReg(I2C_SLV0_DO, 0x16); // 0x10 (16-bit) | 0x06 (100 Hz)
    __writeReg(I2C_SLV0_CTRL, 0x81);
    delay_ms(10);

    // 8. Настройка непрерывного чтения 7 байт (включая ST2!)
    __writeReg(I2C_SLV0_ADDR, AK8963_ADDRESS | 0x80);
    __writeReg(I2C_SLV0_REG, AK8963_XOUT_L); // 0x03
    __writeReg(I2C_SLV0_CTRL, 0x87);         // 7 байт: 0x80 | 7
    delay_ms(10);

    // 9. Включить буфер внешних данных
    //__writeReg(USER_CTRL, 0x30); // I2C_MST_EN | EXT_SENS_DATA_EN
}
void SPI_Transfer(uint8_t *tx_buf, uint8_t *rx_buf, uint16_t size)
	{
    // CS низко
    CS_LOW();//(PA3)
    
    for(uint16_t i = 0; i < size; i++) {
        // Ждем готовности передачи
        while(!(SPI1->SR & SPI_SR_TXE));
        
        // Отправляем байт
        SPI1->DR = tx_buf[i];
        
        // Ждем приема
        while(!(SPI1->SR & SPI_SR_RXNE));
        
        // Читаем принятый байт
        rx_buf[i] = SPI1->DR;
    }
    
    // Ждем завершения всех операций
    while(SPI1->SR & SPI_SR_BSY);
    
    // CS высоко
	CS_HIGH();
}
void __writeReg(uint8_t addReg, uint8_t data) {
    CS_LOW();
		/*Wait until TXE is set*/
		while(!(SPI1->SR & (SPI_SR_TXE)))
		{}

		/*Write the data to the data register*/
		*((volatile uint8_t *)&SPI1->DR) = addReg;
				/*Wait until TXE is set*/
		while(!(SPI1->SR & (SPI_SR_TXE)))
		{}

		/*Write the data to the data register*/
		*((volatile uint8_t *)&SPI1->DR) = data;
		
	
	/*Wait until TXE is set*/
	while(!(SPI1->SR & (SPI_SR_TXE))){}

	/*Wait for BUSY flag to reset*/
	while((SPI1->SR & (SPI_SR_BSY))){}

	/*Clear OVR flag*/
	(void)SPI1->DR;
	(void)SPI1->SR;
    CS_HIGH();
    for (uint16_t i = 0; i < 1000; i++) { __NOP(); }
}
uint8_t __readReg(uint8_t reg) {
    uint8_t tx_buf[2] = {0x80 | reg, 0xFF};  // Чтение регистра
    uint8_t rx_buf[2] = {0};
    
    SPI_Transfer(tx_buf, rx_buf, 2);
    return rx_buf[1];  // Ответ во втором байте
}