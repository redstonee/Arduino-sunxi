#ifndef R328_HAL_I2C_H
#define R328_HAL_I2C_H
#include "r328_hal_def.h"
#include "r328_hal_dma.h"
#define I2C_ADDRESSINGMODE_7BIT 0U
#define I2C_MEMADD_SIZE_8BIT 1U
#define I2C_MEMADD_SIZE_16BIT 2U
#define HAL_I2C_ERROR_NONE 0U
#define HAL_I2C_ERROR_BERR (1U << 0)
#define HAL_I2C_ERROR_ARLO (1U << 1)
#define HAL_I2C_ERROR_AF (1U << 2)
#define HAL_I2C_ERROR_TIMEOUT (1U << 3)
#define HAL_I2C_ERROR_DMA (1U << 4)
#define HAL_I2C_ERROR_ABORT (1U << 5)
typedef enum
{
    HAL_I2C_STATE_RESET,
    HAL_I2C_STATE_READY,
    HAL_I2C_STATE_BUSY
} HAL_I2C_StateTypeDef;
typedef struct
{
    uint32_t ClockSpeed, AddressingMode;
} I2C_InitTypeDef;
typedef struct
{
    I2C_TypeDef *Instance;
    I2C_InitTypeDef Init;
    volatile HAL_LockTypeDef Lock;
    volatile HAL_I2C_StateTypeDef State;
    volatile uint32_t ErrorCode;
    uint32_t ActualClockSpeed;
    DMA_HandleTypeDef *hdmatx, *hdmarx;
    /* Private asynchronous state; buffers must remain valid until completion. */
    const uint8_t *TxBuffer;
    uint8_t *RxBuffer;
    volatile uint32_t XferCount;
    uint32_t XferSize, XferStart, XferTimeout;
    uint16_t DeviceAddress, MemAddress;
    uint8_t MemSize, MemRemaining, Read, Memory;
    volatile uint8_t AsyncMode, Phase, DmaDone, BusDone;
    uint8_t Expected, StartAddress;
    uint8_t BusHeld, NackState;
} I2C_HandleTypeDef;
/* Module-wide polling deadline, shared by all instances and directions.
 * Default: HAL_POLLING_DEFAULT_TIMEOUT_MS (100 ms). 0 checks readiness without
 * waiting; HAL_MAX_DELAY waits indefinitely. Set in CPU0 foreground; Init and
 * DeInit preserve it. Each polling call snapshots the value once. */
void HAL_I2C_SetPollingTimeout(uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *handle);
HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef *handle);
/* Polled controller transfer with optional repeated START. A successful transfer
 * with send_stop == 0 retains the handle until the next Transfer/ReleaseBus.
 * NackState reports the raw TWI status before STOP clears it. CPU0 foreground only. */
HAL_StatusTypeDef HAL_I2C_Master_Transfer(I2C_HandleTypeDef *handle, uint16_t address,
                                          const uint8_t *tx, uint8_t *rx, uint32_t count,
                                          uint8_t send_stop, uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Master_ReleaseBus(I2C_HandleTypeDef *handle, uint32_t timeout);
/* STM32 convention: pass the 7-bit address shifted left by one (0x50 << 1). */
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *handle, uint16_t address,
                                          const uint8_t *data, uint32_t size);
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *handle, uint16_t address, uint8_t *data,
                                         uint32_t size);
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *handle, uint16_t address,
                                    uint16_t mem_address, uint32_t mem_size, const uint8_t *data,
                                    uint32_t size);
HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *handle, uint16_t address,
                                   uint16_t mem_address, uint32_t mem_size, uint8_t *data,
                                   uint32_t size);
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *handle, uint16_t address,
                                        uint32_t trials);
void HAL_I2C_MspInit(I2C_HandleTypeDef *handle);
/* Nonblocking transfers complete in TWI/DMA IRQs, without Process. Callbacks
 * run after unlocking, normally in IRQ context; keep them short/nonblocking.
 * Async startup is allowed in foreground or this handle's completion callback.
 * Abort/optional Process may invoke callbacks in their caller's context.
 * IT checks STOP with a bounded wait in the final byte IRQ (idle has no IRQ).
 * DMA completion includes both packet-engine bus completion and DMA completion. */
HAL_StatusTypeDef HAL_I2C_Master_Transmit_IT(I2C_HandleTypeDef *h, uint16_t address,
                                             const uint8_t *data, uint32_t size);
HAL_StatusTypeDef HAL_I2C_Master_Receive_IT(I2C_HandleTypeDef *h, uint16_t address, uint8_t *data,
                                            uint32_t size);
HAL_StatusTypeDef HAL_I2C_Mem_Write_IT(I2C_HandleTypeDef *h, uint16_t address, uint16_t mem,
                                       uint32_t mem_size, const uint8_t *data, uint32_t size);
HAL_StatusTypeDef HAL_I2C_Mem_Read_IT(I2C_HandleTypeDef *h, uint16_t address, uint16_t mem,
                                      uint32_t mem_size, uint8_t *data, uint32_t size);
HAL_StatusTypeDef HAL_I2C_Master_Transmit_DMA(I2C_HandleTypeDef *h, uint16_t address,
                                              const uint8_t *data, uint32_t size);
HAL_StatusTypeDef HAL_I2C_Master_Receive_DMA(I2C_HandleTypeDef *h, uint16_t address, uint8_t *data,
                                             uint32_t size);
HAL_StatusTypeDef HAL_I2C_Mem_Write_DMA(I2C_HandleTypeDef *h, uint16_t address, uint16_t mem,
                                        uint32_t mem_size, const uint8_t *data, uint32_t size);
HAL_StatusTypeDef HAL_I2C_Mem_Read_DMA(I2C_HandleTypeDef *h, uint16_t address, uint16_t mem,
                                       uint32_t mem_size, uint8_t *data, uint32_t size);
/* Optional Process-based deadline. Init sets 100 ms; set while READY.
 * Without Process no software timeout is enforced. HAL_MAX_DELAY disables it. */
HAL_StatusTypeDef HAL_I2C_SetAsyncTimeout(I2C_HandleTypeDef *h, uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Abort(I2C_HandleTypeDef *h);
/* Optional foreground timeout check / retry after DMA stop failure.
 * Normal IT/DMA completion does not require Process or reserve a timer IRQ. */
void HAL_I2C_Process(I2C_HandleTypeDef *h);
void HAL_I2C_IRQHandler(I2C_HandleTypeDef *h);
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *h);
void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *h);
void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *h);
void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *h);
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *h);
void HAL_I2C_MspDeInit(I2C_HandleTypeDef *handle);
#endif
