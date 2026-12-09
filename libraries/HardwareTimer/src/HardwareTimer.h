#pragma once

#include "SunxiHAL.h"

enum TimerFormat_t
{
    TICK_FORMAT,
    MICROSEC_FORMAT,
    HERTZ_FORMAT
};

class HardwareTimer
{
  public:
    explicit HardwareTimer(TIM_TypeDef *instance);
    ~HardwareTimer();
    HardwareTimer(const HardwareTimer &) = delete;
    HardwareTimer &operator=(const HardwareTimer &) = delete;

    bool setOverflow(uint64_t value, TimerFormat_t format = TICK_FORMAT);
    uint64_t getOverflow(TimerFormat_t format = TICK_FORMAT) const;
    bool setPrescaleFactor(uint32_t factor);
    uint32_t getPrescaleFactor() const;
    constexpr uint32_t getTimerClkFreq() const
    {
        return R328_OSC24M_HZ;
    }
    uint32_t getCount() const;
    bool setOneShot(bool enabled = true);

    bool attachInterrupt(void (*callback)());
    bool attachInterrupt(void (*callback)(void *), void *context);
    bool detachInterrupt();

    bool resume();
    bool pause();
    bool end();
    bool isRunning() const;
    HAL_StatusTypeDef lastStatus() const
    {
        return _status;
    }

  private:
    struct Handle : TIM_HandleTypeDef
    {
        HardwareTimer *owner;
    };

    bool result(HAL_StatusTypeDef status);
    static void dispatch(TIM_HandleTypeDef *handle);

    Handle _handle{};
    void (*_callback)() = nullptr;
    void (*_callbackWithContext)(void *) = nullptr;
    void *_context = nullptr;
    HAL_StatusTypeDef _status = HAL_OK;
};

extern HardwareTimer Timer0;
extern HardwareTimer Timer1;
