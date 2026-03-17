#include "7IN1_SoilSensor.h"
void SoilSensor_Init(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size){
	HAL_UARTEx_ReceiveToIdle_IT(huart, pData, Size);
}

void Read_SoilSensor(void){

}