/*
 * Copyright 2019 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "access_lockout.h"
#include "access_profiles.h"
#include "app.h"
#include "board.h"
#include "code_entry.h"
#include "fsl_clock.h"
#include "fsl_ctimer.h"
#include "fsl_dac.h"
#include "fsl_gpio.h"
#include "fsl_lpuart.h"
#include "fsl_port.h"
#include "fsl_pwm.h"
#include "fsl_reset.h"
#include "keypad.h"
#include "lcd.h"
#include "potentiometer.h"
#include "presence.h"
#include "threshold_filter.h"
#include "temperature.h"
#include "stepper_motor.h"
#include "ultrasonic.h"

enum
{
    TimerCounterHz = 1000000U,
    TickHz = 1000U,
    ButtonDebounceMs = 30U,
    ReportIntervalMs = 1000U,
    FallbackTemperatureMilliC = 20000,
    AccessMessageMs = 3000U,
    MotorQuarterTurnSteps = 1024U,
    CloseDelayMs = 3000U,
    GreenPwmHz = 1000U,
    GreenMinimumDuty = 25U,
    GreenFullDuty = 100U,
    DistanceDacPin = 2U,
    DistanceDacFullScaleMm = 500U,
    DistanceDacMaxCode = 4095U,
    DistanceDacAnalogEnable = 1U << 4U,
};

typedef enum
{
    AccessMessageNone,
    AccessMessageApproved,
    AccessMessageInvalid,
    AccessMessageFull,
} access_message_t;

typedef enum
{
    BarrierReference,
    BarrierWaiting,
    BarrierCode,
    BarrierOpening,
    BarrierOpen,
    BarrierClosing,
} barrier_state_t;

static volatile uint32_t s_timeMs;
static volatile uint32_t s_buttonEdges;

enum { ConsoleRxCapacity = 128U, ConsoleCommandLimit = 32U };

typedef enum
{
    ConsoleNoCommand,
    ConsoleStatus,
    ConsoleStreamOn,
    ConsoleStreamOff,
    ConsoleInvalid,
} console_command_t;

static char s_txLine[256];
static volatile char s_rxBytes[ConsoleRxCapacity];
static volatile uint32_t s_rxWrite;
static volatile uint32_t s_rxRead;
static volatile bool s_rxLost;
static char s_command[ConsoleCommandLimit + 1U];
static unsigned s_commandLength;
static bool s_discardCommand;

static const char *const s_barrierNames[] = {
    [BarrierReference] = "REFERENCIA",
    [BarrierWaiting] = "ESPERA",
    [BarrierCode] = "CODIGO",
    [BarrierOpening] = "ABRIENDO",
    [BarrierOpen] = "ABIERTA",
    [BarrierClosing] = "CERRANDO",
};
static const char *const s_presenceNames[] = {
    [PresenceUnknown] = "DESCONOCIDA",
    [PresenceDetected] = "PRESENCIA",
    [PresenceClear] = "ZONA_LIBRE",
};
static size_t s_txLength;
static size_t s_txOffset;

typedef struct
{
    bool candidatePressed;
    bool stablePressed;
    uint32_t candidateSinceMs;
    uint32_t observedEdges;
} button_state_t;

static void TickInterrupt(uint32_t flags)
{
    if ((flags & kCTIMER_Match0Flag) != 0U)
    {
        ++s_timeMs;
    }
}

static void StartTimebase(void)
{
    static ctimer_callback_t callbacks[] = {TickInterrupt};

    CLOCK_AttachClk(kFRO12M_to_CTIMER0);
    CLOCK_SetClockDiv(kCLOCK_DivCTIMER0, 1U);

    ctimer_config_t config;
    CTIMER_GetDefaultConfig(&config);
    config.prescale = CLOCK_GetCTimerClkFreq(0U) / TimerCounterHz - 1U;

    const ctimer_match_config_t match = {
        .matchValue = TimerCounterHz / TickHz - 1U,
        .enableCounterReset = true,
        .outControl = kCTIMER_Output_NoAction,
        .enableInterrupt = true,
    };

    CTIMER_Init(CTIMER0, &config);
    CTIMER_SetupMatch(CTIMER0, kCTIMER_Match_0, &match);
    CTIMER_RegisterCallBack(CTIMER0, callbacks, kCTIMER_SingleCallback);
    EnableIRQ(CTIMER0_IRQn);
    CTIMER_StartTimer(CTIMER0);
}

static status_t InitConsole(void)
{
    CLOCK_EnableClock(kCLOCK_GatePORT0);
    RESET_ReleasePeripheralReset(kPORT0_RST_SHIFT_RSTn);

    const port_pin_config_t uartPins = {
        .mux = kPORT_MuxAlt2,
        .inputBuffer = kPORT_InputBufferEnable,
    };
    PORT_SetPinConfig(PORT0, 3U, &uartPins); /* MCU-Link VCOM TX */
    PORT_SetPinConfig(PORT0, 2U, &uartPins); /* MCU-Link VCOM RX */

    CLOCK_AttachClk(BOARD_DEBUG_UART_CLK_ATTACH);
    CLOCK_SetClockDiv(kCLOCK_DivLPUART0, 1U);
    RESET_PeripheralReset(BOARD_DEBUG_UART_RST);

    lpuart_config_t config;
    LPUART_GetDefaultConfig(&config);
    config.baudRate_Bps = 115200U;
    config.enableTx = true;
    config.enableRx = true;
    const status_t status = LPUART_Init(LPUART0, &config, CLOCK_GetLpuartClkFreq(0U));
    if (status == kStatus_Success)
    {
        LPUART_EnableInterrupts(LPUART0, kLPUART_RxDataRegFullInterruptEnable);
        EnableIRQ(BOARD_UART_IRQ);
    }
    return status;
}

void BOARD_UART_IRQ_HANDLER(void)
{
    const uint32_t errors = kLPUART_RxOverrunFlag | kLPUART_NoiseErrorFlag |
                            kLPUART_FramingErrorFlag | kLPUART_ParityErrorFlag;
    const uint32_t flags = LPUART_GetStatusFlags(LPUART0);
    if ((flags & errors) != 0U)
    {
        s_rxLost = true;
        (void)LPUART_ClearStatusFlags(LPUART0, flags & errors);
    }

    if ((flags & kLPUART_RxDataRegFullFlag) != 0U)
    {
        const char received = (char)LPUART_ReadByte(LPUART0);
        const uint32_t write = s_rxWrite;
        if (write - s_rxRead == ConsoleRxCapacity)
        {
            s_rxLost = true;
        }
        else
        {
            s_rxBytes[write % ConsoleRxCapacity] = received;
            s_rxWrite = write + 1U;
        }
    }
    SDK_ISR_EXIT_BARRIER;
}

static console_command_t ParseConsoleByte(char received)
{
    if (received == '\r' || received == '\n')
    {
        const bool discard = s_discardCommand;
        s_discardCommand = false;
        if (!discard && s_commandLength == 0U)
        {
            return ConsoleNoCommand;
        }
        s_command[s_commandLength] = '\0';
        s_commandLength = 0U;
        if (!discard)
        {
            if (strcmp(s_command, "STATUS") == 0)
            {
                return ConsoleStatus;
            }
            if (strcmp(s_command, "STREAM ON") == 0)
            {
                return ConsoleStreamOn;
            }
            if (strcmp(s_command, "STREAM OFF") == 0)
            {
                return ConsoleStreamOff;
            }
        }
        return ConsoleInvalid;
    }

    if (s_commandLength == ConsoleCommandLimit || received < ' ' || received > '~')
    {
        s_discardCommand = true;
    }
    if (!s_discardCommand)
    {
        s_command[s_commandLength++] = received;
    }
    return ConsoleNoCommand;
}

static console_command_t ReadConsoleCommand(void)
{
    const uint32_t irqMask = DisableGlobalIRQ();
    if (s_rxLost)
    {
        s_rxRead = s_rxWrite;
        s_rxLost = false;
        s_discardCommand = true;
    }
    EnableGlobalIRQ(irqMask);

    while (s_rxRead != s_rxWrite)
    {
        const uint32_t read = s_rxRead;
        const char received = s_rxBytes[read % ConsoleRxCapacity];
        s_rxRead = read + 1U;
        const console_command_t command = ParseConsoleByte(received);
        if (command != ConsoleNoCommand)
        {
            return command;
        }
    }
    return ConsoleNoCommand;
}

static void QueueLine(int length)
{
    s_txOffset = 0U;
    s_txLength = (length > 0 && (size_t)length < sizeof(s_txLine)) ? (size_t)length : 0U;
}

static void ServiceConsole(void)
{
    if (s_txOffset < s_txLength && (LPUART_GetStatusFlags(LPUART0) & kLPUART_TxDataRegEmptyFlag) != 0U)
    {
        LPUART_WriteByte(LPUART0, (uint8_t)s_txLine[s_txOffset]);
        ++s_txOffset;
    }
}

void BOARD_SW2_IRQ_HANDLER(void)
{
    const uint32_t mask = 1UL << BOARD_SW2_GPIO_PIN;
    if ((GPIO_GpioGetInterruptFlags(BOARD_SW2_GPIO) & mask) != 0U)
    {
        GPIO_GpioClearInterruptFlags(BOARD_SW2_GPIO, mask);
        ++s_buttonEdges;
    }
    SDK_ISR_EXIT_BARRIER;
}

static void InitButton(void)
{
    const port_pin_config_t pin = {
        .mux = kPORT_MuxAlt0,
        .pullSelect = kPORT_PullUp,
        .inputBuffer = kPORT_InputBufferEnable,
    };
    const gpio_pin_config_t gpio = {.pinDirection = kGPIO_DigitalInput};

    CLOCK_EnableClock(kCLOCK_GatePORT1);
    CLOCK_EnableClock(kCLOCK_GateGPIO1);
    RESET_ReleasePeripheralReset(kPORT1_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO1_RST_SHIFT_RSTn);

    PORT_SetPinConfig(PORT1, BOARD_SW2_GPIO_PIN, &pin);
    GPIO_PinInit(BOARD_SW2_GPIO, BOARD_SW2_GPIO_PIN, &gpio);
    GPIO_GpioClearInterruptFlags(BOARD_SW2_GPIO, 1UL << BOARD_SW2_GPIO_PIN);
    GPIO_SetPinInterruptConfig(BOARD_SW2_GPIO, BOARD_SW2_GPIO_PIN, kGPIO_InterruptEitherEdge);
    EnableIRQ(BOARD_SW2_IRQ);
}

static bool ReadButton(void)
{
    return GPIO_PinRead(BOARD_SW2_GPIO, BOARD_SW2_GPIO_PIN) == 0U;
}

static bool UpdateButton(button_state_t *button, uint32_t nowMs)
{
    const uint32_t edges = s_buttonEdges;
    const bool pressed = ReadButton();
    if (edges != button->observedEdges || pressed != button->candidatePressed)
    {
        button->observedEdges = edges;
        button->candidatePressed = pressed;
        button->candidateSinceMs = nowMs;
        return false;
    }

    if (pressed != button->stablePressed && (uint32_t)(nowMs - button->candidateSinceMs) >= ButtonDebounceMs)
    {
        button->stablePressed = pressed;
        return pressed;
    }

    return false;
}

/* D12 connects all three active-low channels to GPIO3. */
enum
{
    StatusLedRed = 1UL << BOARD_LED_RED_GPIO_PIN,
    StatusLedGreen = 1UL << BOARD_LED_GREEN_GPIO_PIN,
    StatusLedBlue = 1UL << BOARD_LED_BLUE_GPIO_PIN,
    StatusLedMask = StatusLedRed | StatusLedGreen | StatusLedBlue,
};

static bool InitGreenPwm(void)
{
    CLOCK_EnableClock(kCLOCK_GateFLEXPWM1);
    RESET_PeripheralReset(kFLEXPWM1_RST_SHIFT_RSTn);
    CLOCK_EnableClock(kCLOCK_GatePWM1SM2);

    pwm_config_t config;
    PWM_GetDefaultConfig(&config);
    config.reloadLogic = kPWM_ReloadPwmFullCycle;

    const pwm_signal_param_t signal = {
        .pwmChannel = kPWM_PwmB,
        .level = kPWM_LowTrue,
        .faultState = kPWM_PwmFaultState0,
        .pwmchannelenable = true,
    };
    if (PWM_Init(FLEXPWM1, kPWM_Module_2, &config) != kStatus_Success ||
        PWM_SetupPwm(FLEXPWM1, kPWM_Module_2, &signal, 1U, kPWM_EdgeAligned,
                     GreenPwmHz, CLOCK_GetFreq(kCLOCK_BusClk)) != kStatus_Success)
    {
        return false;
    }

    /* The indicator has no external fault inputs. */
    PWM_SetupFaultDisableMap(FLEXPWM1, kPWM_Module_2, kPWM_PwmB, kPWM_faultchannel_0, 0U);
    PWM_SetPwmLdok(FLEXPWM1, kPWM_Control_Module_2, true);
    PWM_StartTimer(FLEXPWM1, kPWM_Control_Module_2);
    PORT_SetPinMux(PORT3, BOARD_LED_GREEN_GPIO_PIN, kPORT_MuxAlt7);
    return true;
}

static void SetGreenPwmDuty(uint8_t duty)
{
    PWM_SetPwmLdok(FLEXPWM1, kPWM_Control_Module_2, false);
    PWM_UpdatePwmDutycycle(FLEXPWM1, kPWM_Module_2, kPWM_PwmB, kPWM_EdgeAligned, duty);
    PWM_SetPwmLdok(FLEXPWM1, kPWM_Control_Module_2, true);
}

static uint32_t StatusLedForCycle(barrier_state_t state, bool locked)
{
    switch (state)
    {
        case BarrierCode:
            return locked ? StatusLedRed : StatusLedBlue;
        case BarrierOpening:
        case BarrierOpen:
        case BarrierClosing:
            return StatusLedGreen;
        default:
            return 0U;
    }
}

static void InitDistanceDac(void)
{
    /* Keypad_Init enables PORT2 before this pin is configured. */
    const port_pin_config_t pin = {
        .mux = kPORT_MuxAlt0,
        .inputBuffer = kPORT_InputBufferDisable,
    };
    PORT_SetPinConfig(PORT2, DistanceDacPin, &pin);
    CLOCK_AttachClk(kFRO12M_to_DAC0);
    CLOCK_SetClockDiv(kCLOCK_DivDAC0, 1U);
    RESET_ReleasePeripheralReset(kDAC0_RST_SHIFT_RSTn);
    SPC0->ACTIVE_CFG1 |= DistanceDacAnalogEnable;

    dac_config_t config;
    DAC_GetDefaultConfig(&config);
    DAC_Init(DAC0, &config);
    DAC_Enable(DAC0, true);
    DAC_SetData(DAC0, 0U);
}

static void UpdateDistanceDac(uint32_t distanceMm, bool valid, uint16_t *code)
{
    if (valid)
    {
        const uint32_t cappedMm = distanceMm < DistanceDacFullScaleMm ? distanceMm : DistanceDacFullScaleMm;
        *code = (uint16_t)((cappedMm * DistanceDacMaxCode + DistanceDacFullScaleMm / 2U) / DistanceDacFullScaleMm);
        DAC_SetData(DAC0, *code);
    }
}

static void ShowLockout(unsigned seconds)
{
    char line[24];
    (void)snprintf(line, sizeof(line), "Espere %u s", seconds);
    Lcd_SetLines("Muchos intentos", line);
}

static void ShowCodeEntry(uint8_t length)
{
    char line[sizeof("Codigo ") + CodeEntryCapacity] = "Codigo ";
    const size_t prefix = sizeof("Codigo ") - 1U;
    memset(&line[prefix], '*', length);
    line[prefix + length] = '\0';
    Lcd_SetLines("Carro detectado", length == 0U ? "Min. 4 digitos" : line);
}

int main(void)
{
    BOARD_InitHardware();
    if (InitConsole() != kStatus_Success)
    {
        return 1;
    }

    const bool greenPwmReady = InitGreenPwm();
    InitButton();
    Keypad_Init();
    InitDistanceDac();
    Ultrasonic_Init();
    Stepper_Init();
    Temperature_Init();
    const bool potReady = Potentiometer_Init();
    const bool pressedAtBoot = ReadButton();
    button_state_t button = {
        .candidatePressed = pressedAtBoot,
        .stablePressed = pressedAtBoot,
        .observedEdges = s_buttonEdges,
    };

    Lcd_Init(0U);
    Lcd_SetLines("Alinear cerrado", "Pulse #");
    StartTimebase();
    QueueLine(snprintf(s_txLine, sizeof(s_txLine), "BOOT Hito=7 tick_ms=1 baud=115200\r\n"));

    uint32_t lastReportMs = 0U;
    uint32_t pressCount = 0U;
    uint32_t reportedPresses = 0U;
    uint32_t lastPressMs = 0U;
    bool paused = false;
    uint32_t pauseStartedMs = 0U;
    uint32_t pausedTotalMs = 0U;
    barrier_state_t barrierState = BarrierReference;
    uint32_t statusLed = 0U;
    uint8_t greenDuty = 0U;
    const char *pendingMotorEvent = NULL;
    bool closeCountdownActive = false;
    bool closeCountdownPending = false;
    uint32_t closeCountdownSinceMs = 0U;
    uint32_t closeCountdownReportedMs = 0U;
    unsigned displayedCloseSeconds = 0U;
    char greeting[17];
    code_entry_t entry = {0};
    access_lockout_t lockout = {0};
    unsigned displayedLockoutSeconds = 0U;
    const char *pendingAccessEvent = NULL;
    uint32_t confirmationMs = 0U;
    access_message_t accessMessage = AccessMessageNone;
    uint32_t accessMessageSinceMs = 0U;
    lcd_status_t reportedLcdStatus = LcdPending;
    bool echoSeen = false;
    bool echoTimeoutPending = false;
    bool echoValid = false;
    bool streamEnabled = true;
    uint32_t reportedLcdRevision = 0U;
    presence_state_t reportedPresence = PresenceUnknown;
    const char *reportedState = NULL;
    uint32_t echoWidthUs = 0U;
    uint32_t echoTimeoutMs = 0U;
    uint16_t echoTimeoutDacCode = 0U;
    uint32_t echoDistanceMm = 0U;
    uint16_t distanceDacCode = 0U;
    uint16_t echoThresholdMm = 0U;
    presence_detector_t presence = {0};
    presence_state_t echoPresence = PresenceUnknown;
    bool potCalibrationError = !potReady;
    uint16_t potSample = 0U;
    threshold_filter_t thresholdFilter = {0};
    threshold_reading_t thresholdReading = {0};
    bool thresholdReady = false;
    temperature_event_t tempPending = TemperaturePending;
    int32_t temperatureMilliC = FallbackTemperatureMilliC;

    for (;;)
    {
        const uint32_t nowMs = s_timeMs;
        const bool pauseToggled = UpdateButton(&button, nowMs);
        if (pauseToggled)
        {
            ++pressCount;
            lastPressMs = nowMs;
            paused = !paused;
            if (paused)
            {
                pauseStartedMs = nowMs;
            }
            else
            {
                pausedTotalMs += nowMs - pauseStartedMs;
                Keypad_RequireRelease(nowMs);
            }
            Lcd_SetPaused(paused);
        }

        /* Motion and access deadlines exclude pauses. Hardware uses real time. */
        const uint32_t cycleMs = (paused ? pauseStartedMs : nowMs) - pausedTotalMs;
        char key = Keypad_Poll(nowMs);
        if (pauseToggled)
        {
            key = '\0';
        }

        if (!paused)
        {
            if (Stepper_Poll(cycleMs))
            {
                if (barrierState == BarrierOpening)
                {
                    barrierState = BarrierOpen;
                    pendingMotorEvent = "MOTOR_AT_90";
                    if (!closeCountdownActive && accessMessage != AccessMessageApproved)
                    {
                        Lcd_SetLines("Puede pasar", "Barrera abierta");
                    }
                }
                else if (barrierState == BarrierClosing)
                {
                    barrierState = BarrierWaiting;
                    pendingMotorEvent = "MOTOR_AT_ZERO";
                    accessMessage = AccessMessageNone;
                    presence = (presence_detector_t){0};
                    echoPresence = PresenceUnknown;
                    Lcd_SetLines("Sin autos", "Esperando...");
                }
            }

            if (barrierState == BarrierReference && key == '#')
            {
                barrierState = BarrierWaiting;
                pendingMotorEvent = "MOTOR_REFERENCE";
                presence = (presence_detector_t){0};
                echoPresence = PresenceUnknown;
                Lcd_SetLines("Sin autos", "Esperando...");
                key = '\0';
            }
            else if ((barrierState == BarrierOpening || barrierState == BarrierOpen) &&
                     accessMessage == AccessMessageApproved && key != '\0')
            {
                accessMessage = AccessMessageNone;
                if (closeCountdownActive)
                {
                    displayedCloseSeconds = 0U;
                }
                else if (barrierState == BarrierOpening)
                {
                    Lcd_SetLines("Abriendo...", "Espere");
                }
                else
                {
                    Lcd_SetLines("Puede pasar", "Barrera abierta");
                }
            }
            if (AccessLockout_Expire(&lockout, cycleMs))
            {
                pendingAccessEvent = "ACCESS_UNLOCKED";
                confirmationMs = nowMs;
                displayedLockoutSeconds = 0U;
                barrierState = BarrierWaiting;
                presence = (presence_detector_t){0};
                echoPresence = PresenceUnknown;
                Lcd_SetLines("Sin autos", "Esperando...");
            }
            if (barrierState == BarrierWaiting && echoPresence == PresenceDetected)
            {
                barrierState = BarrierCode;
                ShowCodeEntry(0U);
            }
            const unsigned lockoutSeconds = AccessLockout_RemainingSeconds(&lockout, cycleMs);
            if (lockoutSeconds != 0U)
            {
                if (lockoutSeconds != displayedLockoutSeconds)
                {
                    ShowLockout(lockoutSeconds);
                    displayedLockoutSeconds = lockoutSeconds;
                }
                key = '\0';
            }
            if (barrierState != BarrierCode)
            {
                key = '\0';
            }
            const bool timedMessageExpired =
                (accessMessage == AccessMessageInvalid || accessMessage == AccessMessageFull) &&
                (uint32_t)(cycleMs - accessMessageSinceMs) >= AccessMessageMs;
            const bool dismissWithKey = key != '\0' &&
                (accessMessage != AccessMessageFull || key == '*' || key == '#');
            if (accessMessage != AccessMessageNone && (timedMessageExpired || dismissWithKey))
            {
                accessMessage = AccessMessageNone;
                ShowCodeEntry(entry.length);
            }

            switch (CodeEntry_HandleKey(&entry, key))
            {
                case CodeEntryEdited:
                    ShowCodeEntry(entry.length);
                    break;
                case CodeEntryFull:
                    if (accessMessage != AccessMessageFull)
                    {
                        Lcd_SetLines("Carro detectado", "Maximo 6");
                        accessMessage = AccessMessageFull;
                        accessMessageSinceMs = cycleMs;
                    }
                    break;
                case CodeEntryConfirmed:
                {
                    const access_profile_t *profile = AccessProfiles_Find(entry.value);
                    confirmationMs = nowMs;
                    CodeEntry_Clear(&entry);
                    if (profile != NULL)
                    {
                        if (!Stepper_Start(MotorQuarterTurnSteps, true, cycleMs))
                        {
                            Lcd_SetLines("Motor ocupado", "Intente de nuevo");
                            break;
                        }
                        barrierState = BarrierOpening;
                        pendingMotorEvent = "MOTOR_FORWARD";
                        lockout = (access_lockout_t){0};
                        closeCountdownActive = false;
                        displayedCloseSeconds = 0U;
                        (void)snprintf(greeting, sizeof(greeting), "Hola, %s %s", profile->firstName, profile->lastName);
                        Lcd_SetLines("Acceso aprobado", greeting);
                        accessMessage = AccessMessageApproved;
                        pendingAccessEvent = "ACCESS_GRANTED";
                    }
                    else
                    {
                        if (AccessLockout_RecordFailure(&lockout, cycleMs))
                        {
                            accessMessage = AccessMessageNone;
                            displayedLockoutSeconds = AccessLockout_RemainingSeconds(&lockout, cycleMs);
                            ShowLockout(displayedLockoutSeconds);
                            pendingAccessEvent = "ACCESS_LOCKED";
                        }
                        else
                        {
                            char attempts[24];
                            (void)snprintf(attempts, sizeof(attempts), "Intento %u/%u",
                                           lockout.failures, (unsigned)AccessAttemptLimit);
                            Lcd_SetLines("Codigo invalido", attempts);
                            accessMessage = AccessMessageInvalid;
                            accessMessageSinceMs = cycleMs;
                            pendingAccessEvent = "ACCESS_DENIED";
                        }
                    }
                    break;
                }
                case CodeEntryUnchanged:
                    break;
            }
        }

        if (potReady && Potentiometer_Poll(nowMs, &potSample))
        {
            thresholdReady = ThresholdFilter_Add(&thresholdFilter, potSample, &thresholdReading);
        }

        const temperature_event_t tempEvent = Temperature_Poll(nowMs, &temperatureMilliC);
        if (tempEvent != TemperaturePending)
        {
            if (tempEvent == TemperatureError)
            {
                temperatureMilliC = FallbackTemperatureMilliC;
            }
            tempPending = tempEvent;
        }

        if (Ultrasonic_Poll(nowMs, &echoWidthUs))
        {
            if (echoWidthUs == 0U && (!echoSeen || echoValid))
            {
                echoTimeoutPending = true;
                echoTimeoutMs = nowMs;
                echoTimeoutDacCode = distanceDacCode;
            }
            echoSeen = true;
            echoValid = echoWidthUs != 0U;
            echoDistanceMm = Ultrasonic_DistanceMm(echoWidthUs, temperatureMilliC);
            UpdateDistanceDac(echoDistanceMm, echoWidthUs != 0U, &distanceDacCode);
            if (thresholdReady)
            {
                if (barrierState == BarrierReference || barrierState == BarrierWaiting)
                {
                    echoThresholdMm = thresholdReading.thresholdMm;
                }
                echoPresence = Presence_Update(&presence, echoWidthUs != 0U, echoDistanceMm, echoThresholdMm);
            }
        }

        if (!paused && barrierState == BarrierOpen)
        {
            if (!closeCountdownActive && echoPresence == PresenceClear)
            {
                closeCountdownActive = true;
                closeCountdownSinceMs = cycleMs;
                closeCountdownReportedMs = nowMs;
                closeCountdownPending = true;
            }

            if (closeCountdownActive)
            {
                const uint32_t elapsedMs = cycleMs - closeCountdownSinceMs;
                if (elapsedMs >= CloseDelayMs)
                {
                    if (pendingMotorEvent == NULL &&
                        Stepper_Start(MotorQuarterTurnSteps, false, cycleMs))
                    {
                        barrierState = BarrierClosing;
                        pendingMotorEvent = "MOTOR_REVERSE";
                        Lcd_SetLines("Cerrando...", "Espere");
                    }
                }
                else
                {
                    const unsigned seconds = (CloseDelayMs - elapsedMs + 999U) / 1000U;
                    if (seconds != displayedCloseSeconds)
                    {
                        displayedCloseSeconds = seconds;
                        char line[17];
                        (void)snprintf(line, sizeof(line), "Cierre en %u s", seconds);
                        Lcd_SetLines(line, accessMessage == AccessMessageApproved ? greeting : "Espere");
                    }
                }
            }
        }

        const uint32_t nextLed = StatusLedForCycle(barrierState, lockout.failures >= AccessAttemptLimit);
        if (nextLed != statusLed)
        {
            const uint32_t gpioMask = greenPwmReady ? (StatusLedRed | StatusLedBlue) : StatusLedMask;
            GPIO_PortSet(GPIO3, gpioMask & ~nextLed);
            GPIO_PortClear(GPIO3, gpioMask & nextLed);
            statusLed = nextLed;
        }

        if (greenPwmReady && !paused)
        {
            uint8_t nextDuty = 0U;
            if (nextLed == StatusLedGreen)
            {
                nextDuty = GreenFullDuty;
                if (barrierState == BarrierOpen && closeCountdownActive)
                {
                    const uint32_t elapsedMs = cycleMs - closeCountdownSinceMs;
                    if (elapsedMs < CloseDelayMs)
                    {
                        nextDuty = (uint8_t)(GreenMinimumDuty +
                            (GreenFullDuty - GreenMinimumDuty) * elapsedMs / CloseDelayMs);
                    }
                }
            }
            if (nextDuty != greenDuty)
            {
                SetGreenPwmDuty(nextDuty);
                greenDuty = nextDuty;
            }
        }

        const lcd_status_t lcdStatus = Lcd_Poll(nowMs);
        if (s_txOffset == s_txLength)
        {
            console_command_t command = ConsoleNoCommand;
            char lcdLines[2][LcdColumns];
            const uint32_t lcdRevision = Lcd_GetVisibleLines(lcdLines);
            const bool locked = lockout.failures >= AccessAttemptLimit;
            const char *stateName = locked ? "BLOQUEO" : s_barrierNames[barrierState];
            if (reportedPresses != pressCount)
            {
                reportedPresses = pressCount;
                QueueLine(snprintf(s_txLine, sizeof(s_txLine),
                                   "SW2_PRESS t_ms=%" PRIu32 " count=%" PRIu32 " paused=%u\r\n",
                                   lastPressMs, reportedPresses, (unsigned)paused));
            }
            else if (pendingMotorEvent != NULL)
            {
                QueueLine(snprintf(s_txLine, sizeof(s_txLine), "%s t_ms=%" PRIu32 "\r\n",
                                   pendingMotorEvent, nowMs));
                pendingMotorEvent = NULL;
            }
            else if (pendingAccessEvent != NULL)
            {
                QueueLine(snprintf(s_txLine, sizeof(s_txLine), "%s t_ms=%" PRIu32 " attempts=%u\r\n",
                                   pendingAccessEvent, confirmationMs, lockout.failures));
                pendingAccessEvent = NULL;
            }
            else if (closeCountdownPending)
            {
                QueueLine(snprintf(s_txLine, sizeof(s_txLine), "CLOSE_COUNTDOWN t_ms=%" PRIu32 "\r\n",
                                   closeCountdownReportedMs));
                closeCountdownPending = false;
            }
            else if (lcdStatus != reportedLcdStatus)
            {
                reportedLcdStatus = lcdStatus;
                QueueLine(snprintf(s_txLine, sizeof(s_txLine), "%s t_ms=%" PRIu32 "\r\n",
                                   lcdStatus == LcdReady ? "LCD_READY" : "LCD_ERROR", nowMs));
            }
            else if (lcdRevision != reportedLcdRevision)
            {
                reportedLcdRevision = lcdRevision;
                QueueLine(snprintf(s_txLine, sizeof(s_txLine), "LCD t_ms=%" PRIu32 " L1=\"%.*s\" L2=\"%.*s\"\r\n",
                                   nowMs, LcdColumns, lcdLines[0], LcdColumns, lcdLines[1]));
            }
            else if (stateName != reportedState || echoPresence != reportedPresence)
            {
                reportedState = stateName;
                reportedPresence = echoPresence;
                QueueLine(snprintf(s_txLine, sizeof(s_txLine), "STATE t_ms=%" PRIu32 " state=%s presence=%s\r\n",
                                   nowMs, stateName, s_presenceNames[echoPresence]));
            }
            else if (echoTimeoutPending)
            {
                echoTimeoutPending = false;
                QueueLine(snprintf(s_txLine, sizeof(s_txLine), "ECHO_TIMEOUT t_ms=%" PRIu32 " state=%s dac=%u\r\n",
                                   echoTimeoutMs, s_presenceNames[echoPresence], (unsigned)echoTimeoutDacCode));
            }
            else if (potCalibrationError)
            {
                potCalibrationError = false;
                QueueLine(snprintf(s_txLine, sizeof(s_txLine), "POT_CAL_ERROR\r\n"));
            }
            else if (tempPending == TemperatureError)
            {
                tempPending = TemperaturePending;
                QueueLine(snprintf(s_txLine, sizeof(s_txLine), "TEMP_ERROR t_ms=%" PRIu32 " fallback_mc=%d\r\n",
                                   nowMs, FallbackTemperatureMilliC));
            }
            else if ((command = ReadConsoleCommand()) != ConsoleNoCommand && command != ConsoleStatus)
            {
                if (command == ConsoleInvalid)
                {
                    QueueLine(snprintf(s_txLine, sizeof(s_txLine), "ERR\r\n"));
                }
                else
                {
                    streamEnabled = command == ConsoleStreamOn;
                    QueueLine(snprintf(s_txLine, sizeof(s_txLine), "OK STREAM %s\r\n",
                                       streamEnabled ? "ON" : "OFF"));
                }
            }
            else if (command == ConsoleStatus || (streamEnabled && nowMs - lastReportMs >= ReportIntervalMs))
            {
                if (command != ConsoleStatus)
                {
                    lastReportMs = nowMs;
                }

                const bool closingCount = barrierState == BarrierOpen && closeCountdownActive;
                const uint32_t elapsedMs = cycleMs - closeCountdownSinceMs;
                const uint32_t closeRemainingMs = closingCount && elapsedMs < CloseDelayMs ? CloseDelayMs - elapsedMs : 0U;
                const uint32_t lockRemainingMs = locked ? AccessLockout_RemainingMs(&lockout, cycleMs) : 0U;
                QueueLine(snprintf(s_txLine, sizeof(s_txLine),
                                   "%s t_ms=%" PRIu32 " state=%s paused=%u presence=%s echo=%s d_mm=%" PRId32
                                   " thr_mm=%u candidate_mm=%u attempts=%u remaining_ms=%" PRIu32
                                   " pos_steps=%d duty=%u dac=%u raw=%u temp_mc=%" PRId32 "\r\n",
                                   command == ConsoleStatus ? "STATUS" : "DATA", nowMs, stateName, (unsigned)paused,
                                   s_presenceNames[echoPresence], echoValid ? "OK" : (echoSeen ? "TIMEOUT" : "PENDING"),
                                   echoValid ? (int32_t)echoDistanceMm : -1, (unsigned)echoThresholdMm,
                                   (unsigned)thresholdReading.thresholdMm, lockout.failures,
                                   locked ? lockRemainingMs : closeRemainingMs,
                                   barrierState == BarrierReference ? -1 : (int)Stepper_PositionSteps(),
                                   (unsigned)greenDuty, (unsigned)distanceDacCode, (unsigned)potSample, temperatureMilliC));
            }
        }

        ServiceConsole();
    }
}
