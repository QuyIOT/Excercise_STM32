#ifndef DHT11_H
#define DHT11_H

#include "stdint.h"
#include <Delay.h>

extern uint8_t intTem;
extern uint8_t floatTem;
extern uint8_t intHum;
extern uint8_t floatHum;
extern uint8_t checkSum;

void Set_Output();
void Set_Input();
void DHT11_Start(TIM_HandleTypeDef *htim);
uint8_t DHT11_ReadByte(TIM_HandleTypeDef *htim);
void DHT11_Handle(TIM_HandleTypeDef *htim);

#endif
