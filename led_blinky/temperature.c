#include "temperature.h"

#include "fsl_clock.h"
#include "fsl_lpi2c.h"
#include "fsl_port.h"
#include "fsl_reset.h"

enum
{
    TemperatureAddress = 0x48U,
    RegisterTemperature = 0x00U,
    ReadPeriodMs = 1000U,
    TransferTimeoutMs = 20U,
};

static lpi2c_master_handle_t s_handle;
static uint8_t s_bytes[2];
static uint32_t s_startedMs;
static bool s_pending;
static volatile bool s_done;
static volatile status_t s_result;

static void OnReadComplete(LPI2C_Type *base, lpi2c_master_handle_t *handle, status_t result, void *userData)
{
    (void)base;
    (void)handle;
    (void)userData;
    s_result = result;
    s_done = true;
}

void Temperature_Init(void)
{
    const port_pin_config_t busPin = {
        .mux = kPORT_MuxAlt2,
        .openDrainEnable = kPORT_OpenDrainEnable,
        .inputBuffer = kPORT_InputBufferEnable,
    };
    CLOCK_EnableClock(kCLOCK_GatePORT0);
    PORT_SetPinConfig(PORT0, 16U, &busPin);
    PORT_SetPinConfig(PORT0, 17U, &busPin);

    CLOCK_AttachClk(kFRO12M_to_LPI2C0);
    CLOCK_SetClockDiv(kCLOCK_DivLPI2C0, 1U);
    RESET_ReleasePeripheralReset(kLPI2C0_RST_SHIFT_RSTn);
    lpi2c_master_config_t config;
    LPI2C_MasterGetDefaultConfig(&config);
    config.baudRate_Hz = 100000U;
    LPI2C_MasterInit(LPI2C0, &config, CLOCK_GetLpi2cClkFreq(0U));
    LPI2C_MasterTransferCreateHandle(LPI2C0, &s_handle, OnReadComplete, NULL);
}

static int32_t DecodeMilliC(uint8_t msb, uint8_t lsb)
{
    /* Bits 15:4 hold a signed two's-complement count in units of 1/16 C. */
    const uint16_t bits = ((uint16_t)msb << 4U) | (lsb >> 4U);
    const int32_t raw = bits >= 0x800U ? (int32_t)bits - 4096 : (int32_t)bits;
    return (raw * 125 + (raw < 0 ? -1 : 1)) / 2;
}

temperature_event_t Temperature_Poll(uint32_t nowMs, int32_t *milliC)
{
    const uint32_t elapsed = nowMs - s_startedMs;
    if (s_pending)
    {
        if (!s_done && elapsed < TransferTimeoutMs)
        {
            return TemperaturePending;
        }

        const uint32_t irqState = DisableGlobalIRQ();
        const bool complete = s_done;
        if (!complete)
        {
            LPI2C_MasterTransferAbort(LPI2C0, &s_handle);
        }
        EnableGlobalIRQ(irqState);
        s_pending = false;

        if (!complete || s_result != kStatus_Success)
        {
            return TemperatureError;
        }
        *milliC = DecodeMilliC(s_bytes[0], s_bytes[1]);
        return TemperatureSample;
    }

    if (elapsed < ReadPeriodMs)
    {
        return TemperaturePending;
    }

    lpi2c_master_transfer_t transfer = {
        .slaveAddress = TemperatureAddress,
        .direction = kLPI2C_Read,
        .subaddress = RegisterTemperature,
        .subaddressSize = 1U,
        .data = s_bytes,
        .dataSize = sizeof(s_bytes),
        .flags = kLPI2C_TransferDefaultFlag,
    };
    s_startedMs = nowMs;
    s_done = false;
    s_pending = LPI2C_MasterTransferNonBlocking(LPI2C0, &s_handle, &transfer) == kStatus_Success;
    return s_pending ? TemperaturePending : TemperatureError;
}
