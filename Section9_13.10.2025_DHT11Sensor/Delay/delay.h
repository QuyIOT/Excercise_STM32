#ifndef	DELAY_H
#define	DELAY_H

#include "stdint.h"
#include "stm32f1xx_hal.h"

void Delay_us(TIM_HandleTypeDef *htim, uint16_t time_us);
void Delay_ms(TIM_HandleTypeDef *htim, uint16_t time_ms);

#endif
