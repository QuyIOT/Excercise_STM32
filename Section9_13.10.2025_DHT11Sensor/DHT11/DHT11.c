#include <DHT11.h>

void Set_Output(){
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}
void Set_Input(){
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void DHT11_Start(TIM_HandleTypeDef *htim){
	Set_Output();
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
	Delay_ms(htim, 20);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);
	Set_Input();
	while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == 1);
	while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == 0);
	while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == 1);
}

uint8_t DHT11_ReadByte(TIM_HandleTypeDef *htim){
	uint8_t DHT11byte;
	for(uint8_t i = 0; i < 8; i++){
		while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == 0);
		Delay_us(htim, 50);
		if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == 1){
			DHT11byte = (DHT11byte << 1) | (1 << 0);
		}else{
			DHT11byte = (DHT11byte << 1) & ~(1 << 0);
		}
		while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == 1);
	}
	return DHT11byte;
}

void DHT11_Handle(TIM_HandleTypeDef *htim){
	DHT11_Start(htim);
	intTem = DHT11_ReadByte(htim);
	floatTem = DHT11_ReadByte(htim);
	intHum = DHT11_ReadByte(htim);
	floatHum = DHT11_ReadByte(htim);
	checkSum = DHT11_ReadByte(htim);
}
