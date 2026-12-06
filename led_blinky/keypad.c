#include "keypad.h"

#include <stdbool.h>

#include "fsl_clock.h"
#include "fsl_gpio.h"
#include "fsl_port.h"
#include "fsl_reset.h"

enum
{
    KeypadSide = 4U,
    RowIntervalMs = 1U,
    DebounceMs = 30U,
};

typedef struct
{
    GPIO_Type *gpio;
    PORT_Type *port;
    uint8_t pin;
} row_pin_t;

static const row_pin_t s_rows[KeypadSide] = {
    {GPIO2, PORT2, 7U},
    {GPIO2, PORT2, 20U},
    {GPIO3, PORT3, 11U},
    {GPIO3, PORT3, 10U},
};

static const uint8_t s_columns[KeypadSide] = {9U, 8U, 7U, 6U};
static const char s_keys[KeypadSide][KeypadSide] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'},
};

static struct
{
    unsigned row;
    uint32_t lastRowMs;
    uint32_t candidateSinceMs;
    uint16_t frame;
    uint16_t candidate;
    char frameKey;
    bool waitForRelease;
} s_scan;

void Keypad_Init(void)
{
    const port_pin_config_t rowConfig = {
        .mux = kPORT_MuxAlt0,
        .openDrainEnable = kPORT_OpenDrainEnable,
    };
    const port_pin_config_t columnConfig = {
        .mux = kPORT_MuxAlt0,
        .pullSelect = kPORT_PullUp,
        .inputBuffer = kPORT_InputBufferEnable,
    };
    const gpio_pin_config_t released = {.pinDirection = kGPIO_DigitalOutput, .outputLogic = 1U};
    const gpio_pin_config_t input = {.pinDirection = kGPIO_DigitalInput};

    CLOCK_EnableClock(kCLOCK_GatePORT2);
    CLOCK_EnableClock(kCLOCK_GateGPIO2);
    CLOCK_EnableClock(kCLOCK_GatePORT3);
    CLOCK_EnableClock(kCLOCK_GateGPIO3);
    RESET_ReleasePeripheralReset(kPORT2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO2_RST_SHIFT_RSTn);

    for (unsigned i = 0U; i < KeypadSide; ++i)
    {
        const row_pin_t *row = &s_rows[i];
        GPIO_PinInit(row->gpio, row->pin, &released);
        PORT_SetPinConfig(row->port, row->pin, &rowConfig);
        PORT_SetPinConfig(PORT3, s_columns[i], &columnConfig);
        GPIO_PinInit(GPIO3, s_columns[i], &input);
    }

    /* Open drain releases all inactive rows, even when two keys join them. */
    GPIO_PinWrite(s_rows[0].gpio, s_rows[0].pin, 0U);
}

static char AcceptFrame(uint16_t sample, char key, uint32_t nowMs)
{
    if ((sample & (sample - 1U)) != 0U)
    {
        /* After an ambiguous frame, every key must be released before rearming. */
        s_scan.waitForRelease = true;
    }
    if (sample != s_scan.candidate)
    {
        s_scan.candidate = sample;
        s_scan.candidateSinceMs = nowMs;
        return '\0';
    }
    if ((uint32_t)(nowMs - s_scan.candidateSinceMs) < DebounceMs)
    {
        return '\0';
    }
    if (sample == 0U)
    {
        s_scan.waitForRelease = false;
    }
    else if (!s_scan.waitForRelease)
    {
        s_scan.waitForRelease = true;
        return key;
    }
    return '\0';
}

void Keypad_RequireRelease(uint32_t nowMs)
{
    s_scan.waitForRelease = true;
    s_scan.candidateSinceMs = nowMs;
}

char Keypad_Poll(uint32_t nowMs)
{
    if ((uint32_t)(nowMs - s_scan.lastRowMs) < RowIntervalMs)
    {
        return '\0';
    }
    s_scan.lastRowMs = nowMs;

    const unsigned rowIndex = s_scan.row;
    for (unsigned col = 0U; col < KeypadSide; ++col)
    {
        if (GPIO_PinRead(GPIO3, s_columns[col]) == 0U)
        {
            s_scan.frame |= (uint16_t)(1U << (rowIndex * KeypadSide + col));
            s_scan.frameKey = s_keys[rowIndex][col];
        }
    }

    GPIO_PinWrite(s_rows[rowIndex].gpio, s_rows[rowIndex].pin, 1U);
    s_scan.row = (rowIndex + 1U) % KeypadSide;
    GPIO_PinWrite(s_rows[s_scan.row].gpio, s_rows[s_scan.row].pin, 0U);

    if (s_scan.row == 0U)
    {
        const uint16_t sample = s_scan.frame;
        const char key = s_scan.frameKey;
        s_scan.frame = 0U;
        return AcceptFrame(sample, key, nowMs);
    }
    return '\0';
}
