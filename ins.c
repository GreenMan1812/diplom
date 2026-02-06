#include "ins.h"
typedef struct {
	float alpha;                   // Вес старого состояния. 
	float beta;                    // Вес нового состояния.
	mpuData_t now_state;
	mpuData_t last_state;
}alphaFilter_t;

static alphaFilter_t alpha_Filter; 


void alphaFilterInit(float alpha){
		alpha_Filter.alpha = alpha;
		alpha_Filter.beta  = 1.0f - alpha;
		while(!data_get){};
//		byte2RawData();
		alpha_Filter.last_state = raw_data;
}

void alphaFilterUpdate(){
	for(uint8_t i =0; i < 3; i++){
		alpha_Filter.now_state.arr[i] = alpha_Filter.last_state.arr[i] * alpha_Filter.alpha + 
																		raw_data.arr[i] * alpha_Filter.beta;
	}
	alpha_Filter.last_state = alpha_Filter.now_state;
	uint8_t flag[3] = {0x73, 0x74, 0x61};// "sta"
	addElement(flag, 3);
	addElement(alpha_Filter.now_state.byte_data, sizeof(mpuData_t));
	addElement(raw_data.byte_data, sizeof(mpuData_t));
	//startTransmitter();
}
// tau = Ts * alpha / beta
// 
