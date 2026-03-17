#ifndef KALMAN_H
#define KALMAN_H

typedef struct
{
    float q; // process noise
    float r; // measurement noise
    float x; // estimated value
    float p; // estimation error
    float k; // kalman gain

} Kalman_t;

void Kalman_Init(Kalman_t *kalman, float q, float r, float initial_value);

float Kalman_Update(Kalman_t *kalman, float measurement);

#endif
