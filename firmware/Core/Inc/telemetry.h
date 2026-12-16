#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>

/**
 * @brief Initialize non-blocking USB CDC radar telemetry state.
 */
void Telemetry_Init(void);

/**
 * @brief Non-blocking telemetry & command task; call every main loop iteration.
 *        Streams "RADAR,<ms>,<angle>,<dist_mm>,<zone>,<dir>,<estop>\r\n" at ~22 Hz.
 */
void Telemetry_Task(uint32_t now_ms,
                    uint8_t angle_deg,
                    uint16_t dist_mm,
                    uint8_t zone,
                    int8_t sweep_dir,
                    uint8_t estop);

/**
 * @brief Called from usbd_cdc_if.c on CDC_SET_CONTROL_LINE_STATE (DTR tracking).
 */
void Telemetry_OnUsbControlLine(uint16_t wValue);

/**
 * @brief Called from usbd_cdc_if.c on CDC_Receive_FS() to enqueue host commands.
 */
void Telemetry_OnUsbReceive(const uint8_t *buf, uint32_t len);

/**
 * @brief Return 1 if automatic servo sweep was paused by a PC command.
 */
uint8_t Telemetry_IsSweepPaused(void);

/**
 * @brief Return 1 if the servo is in manual PC aim mode ("AIM <deg>").
 */
uint8_t Telemetry_IsManualMode(void);

/**
 * @brief Return the target angle requested in manual PC aim mode.
 */
uint8_t Telemetry_GetManualAngle(void);

#endif /* TELEMETRY_H */
