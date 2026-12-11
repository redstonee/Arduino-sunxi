#pragma once

#include "R328HAL.h"

namespace sunxi
{

inline constexpr uint32_t counterFrequency = R328_ARCH_COUNTER_HZ;

inline uint64_t readCounter()
{
    return R328_ArchCounter_Read();
}

inline HAL_StatusTypeDef initBusClock()
{
    return HAL_RCC_APB2_Config24M();
}

inline uint32_t saveInterrupts()
{
    return R328_IRQ_Save();
}

inline void restoreInterrupts(uint32_t state)
{
    R328_IRQ_Restore(state);
}

inline void enableInterrupts()
{
    R328_IRQ_Enable();
}

inline void disableInterrupts()
{
    R328_IRQ_Disable();
}

inline void waitForInterrupt()
{
    R328_WFI();
}

inline void dataSyncBarrier()
{
    R328_DSB();
}

inline bool startSecondaryCore(void (*entry)(void *), void *argument)
{
    return HAL_CPU_StartCPU1(entry, argument) == HAL_OK;
}

} // namespace sunxi
