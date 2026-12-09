#ifndef R328_HAL_ADC_H
#define R328_HAL_ADC_H

#include "r328_hal_def.h"

/* One conversion on dedicated GPADC input 0..3. The result is 12 bits. */
HAL_StatusTypeDef HAL_ADC_ReadChannel(uint8_t channel, uint16_t *value);

#endif
