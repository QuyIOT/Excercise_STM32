#include <delay.h>

void Delay_us(TIM_HandleTypeDef *htim, uint16_t time_us){
	HAL_TIM_Base_Start(htim);
	htim->Instance->CNT = 0;
	while(htim->Instance->CNT < time_us){}
	HAL_TIM_Base_Stop(htim);
}

void Delay_ms(TIM_HandleTypeDef *htim, uint16_t time_ms){
	for(int i = 0; i < time_ms; i++){
		Delay_us(htim, 1000);
	}
}
