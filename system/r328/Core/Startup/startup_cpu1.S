.syntax unified
.cpu cortex-a7
.arm

/* CPU1 comes here through BROM's DCXO software entry, not CPU0's reset path. */
.section .text.cpu1.startup, "ax", %progbits
.balign 32
.global CPU1_Reset_Handler
.type CPU1_Reset_Handler, %function
CPU1_Reset_Handler:
    cpsid if
    cps #0x13
    mrc p15, 0, r0, c0, c0, 5
    and r0, r0, #0xff
    cmp r0, #1
    bne startup_halt
    mrc p15, 0, r0, c1, c0, 0
    tst r0, #5                       /* Require MMU and D-cache disabled. */
    bne startup_halt
    bic r0, r0, #(1 << 12)
    bic r0, r0, #(1 << 11)
    bic r0, r0, #(1 << 13)
    bic r0, r0, #(1 << 25)
    bic r0, r0, #(1 << 30)
    mcr p15, 0, r0, c1, c0, 0
    dsb sy
    isb sy
    mov r0, #0
    mcr p15, 0, r0, c7, c5, 0
    mcr p15, 0, r0, c7, c5, 6
    dsb sy
    isb sy
    /* Shared vector code, private banked SPs. IRQ/FIQ remain masked. */
    ldr r0, =_start
    mcr p15, 0, r0, c12, c0, 0
    isb sy
    cps #0x12
    ldr sp, =__cpu1_irq_stack_top__
    cps #0x11
    ldr sp, =__cpu1_fiq_stack_top__
    cps #0x17
    ldr sp, =__cpu1_abt_stack_top__
    cps #0x1b
    ldr sp, =__cpu1_und_stack_top__
    cps #0x13
    ldr sp, =__cpu1_svc_stack_top__

    ldr r1, =__cpu1_bss_start__
    ldr r2, =__cpu1_bss_end__
    mov r3, #0
1:
    cmp r1, r2
    strlo r3, [r1], #4
    blo 1b
    dsb sy
    /* No SystemInit, HAL_Init, main, .data copy or CPU0 .bss clear. */
    bl HAL_CPU1_Run
    b startup_halt
.size CPU1_Reset_Handler, . - CPU1_Reset_Handler

.section .note.GNU-stack, "", %progbits
