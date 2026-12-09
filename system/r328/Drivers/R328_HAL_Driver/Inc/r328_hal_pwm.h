#ifndef R328_HAL_PWM_H
#define R328_HAL_PWM_H

#include "r328_hal_def.h"

#define HAL_PWM_CLOCK_HZ R328_OSC24M_HZ

/* Start or update an active-high waveform on PWM channel 0..7. */
HAL_StatusTypeDef HAL_PWM_Start(uint8_t channel, uint32_t period, uint32_t active);
void HAL_PWM_Stop(uint8_t channel);

#endif
