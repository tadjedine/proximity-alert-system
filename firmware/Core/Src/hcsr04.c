#include "hcsr04.h"

#define HCSR04_PING_INTERVAL_MS   70U
#define HCSR04_ECHO_TIMEOUT_MS    45U
#define HCSR04_TRIG_PULSE_US      12U
#define HCSR04_MIN_VALID_US       100U
#define HCSR04_MAX_VALID_US       25000U

static TIM_HandleTypeDef *s_htim = NULL;
static uint32_t s_channel = TIM_CHANNEL_1;
static HAL_TIM_ActiveChannel s_active_channel = HAL_TIM_ACTIVE_CHANNEL_1;
static GPIO_TypeDef *s_trig_port = NULL;
static uint16_t s_trig_pin = 0U;
static GPIO_TypeDef *s_echo_port = NULL;
static uint16_t s_echo_pin = 0U;

static volatile uint16_t s_rising_tick = 0U;
static volatile uint8_t s_waiting_echo = 0U;
static volatile uint8_t s_waiting_falling = 0U;
static volatile uint16_t s_latest_raw_mm = HCSR04_OUT_OF_RANGE_MM;
static volatile uint8_t s_new_sample = 0U;

static uint16_t s_hist_mm[3] = {
    HCSR04_OUT_OF_RANGE_MM,
    HCSR04_OUT_OF_RANGE_MM,
    HCSR04_OUT_OF_RANGE_MM
};
static uint8_t s_hist_idx = 0U;
static uint16_t s_filtered_mm = HCSR04_OUT_OF_RANGE_MM;
static uint32_t s_trigger_ms = 0U;
static uint32_t s_last_ping_ms = 0U;

static HAL_TIM_ActiveChannel channel_to_active(uint32_t channel)
{
    switch (channel)
    {
        case TIM_CHANNEL_1: return HAL_TIM_ACTIVE_CHANNEL_1;
        case TIM_CHANNEL_2: return HAL_TIM_ACTIVE_CHANNEL_2;
        case TIM_CHANNEL_3: return HAL_TIM_ACTIVE_CHANNEL_3;
        case TIM_CHANNEL_4: return HAL_TIM_ACTIVE_CHANNEL_4;
        default:            return HAL_TIM_ACTIVE_CHANNEL_CLEARED;
    }
}

static uint16_t median3(uint16_t a, uint16_t b, uint16_t c)
{
    if (a > b) { uint16_t t = a; a = b; b = t; }
    if (b > c) { uint16_t t = b; b = c; c = t; }
    if (a > b) { uint16_t t = a; a = b; b = t; }
    return b;
}

static void push_sample(uint16_t sample_mm)
{
    s_hist_mm[s_hist_idx] = sample_mm;
    s_hist_idx = (uint8_t)((s_hist_idx + 1U) % 3U);
    s_filtered_mm = median3(s_hist_mm[0], s_hist_mm[1], s_hist_mm[2]);
}

static void trigger_ping(uint32_t now_ms)
{
    uint16_t t0;

    s_waiting_falling = 0U;
    s_waiting_echo = 1U;
    s_trigger_ms = now_ms;

    /* TIM1 runs at 1 MHz (1 us/tick); uint16_t subtraction handles rollover. */
    t0 = (uint16_t)__HAL_TIM_GET_COUNTER(s_htim);
    HAL_GPIO_WritePin(s_trig_port, s_trig_pin, GPIO_PIN_SET);
    while ((uint16_t)(__HAL_TIM_GET_COUNTER(s_htim) - t0) < HCSR04_TRIG_PULSE_US)
    {
        /* Busy-wait 12 us only (>= 10 us required by HC-SR04 datasheet). */
    }
    HAL_GPIO_WritePin(s_trig_port, s_trig_pin, GPIO_PIN_RESET);
}

void HCSR04_Init(TIM_HandleTypeDef *htim,
                 uint32_t channel,
                 GPIO_TypeDef *trig_port,
                 uint16_t trig_pin,
                 GPIO_TypeDef *echo_port,
                 uint16_t echo_pin)
{
    s_htim = htim;
    s_channel = channel;
    s_active_channel = channel_to_active(channel);
    s_trig_port = trig_port;
    s_trig_pin = trig_pin;
    s_echo_port = echo_port;
    s_echo_pin = echo_pin;

    HAL_GPIO_WritePin(s_trig_port, s_trig_pin, GPIO_PIN_RESET);
    HAL_TIM_IC_Start_IT(s_htim, s_channel);
}

void HCSR04_Task(uint32_t now_ms)
{
    if (s_htim == NULL)
    {
        return;
    }

    if (s_new_sample)
    {
        uint16_t sample_mm = s_latest_raw_mm;
        s_new_sample = 0U;
        push_sample(sample_mm);
    }

    /* Recover if no echo pulse arrived within timeout (open air or unplugged). */
    if (s_waiting_echo && (now_ms - s_trigger_ms) >= HCSR04_ECHO_TIMEOUT_MS)
    {
        s_waiting_echo = 0U;
        s_waiting_falling = 0U;
        push_sample(HCSR04_OUT_OF_RANGE_MM);
    }

    if (!s_waiting_echo && (now_ms - s_last_ping_ms) >= HCSR04_PING_INTERVAL_MS)
    {
        s_last_ping_ms = now_ms;
        trigger_ping(now_ms);
    }
}

void HCSR04_CaptureCallback(TIM_HandleTypeDef *htim)
{
    uint16_t captured;
    GPIO_PinState level;

    if (s_htim == NULL || htim->Instance != s_htim->Instance ||
        htim->Channel != s_active_channel)
    {
        return;
    }

    captured = (uint16_t)HAL_TIM_ReadCapturedValue(htim, s_channel);
    level = HAL_GPIO_ReadPin(s_echo_port, s_echo_pin);

    if (level == GPIO_PIN_SET)
    {
        if (s_waiting_echo && !s_waiting_falling)
        {
            s_rising_tick = captured;
            s_waiting_falling = 1U;
        }
    }
    else
    {
        if (s_waiting_echo && s_waiting_falling)
        {
            uint16_t pulse_us = (uint16_t)(captured - s_rising_tick);
            s_waiting_falling = 0U;
            s_waiting_echo = 0U;

            if (pulse_us >= HCSR04_MIN_VALID_US && pulse_us <= HCSR04_MAX_VALID_US)
            {
                /* Speed of sound ~343 m/s => round-trip distance_mm = us * 343 / 2000. */
                s_latest_raw_mm = (uint16_t)(((uint32_t)pulse_us * 343U) / 2000U);
                s_new_sample = 1U;
            }
            else if (pulse_us > HCSR04_MAX_VALID_US)
            {
                s_latest_raw_mm = HCSR04_OUT_OF_RANGE_MM;
                s_new_sample = 1U;
            }
        }
    }
}

uint16_t HCSR04_GetDistanceMm(void)
{
    return s_filtered_mm;
}
