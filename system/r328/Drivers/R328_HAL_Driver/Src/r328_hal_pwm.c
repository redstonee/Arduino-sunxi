#include "r328_hal_pwm.h"

#define PWM_BASE 0x0300A000UL
#define PWM_ENABLED R328_REG32(PWM_BASE + 0x40U)
#define PWM_CLOCK(channel) R328_REG32(PWM_BASE + 0x20U + ((channel) / 2U) * 4U)
#define PWM_CLOCK_GATE (1U << 4)
#define PWM_CLOCK_SOURCE_DIVIDER ((3U << 7) | 15U)

HAL_StatusTypeDef HAL_PWM_Start(uint8_t channel, uint32_t period, uint32_t active)
{
    if (channel >= 8U || period == 0U || period > 65536U || active >= period)
    {
        return HAL_ERROR;
    }
    const uint32_t state = R328_IRQ_Save();
    const uint32_t mask = 1U << channel;
    const uintptr_t control = PWM_BASE + 0x60U + channel * 0x20U;
    R328_CCU_REG(0x07ACU) |= (1U << 16) | 1U;
    PWM_ENABLED &= ~mask;
    const uint32_t clock_mask = PWM_CLOCK_SOURCE_DIVIDER | (1U << (5U + channel % 2U));
    PWM_CLOCK(channel) = (PWM_CLOCK(channel) & ~clock_mask) | PWM_CLOCK_GATE;
    R328_REG32(control) = 1U << 8; /* Active high. */
    R328_REG32(control + 4U) = ((period - 1U) << 16) | active;
    PWM_ENABLED |= mask;
    R328_IRQ_Restore(state);
    return HAL_OK;
}

void HAL_PWM_Stop(uint8_t channel)
{
    if (channel >= 8U)
    {
        return;
    }
    const uint32_t state = R328_IRQ_Save();
    PWM_ENABLED &= ~(1U << channel);
    if ((PWM_ENABLED & (1U << (channel ^ 1U))) == 0U)
    {
        PWM_CLOCK(channel) &= ~PWM_CLOCK_GATE;
    }
    R328_IRQ_Restore(state);
}
