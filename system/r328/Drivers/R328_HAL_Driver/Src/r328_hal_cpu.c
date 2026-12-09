#include "r328_hal_cpu.h"
#include "r328_hal_conf.h"

extern unsigned char __cpu0_ram_start__, __cpu0_ram_end__;
extern unsigned char __heap_start__, __heap_end__, __stack_bottom__;
extern unsigned char __cpu1_ram_start__, __cpu1_ram_end__;
extern unsigned char __cpu1_free_start__, __cpu1_free_end__, __cpu1_stack_bottom__;
extern void CPU1_Reset_Handler(void);

static HAL_CPU_EntryTypeDef cpu1_entry;
static void *cpu1_argument;
static volatile HAL_CPU_StateTypeDef cpu1_state;

HAL_CPU_StateTypeDef HAL_CPU_GetCPU1State(void)
{
    HAL_CPU_StateTypeDef state = cpu1_state;
    R328_DSB();
    return state;
}

HAL_StatusTypeDef HAL_CPU_GetMemoryInfo(uint32_t core, HAL_CPU_MemoryInfoTypeDef *info)
{
    if (info == NULL || core > 1U)
    {
        return HAL_ERROR;
    }
    uintptr_t end;
    uintptr_t free_end;
    if (core == 0U)
    {
        info->BaseAddress = (uintptr_t)&__cpu0_ram_start__;
        end = (uintptr_t)&__cpu0_ram_end__;
        info->FreeBaseAddress = (uintptr_t)&__heap_start__;
        free_end = (uintptr_t)&__heap_end__;
        info->StackBaseAddress = (uintptr_t)&__stack_bottom__;
    }
    else
    {
        info->BaseAddress = (uintptr_t)&__cpu1_ram_start__;
        end = (uintptr_t)&__cpu1_ram_end__;
        info->FreeBaseAddress = (uintptr_t)&__cpu1_free_start__;
        free_end = (uintptr_t)&__cpu1_free_end__;
        info->StackBaseAddress = (uintptr_t)&__cpu1_stack_bottom__;
    }
    info->Size = end - info->BaseAddress;
    info->FreeSize = free_end - info->FreeBaseAddress;
    info->StackSize = end - info->StackBaseAddress;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_CPU_StartCPU1(HAL_CPU_EntryTypeDef entry, void *argument)
{
#if defined(R328_GIC_NONSECURE)
    UNUSED(entry);
    UNUSED(argument);
    /* Direct reset and Secure BROM entry require a Secure CPU0 caller. */
    return HAL_ERROR;
#else
    if (entry == NULL || R328_GetCoreID() != 0U || (R328_SystemControl_Read() & 5U) != 0U ||
        (uintptr_t)&__cpu1_ram_end__ == (uintptr_t)&__cpu1_ram_start__)
    {
        return HAL_ERROR;
    }
    uint32_t irq_state = R328_IRQ_Save();
    if (cpu1_state != HAL_CPU_STATE_OFFLINE ||
        (CPUCFG_C0_RST_CTRL & CPUCFG_CPU1_RESET_RELEASE) != 0U)
    {
        R328_IRQ_Restore(irq_state);
        return HAL_BUSY;
    }
    cpu1_entry = entry;
    cpu1_argument = argument;
    cpu1_state = HAL_CPU_STATE_STARTING;
    /* Enable CPU1's automatic L1 invalidation on reset. Never reset the
     * shared L2, AXI/DDR interface, CPU0, clocks or interrupt distributor. */
    CPUCFG_C0_CTRL_REG0 &= ~CPUCFG_CPU1_L1_RESET_DISABLE;
    DCXO_CPU1_SOFT_ENTRY = (uint32_t)(uintptr_t)CPU1_Reset_Handler;
    R328_DSB();
    CPUCFG_C0_RST_CTRL |= CPUCFG_CPU1_RESET_RELEASE;
    R328_DSB();
    R328_SEV();
    R328_IRQ_Restore(irq_state);

    const uint64_t deadline_cycles =
        (uint64_t)HAL_CPU_START_TIMEOUT_MS * (R328_ARCH_COUNTER_HZ / 1000U);
    uint64_t start = R328_ArchCounter_Read();
    for (uint32_t remaining = HAL_REGISTER_POLL_LIMIT; remaining != 0U; --remaining)
    {
        HAL_CPU_StateTypeDef state = HAL_CPU_GetCPU1State();
        if (state == HAL_CPU_STATE_RUNNING || state == HAL_CPU_STATE_RETURNED)
        {
            return HAL_OK;
        }
        if ((R328_ArchCounter_Read() - start) >= deadline_cycles)
        {
            break;
        }
    }
    /* Do not leave a late secondary modifying memory after a failed launch. */
    irq_state = R328_IRQ_Save();
    CPUCFG_C0_RST_CTRL &= ~CPUCFG_CPU1_RESET_RELEASE;
    R328_DSB();
    DCXO_CPU1_SOFT_ENTRY = 0U;
    cpu1_state = HAL_CPU_STATE_ERROR;
    R328_DSB();
    R328_IRQ_Restore(irq_state);
    return HAL_TIMEOUT;
#endif
}

/* Called only by startup_cpu1.S, after private stacks/BSS are ready.
 * Returning goes to startup_halt, never to main or BROM. */
void HAL_CPU1_Run(void)
{
    R328_DSB();
    HAL_CPU_EntryTypeDef entry = cpu1_entry;
    void *argument = cpu1_argument;
    if (cpu1_state != HAL_CPU_STATE_STARTING || entry == NULL)
    {
        return;
    }
    cpu1_state = HAL_CPU_STATE_RUNNING;
    R328_DSB();
    R328_SEV();
    entry(argument);
    R328_DSB();
    cpu1_state = HAL_CPU_STATE_RETURNED;
    R328_DSB();
    R328_SEV();
}
