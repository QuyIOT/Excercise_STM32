#include "LCD_8bits.h"

void LCD_Init(){
	HAL_GPIO_WritePin(mLCD.PORT_CON, mLCD.RW, 0);
	HAL_Delay(50);
	LCD_Write_Byte(0x38,CMD);
	HAL_Delay(5);
	LCD_Write_Byte(0x0C,CMD);
	HAL_Delay(5);
	LCD_Write_Byte(0x01,CMD);
	HAL_Delay(5);
	LCD_Write_Byte(0x06,CMD);
}

void LCD_Write_Byte(uint8_t data, uint8_t mode){
	if(mode == 0x00){
		HAL_GPIO_WritePin(mLCD.PORT_CON, mLCD.RS, 0);
	}else if(mode == 0x01){
		HAL_GPIO_WritePin(mLCD.PORT_CON, mLCD.RS, 1);
	}
	
	HAL_GPIO_WritePin(mLCD.PORT_DATA, mLCD.D0, (data&0x01)?1:0);
	HAL_GPIO_WritePin(mLCD.PORT_DATA, mLCD.D1, (data&0x02)?1:0);
	HAL_GPIO_WritePin(mLCD.PORT_DATA, mLCD.D2, (data&0x04)?1:0);
	HAL_GPIO_WritePin(mLCD.PORT_DATA, mLCD.D3, (data&0x08)?1:0);
	HAL_GPIO_WritePin(mLCD.PORT_DATA, mLCD.D4, (data&0x10)?1:0);
	HAL_GPIO_WritePin(mLCD.PORT_DATA, mLCD.D5, (data&0x20)?1:0);
	HAL_GPIO_WritePin(mLCD.PORT_DATA, mLCD.D6, (data&0x40)?1:0);
	HAL_GPIO_WritePin(mLCD.PORT_DATA, mLCD.D7, (data&0x80)?1:0);
	
	HAL_GPIO_WritePin(mLCD.PORT_CON, mLCD.E, 0);
	HAL_Delay(1);
	HAL_GPIO_WritePin(mLCD.PORT_CON, mLCD.E, 1);
	HAL_Delay(1);
	HAL_GPIO_WritePin(mLCD.PORT_CON, mLCD.E, 0);
	HAL_Delay(1);
	
}

void LCD_Write_String(char *str){
	while(*str){
		LCD_Write_Byte(*str++, DATA);
	}
}