#ifndef __PID_H
#define __PID_H
#include "mymain.h"
typedef struct {
    float Kp, Ki, Kd;
    float integral;
    float prev_error;
    int16_t out_max;
    int16_t out_min;
} PID_t;

void PID_Init(PID_t *pid, float kp, float ki, float kd, int16_t max, int16_t min);
int16_t PID_Calc(PID_t *pid, float setpoint, float feedback);
#endif
