#include "ultrasonic.h"

#include "fsl_clock.h"
#include "fsl_ctimer.h"
#include "fsl_gpio.h"
#include "fsl_inputmux.h"
#include "fsl_port.h"
#include "fsl_reset.h"

enum
{
    TriggerPin = 17U,
    EchoPin = 6U,
    CounterHz = 1000000U,
    TriggerUs = 12U,
    EchoTimeoutUs = 30000U,
    MeasurementIntervalMs = 80U,
};

static uint32_t s_lastStartMs;
static bool s_waiting;
static volatile uint32_t s_riseUs;
static volatile uint32_t s_resultUs;
static volatile bool s_ready;

static void StopMeasurement(uint32_t widthUs)
{
    CTIMER_StopTimer(CTIMER1);
    CTIMER_EnableRisingEdgeCapture(CTIMER1, kCTIMER_Capture_0, false);
    CTIMER_EnableFallingEdgeCapture(CTIMER1, kCTIMER_Capture_1, false);
    GPIO_PinWrite(GPIO3, TriggerPin, 0U);
    s_resultUs = widthUs;
    s_ready = true;
}

static void OnTimerEvent(uint32_t flags)
{
    if ((flags & kCTIMER_Match0Flag) != 0U)
    {
        GPIO_PinWrite(GPIO3, TriggerPin, 0U);
    }

    if ((flags & kCTIMER_Capture0Flag) != 0U && s_riseUs == 0U)
    {
        const uint32_t riseUs = CTIMER_GetCaptureValue(CTIMER1, kCTIMER_Capture_0);
        if (riseUs >= TriggerUs && riseUs < EchoTimeoutUs)
        {
            s_riseUs = riseUs;
        }
    }

    if ((flags & kCTIMER_Capture1Flag) != 0U && s_riseUs != 0U)
    {
        const uint32_t fallUs = CTIMER_GetCaptureValue(CTIMER1, kCTIMER_Capture_1);
        if (fallUs > s_riseUs && fallUs < EchoTimeoutUs)
        {
            StopMeasurement(fallUs - s_riseUs);
            return;
        }
    }

    if ((flags & kCTIMER_Match1Flag) != 0U)
    {
        StopMeasurement(0U);
    }
}

void Ultrasonic_Init(void)
{
    const gpio_pin_config_t trigger = {.pinDirection = kGPIO_DigitalOutput, .outputLogic = 0U};
    const port_pin_config_t echo = {.mux = kPORT_MuxAlt4, .inputBuffer = kPORT_InputBufferEnable};
    CLOCK_EnableClock(kCLOCK_GatePORT1);
    CLOCK_EnableClock(kCLOCK_GatePORT3);
    CLOCK_EnableClock(kCLOCK_GateGPIO3);
    GPIO_PinInit(GPIO3, TriggerPin, &trigger);
    PORT_SetPinMux(PORT3, TriggerPin, kPORT_MuxAlt0);
    PORT_SetPinConfig(PORT1, EchoPin, &echo);

    CLOCK_EnableClock(kCLOCK_GateINPUTMUX0);
    RESET_ReleasePeripheralReset(kINPUTMUX0_RST_SHIFT_RSTn);
    /* The same external signal timestamps each edge in a different register. */
    INPUTMUX_AttachSignal(INPUTMUX0, kINPUTMUX_INDEX_CTIMER1CAPTSEL0, kINPUTMUX_CtimerInp6ToTimer1Captsel);
    INPUTMUX_AttachSignal(INPUTMUX0, kINPUTMUX_INDEX_CTIMER1CAPTSEL1, kINPUTMUX_CtimerInp6ToTimer1Captsel);

    CLOCK_AttachClk(kFRO12M_to_CTIMER1);
    CLOCK_SetClockDiv(kCLOCK_DivCTIMER1, 1U);
    ctimer_config_t timer;
    CTIMER_GetDefaultConfig(&timer);
    timer.prescale = CLOCK_GetCTimerClkFreq(1U) / CounterHz - 1U;
    CTIMER_Init(CTIMER1, &timer);

    const ctimer_match_config_t triggerEnd = {.matchValue = TriggerUs, .enableInterrupt = true};
    const ctimer_match_config_t timeout = {
        .matchValue = EchoTimeoutUs,
        .enableCounterStop = true,
        .enableInterrupt = true,
    };
    CTIMER_SetupMatch(CTIMER1, kCTIMER_Match_0, &triggerEnd);
    CTIMER_SetupMatch(CTIMER1, kCTIMER_Match_1, &timeout);
    static ctimer_callback_t callback[] = {OnTimerEvent};
    CTIMER_RegisterCallBack(CTIMER1, callback, kCTIMER_SingleCallback);
    EnableIRQ(CTIMER1_IRQn);
}

bool Ultrasonic_Poll(uint32_t nowMs, uint32_t *widthUs)
{
    if (s_waiting)
    {
        if (!s_ready)
        {
            return false;
        }
        *widthUs = s_resultUs;
        s_waiting = false;
        return true;
    }
    if ((uint32_t)(nowMs - s_lastStartMs) < MeasurementIntervalMs)
    {
        return false;
    }

    s_lastStartMs = nowMs;
    s_waiting = true;
    s_ready = false;
    s_riseUs = 0U;
    CTIMER_Reset(CTIMER1);
    CTIMER_ClearStatusFlags(CTIMER1, kCTIMER_Match0Flag | kCTIMER_Match1Flag |
                                       kCTIMER_Capture0Flag | kCTIMER_Capture1Flag);
    CTIMER_SetupCapture(CTIMER1, kCTIMER_Capture_0, kCTIMER_Capture_RiseEdge, true);
    CTIMER_SetupCapture(CTIMER1, kCTIMER_Capture_1, kCTIMER_Capture_FallEdge, true);
    GPIO_PinWrite(GPIO3, TriggerPin, 1U);
    CTIMER_StartTimer(CTIMER1);
    return false;
}

uint32_t Ultrasonic_DistanceMm(uint32_t widthUs)
{
    /* Round the round-trip time at a nominal 343 m/s to the nearest mm. */
    return (widthUs * 343U + 1000U) / 2000U;
}
