#ifndef SERVO_H
#define SERVO_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

/**
 * @brief Initialize SG90 servo PWM (50 Hz, 1 us/tick) and center at 90 deg.
 * @param htim     Timer handle configured with 1 MHz clock and ARR = 19999 (20 ms).
 * @param channel  PWM channel (e.g., TIM_CHANNEL_3 on PB8).
 */
void Servo_Init(TIM_HandleTypeDef *htim, uint32_t channel);

/**
 * @brief Move servo to an angle between 0 and 180 degrees.
 */
void Servo_SetAngle(uint8_t angle_deg);

/**
 * @brief Non-blocking radar sweep task (20..160 deg); halts in place when paused.
 */
void Servo_SweepTask(uint32_t now_ms, uint8_t paused);

/**
 * @brief Return the current servo angle in degrees (for Live Expressions).
 */
uint8_t Servo_GetAngle(void);

/**
 * @brief Return the current sweep direction (+1 increasing, -1 decreasing).
 */
int8_t Servo_GetDir(void);

/**
 * @brief Return configured minimum and maximum sweep angles in degrees.
 */
uint8_t Servo_GetMinAngle(void);
uint8_t Servo_GetMaxAngle(void);

#endif /* SERVO_H */
