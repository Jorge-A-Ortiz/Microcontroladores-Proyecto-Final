#include "lcd.h"

#include <stdbool.h>
#include <string.h>

#include "fsl_clock.h"
#include "fsl_lpi2c.h"
#include "fsl_port.h"
#include "fsl_reset.h"

enum
{
    LcdAddress = 0x27U,
    LcdBaudRate = 100000U,
    LcdPowerUpMs = 50U,
    LcdTransferTimeoutMs = 20U,
    LcdLineBytes = LcdColumns + 1U,
    LcdFrameBytes = 2U * LcdLineBytes,
    BackpackRegisterSelect = 0x01U,
    BackpackEnable = 0x04U,
    BackpackBacklight = 0x08U,
};

typedef struct
{
    uint8_t value;
    uint8_t waitMs;
    bool nibbleOnly;
} startup_step_t;

/* Recover four-bit alignment even if the LCD stayed powered across reset. */
static const startup_step_t s_startup[] = {
    {0x30U, 5U, true}, {0x30U, 1U, true}, {0x30U, 1U, true}, {0x20U, 1U, true},
    {0x28U, 0U, false}, {0x08U, 0U, false}, {0x01U, 2U, false},
    {0x06U, 0U, false}, {0x0CU, 0U, false},
};

static lpi2c_master_handle_t s_handle;
static volatile status_t s_result;
static volatile bool s_complete;
static bool s_inFlight;
static uint32_t s_transferStartMs;
static uint32_t s_waitStartMs;
static uint32_t s_waitMs;
static uint8_t s_payload[6];

static lcd_status_t s_status;
static unsigned s_startupIndex;
static unsigned s_frameIndex;
static bool s_writing;
static bool s_pending;
static bool s_paused;
static char s_requested[2][LcdColumns];
static char s_frame[2][LcdColumns];
static char s_visible[2][LcdColumns];
static uint32_t s_visibleRevision;

uint32_t Lcd_GetVisibleLines(char lines[2][LcdColumns])
{
    memcpy(lines, s_visible, sizeof(s_visible));
    return s_visibleRevision;
}

static void OnTransferComplete(LPI2C_Type *base, lpi2c_master_handle_t *handle,
                               status_t result, void *userData)
{
    (void)base;
    (void)handle;
    (void)userData;
    s_result = result;
    s_complete = true;
}

static void MarkFailed(void)
{
    DisableIRQ(LPI2C3_IRQn);
    LPI2C_MasterEnable(LPI2C3, false);
    s_inFlight = false;
    s_status = LcdFailed;
}

void Lcd_Init(uint32_t nowMs)
{
    const port_pin_config_t busPin = {
        .mux = kPORT_MuxAlt2,
        .openDrainEnable = kPORT_OpenDrainEnable,
        .inputBuffer = kPORT_InputBufferEnable,
    };
    CLOCK_EnableClock(kCLOCK_GatePORT3);
    PORT_SetPinConfig(PORT3, 27U, &busPin); /* SCL, J5-5 */
    PORT_SetPinConfig(PORT3, 28U, &busPin); /* SDA, J5-6 */

    CLOCK_AttachClk(kFRO12M_to_LPI2C3);
    CLOCK_SetClockDiv(kCLOCK_DivLPI2C3, 1U);
    RESET_ReleasePeripheralReset(kLPI2C3_RST_SHIFT_RSTn);

    lpi2c_master_config_t config;
    LPI2C_MasterGetDefaultConfig(&config);
    config.baudRate_Hz = LcdBaudRate;
    LPI2C_MasterInit(LPI2C3, &config, CLOCK_GetLpi2cClkFreq(3U));
    LPI2C_MasterTransferCreateHandle(LPI2C3, &s_handle, OnTransferComplete, NULL);

    s_waitStartMs = nowMs;
    s_waitMs = LcdPowerUpMs;
}

void Lcd_SetLines(const char *first, const char *second)
{
    const char *lines[2] = {first, second};
    for (unsigned line = 0U; line < 2U; ++line)
    {
        const char *text = lines[line];
        for (unsigned column = 0U; column < LcdColumns; ++column)
        {
            s_requested[line][column] = (*text != '\0') ? *text++ : ' ';
        }
    }
    s_pending = true;
}

void Lcd_SetPaused(bool paused)
{
    s_paused = paused;
    s_pending = true;
}

static void PackNibble(uint8_t *payload, uint8_t upperBits, uint8_t flags)
{
    /* P1 (RW) stays low. Pulse P2 (E) after setting RS and D4-D7. */
    const uint8_t value = (uint8_t)((upperBits & 0xF0U) | BackpackBacklight | flags);
    payload[0] = value;
    payload[1] = (uint8_t)(value | BackpackEnable);
    payload[2] = value;
}

static void Send(uint8_t value, bool data, bool nibbleOnly, uint32_t waitMs, uint32_t nowMs)
{
    const uint8_t flags = data ? BackpackRegisterSelect : 0U;
    PackNibble(s_payload, value, flags);
    if (!nibbleOnly)
    {
        PackNibble(&s_payload[3], (uint8_t)(value << 4U), flags);
    }

    lpi2c_master_transfer_t transfer = {
        .slaveAddress = LcdAddress,
        .direction = kLPI2C_Write,
        .data = s_payload,
        .dataSize = nibbleOnly ? 3U : sizeof(s_payload),
        .flags = kLPI2C_TransferDefaultFlag,
    };
    s_complete = false;
    s_inFlight = true;
    s_transferStartMs = nowMs;
    s_waitMs = waitMs;
    if (LPI2C_MasterTransferNonBlocking(LPI2C3, &s_handle, &transfer) != kStatus_Success)
    {
        MarkFailed();
    }
}

lcd_status_t Lcd_Poll(uint32_t nowMs)
{
    if (s_status == LcdFailed)
    {
        return s_status;
    }

    if (s_inFlight)
    {
        if (!s_complete)
        {
            if ((uint32_t)(nowMs - s_transferStartMs) >= LcdTransferTimeoutMs)
            {
                MarkFailed();
            }
            return s_status;
        }
        if (s_result != kStatus_Success)
        {
            MarkFailed();
            return s_status;
        }
        s_inFlight = false;
        s_waitStartMs = nowMs;
    }

    if ((uint32_t)(nowMs - s_waitStartMs) < s_waitMs)
    {
        return s_status;
    }
    if (s_startupIndex < sizeof(s_startup) / sizeof(s_startup[0]))
    {
        const startup_step_t *step = &s_startup[s_startupIndex++];
        Send(step->value, false, step->nibbleOnly, step->waitMs, nowMs);
        return s_status;
    }

    if (s_writing && s_frameIndex == LcdFrameBytes)
    {
        s_writing = false;
        s_status = LcdReady;
        if (s_visibleRevision == 0U || memcmp(s_visible, s_frame, sizeof(s_visible)) != 0)
        {
            memcpy(s_visible, s_frame, sizeof(s_visible));
            ++s_visibleRevision;
        }
    }
    if (!s_writing)
    {
        if (!s_pending)
        {
            return s_status;
        }
        static const char pauseLines[2][LcdColumns] = {"Sistema pausado ", "SW2 reanuda     "};
        memcpy(s_frame, s_paused ? pauseLines : s_requested, sizeof(s_frame));
        s_frameIndex = 0U;
        s_writing = true;
        s_pending = false;
    }

    const unsigned line = s_frameIndex / LcdLineBytes;
    const unsigned position = s_frameIndex % LcdLineBytes;
    ++s_frameIndex;
    if (position == 0U)
    {
        Send(line == 0U ? 0x80U : 0xC0U, false, false, 0U, nowMs);
    }
    else
    {
        Send((uint8_t)s_frame[line][position - 1U], true, false, 0U, nowMs);
    }
    return s_status;
}
