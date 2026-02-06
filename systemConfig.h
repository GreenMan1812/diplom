#ifndef SYS_CONF_
#define SYS_CONF_
#include "main.h"
void SystemConfigClock(void);
void peripheral_init(void);
void delay_ms(uint16_t ms );
#define SYSTEM_CORE_CLOCK (uint32_t)(192000000)	// Hz
#define PLK1_CLOCK 				(uint32_t)(48000000)	// Hz
#define PLK2_CLOCK 				(uint32_t)(96000000)	// Hz

#define TIM2_ENABLE   		SET_BIT(TIM2->CR1,  TIM_CR1_CEN)
#endif