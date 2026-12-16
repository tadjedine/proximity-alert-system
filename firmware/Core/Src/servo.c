#include "servo.h"

#define SERVO_MIN_US            600U
#define SERVO_MAX_US            2400U
#define SERVO_MAX_DEG           180U

#define SERVO_SWEEP_MIN_DEG     20U
#define SERVO_SWEEP_MAX_DEG     160U
#define SERVO_STEP_DEG          3U
#define SERVO_STEP_INTERVAL_MS  45U

static TIM_HandleTypeDef *s_htim = NULL;
static uint32_t s_channel = TIM_CHANNEL_3;
static uint8_t s_angle_deg = 90U;
static int8_t s_dir = 1;
static uint32_t s_last_step_ms = 0U;

void Servo_Init(TIM_HandleTypeDef *htim, uint32_t channel)
{
    s_htim = htim;
    s_channel = channel;
    s_angle_deg = 90U;
    s_dir = 1;
    s_last_step_ms = HAL_GetTick();

    Servo_SetAngle(s_angle_deg);
    HAL_TIM_PWM_Start(s_htim, s_channel);
}

void Servo_SetAngle(uint8_t angle_deg)
{
    uint32_t pulse_us;

    if (s_htim == NULL)
    {
        return;
    }

    if (angle_deg > SERVO_MAX_DEG)
    {
        angle_deg = SERVO_MAX_DEG;
    }

    s_angle_deg = angle_deg;
    pulse_us = SERVO_MIN_US + (((uint32_t)angle_deg * (SERVO_MAX_US - SERVO_MIN_US)) / SERVO_MAX_DEG);
    __HAL_TIM_SET_COMPARE(s_htim, s_channel, pulse_us);
}

void Servo_SweepTask(uint32_t now_ms, uint8_t paused)
{
    if (paused)
    {
        s_last_step_ms = now_ms;
        return;
    }

    if ((now_ms - s_last_step_ms) < SERVO_STEP_INTERVAL_MS)
    {
        return;
    }
    s_last_step_ms = now_ms;

    if (s_dir > 0)
    {
        if ((uint8_t)(s_angle_deg + SERVO_STEP_DEG) >= SERVO_SWEEP_MAX_DEG)
        {
            s_angle_deg = SERVO_SWEEP_MAX_DEG;
            s_dir = -1;
        }
        else
        {
            s_angle_deg = (uint8_t)(s_angle_deg + SERVO_STEP_DEG);
        }
    }
    else
    {
        if (s_angle_deg <= (uint8_t)(SERVO_SWEEP_MIN_DEG + SERVO_STEP_DEG))
        {
            s_angle_deg = SERVO_SWEEP_MIN_DEG;
            s_dir = 1;
        }
        else
        {
            s_angle_deg = (uint8_t)(s_angle_deg - SERVO_STEP_DEG);
        }
    }

    Servo_SetAngle(s_angle_deg);
}

uint8_t Servo_GetAngle(void)
{
    return s_angle_deg;
}

int8_t Servo_GetDir(void)
{
    return s_dir;
}

uint8_t Servo_GetMinAngle(void)
{
    return SERVO_SWEEP_MIN_DEG;
}

uint8_t Servo_GetMaxAngle(void)
{
    return SERVO_SWEEP_MAX_DEG;
}
