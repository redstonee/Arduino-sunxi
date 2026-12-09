#ifndef R328_HAL_CPU_H
#define R328_HAL_CPU_H

#include "r328_hal_def.h"

/* Zero-initialized CPU1-owned objects. Nonzero initializers are not supported;
 * initialize those objects explicitly in the CPU1 entry function. */
#define HAL_CPU1_BSS __attribute__((section(".bss.cpu1"), aligned(8)))
/* Contents are unspecified on entry; never initialized by either core. */
#define HAL_CPU1_NOINIT __attribute__((section(".noinit.cpu1"), aligned(8)))

typedef void (*HAL_CPU_EntryTypeDef)(void *argument);

typedef enum
{
    HAL_CPU_STATE_OFFLINE = 0,
    HAL_CPU_STATE_STARTING,
    HAL_CPU_STATE_RUNNING,
    HAL_CPU_STATE_RETURNED,
    HAL_CPU_STATE_ERROR
} HAL_CPU_StateTypeDef;

typedef struct
{
    uintptr_t BaseAddress;
    size_t Size;
    uintptr_t FreeBaseAddress;
    size_t FreeSize;
    uintptr_t StackBaseAddress;
    size_t StackSize;
} HAL_CPU_MemoryInfoTypeDef;

/* CPU0 foreground, Secure state, MMU/D-cache off. One launch per reset.
 * Waits for CPU1 startup acknowledgement, not for completion of the callback.
 * HAL_TIMEOUT holds CPU1 in reset; a callback may have run before the timeout.
 * CPU1 does not initialize peripherals and keeps IRQ/FIQ masked.
 * Callback/argument storage must remain valid until the callback returns. */
HAL_StatusTypeDef HAL_CPU_StartCPU1(HAL_CPU_EntryTypeDef entry, void *argument);
HAL_CPU_StateTypeDef HAL_CPU_GetCPU1State(void);
HAL_StatusTypeDef HAL_CPU_GetMemoryInfo(uint32_t core, HAL_CPU_MemoryInfoTypeDef *info);

#endif
