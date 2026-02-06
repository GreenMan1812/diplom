#include "systemConfig.h"

void SystemConfigClock(void) {
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));

    FLASH->ACR = FLASH_ACR_LATENCY_6WS |   // 6 wait states
             FLASH_ACR_PRFTEN      |   // Prefetch enable
             FLASH_ACR_ARTEN;          // ART Accelerator enable

    RCC->PLLCFGR = (8U << RCC_PLLCFGR_PLLM_Pos) |
                   (384U << RCC_PLLCFGR_PLLN_Pos) |
                   (0U << RCC_PLLCFGR_PLLP_Pos) |
                   (8U << RCC_PLLCFGR_PLLQ_Pos) |
                   RCC_PLLCFGR_PLLSRC_HSE;

    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    RCC->CFGR = RCC_CFGR_SW_PLL | 
                RCC_CFGR_HPRE_DIV1 | 
                RCC_CFGR_PPRE1_DIV4 | 
                RCC_CFGR_PPRE2_DIV2;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
		// init timer for delay
	RCC->APB1ENR |= RCC_APB1ENR_TIM7EN;
//  TIM7->PSC = 9600 * 5 - 1;           					// Делитель 96: 96 MHz / 9600 => 1 тик 5e-4 s. =>
//	TIM7->SR &= ~TIM_SR_UIF;             // Сброс флага обновления	
//	TIM7->ARR = 0xFFFF;
//	TIM7->CR1 |= TIM_CR1_CEN;
	TIM7->PSC = 9599;           					// Делитель 96: 96 MHz / 96 => 1 тик 1e-4 s. =>
  TIM7->ARR = 9;          					// 10 тиков: 1e-4 * 1e1 = 1e-3 c
	TIM7->SR = ~TIM_SR_UIF;             // Сброс флага обновления
  TIM7->DIER |= TIM_DIER_UIE;         // Разрешить прерывание по переполнению
	TIM7->CR1 |= TIM_CR1_CEN;
	NVIC_EnableIRQ(TIM2_IRQn);

}

uint16_t timerCount = 0;
void delay_ms(uint16_t ms )
{
	timerCount = ms;
	TIM7->CR1 |= TIM_CR1_CEN;
	NVIC_EnableIRQ(TIM7_IRQn);
  while (timerCount){__NOP();};
	NVIC_DisableIRQ(TIM7_IRQn);

	//TIM3->SR &= ~TIM_SR_UIF
}
void TIM7_IRQHandler(void) {
    if (TIM7->SR & TIM_SR_UIF) {
        TIM7->SR = ~TIM_SR_UIF;
				timerCount--;
			//
    }
}
void peripheral_init(void){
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
	
}