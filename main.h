#ifndef MAIN_H_
#define MAIN_H_
#include "stm32f7xx.h"                  // Device header
#include "stdint.h"
#include "systemConfig.h"
#include "usart.h"
#include "dma.h"
//#include "spi.h"
#include "mpu9250.h"
#include "ins.h"
//typedef enum{
//	data_get,
//	data_copy, 
//	idle, 
//	first_
//}state_t;
void filterHandler();

//extern state_t State;
#endif