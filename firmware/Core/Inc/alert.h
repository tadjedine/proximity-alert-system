#ifndef ALERT_H
#define ALERT_H

#include <stdint.h>

typedef enum
{
    ALERT_ZONE_SAFE = 0,
    ALERT_ZONE_CAUTION,
    ALERT_ZONE_DANGER,
    ALERT_ZONE_ESTOP
} AlertZone_t;

/**
 * @brief Initialize LEDs (all off) and reset alert state to SAFE.
 */
void Alert_Init(void);

/**
 * @brief Non-blocking alert controller; call every loop iteration.
 *        Updates LEDs and buzzer cadence using hysteresis and handles ESTOP toggle.
 */
void Alert_Task(uint32_t now_ms, uint16_t distance_mm);

/**
 * @brief Call from HAL_GPIO_EXTI_Callback() on button press (falling edge).
 *        Debounced in software (50 ms) and kept short for ISR safety.
 */
void Alert_OnButtonExti(uint16_t gpio_pin);

/**
 * @brief Return the current alert zone (useful for Live Expressions & v2 OLED/UART).
 */
AlertZone_t Alert_GetZone(void);

#endif /* ALERT_H */
