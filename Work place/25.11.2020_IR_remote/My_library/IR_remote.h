#ifndef 		__IR_REMOTE_H
#define 		__IR_REMOTE_H

#include "stdint.h"
#include "stm32f1xx_hal.h"

typedef struct{
	uint32_t rec;
	uint32_t tempData;
	uint8_t cmd;
	uint8_t cmdli;
}data_t;

void IR_sensor_INIT(TIM_HandleTypeDef * const htim);
void read_IR_sersor(data_t * const data, TIM_HandleTypeDef const* const htim, uint16_t GPIO_Pin);

#endif
