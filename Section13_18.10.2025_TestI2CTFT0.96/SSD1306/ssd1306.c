#include "ssd1306.h"

// Buffer màn hình
static uint8_t SSD1306_Buffer[SSD1306_BUFFER_SIZE];

// Ð?i tu?ng màn hình
static SSD1306_t SSD1306;

// Hàm g?i l?nh
void ssd1306_WriteCommand(uint8_t command) {
    HAL_I2C_Mem_Write(&SSD1306_I2C_PORT, SSD1306_I2C_ADDR, 0x00, 1, &command, 1, HAL_MAX_DELAY);
}

// Hàm g?i d? li?u
void ssd1306_WriteData(uint8_t* data, size_t size) {
    HAL_I2C_Mem_Write(&SSD1306_I2C_PORT, SSD1306_I2C_ADDR, 0x40, 1, data, size, HAL_MAX_DELAY);
}

// Kh?i t?o màn hình
void ssd1306_Init(void) {
    // Ð?i màn hình kh?i d?ng
    HAL_Delay(100);
    
    // T?t hi?n th?
    ssd1306_SetDisplayOn(0);
    
    // C?u hình màn hình
    ssd1306_WriteCommand(0x20); // Ch? d? d?a ch? b? nh?
    ssd1306_WriteCommand(0x00); // Horizontal addressing mode
    
    ssd1306_WriteCommand(0xB0); // Set page start address
    
    ssd1306_WriteCommand(0xC8); // Scan direction (COM0 to COM63)
    ssd1306_WriteCommand(0x00); // Set column address low
    ssd1306_WriteCommand(0x10); // Set column address high
    
    ssd1306_WriteCommand(0x40); // Set start line address
    
    ssd1306_WriteCommand(0x81); // Set contrast
    ssd1306_WriteCommand(0xFF); // Contrast value
    
    ssd1306_WriteCommand(0xA1); // Segment remap (0 to 127)
    ssd1306_WriteCommand(0xA6); // Normal display (not inverted)
    
    ssd1306_WriteCommand(0xA8); // Set multiplex ratio
    ssd1306_WriteCommand(0x3F); // 1/64 duty
    
    ssd1306_WriteCommand(0xA4); // Output follows RAM content
    
    ssd1306_WriteCommand(0xD3); // Set display offset
    ssd1306_WriteCommand(0x00); // No offset
    
    ssd1306_WriteCommand(0xD5); // Set display clock divide ratio
    ssd1306_WriteCommand(0xF0); // Set frequency
    
    ssd1306_WriteCommand(0xD9); // Set pre-charge period
    ssd1306_WriteCommand(0x22); // 
    
    ssd1306_WriteCommand(0xDA); // Set com pins hardware configuration
    ssd1306_WriteCommand(0x12); // 
    
    ssd1306_WriteCommand(0xDB); // Set vcomh
    ssd1306_WriteCommand(0x20); // 0.77xVcc
    
    ssd1306_WriteCommand(0x8D); // Charge pump setting
    ssd1306_WriteCommand(0x14); // Enable charge pump
    
    // B?t hi?n th?
    ssd1306_SetDisplayOn(1);
    
    // Xóa màn hình
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();
    
    // Thi?t l?p giá tr? m?c d?nh
    SSD1306.CurrentX = 0;
    SSD1306.CurrentY = 0;
    SSD1306.Initialized = 1;
}

// Làm d?y màn hình v?i màu
void ssd1306_Fill(SSD1306_COLOR color) {
    memset(SSD1306_Buffer, (color == Black) ? 0x00 : 0xFF, SSD1306_BUFFER_SIZE);
}

// C?p nh?t màn hình
void ssd1306_UpdateScreen(void) {
    for(uint8_t i = 0; i < SSD1306_HEIGHT/8; i++) {
        ssd1306_WriteCommand(0xB0 + i); // Set page address
        ssd1306_WriteCommand(0x00);     // Set lower column address
        ssd1306_WriteCommand(0x10);     // Set higher column address
        ssd1306_WriteData(&SSD1306_Buffer[SSD1306_WIDTH * i], SSD1306_WIDTH);
    }
}

// V? di?m ?nh
void ssd1306_DrawPixel(uint8_t x, uint8_t y, SSD1306_COLOR color) {
    if(x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) {
        return;
    }
    
    if(color == White) {
        SSD1306_Buffer[x + (y / 8) * SSD1306_WIDTH] |= 1 << (y % 8);
    } else {
        SSD1306_Buffer[x + (y / 8) * SSD1306_WIDTH] &= ~(1 << (y % 8));
    }
}

// Vi?t ký t?
// S?a l?i hàm WriteChar
char ssd1306_WriteChar(char ch, SSD1306_Font_t Font, SSD1306_COLOR color) {
    uint32_t i, j;
    
    // Ki?m tra ký t? h?p l?
    if (ch < 32 || ch > 126) {
        ch = '?'; // Hi?n th? d?u ? n?u ký t? không h?p l?
    }
    
    // Ki?m tra không gian còn l?i
    if (SSD1306_WIDTH < (SSD1306.CurrentX + Font.width) ||
        SSD1306_HEIGHT < (SSD1306.CurrentY + Font.height)) {
        return 0;
    }
    
    // Ðon gi?n hóa: map ký t? tr?c ti?p
    uint32_t char_index = 0;
    
    // Map các ký t? chúng ta có
    switch(ch) {
        case 'S': char_index = 0; break;
        case 'T': char_index = 1; break;
        case 'M': char_index = 2; break;
        case '3': char_index = 3; break;
        case '2': char_index = 4; break;
        case '1': char_index = 5; break;
        case '0': char_index = 6; break;
        case '8': char_index = 7; break;
        case 'C': char_index = 8; break;
        case ' ': char_index = 9; break;
        case 'O': char_index = 10; break;
        case 'L': char_index = 11; break;
        case 'E': char_index = 12; break;
        case 'D': char_index = 13; break;
        case 'V': char_index = 14; break;
        case '6': char_index = 15; break;
        default: char_index = 0; break; // M?c d?nh hi?n th? 'S'
    }
    
    // Tính offset trong font data
    uint32_t char_offset = char_index * Font.height;
    
    // V? t?ng hàng c?a ký t?
    for(i = 0; i < Font.height; i++) {
        uint8_t byte_row = Font.data[char_offset + i];
        
        // V? t?ng pixel trong hàng
        for(j = 0; j < Font.width; j++) {
            // Ki?m tra bit (t? trái sang ph?i)
            if(byte_row & (0x80 >> j)) {
                ssd1306_DrawPixel(SSD1306.CurrentX + j, SSD1306.CurrentY + i, color);
            } else {
                // V? n?n (màu ngu?c l?i)
                ssd1306_DrawPixel(SSD1306.CurrentX + j, SSD1306.CurrentY + i, (SSD1306_COLOR)!color);
            }
        }
    }
    
    SSD1306.CurrentX += Font.width;
    
    // Thêm kho?ng cách gi?a các ký t?
    SSD1306.CurrentX += 1;
    
    return ch;
}

// Vi?t chu?i
char ssd1306_WriteString(char* str, SSD1306_Font_t Font, SSD1306_COLOR color) {
    while (*str) {
        if (ssd1306_WriteChar(*str, Font, color) != *str) {
            return *str;
        }
        str++;
    }
    return *str;
}

// Ð?t v? trí con tr?
void ssd1306_SetCursor(uint8_t x, uint8_t y) {
    SSD1306.CurrentX = x;
    SSD1306.CurrentY = y;
}

// V? du?ng th?ng
void ssd1306_Line(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color) {
    int32_t deltaX = abs(x2 - x1);
    int32_t deltaY = abs(y2 - y1);
    int32_t signX = (x1 < x2) ? 1 : -1;
    int32_t signY = (y1 < y2) ? 1 : -1;
    int32_t error = deltaX - deltaY;
    int32_t error2;
    
    ssd1306_DrawPixel(x2, y2, color);

    while((x1 != x2) || (y1 != y2)) {
        ssd1306_DrawPixel(x1, y1, color);
        error2 = error * 2;
        if(error2 > -deltaY) {
            error -= deltaY;
            x1 += signX;
        }
        if(error2 < deltaX) {
            error += deltaX;
            y1 += signY;
        }
    }
}

// V? hình ch? nh?t r?ng
void ssd1306_DrawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color) {
    ssd1306_Line(x1, y1, x2, y1, color);
    ssd1306_Line(x2, y1, x2, y2, color);
    ssd1306_Line(x2, y2, x1, y2, color);
    ssd1306_Line(x1, y2, x1, y1, color);
}

// V? hình ch? nh?t d?c
void ssd1306_FillRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color) {
    uint8_t x_start = (x1 <= x2) ? x1 : x2;
    uint8_t x_end = (x1 <= x2) ? x2 : x1;
    uint8_t y_start = (y1 <= y2) ? y1 : y2;
    uint8_t y_end = (y1 <= y2) ? y2 : y1;

    for (uint8_t y = y_start; y <= y_end && y < SSD1306_HEIGHT; y++) {
        for (uint8_t x = x_start; x <= x_end && x < SSD1306_WIDTH; x++) {
            ssd1306_DrawPixel(x, y, color);
        }
    }
}

// V? du?ng tròn
void ssd1306_DrawCircle(uint8_t x, uint8_t y, uint8_t r, SSD1306_COLOR color) {
    int32_t _x = -r;
    int32_t _y = 0;
    int32_t err = 2 - 2 * r;
    int32_t e2;

    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) {
        return;
    }

    do {
        ssd1306_DrawPixel(x - _x, y + _y, color);
        ssd1306_DrawPixel(x + _x, y + _y, color);
        ssd1306_DrawPixel(x + _x, y - _y, color);
        ssd1306_DrawPixel(x - _x, y - _y, color);
        e2 = err;

        if (e2 <= _y) {
            _y++;
            err = err + (_y * 2 + 1);
            if(-_x == _y && e2 <= _x) {
                e2 = 0;
            }
        }

        if (e2 > _x) {
            _x++;
            err = err + (_x * 2 + 1);
        }
    } while (_x <= 0);
}

// B?t/t?t màn hình
void ssd1306_SetDisplayOn(uint8_t on) {
    if (on) {
        ssd1306_WriteCommand(0xAF); // Display on
        SSD1306.DisplayOn = 1;
    } else {
        ssd1306_WriteCommand(0xAE); // Display off
        SSD1306.DisplayOn = 0;
    }
}

// Hàm test hi?n th? m?t ký t? don
void ssd1306_TestChar(char ch, SSD1306_Font_t Font) {
    ssd1306_Fill(Black);
    ssd1306_SetCursor(10, 10);
    ssd1306_WriteChar(ch, Font, White);
    ssd1306_UpdateScreen();
}

// Hàm test hi?n th? grid d? ki?m tra t?a d?
void ssd1306_TestGrid(void) {
    ssd1306_Fill(Black);
    
    // V? khung
    ssd1306_DrawRectangle(0, 0, SSD1306_WIDTH-1, SSD1306_HEIGHT-1, White);
    
    // V? các du?ng ngang
    for(uint8_t y = 0; y < SSD1306_HEIGHT; y += 8) {
        ssd1306_Line(0, y, SSD1306_WIDTH-1, y, White);
    }
    
    // V? các du?ng d?c
    for(uint8_t x = 0; x < SSD1306_WIDTH; x += 16) {
        ssd1306_Line(x, 0, x, SSD1306_HEIGHT-1, White);
    }
    
    ssd1306_UpdateScreen();
}
