#include "pid.h"

void PID_Init(PID_t *pid, float kp, float ki, float kd, int16_t max, int16_t min) {
    pid->Kp = kp; pid->Ki = ki; pid->Kd = kd;
    pid->integral = 0;
    pid->prev_error = 0;
    pid->out_max = max;
    pid->out_min = min;
}

int16_t PID_Calc(PID_t *pid, float setpoint, float feedback) {
    float error = setpoint - feedback;
    pid->integral += error;
    float derivative = error - pid->prev_error;
    float output = pid->Kp * error + pid->Ki * pid->integral + pid->Kd * derivative;

    if (output > pid->out_max) output = pid->out_max;
    else if (output < pid->out_min) output = pid->out_min;

    pid->prev_error = error;
    return (int16_t)output;
}
