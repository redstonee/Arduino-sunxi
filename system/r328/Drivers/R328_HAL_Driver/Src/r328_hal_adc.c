#include "r328_hal_adc.h"

#include <stdbool.h>

#define ADC_BASE 0x05070000UL
#define ADC_REG(offset) R328_REG32(ADC_BASE + (offset))
#define ADC_ENABLE (1U << 16)

static volatile HAL_LockTypeDef adc_lock;

HAL_StatusTypeDef HAL_ADC_ReadChannel(uint8_t channel, uint16_t *value)
{
    if (channel >= 4U || value == NULL)
    {
        return HAL_ERROR;
    }
    if (HAL_TryLock(&adc_lock) != HAL_OK)
    {
        return HAL_BUSY;
    }

    const uint32_t mask = 1U << channel;
    R328_CCU_REG(0x09ECU) |= (1U << 16) | 1U;
    ADC_REG(0x00U) = (479U << 16) | 47U; /* 50 kHz, 2 us acquire. */
    ADC_REG(0x04U) = 1U << 23;           /* Single conversion, automatic calibration. */
    ADC_REG(0x08U) = mask;
    ADC_REG(0x28U) = mask;
    ADC_REG(0x38U) = mask;
    ADC_REG(0x04U) |= ADC_ENABLE;

    const uint64_t start = R328_ArchCounter_Read();
    const uint32_t timeout_ticks = R328_ARCH_COUNTER_HZ / 250U; /* 4 ms. */
    while ((ADC_REG(0x38U) & mask) == 0U && R328_ArchCounter_Read() - start < timeout_ticks)
    {
    }
    const bool ready = (ADC_REG(0x38U) & mask) != 0U;
    if (ready)
    {
        *value = ADC_REG(0x80U + 4U * channel) & 0x0FFFU;
    }

    ADC_REG(0x04U) &= ~ADC_ENABLE;
    ADC_REG(0x28U) = 0U;
    ADC_REG(0x38U) = mask;
    HAL_Unlock(&adc_lock);
    return ready ? HAL_OK : HAL_TIMEOUT;
}
