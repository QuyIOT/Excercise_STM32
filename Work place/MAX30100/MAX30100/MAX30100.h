#ifndef MAX30100_H
#define MAX30100_H

#include "stm32f1xx_hal.h"

#define MAX30100_I2C_ADDR                0xAE

#define MAX30100_REG_INT_STATUS          0x00
#define MAX30100_REG_INT_ENABLE          0x01
#define MAX30100_REG_FIFO_WRITE_PTR      0x02
#define MAX30100_REG_OVF_COUNTER         0x03
#define MAX30100_REG_FIFO_READ_PTR       0x04
#define MAX30100_REG_FIFO_DATA           0x05
#define MAX30100_REG_MODE_CONFIG         0x06
#define MAX30100_REG_SPO2_CONFIG         0x07
#define MAX30100_REG_LED_CONFIG          0x09
#define MAX30100_REG_TEMP_INT            0x16
#define MAX30100_REG_TEMP_FRAC           0x17
#define MAX30100_REG_REV_ID              0xFE
#define MAX30100_REG_PART_ID             0xFF

#define MAX30100_MODE_HR_ONLY            0x02
#define MAX30100_MODE_SPO2               0x03

HAL_StatusTypeDef MAX30100_Init(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef MAX30100_Reset(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef MAX30100_SetMode(I2C_HandleTypeDef *hi2c, uint8_t mode);
HAL_StatusTypeDef MAX30100_SetLEDCurrent(I2C_HandleTypeDef *hi2c, uint8_t red_ma, uint8_t ir_ma);
HAL_StatusTypeDef MAX30100_ReadFIFO(I2C_HandleTypeDef *hi2c, uint16_t *red_buf, uint16_t *ir_buf, uint8_t *samples_read);
float             MAX30100_ReadTemp(I2C_HandleTypeDef *hi2c);
uint16_t          MAX30100_CalculateBPM(uint16_t *ir_buffer, uint8_t num_samples, uint16_t sample_rate_hz);

static HAL_StatusTypeDef MAX30100_WriteReg(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t val);
static HAL_StatusTypeDef MAX30100_ReadReg(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t *val);
static HAL_StatusTypeDef MAX30100_ReadFIFO_Raw(I2C_HandleTypeDef *hi2c, uint8_t *buf, uint8_t len);

#endif /* MAX30100_H */