#include "telemetry.h"
#include "servo.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"
#include "usbd_cdc.h"
#include <string.h>

#define TELEMETRY_INTERVAL_MS   45U
#define TELEMETRY_RX_BUF_SIZE   64U
#define TELEMETRY_TX_BUF_SIZE   96U
#define TELEMETRY_CMD_MAX_LEN   32U

extern USBD_HandleTypeDef hUsbDeviceFS;

static volatile uint8_t  s_dtr_active = 0U;
static volatile uint8_t  s_rx_seen = 0U;
static volatile uint8_t  s_rx_buf[TELEMETRY_RX_BUF_SIZE];
static volatile uint16_t s_rx_head = 0U;
static volatile uint16_t s_rx_tail = 0U;

static uint8_t  s_tx_buf[TELEMETRY_TX_BUF_SIZE];
static char     s_cmd_buf[TELEMETRY_CMD_MAX_LEN];
static uint8_t  s_cmd_len = 0U;

static uint32_t s_last_tx_ms = 0U;
static uint8_t  s_pc_paused = 0U;
static uint8_t  s_manual_mode = 0U;
static uint8_t  s_manual_angle = 90U;
static uint8_t  s_pending_pong = 0U;
static uint8_t  s_force_tx = 0U;

static uint16_t append_str(uint8_t *dst, uint16_t pos, uint16_t cap, const char *s)
{
    while (*s != '\0' && pos < cap)
    {
        dst[pos++] = (uint8_t)(*s++);
    }
    return pos;
}

static uint16_t append_u32(uint8_t *dst, uint16_t pos, uint16_t cap, uint32_t val)
{
    char rev[10];
    uint8_t n = 0U;

    if (val == 0U)
    {
        if (pos < cap)
        {
            dst[pos++] = (uint8_t)'0';
        }
        return pos;
    }

    while (val > 0U && n < sizeof(rev))
    {
        rev[n++] = (char)('0' + (val % 10U));
        val /= 10U;
    }

    while (n > 0U && pos < cap)
    {
        dst[pos++] = (uint8_t)rev[--n];
    }
    return pos;
}

static uint16_t append_i32(uint8_t *dst, uint16_t pos, uint16_t cap, int32_t val)
{
    if (val < 0)
    {
        if (pos < cap)
        {
            dst[pos++] = (uint8_t)'-';
        }
        return append_u32(dst, pos, cap, (uint32_t)(-val));
    }
    return append_u32(dst, pos, cap, (uint32_t)val);
}

static void to_upper_ascii(char *s)
{
    while (*s != '\0')
    {
        if (*s >= 'a' && *s <= 'z')
        {
            *s = (char)(*s - ('a' - 'A'));
        }
        s++;
    }
}

static void handle_command(char *cmd)
{
    to_upper_ascii(cmd);

    if (strcmp(cmd, "PAUSE") == 0)
    {
        s_pc_paused = 1U;
        s_force_tx = 1U;
    }
    else if (strcmp(cmd, "RESUME") == 0 || strcmp(cmd, "AUTO") == 0)
    {
        s_pc_paused = 0U;
        s_manual_mode = 0U;
        s_force_tx = 1U;
    }
    else if (strcmp(cmd, "PING") == 0)
    {
        s_pending_pong = 1U;
    }
    else if (strcmp(cmd, "STATUS") == 0)
    {
        s_force_tx = 1U;
    }
    else if (strncmp(cmd, "AIM ", 4) == 0)
    {
        const char *p = cmd + 4;
        uint32_t deg = 0U;
        uint8_t has_digit = 0U;

        while (*p == ' ')
        {
            p++;
        }
        while (*p >= '0' && *p <= '9')
        {
            has_digit = 1U;
            deg = (deg * 10U) + (uint32_t)(*p - '0');
            if (deg > 180U)
            {
                deg = 180U;
                break;
            }
            p++;
        }

        if (has_digit)
        {
            uint8_t min_deg = Servo_GetMinAngle();
            uint8_t max_deg = Servo_GetMaxAngle();
            if (deg < min_deg) deg = min_deg;
            if (deg > max_deg) deg = max_deg;
            s_manual_angle = (uint8_t)deg;
            s_manual_mode = 1U;
            s_force_tx = 1U;
        }
    }
}

static void process_rx_bytes(void)
{
    while (s_rx_tail != s_rx_head)
    {
        uint8_t c = s_rx_buf[s_rx_tail];
        s_rx_tail = (uint16_t)((s_rx_tail + 1U) % TELEMETRY_RX_BUF_SIZE);

        if (c == '\r' || c == '\n')
        {
            if (s_cmd_len > 0U)
            {
                s_cmd_buf[s_cmd_len] = '\0';
                handle_command(s_cmd_buf);
                s_cmd_len = 0U;
            }
        }
        else if (c >= 32U && c < 127U)
        {
            if (s_cmd_len < (TELEMETRY_CMD_MAX_LEN - 1U))
            {
                s_cmd_buf[s_cmd_len++] = (char)c;
            }
            else
            {
                /* Overflow guard: drop oversized command until next newline. */
                s_cmd_len = 0U;
            }
        }
    }
}

void Telemetry_Init(void)
{
    s_dtr_active = 0U;
    s_rx_seen = 0U;
    s_rx_head = 0U;
    s_rx_tail = 0U;
    s_cmd_len = 0U;
    s_last_tx_ms = 0U;
    s_pc_paused = 0U;
    s_manual_mode = 0U;
    s_manual_angle = 90U;
    s_pending_pong = 0U;
    s_force_tx = 0U;
}

void Telemetry_OnUsbControlLine(uint16_t wValue)
{
    s_dtr_active = (uint8_t)(wValue & 0x0001U);
    if (s_dtr_active)
    {
        s_force_tx = 1U;
    }
    else
    {
        s_rx_seen = 0U;
    }
}

void Telemetry_OnUsbReceive(const uint8_t *buf, uint32_t len)
{
    s_rx_seen = 1U;
    for (uint32_t i = 0U; i < len; i++)
    {
        uint16_t next = (uint16_t)((s_rx_head + 1U) % TELEMETRY_RX_BUF_SIZE);
        if (next != s_rx_tail)
        {
            s_rx_buf[s_rx_head] = buf[i];
            s_rx_head = next;
        }
    }
}

void Telemetry_Task(uint32_t now_ms,
                    uint8_t angle_deg,
                    uint16_t dist_mm,
                    uint8_t zone,
                    int8_t sweep_dir,
                    uint8_t estop)
{
    USBD_CDC_HandleTypeDef *hcdc;
    uint16_t len;

    process_rx_bytes();

    if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED || hUsbDeviceFS.pClassData == NULL)
    {
        s_dtr_active = 0U;
        s_rx_seen = 0U;
        return;
    }

    if (!s_dtr_active && !s_rx_seen)
    {
        return;
    }

    hcdc = (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData;
    if (hcdc->TxState != 0U)
    {
        return;
    }

    if (s_pending_pong)
    {
        len = append_str(s_tx_buf, 0U, TELEMETRY_TX_BUF_SIZE, "PONG,RADAR_V1\r\n");
        if (CDC_Transmit_FS(s_tx_buf, len) == USBD_OK)
        {
            s_pending_pong = 0U;
        }
        return;
    }

    if (!s_force_tx && (now_ms - s_last_tx_ms) < TELEMETRY_INTERVAL_MS)
    {
        return;
    }

    len = 0U;
    len = append_str(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, "RADAR,");
    len = append_u32(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, now_ms);
    len = append_str(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, ",");
    len = append_u32(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, (uint32_t)angle_deg);
    len = append_str(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, ",");
    len = append_u32(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, (uint32_t)dist_mm);
    len = append_str(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, ",");
    len = append_u32(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, (uint32_t)zone);
    len = append_str(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, ",");
    len = append_i32(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, (int32_t)sweep_dir);
    len = append_str(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, ",");
    len = append_u32(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, (uint32_t)estop);
    len = append_str(s_tx_buf, len, TELEMETRY_TX_BUF_SIZE, "\r\n");

    if (CDC_Transmit_FS(s_tx_buf, len) == USBD_OK)
    {
        s_last_tx_ms = now_ms;
        s_force_tx = 0U;
    }
}

uint8_t Telemetry_IsSweepPaused(void)
{
    return s_pc_paused;
}

uint8_t Telemetry_IsManualMode(void)
{
    return s_manual_mode;
}

uint8_t Telemetry_GetManualAngle(void)
{
    return s_manual_angle;
}
