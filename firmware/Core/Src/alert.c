#include "alert.h"
#include "main.h"
#include "buzzer.h"

#define ALERT_CAUTION_ENTER_MM   500U
#define ALERT_CAUTION_EXIT_MM    520U
#define ALERT_DANGER_ENTER_MM    200U
#define ALERT_DANGER_EXIT_MM     220U
#define ALERT_CRITICAL_MM        100U

#define ALERT_ESTOP_DEBOUNCE_MS  50U
#define ALERT_ESTOP_BLINK_MS     200U

#define ALERT_CAUTION_FREQ_HZ    1200U
#define ALERT_DANGER_FREQ_HZ     2400U

static AlertZone_t s_zone = ALERT_ZONE_SAFE;
static uint8_t s_estop_active = 0U;
static volatile uint8_t s_estop_irq_event = 0U;

static uint32_t s_beep_cycle_ms = 0U;
static uint32_t s_blink_ms = 0U;
static GPIO_PinState s_estop_led_state = GPIO_PIN_RESET;

static void set_leds(GPIO_PinState green, GPIO_PinState yellow, GPIO_PinState red)
{
    HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, green);
    HAL_GPIO_WritePin(LED_YELLOW_GPIO_Port, LED_YELLOW_Pin, yellow);
    HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, red);
}

static void update_beep_pattern(uint32_t now_ms,
                                uint16_t freq_hz,
                                uint32_t on_ms,
                                uint32_t period_ms)
{
    uint32_t elapsed = now_ms - s_beep_cycle_ms;

    if (elapsed >= period_ms)
    {
        s_beep_cycle_ms = now_ms;
        elapsed = 0U;
    }

    if (elapsed < on_ms)
    {
        Buzzer_SetTone(freq_hz);
    }
    else
    {
        Buzzer_Off();
    }
}

static AlertZone_t evaluate_zone_with_hysteresis(AlertZone_t current, uint16_t dist_mm)
{
    switch (current)
    {
        case ALERT_ZONE_SAFE:
            if (dist_mm < ALERT_DANGER_ENTER_MM)  return ALERT_ZONE_DANGER;
            if (dist_mm < ALERT_CAUTION_ENTER_MM) return ALERT_ZONE_CAUTION;
            return ALERT_ZONE_SAFE;

        case ALERT_ZONE_CAUTION:
            if (dist_mm < ALERT_DANGER_ENTER_MM)  return ALERT_ZONE_DANGER;
            if (dist_mm >= ALERT_CAUTION_EXIT_MM) return ALERT_ZONE_SAFE;
            return ALERT_ZONE_CAUTION;

        case ALERT_ZONE_DANGER:
            if (dist_mm >= ALERT_CAUTION_EXIT_MM) return ALERT_ZONE_SAFE;
            if (dist_mm >= ALERT_DANGER_EXIT_MM)  return ALERT_ZONE_CAUTION;
            return ALERT_ZONE_DANGER;

        default:
            return ALERT_ZONE_SAFE;
    }
}

void Alert_Init(void)
{
    s_zone = ALERT_ZONE_SAFE;
    s_estop_active = 0U;
    s_estop_irq_event = 0U;
    s_beep_cycle_ms = 0U;
    s_blink_ms = 0U;
    s_estop_led_state = GPIO_PIN_RESET;

    set_leds(GPIO_PIN_RESET, GPIO_PIN_RESET, GPIO_PIN_RESET);
    Buzzer_Off();
}

void Alert_OnButtonExti(uint16_t gpio_pin)
{
    static uint32_t s_last_press_ms = 0U;
    uint32_t now = HAL_GetTick();

    if (gpio_pin == BTN_ESTOP_Pin && (now - s_last_press_ms) >= ALERT_ESTOP_DEBOUNCE_MS)
    {
        s_last_press_ms = now;
        s_estop_irq_event = 1U;
    }
}

void Alert_Task(uint32_t now_ms, uint16_t distance_mm)
{
    if (s_estop_irq_event)
    {
        s_estop_irq_event = 0U;
        s_estop_active = (uint8_t)(!s_estop_active);

        if (s_estop_active)
        {
            s_zone = ALERT_ZONE_ESTOP;
            s_blink_ms = now_ms;
            s_estop_led_state = GPIO_PIN_SET;
            Buzzer_Off();
            set_leds(GPIO_PIN_RESET, GPIO_PIN_RESET, s_estop_led_state);
            return;
        }
        else
        {
            s_zone = ALERT_ZONE_SAFE;
            s_beep_cycle_ms = now_ms;
            Buzzer_Off();
        }
    }

    if (s_estop_active)
    {
        Buzzer_Off();
        if ((now_ms - s_blink_ms) >= ALERT_ESTOP_BLINK_MS)
        {
            s_blink_ms = now_ms;
            s_estop_led_state = (s_estop_led_state == GPIO_PIN_SET)
                                ? GPIO_PIN_RESET
                                : GPIO_PIN_SET;
        }
        set_leds(GPIO_PIN_RESET, GPIO_PIN_RESET, s_estop_led_state);
        return;
    }

    AlertZone_t next_zone = evaluate_zone_with_hysteresis(s_zone, distance_mm);
    if (next_zone != s_zone)
    {
        s_zone = next_zone;
        s_beep_cycle_ms = now_ms;
    }

    switch (s_zone)
    {
        case ALERT_ZONE_SAFE:
            set_leds(GPIO_PIN_SET, GPIO_PIN_RESET, GPIO_PIN_RESET);
            Buzzer_Off();
            break;

        case ALERT_ZONE_CAUTION:
        {
            uint16_t clamped = distance_mm;
            uint32_t period_ms;

            if (clamped < ALERT_DANGER_ENTER_MM)  clamped = ALERT_DANGER_ENTER_MM;
            if (clamped > ALERT_CAUTION_ENTER_MM) clamped = ALERT_CAUTION_ENTER_MM;

            /* Scale beep cadence from 220 ms (at 20 cm) up to 600 ms (at 50 cm). */
            period_ms = 220U + (((uint32_t)(clamped - ALERT_DANGER_ENTER_MM) * 380U) /
                                (ALERT_CAUTION_ENTER_MM - ALERT_DANGER_ENTER_MM));
            set_leds(GPIO_PIN_RESET, GPIO_PIN_SET, GPIO_PIN_RESET);
            update_beep_pattern(now_ms, ALERT_CAUTION_FREQ_HZ, 80U, period_ms);
            break;
        }

        case ALERT_ZONE_DANGER:
            set_leds(GPIO_PIN_RESET, GPIO_PIN_RESET, GPIO_PIN_SET);
            if (distance_mm < ALERT_CRITICAL_MM)
            {
                /* Critical proximity (< 10 cm): continuous alarm tone. */
                Buzzer_SetTone(ALERT_DANGER_FREQ_HZ);
            }
            else
            {
                update_beep_pattern(now_ms, ALERT_DANGER_FREQ_HZ, 70U, 140U);
            }
            break;

        case ALERT_ZONE_ESTOP:
        default:
            Buzzer_Off();
            break;
    }
}

AlertZone_t Alert_GetZone(void)
{
    return s_zone;
}
