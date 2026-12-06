#include "stepper_motor.h"

#include "fsl_gpio.h"
#include "fsl_port.h"

enum
{
    Coil1 = 1U << 16U,
    Coil2 = 1U << 15U,
    Coil3 = 1U << 14U,
    Coil4 = 1U << 18U,
    CoilMask = Coil1 | Coil2 | Coil3 | Coil4,
    PhaseCount = 8U,
    StepIntervalMs = 5U,
};

static const uint32_t s_phases[PhaseCount] = {
    Coil1, Coil1 | Coil2, Coil2, Coil2 | Coil3,
    Coil3, Coil3 | Coil4, Coil4, Coil4 | Coil1,
};

static unsigned s_phase;
static uint16_t s_remaining;
static uint16_t s_position;
static uint32_t s_lastStepMs;
static bool s_active;
static bool s_forward;

uint16_t Stepper_PositionSteps(void)
{
    return s_position;
}

void Stepper_Init(void)
{
    static const uint8_t pins[] = {16U, 15U, 14U, 18U};
    const gpio_pin_config_t coil = {.pinDirection = kGPIO_DigitalOutput, .outputLogic = 0U};

    /* BOARD_InitHardware already enables PORT3 and GPIO3. */
    for (unsigned i = 0U; i < sizeof(pins) / sizeof(pins[0]); ++i)
    {
        GPIO_PinInit(GPIO3, pins[i], &coil);
        PORT_SetPinMux(PORT3, pins[i], kPORT_MuxAlt0);
    }
}

bool Stepper_Start(uint16_t steps, bool forward, uint32_t nowMs)
{
    if (s_active || steps == 0U)
    {
        return false;
    }
    s_remaining = steps;
    s_forward = forward;
    s_lastStepMs = nowMs;
    s_active = true;
    return true;
}

bool Stepper_Poll(uint32_t nowMs)
{
    if (!s_active || (uint32_t)(nowMs - s_lastStepMs) < StepIntervalMs)
    {
        return false;
    }
    s_lastStepMs = nowMs;

    if (s_remaining == 0U)
    {
        /* Give the last half-step a full interval before releasing the coils. */
        GPIO_PortClear(GPIO3, CoilMask);
        s_active = false;
        return true;
    }

    s_phase = (s_phase + (s_forward ? 1U : PhaseCount - 1U)) % PhaseCount;
    const uint32_t outputs = s_phases[s_phase];
    GPIO_PortClear(GPIO3, CoilMask & ~outputs);
    GPIO_PortSet(GPIO3, outputs);
    if (s_forward)
    {
        ++s_position;
    }
    else if (s_position != 0U)
    {
        --s_position;
    }
    --s_remaining;
    return false;
}
