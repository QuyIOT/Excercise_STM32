#ifndef MAX30102_H
#define MAX30102_H

#include "stm32f1xx_hal.h"
#include <math.h>
#include <string.h>

#define MAX30102_I2C_ADDRESS    0xAE

// Register addresses
#define MAX30102_REG_INT_STATUS     0x00
#define MAX30102_REG_INT_ENABLE     0x01
#define MAX30102_REG_FIFO_WR_PTR    0x02
#define MAX30102_REG_OVF_COUNTER    0x03
#define MAX30102_REG_FIFO_RD_PTR    0x04
#define MAX30102_REG_FIFO_DATA      0x05
#define MAX30102_REG_MODE_CONFIG    0x06
#define MAX30102_REG_SPO2_CONFIG    0x07
#define MAX30102_REG_LED_CONFIG     0x09
#define MAX3010202_REG_TEMP_INTG    0x16
#define MAX30102_REG_TEMP_FRAC      0x17
#define MAX30102_REG_PROX_INT_THRESH 0x10
#define MAX30102_REG_REV_ID         0xFE
#define MAX30102_REG_PART_ID        0xFF

// Buffer size for processing
#define SAMPLE_RATE         100
#define BUFFER_SIZE         500
#define MIN_PEAK_HEIGHT     50000
#define MIN_PEAK_DISTANCE   25

typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint32_t irBuffer[BUFFER_SIZE];
    uint32_t redBuffer[BUFFER_SIZE];
    uint16_t bufferIndex;
    uint8_t ready;
    float lastBPM;
    float lastSpO2;
} MAX30102_HandleTypeDef;

// Function prototypes
uint8_t MAX30102_Init(MAX30102_HandleTypeDef *hmax, I2C_HandleTypeDef *hi2c);
uint8_t MAX30102_ReadFIFO(MAX30102_HandleTypeDef *hmax);
void MAX30102_CalculateVitals(MAX30102_HandleTypeDef *hmax, float *bpm, float *spO2);
uint8_t MAX30102_WriteRegister(MAX30102_HandleTypeDef *hmax, uint8_t reg, uint8_t value);
uint8_t MAX30102_ReadRegister(MAX30102_HandleTypeDef *hmax, uint8_t reg, uint8_t *value);

#endif
