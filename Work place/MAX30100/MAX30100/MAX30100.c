#include "max30100.h"

HAL_StatusTypeDef MAX30100_Init(I2C_HandleTypeDef *hi2c)
{
    uint8_t id;
    HAL_StatusTypeDef ret;

    ret = MAX30100_Reset(hi2c);
    if (ret != HAL_OK) return ret;
    HAL_Delay(100);

    ret = MAX30100_ReadReg(hi2c, MAX30100_REG_PART_ID, &id);
    if (ret != HAL_OK || id != 0x11) return HAL_ERROR;

    ret = MAX30100_SetMode(hi2c, MAX30100_MODE_SPO2);
    if (ret != HAL_OK) return ret;

    // 400Hz, 16-bit, 1600us pulse width
    ret = MAX30100_WriteReg(hi2c, MAX30100_REG_SPO2_CONFIG, 0x47);
    if (ret != HAL_OK) return ret;

    // LED 11mA (0x2F) - ?n d?nh, d? sáng
    ret = MAX30100_SetLEDCurrent(hi2c, 0x2F, 0x2F);
    if (ret != HAL_OK) return ret;

    HAL_Delay(50);
    return HAL_OK;
}

HAL_StatusTypeDef MAX30100_Reset(I2C_HandleTypeDef *hi2c)
{
    return MAX30100_WriteReg(hi2c, MAX30100_REG_MODE_CONFIG, 0x40);
}

HAL_StatusTypeDef MAX30100_SetMode(I2C_HandleTypeDef *hi2c, uint8_t mode)
{
    uint8_t reg;
    HAL_StatusTypeDef ret = MAX30100_ReadReg(hi2c, MAX30100_REG_MODE_CONFIG, &reg);
    if (ret != HAL_OK) return ret;
    reg = (reg & 0xF8) | (mode & 0x07);
    return MAX30100_WriteReg(hi2c, MAX30100_REG_MODE_CONFIG, reg);
}

HAL_StatusTypeDef MAX30100_SetLEDCurrent(I2C_HandleTypeDef *hi2c, uint8_t red_ma, uint8_t ir_ma)
{
    uint8_t val = ((ir_ma & 0x0F) << 4) | (red_ma & 0x0F);
    return MAX30100_WriteReg(hi2c, MAX30100_REG_LED_CONFIG, val);
}

HAL_StatusTypeDef MAX30100_ReadFIFO(I2C_HandleTypeDef *hi2c, uint16_t *red_buf, uint16_t *ir_buf, uint8_t *samples_read)
{
    uint8_t wr_ptr, rd_ptr, raw[64];
    HAL_StatusTypeDef ret;

    ret = MAX30100_ReadReg(hi2c, MAX30100_REG_FIFO_WRITE_PTR, &wr_ptr);
    if (ret != HAL_OK) return ret;
    ret = MAX30100_ReadReg(hi2c, MAX30100_REG_FIFO_READ_PTR, &rd_ptr);
    if (ret != HAL_OK) return ret;

    uint8_t avail = (wr_ptr - rd_ptr) & 0x0F;
    if (avail == 0) { *samples_read = 0; return HAL_OK; }
    if (avail > 16) avail = 16;

    ret = MAX30100_ReadFIFO_Raw(hi2c, raw, avail * 4);
    if (ret != HAL_OK) return ret;

    for (uint8_t i = 0; i < avail; i++) {
        uint8_t off = i * 4;
        red_buf[i] = (uint16_t)(raw[off] << 8) | raw[off + 1];
        ir_buf[i]  = (uint16_t)(raw[off + 2] << 8) | raw[off + 3];
    }

    *samples_read = avail;
    return HAL_OK;
}

float MAX30100_ReadTemp(I2C_HandleTypeDef *hi2c)
{
    uint8_t integer, frac;
    MAX30100_WriteReg(hi2c, MAX30100_REG_TEMP_INT, 0x01);
    HAL_Delay(1);
    MAX30100_ReadReg(hi2c, MAX30100_REG_TEMP_INT, &integer);
    MAX30100_ReadReg(hi2c, MAX30100_REG_TEMP_FRAC, &frac);
    return (float)integer + ((frac >> 4) * 0.0625f);
}

// TÍNH BPM CHÍNH XÁC (l?c DC, phát hi?n AC)
uint16_t MAX30100_CalculateBPM(uint16_t *ir_buffer, uint8_t num_samples, uint16_t sample_rate_hz)
{
    if (num_samples < 50) return 0;

    uint32_t sum = 0;
    for (uint8_t i = 0; i < num_samples; i++) sum += ir_buffer[i];
    uint16_t dc = sum / num_samples;

    uint8_t peaks = 0;
    uint8_t last_peak = 0;
    uint16_t min_dist = sample_rate_hz / 3;  // 200 BPM max

    for (uint8_t i = 1; i < num_samples - 1; i++) {
        int16_t ac = ir_buffer[i] - dc;
        int16_t ac_prev = ir_buffer[i-1] - dc;
        int16_t ac_next = ir_buffer[i+1] - dc;

        if (ac > ac_prev && ac > ac_next && ac > 100 && (i - last_peak) > min_dist) {
            peaks++;
            last_peak = i;
        }
    }

    if (peaks < 2) return 0;

    float time_s = (float)num_samples / sample_rate_hz;
    float bpm = (peaks * 60.0f) / time_s;
    return (uint16_t)(bpm + 0.5f);
}

static HAL_StatusTypeDef MAX30100_WriteReg(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = {reg, val};
    return HAL_I2C_Master_Transmit(hi2c, MAX30100_I2C_ADDR, buf, 2, 100);
}

static HAL_StatusTypeDef MAX30100_ReadReg(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t *val)
{
    HAL_StatusTypeDef ret = HAL_I2C_Master_Transmit(hi2c, MAX30100_I2C_ADDR, &reg, 1, 100);
    if (ret != HAL_OK) return ret;
    return HAL_I2C_Master_Receive(hi2c, MAX30100_I2C_ADDR, val, 1, 100);
}

static HAL_StatusTypeDef MAX30100_ReadFIFO_Raw(I2C_HandleTypeDef *hi2c, uint8_t *buf, uint8_t len)
{
    uint8_t reg = MAX30100_REG_FIFO_DATA;
    HAL_StatusTypeDef ret = HAL_I2C_Master_Transmit(hi2c, MAX30100_I2C_ADDR, &reg, 1, 100);
    if (ret != HAL_OK) return ret;
    return HAL_I2C_Master_Receive(hi2c, MAX30100_I2C_ADDR, buf, len, 100);
}