#ifndef __7IN1_SOILSENSOR
#define __7IN1_SOILSENSOR

#include"stdint.h"
#include"main.h"

typedef struct{
	uint16_t soilHumidity; 
	uint16_t	soilTemperature; 
  uint16_t  soilConductivity; 
  uint16_t  soilPH;
  uint16_t  nitrogen;
  uint16_t  phosphorus;
  uint16_t  potassium;
}soilSensor_t;


void SoilSensor_Init(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size);
void Read_SoilSensor(void);

#endif
