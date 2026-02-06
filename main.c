#include "main.h"
int main(void)
{
	/*Enable float point*/
	//SCB->CPACR |= ((3UL << 10*2)|(3UL << 11*2));
	SystemConfigClock();
	usartInit();
	enableUsartDma();
	initFifoUsart(5);
	MPU9250Init();
	MPU9250Start();
	//alphaFilterInit(0.9);
	//State = idle;
	while(1)
	{
		__NOP();
		//filterHandler();	
	}
}


void filterHandler(){
	if(data_get){
		data_get = 0;
	//	byte2RawData();
		alphaFilterUpdate();
	}
}