#include "kalman.h"

void Kalman_Init(Kalman_t *kalman, float q, float r, float initial_value)
{
    kalman->q = q;
    kalman->r = r;
    kalman->x = initial_value;
    kalman->p = 1;
}

float Kalman_Update(Kalman_t *kalman, float measurement)
{
    // Predict
    kalman->p = kalman->p + kalman->q;

    // Update
    kalman->k = kalman->p / (kalman->p + kalman->r);

    kalman->x = kalman->x + kalman->k * (measurement - kalman->x);

    kalman->p = (1 - kalman->k) * kalman->p;

    return kalman->x;
}
