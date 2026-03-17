#ifndef VITAL_SIGNS_H
#define VITAL_SIGNS_H

#include "stm32f1xx_hal.h"
#include <math.h>
#include <string.h>

#define SAMPLE_RATE         100
#define BUFFER_SIZE         500
#define MIN_PEAK_HEIGHT     50000
#define MIN_PEAK_DISTANCE   25
#define MAX_BPM             220
#define MIN_BPM             30

typedef struct {
    uint32_t irBuffer[BUFFER_SIZE];
    uint32_t redBuffer[BUFFER_SIZE];
    uint16_t bufferIndex;
    float lastBPM;
    float lastSpO2;
    uint8_t isBufferReady;
} VitalSigns_HandleTypeDef;

// Function prototypes
void VitalSigns_Init(VitalSigns_HandleTypeDef *hvs);
void VitalSigns_AddData(VitalSigns_HandleTypeDef *hvs, uint32_t irValue, uint32_t redValue);
void VitalSigns_Calculate(VitalSigns_HandleTypeDef *hvs, float *bpm, float *spO2);
uint8_t VitalSigns_IsDataReady(VitalSigns_HandleTypeDef *hvs);

#endif
