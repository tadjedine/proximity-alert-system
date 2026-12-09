#ifndef BUZZER_H
#define BUZZER_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

/**
 * @brief Initialize PWM output for a passive buzzer (starts silent).
 * @param htim     Timer handle configured with 1 MHz counter clock (PSC = 95 at 96 MHz).
 * @param channel  PWM channel (e.g., TIM_CHANNEL_3 on PB0).
 */
void Buzzer_Init(TIM_HandleTypeDef *htim, uint32_t channel);

/**
 * @brief Play a continuous square-wave tone at the given frequency (50% duty cycle).
 * @param freq_hz  Frequency in Hz (clamped to 200..5000 Hz; 0 silences buzzer).
 */
void Buzzer_SetTone(uint16_t freq_hz);

/**
 * @brief Silence the buzzer (0% duty cycle).
 */
void Buzzer_Off(void);

#endif /* BUZZER_H */
