#include "buzzer.h"

#define BUZZER_TIMER_CLK_HZ  1000000U
#define BUZZER_MIN_FREQ_HZ   200U
#define BUZZER_MAX_FREQ_HZ   5000U

static TIM_HandleTypeDef *s_htim = NULL;
static uint32_t s_channel = TIM_CHANNEL_3;
static uint16_t s_current_freq_hz = 0U;

void Buzzer_Init(TIM_HandleTypeDef *htim, uint32_t channel)
{
    s_htim = htim;
    s_channel = channel;
    s_current_freq_hz = 0U;

    __HAL_TIM_SET_COMPARE(s_htim, s_channel, 0U);
    HAL_TIM_PWM_Start(s_htim, s_channel);
}

void Buzzer_SetTone(uint16_t freq_hz)
{
    uint32_t arr;
    uint32_t ccr;

    if (s_htim == NULL)
    {
        return;
    }
    if (freq_hz == 0U)
    {
        Buzzer_Off();
        return;
    }

    if (freq_hz < BUZZER_MIN_FREQ_HZ)
    {
        freq_hz = BUZZER_MIN_FREQ_HZ;
    }
    else if (freq_hz > BUZZER_MAX_FREQ_HZ)
    {
        freq_hz = BUZZER_MAX_FREQ_HZ;
    }

    arr = (BUZZER_TIMER_CLK_HZ / (uint32_t)freq_hz) - 1U;
    ccr = (arr + 1U) / 2U;

    if (freq_hz != s_current_freq_hz)
    {
        __HAL_TIM_SET_AUTORELOAD(s_htim, arr);
        /* Reset CNT so it cannot overshoot past a newly lowered ARR when ARPE is off. */
        __HAL_TIM_SET_COUNTER(s_htim, 0U);
        s_current_freq_hz = freq_hz;
    }

    __HAL_TIM_SET_COMPARE(s_htim, s_channel, ccr);
}

void Buzzer_Off(void)
{
    if (s_htim == NULL)
    {
        return;
    }

    __HAL_TIM_SET_COMPARE(s_htim, s_channel, 0U);
}
