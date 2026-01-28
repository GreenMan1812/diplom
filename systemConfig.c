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