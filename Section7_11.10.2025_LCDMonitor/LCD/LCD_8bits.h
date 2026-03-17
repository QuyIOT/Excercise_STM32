#ifndef	LCD_8_BITS_H
#define LCD_8_BITS_H

#include "stdint.h"
#include "stm32f1xx_hal.h"

#define CMD  		(0x00)
#define DATA	  (0x01)

/*
RS, RW, E: PORT
D0-D7: PORT
*/

typedef struct{
	GPIO_TypeDef *PORT_CON;
	GPIO_TypeDef *PORT_DATA;
	uint16_t D0;
	uint16_t D1;
	uint16_t D2;
	uint16_t D3;
	uint16_t D4;
	uint16_t D5;
	uint16_t D6;
	uint16_t D7;
	uint16_t RS;
	uint16_t RW;
	uint16_t E;
}LCD;

extern LCD mLCD;
	
void LCD_Init();
void LCD_Write_Byte(uint8_t data, uint8_t mode);
void LCD_Write_String(char *str);

#endif