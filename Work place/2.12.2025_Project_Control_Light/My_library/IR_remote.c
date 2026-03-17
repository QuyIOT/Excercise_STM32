#include <IR_remote.h>

void IR_sensor_INIT(TIM_HandleTypeDef * const htim);
void read_IR_sersor(data_t * const data, TIM_HandleTypeDef const* const htim, uint16_t GPIO_Pin);

void IR_sensor_INIT(TIM_HandleTypeDef * const htim){
	  HAL_TIM_Base_Start(htim);
  __HAL_TIM_SET_COUNTER(htim, 0);
}

void read_IR_sersor(data_t * const data, TIM_HandleTypeDef const* const htim, uint16_t GPIO_Pin){
		static uint8_t count;
		if(GPIO_Pin == GPIO_PIN_1){
		if(__HAL_TIM_GET_COUNTER(htim) > 8000){
			data->tempData = 0;
			count = 0;
		}else if(__HAL_TIM_GET_COUNTER(htim) > 1700){
			data->tempData |= (1 << (31-count));
			count++;
		}else if(__HAL_TIM_GET_COUNTER(htim) > 1000){
			data->tempData &= ~(1 << (31-count));
			count++;
		}
		if(count == 32){
			data->cmdli = data->tempData;
			data->cmd = ~(data->tempData >> 8);
			if(data->cmdli == data->cmd){
				data->rec = data->tempData;
			}
			count = 0;
		}
		__HAL_TIM_SET_COUNTER(htim, 0);
	}
}
