#include "vital_signs.h"

// Static function prototypes
static void preprocessData(uint32_t *buffer, uint16_t length);
static float calculateBPMFromIR(uint32_t *irBuffer, uint16_t bufferLength);
static float calculateSpO2FromBuffers(uint32_t *irBuffer, uint32_t *redBuffer, uint16_t bufferLength);
static float calculateACComponent(uint32_t *buffer, uint16_t length);
static float calculateDCComponent(uint32_t *buffer, uint16_t length);
static uint32_t calculateMean(uint32_t *buffer, uint16_t length);
static void movingAverageFilter(uint32_t *buffer, uint16_t length, uint8_t windowSize);
static void removeDCOffset(uint32_t *buffer, uint16_t length);
static float constrainFloat(float value, float minVal, float maxVal);

void VitalSigns_Init(VitalSigns_HandleTypeDef *hvs)
{
    if (hvs == NULL) return;
    
    for (uint16_t i = 0; i < BUFFER_SIZE; i++) {
        hvs->irBuffer[i] = 0;
        hvs->redBuffer[i] = 0;
    }
    
    hvs->bufferIndex = 0;
    hvs->lastBPM = 0.0f;
    hvs->lastSpO2 = 0.0f;
    hvs->isBufferReady = 0;
}

void VitalSigns_AddData(VitalSigns_HandleTypeDef *hvs, uint32_t irValue, uint32_t redValue)
{
    if (hvs == NULL) return;
    
    if (hvs->bufferIndex < BUFFER_SIZE) {
        hvs->irBuffer[hvs->bufferIndex] = irValue;
        hvs->redBuffer[hvs->bufferIndex] = redValue;
        hvs->bufferIndex++;
    }
    
    if (hvs->bufferIndex >= BUFFER_SIZE) {
        hvs->bufferIndex = BUFFER_SIZE; // Không vu?t quá gi?i h?n
        hvs->isBufferReady = 1;
    }
}

void VitalSigns_Calculate(VitalSigns_HandleTypeDef *hvs, float *bpm, float *spO2)
{
    if (hvs == NULL || bpm == NULL || spO2 == NULL) {
        return;
    }
    
    *bpm = 0.0f;
    *spO2 = 0.0f;
    
    // Ch? tính toán khi có d? d? li?u
    uint16_t actualDataSize = hvs->bufferIndex;
    if (actualDataSize < 100) { // C?n ít nh?t 100 m?u
        return;
    }
    
    // S? d?ng kích thu?c th?c t? c?a d? li?u
    float calculatedBPM = calculateBPMFromIR(hvs->irBuffer, actualDataSize);
    float calculatedSpO2 = calculateSpO2FromBuffers(hvs->irBuffer, hvs->redBuffer, actualDataSize);
    
    // Validate results
    if (calculatedBPM >= MIN_BPM && calculatedBPM <= MAX_BPM) {
        *bpm = calculatedBPM;
        hvs->lastBPM = calculatedBPM;
    } else {
        *bpm = hvs->lastBPM;
    }
    
    if (calculatedSpO2 >= 70.0f && calculatedSpO2 <= 100.0f) {
        *spO2 = calculatedSpO2;
        hvs->lastSpO2 = calculatedSpO2;
    } else {
        *spO2 = hvs->lastSpO2;
    }
}

uint8_t VitalSigns_IsDataReady(VitalSigns_HandleTypeDef *hvs)
{
    if (hvs == NULL) return 0;
    return hvs->isBufferReady || (hvs->bufferIndex >= BUFFER_SIZE / 2);
}

static void preprocessData(uint32_t *buffer, uint16_t length)
{
    if (buffer == NULL || length == 0) return;
    
    removeDCOffset(buffer, length);
    movingAverageFilter(buffer, length, 5);
}

static float calculateBPMFromIR(uint32_t *irBuffer, uint16_t bufferLength)
{
    if (irBuffer == NULL || bufferLength < 10) return 0.0f;
    
    int peaks[50];
    int peakCount = 0;
    
    // Tìm peaks v?i ki?m tra biên an toàn
    for (int i = 2; i < bufferLength - 2; i++) {
        if (i >= bufferLength) break; // An toàn
        
        if (irBuffer[i] > irBuffer[i-1] && 
            irBuffer[i] > irBuffer[i-2] &&
            irBuffer[i] > irBuffer[i+1] && 
            irBuffer[i] > irBuffer[i+2] &&
            irBuffer[i] > MIN_PEAK_HEIGHT) {
            
            if (peakCount == 0 || (i - peaks[peakCount-1]) >= MIN_PEAK_DISTANCE) {
                if (peakCount < 50) {
                    peaks[peakCount++] = i;
                }
            }
        }
    }
    
    if (peakCount < 2) {
        return 0.0f;
    }
    
    // Tính kho?ng cách trung bình gi?a các peak
    float totalInterval = 0.0f;
    for (int i = 1; i < peakCount; i++) {
        totalInterval += (float)(peaks[i] - peaks[i-1]);
    }
    float avgInterval = totalInterval / (peakCount - 1);
    
    if (avgInterval <= 0.0f) return 0.0f;
    
    float bpm = (60.0f * SAMPLE_RATE) / avgInterval;
    return constrainFloat(bpm, MIN_BPM, MAX_BPM);
}

static float calculateSpO2FromBuffers(uint32_t *irBuffer, uint32_t *redBuffer, uint16_t bufferLength)
{
    if (irBuffer == NULL || redBuffer == NULL || bufferLength < 10) return 0.0f;
    
    float irAC = calculateACComponent(irBuffer, bufferLength);
    float irDC = calculateDCComponent(irBuffer, bufferLength);
    float redAC = calculateACComponent(redBuffer, bufferLength);
    float redDC = calculateDCComponent(redBuffer, bufferLength);
    
    if (irDC < 1.0f || redDC < 1.0f || irAC < 1.0f || redAC < 1.0f) {
        return 0.0f;
    }
    
    float R = (redAC / redDC) / (irAC / irDC);
    
    // Công th?c tính SpO2 - di?u ch?nh theo c?m bi?n th?c t?
    float spO2 = 110.0f - 25.0f * R;
    
    return constrainFloat(spO2, 70.0f, 100.0f);
}

static float calculateACComponent(uint32_t *buffer, uint16_t length)
{
    if (buffer == NULL || length == 0) return 0.0f;
    
    uint32_t maxVal = buffer[0];
    uint32_t minVal = buffer[0];
    
    for (uint16_t i = 1; i < length; i++) {
        if (buffer[i] > maxVal) maxVal = buffer[i];
        if (buffer[i] < minVal) minVal = buffer[i];
    }
    
    return (float)(maxVal - minVal) / 2.0f;
}

static float calculateDCComponent(uint32_t *buffer, uint16_t length)
{
    if (buffer == NULL || length == 0) return 0.0f;
    
    uint64_t sum = 0;
    for (uint16_t i = 0; i < length; i++) {
        sum += buffer[i];
    }
    
    return (float)sum / (float)length;
}

static uint32_t calculateMean(uint32_t *buffer, uint16_t length)
{
    if (buffer == NULL || length == 0) return 0;
    
    uint64_t sum = 0;
    for (uint16_t i = 0; i < length; i++) {
        sum += buffer[i];
    }
    
    return (uint32_t)(sum / length);
}

static void movingAverageFilter(uint32_t *buffer, uint16_t length, uint8_t windowSize)
{
    if (buffer == NULL || length == 0 || windowSize == 0) return;
    
    uint32_t temp[BUFFER_SIZE];
    uint8_t halfWindow = windowSize / 2;
    
    for (uint16_t i = 0; i < length; i++) {
        uint64_t sum = 0;
        uint16_t count = 0;
        
        for (int16_t j = -halfWindow; j <= halfWindow; j++) {
            int32_t index = i + j;
            if (index >= 0 && index < (int32_t)length) {
                sum += buffer[index];
                count++;
            }
        }
        
        if (count > 0) {
            temp[i] = (uint32_t)(sum / count);
        } else {
            temp[i] = buffer[i];
        }
    }
    
    // Copy d? li?u dã l?c
    for (uint16_t i = 0; i < length; i++) {
        buffer[i] = temp[i];
    }
}

static void removeDCOffset(uint32_t *buffer, uint16_t length)
{
    if (buffer == NULL || length == 0) return;
    
    uint32_t mean = calculateMean(buffer, length);
    
    for (uint16_t i = 0; i < length; i++) {
        if (buffer[i] > mean) {
            buffer[i] -= mean;
        } else {
            buffer[i] = 0;
        }
    }
}

static float constrainFloat(float value, float minVal, float maxVal)
{
    if (value < minVal) return minVal;
    if (value > maxVal) return maxVal;
    return value;
}
