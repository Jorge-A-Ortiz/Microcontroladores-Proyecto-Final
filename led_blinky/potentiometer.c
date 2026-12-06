#include "potentiometer.h"

#include "fsl_clock.h"
#include "fsl_lpadc.h"
#include "fsl_port.h"
#include "fsl_reset.h"

enum
{
    PotPin = 10U,
    PotChannel = 8U,
    CommandId = 1U,
    TriggerId = 0U,
    SampleIntervalMs = 20U,
    StandardResultShift = 3U,
};

static uint32_t s_lastTriggerMs;

bool Potentiometer_Init(void)
{
    CLOCK_EnableClock(kCLOCK_GatePORT1);
    const port_pin_config_t pin = {
        .mux = kPORT_MuxAlt0,
        .inputBuffer = kPORT_InputBufferDisable,
    };
    PORT_SetPinConfig(PORT1, PotPin, &pin);

    CLOCK_AttachClk(kFRO12M_to_ADC1);
    CLOCK_SetClockDiv(kCLOCK_DivADC1, 1U);
    RESET_ReleasePeripheralReset(kADC1_RST_SHIFT_RSTn);

    lpadc_config_t adc;
    LPADC_GetDefaultConfig(&adc);
    adc.referenceVoltageSource = kLPADC_ReferenceVoltageAlt1;
    LPADC_Init(ADC1, &adc);
    LPADC_PrepareAutoCalibration(ADC1);
    if (LPADC_FinishAutoCalibration(ADC1) != kStatus_Success)
    {
        return false;
    }

    lpadc_conv_command_config_t command;
    LPADC_GetDefaultConvCommandConfig(&command);
    command.channelNumber = PotChannel;
    LPADC_SetConvCommandConfig(ADC1, CommandId, &command);

    lpadc_conv_trigger_config_t trigger;
    LPADC_GetDefaultConvTriggerConfig(&trigger);
    trigger.targetCommandId = CommandId;
    LPADC_SetConvTriggerConfig(ADC1, TriggerId, &trigger);
    return true;
}

bool Potentiometer_Poll(uint32_t nowMs, uint16_t *sample)
{
    if ((uint32_t)(nowMs - s_lastTriggerMs) >= SampleIntervalMs)
    {
        s_lastTriggerMs = nowMs;
        LPADC_DoSoftwareTrigger(ADC1, 1UL << TriggerId);
    }

    lpadc_conv_result_t result;
    if (!LPADC_GetConvResult(ADC1, &result))
    {
        return false;
    }

    /* Standard single-ended conversions are aligned to bits 14:3. */
    *sample = result.convValue >> StandardResultShift;
    return true;
}
