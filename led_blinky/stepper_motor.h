#ifndef STEPPER_MOTOR_H
#define STEPPER_MOTOR_H

#include <stdbool.h>
#include <stdint.h>

void Stepper_Init(void);
uint16_t Stepper_PositionSteps(void);
bool Stepper_Start(uint16_t steps, bool forward, uint32_t nowMs);
/* Advances the motor at most one half-step. Returns true once a move finishes. */
bool Stepper_Poll(uint32_t nowMs);

#endif
