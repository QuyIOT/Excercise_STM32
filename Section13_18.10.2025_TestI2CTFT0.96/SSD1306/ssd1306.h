#ifndef __SSD1306_H__
#define __SSD1306_H__

#include "stm32f1xx_hal.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>


// C?u hình I2C
#define SSD1306_I2C_PORT        hi2c1
#define SSD1306_I2C_ADDR        (0x3C << 1)

// Kích thu?c màn hình
#define SSD1306_WIDTH           128
#define SSD1306_HEIGHT          64
#define SSD1306_BUFFER_SIZE     (SSD1306_WIDTH * SSD1306_HEIGHT / 8)

// Màu s?c
typedef enum {
    Black = 0x00,
    White = 0x01
} SSD1306_COLOR;

// Tr?ng thái l?i
typedef enum {
    SSD1306_OK = 0x00,
    SSD1306_ERR = 0x01
} SSD1306_Error_t;

// C?u trúc tr?ng thái
typedef struct {
    uint16_t CurrentX;
    uint16_t CurrentY;
    uint8_t Initialized;
    uint8_t DisplayOn;
} SSD1306_t;

// C?u trúc font ch?
typedef struct {
    const uint8_t width;
    const uint8_t height;
    const uint8_t *data;  // Thay d?i t? uint16_t* sang uint8_t*
} SSD1306_Font_t;

// Khai báo bi?n ngo?i
extern I2C_HandleTypeDef SSD1306_I2C_PORT;
extern SSD1306_Font_t Font_6x8;
extern SSD1306_Font_t Font_7x10;
extern SSD1306_Font_t Font_11x18;
extern SSD1306_Font_t Font_16x26;

// Prototypes
void ssd1306_Init(void);
void ssd1306_Fill(SSD1306_COLOR color);
void ssd1306_UpdateScreen(void);
void ssd1306_DrawPixel(uint8_t x, uint8_t y, SSD1306_COLOR color);
char ssd1306_WriteChar(char ch, SSD1306_Font_t Font, SSD1306_COLOR color);
char ssd1306_WriteString(char* str, SSD1306_Font_t Font, SSD1306_COLOR color);
void ssd1306_SetCursor(uint8_t x, uint8_t y);
void ssd1306_Line(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color);
void ssd1306_DrawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color);
void ssd1306_FillRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color);
void ssd1306_DrawCircle(uint8_t x, uint8_t y, uint8_t r, SSD1306_COLOR color);
void ssd1306_SetDisplayOn(uint8_t on);
void ssd1306_TestChar(char ch, SSD1306_Font_t Font);
void ssd1306_TestGrid(void);

// Hàm low-level
void ssd1306_WriteCommand(uint8_t command);
void ssd1306_WriteData(uint8_t* data, size_t size);

#endif
