#ifndef HCSR04_H
#define HCSR04_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

/** Returned when no obstacle is detected within sensor range (~4 m). */
#define HCSR04_OUT_OF_RANGE_MM  4000U

/**
 * @brief Initialize the HC-SR04 ultrasonic driver and start TIM1 Input Capture.
 * @param htim       Pointer to timer configured at 1 MHz (1 us/tick), Both-Edges IC.
 * @param channel    Timer channel connected to ECHO (e.g., TIM_CHANNEL_1).
 * @param trig_port  GPIO port for TRIG output pin.
 * @param trig_pin   GPIO pin for TRIG output pin.
 * @param echo_port  GPIO port for ECHO input pin (read in ISR to detect edge polarity).
 * @param echo_pin   GPIO pin for ECHO input pin.
 */
void HCSR04_Init(TIM_HandleTypeDef *htim,
                 uint32_t channel,
                 GPIO_TypeDef *trig_port,
                 uint16_t trig_pin,
                 GPIO_TypeDef *echo_port,
                 uint16_t echo_pin);

/**
 * @brief Non-blocking periodic task; call every loop iteration with HAL_GetTick().
 *        Triggers a new ping every 70 ms and recovers cleanly from echo timeouts.
 */
void HCSR04_Task(uint32_t now_ms);

/**
 * @brief Forward HAL_TIM_IC_CaptureCallback() here to measure Echo pulse width.
 */
void HCSR04_CaptureCallback(TIM_HandleTypeDef *htim);

/**
 * @brief Get the latest median-filtered distance in millimeters.
 * @return Distance in mm (or HCSR04_OUT_OF_RANGE_MM when clear/out of range).
 */
uint16_t HCSR04_GetDistanceMm(void);

#endif /* HCSR04_H */
