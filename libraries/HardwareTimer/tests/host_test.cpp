#include "HardwareTimer.h"

#include <cassert>

namespace
{
TIM_HandleTypeDef *owners[2]{};
bool failStart;
bool irqEnabled;

void tick(void *count)
{
    ++*static_cast<unsigned int *>(count);
}
} // namespace

HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *handle)
{
    auto &owner = owners[handle->Instance == TIM0 ? 0 : 1];
    if (owner && owner != handle)
    {
        return HAL_BUSY;
    }
    owner = handle;
    handle->State = HAL_TIM_STATE_READY;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_Base_Start(TIM_HandleTypeDef *handle)
{
    irqEnabled = false;
    if (failStart)
    {
        return HAL_TIMEOUT;
    }
    handle->State = HAL_TIM_STATE_BUSY;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *handle)
{
    const auto result = HAL_TIM_Base_Start(handle);
    irqEnabled = result == HAL_OK;
    return result;
}

HAL_StatusTypeDef HAL_TIM_Base_Stop(TIM_HandleTypeDef *handle)
{
    handle->State = HAL_TIM_STATE_READY;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_Base_DeInit(TIM_HandleTypeDef *handle)
{
    owners[handle->Instance == TIM0 ? 0 : 1] = nullptr;
    handle->State = HAL_TIM_STATE_RESET;
    return HAL_OK;
}

int main()
{
    HardwareTimer timer(TIM0), duplicate(TIM0);
    unsigned int callbacks = 0;
    assert(timer.setOverflow(1000, MICROSEC_FORMAT));
    assert(timer.getOverflow() == 24000 && timer.getOverflow(HERTZ_FORMAT) == 1000);
    assert(timer.setOverflow(200000001, MICROSEC_FORMAT));
    assert(timer.getPrescaleFactor() == 2 && timer.getOverflow(MICROSEC_FORMAT) == 200000001);
    constexpr auto maximumUs = (uint64_t{UINT32_MAX} * 128) / 24;
    assert(timer.setOverflow(maximumUs, MICROSEC_FORMAT));
    assert(timer.getPrescaleFactor() == 128);
    assert(!timer.setOverflow(maximumUs + 1, MICROSEC_FORMAT) && timer.lastStatus() == HAL_ERROR);
    assert(!timer.setOverflow(0) && !timer.setOverflow(24000001, HERTZ_FORMAT));
    assert(timer.setPrescaleFactor(8) && !timer.setPrescaleFactor(3));
    assert(timer.setOverflow(3000) && timer.getOverflow(MICROSEC_FORMAT) == 1000);

    assert(timer.attachInterrupt(tick, &callbacks));
    failStart = true;
    assert(!timer.resume() && timer.lastStatus() == HAL_TIMEOUT && !owners[0]);
    failStart = false;
    assert(timer.resume() && timer.isRunning() && irqEnabled);
    assert(!timer.setOneShot() && timer.lastStatus() == HAL_BUSY);
    assert(!duplicate.resume() && duplicate.lastStatus() == HAL_BUSY);
    auto *handle = owners[0];
    handle->PeriodElapsedCallback(handle);
    assert(callbacks == 1);
    assert(timer.pause() && !timer.isRunning() && owners[0] == handle);
    assert(!duplicate.resume());

    assert(timer.setOneShot() && timer.detachInterrupt());
    assert(timer.resume() && irqEnabled);
    assert(handle->Init.Mode == TIM_MODE_ONESHOT);
    handle->State = HAL_TIM_STATE_READY; // HAL stops a one-shot before dispatch.
    handle->PeriodElapsedCallback(handle);
    assert(callbacks == 1 && !timer.isRunning());
    assert(timer.resume() && timer.end() && !owners[0]);
    assert(duplicate.resume() && !irqEnabled);
    assert(duplicate.end());
}
