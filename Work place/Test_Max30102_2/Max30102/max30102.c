#include "max30102.h"

static void preprocessData(uint32_t *buffer, uint16_t length);
static float calculateBPMFromIR(uint32_t *irBuffer);
static float calculateSpO2FromBuffers(uint32_t *irBuffer, uint32_t *redBuffer);
static float calculateAC(uint32_t *buffer, uint16_t length);
static float calculateDC(uint32_t *buffer, uint16_t length);
static uint32_t calculateMean(uint32_t *buffer, uint16_t length);
static void movingAverageFilter(uint32_t *buffer, uint16_t length, uint8_t windowSize);
static float constrainFloat(float value, float minVal, float maxVal);

uint8_t MAX30102_Init(MAX30102_HandleTypeDef *hmax, I2C_HandleTypeDef *hi2c)
{
    hmax->hi2c = hi2c;
    hmax->bufferIndex = 0;
    hmax->ready = 0;
    hmax->lastBPM = 0.0;
    hmax->lastSpO2 = 0.0;
    
    memset(hmax->irBuffer, 0, sizeof(hmax->irBuffer));
    memset(hmax->redBuffer, 0, sizeof(hmax->redBuffer));
    
    // Reset all registers
    if (MAX30102_WriteRegister(hmax, MAX30102_REG_MODE_CONFIG, 0x40) != HAL_OK)
        return HAL_ERROR;
    
    HAL_Delay(10);
    
    // Set FIFO almost full value (17 samples)
    if (MAX30102_WriteRegister(hmax, MAX30102_REG_FIFO_WR_PTR, 0x4F) != HAL_OK)
        return HAL_ERROR;
    
    // Enable A_FULL interrupt
    if (MAX30102_WriteRegister(hmax, MAX30102_REG_INT_ENABLE, 0x80) != HAL_OK)
        return HAL_ERROR;
    
    // Set mode to SpO2 mode (IR + RED)
    if (MAX30102_WriteRegister(hmax, MAX30102_REG_MODE_CONFIG, 0x03) != HAL_OK)
        return HAL_ERROR;
    
    // Set SpO2 configuration (100 samples/sec, 16-bit resolution)
    if (MAX30102_WriteRegister(hmax, MAX30102_REG_SPO2_CONFIG, 0x27) != HAL_OK)
        return HAL_ERROR;
    
    // Set LED pulse amplitude (IR = 0x24, RED = 0x24)
    if (MAX30102_WriteRegister(hmax, MAX30102_REG_LED_CONFIG, 0x24) != HAL_OK)
        return HAL_ERROR;
    if (MAX30102_WriteRegister(hmax, MAX30102_REG_LED_CONFIG + 1, 0x24) != HAL_OK)
        return HAL_ERROR;
    
    hmax->ready = 1;
    return HAL_OK;
}

uint8_t MAX30102_ReadFIFO(MAX30102_HandleTypeDef *hmax)
{
    uint8_t data[6];
    uint32_t uncompensated_red, uncompensated_ir;
    
    // Read 6 bytes from FIFO (3 bytes for red, 3 bytes for IR)
    if (HAL_I2C_Mem_Read(hmax->hi2c, MAX30102_I2C_ADDRESS, 
                         MAX30102_REG_FIFO_DATA, I2C_MEMADD_SIZE_8BIT, 
                         data, 6, 100) != HAL_OK) {
        return HAL_ERROR;
    }
    
    // Combine bytes to form 18-bit values (shift left by 2 to get 20-bit)
    uncompensated_red = ((data[0] << 16) | (data[1] << 8) | data[2]) & 0x03FFFF;
    uncompensated_ir = ((data[3] << 16) | (data[4] << 8) | data[5]) & 0x03FFFF;
    
    // Store in buffers
    hmax->redBuffer[hmax->bufferIndex] = uncompensated_red;
    hmax->irBuffer[hmax->bufferIndex] = uncompensated_ir;
    
    hmax->bufferIndex = (hmax->bufferIndex + 1) % BUFFER_SIZE;
    
    return HAL_OK;
}

void MAX30102_CalculateVitals(MAX30102_HandleTypeDef *hmax, float *bpm, float *spO2)
{
    if (hmax->bufferIndex < BUFFER_SIZE / 2) {
        *bpm = 0.0;
        *spO2 = 0.0;
        return;
    }
    
    // Create local copies for processing
    uint32_t irTemp[BUFFER_SIZE];
    uint32_t redTemp[BUFFER_SIZE];
    
    memcpy(irTemp, hmax->irBuffer, sizeof(hmax->irBuffer));
    memcpy(redTemp, hmax->redBuffer, sizeof(hmax->redBuffer));
    
    // Preprocess IR data for BPM calculation
    preprocessData(irTemp, BUFFER_SIZE);
    
    // Calculate BPM
    *bpm = calculateBPMFromIR(irTemp);
    
    // Calculate SpO2
    *spO2 = calculateSpO2FromBuffers(hmax->irBuffer, hmax->redBuffer);
    
    hmax->lastBPM = *bpm;
    hmax->lastSpO2 = *spO2;
}

static void preprocessData(uint32_t *buffer, uint16_t length)
{
    // Remove DC offset
    uint32_t mean = calculateMean(buffer, length);
    for (uint16_t i = 0; i < length; i++) {
        if (buffer[i] > mean) {
            buffer[i] -= mean;
        } else {
            buffer[i] = 0;
        }
    }
    
    // Apply moving average filter
    movingAverageFilter(buffer, length, 5);
}

static float calculateBPMFromIR(uint32_t *irBuffer)
{
    int peaks[50];
    int peakCount = 0;
    
    // Find peaks in IR signal
    for (int i = 2; i < BUFFER_SIZE - 2; i++) {
        if (irBuffer[i] > irBuffer[i-1] && 
            irBuffer[i] > irBuffer[i-2] &&
            irBuffer[i] > irBuffer[i+1] && 
            irBuffer[i] > irBuffer[i+2] &&
            irBuffer[i] > MIN_PEAK_HEIGHT) {
            
            // Check minimum distance between peaks
            if (peakCount == 0 || (i - peaks[peakCount-1]) >= MIN_PEAK_DISTANCE) {
                if (peakCount < 50) {
                    peaks[peakCount++] = i;
                }
            }
        }
    }
    
    if (peakCount < 2) {
        return 0.0;
    }
    
    // Calculate average interval between peaks
    float totalInterval = 0;
    for (int i = 1; i < peakCount; i++) {
        totalInterval += (peaks[i] - peaks[i-1]);
    }
    float avgInterval = totalInterval / (peakCount - 1);
    
    return (60.0f * SAMPLE_RATE) / avgInterval;
}

static float calculateSpO2FromBuffers(uint32_t *irBuffer, uint32_t *redBuffer)
{
    float irAC = calculateAC(irBuffer, BUFFER_SIZE);
    float irDC = calculateDC(irBuffer, BUFFER_SIZE);
    float redAC = calculateAC(redBuffer, BUFFER_SIZE);
    float redDC = calculateDC(redBuffer, BUFFER_SIZE);
    
    if (irDC == 0 || redDC == 0) {
        return 0.0;
    }
    
    float R = (redAC / redDC) / (irAC / irDC);
    
    // Calibration formula (needs adjustment based on actual device)
    float spO2 = 104.0f - 17.0f * R;
    
    return constrainFloat(spO2, 70.0f, 100.0f);
}

static float calculateAC(uint32_t *buffer, uint16_t length)
{
    uint32_t maxVal = buffer[0];
    uint32_t minVal = buffer[0];
    
    for (uint16_t i = 1; i < length; i++) {
        if (buffer[i] > maxVal) maxVal = buffer[i];
        if (buffer[i] < minVal) minVal = buffer[i];
    }
    
    return (float)(maxVal - minVal) / 2.0f;
}

static float calculateDC(uint32_t *buffer, uint16_t length)
{
    uint64_t sum = 0;
    for (uint16_t i = 0; i < length; i++) {
        sum += buffer[i];
    }
    return (float)sum / length;
}

static uint32_t calculateMean(uint32_t *buffer, uint16_t length)
{
    uint64_t sum = 0;
    for (uint16_t i = 0; i < length; i++) {
        sum += buffer[i];
    }
    return (uint32_t)(sum / length);
}

static void movingAverageFilter(uint32_t *buffer, uint16_t length, uint8_t windowSize)
{
    uint32_t temp[BUFFER_SIZE];
    
    for (uint16_t i = 0; i < length; i++) {
        uint64_t sum = 0;
        uint8_t count = 0;
        
        for (int8_t j = -windowSize/2; j <= windowSize/2; j++) {
            int index = i + j;
            if (index >= 0 && index < length) {
                sum += buffer[index];
                count++;
            }
        }
        
        temp[i] = (uint32_t)(sum / count);
    }
    
    // Copy result back to buffer
    for (uint16_t i = 0; i < length; i++) {
        buffer[i] = temp[i];
    }
}

static float constrainFloat(float value, float minVal, float maxVal)
{
    if (value < minVal) return minVal;
    if (value > maxVal) return maxVal;
    return value;
}

uint8_t MAX30102_WriteRegister(MAX30102_HandleTypeDef *hmax, uint8_t reg, uint8_t value)
{
    uint8_t data[2] = {reg, value};
    return HAL_I2C_Master_Transmit(hmax->hi2c, MAX30102_I2C_ADDRESS, data, 2, 100);
}

uint8_t MAX30102_ReadRegister(MAX30102_HandleTypeDef *hmax, uint8_t reg, uint8_t *value)
{
    if (HAL_I2C_Master_Transmit(hmax->hi2c, MAX30102_I2C_ADDRESS, &reg, 1, 100) != HAL_OK) {
        return HAL_ERROR;
    }
    return HAL_I2C_Master_Receive(hmax->hi2c, MAX30102_I2C_ADDRESS, value, 1, 100);
}
