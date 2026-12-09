#include "HardwareTimer.h"

namespace
{

constexpr uint32_t cyclesPerMicrosecond = R328_OSC24M_HZ / 1000000U;
constexpr uint64_t maxCycles = uint64_t{UINT32_MAX} << TIM_PRESCALER_128;

} // namespace

HardwareTimer Timer0(TIM0);
HardwareTimer Timer1(TIM1);

HardwareTimer::HardwareTimer(TIM_TypeDef *instance)
{
    _handle.Instance = instance;
    _handle.Init = {TIM_PRESCALER_1, R328_OSC24M_HZ / 1000U, TIM_MODE_CONTINUOUS};
    _handle.PeriodElapsedCallback = dispatch;
    _handle.owner = this;
}

HardwareTimer::~HardwareTimer()
{
    end();
}

bool HardwareTimer::result(HAL_StatusTypeDef status)
{
    _status = status;
    return status == HAL_OK;
}

bool HardwareTimer::setOverflow(uint64_t value, TimerFormat_t format)
{
    if (isRunning())
    {
        return result(HAL_BUSY);
    }
    if (value == 0)
    {
        return result(HAL_ERROR);
    }
    uint32_t prescale = _handle.Init.Prescaler;
    uint64_t ticks;
    switch (format)
    {
    case TICK_FORMAT:
        if (value > UINT32_MAX)
        {
            return result(HAL_ERROR);
        }
        ticks = value;
        break;
    case MICROSEC_FORMAT:
        if (value > maxCycles / cyclesPerMicrosecond)
        {
            return result(HAL_ERROR);
        }
        ticks = value * cyclesPerMicrosecond;
        prescale = TIM_PRESCALER_1;
        while (ticks > UINT32_MAX)
        {
            ticks = (ticks + 1U) / 2U;
            ++prescale;
        }
        break;
    case HERTZ_FORMAT:
        if (value > getTimerClkFreq())
        {
            return result(HAL_ERROR);
        }
        ticks = (getTimerClkFreq() + value - 1U) / value;
        prescale = TIM_PRESCALER_1;
        break;
    default:
        return result(HAL_ERROR);
    }
    _handle.Init.Period = static_cast<uint32_t>(ticks);
    _handle.Init.Prescaler = prescale;
    return result(HAL_OK);
}

uint64_t HardwareTimer::getOverflow(TimerFormat_t format) const
{
    const uint64_t cycles = uint64_t{_handle.Init.Period} << _handle.Init.Prescaler;
    switch (format)
    {
    case TICK_FORMAT:
        return _handle.Init.Period;
    case MICROSEC_FORMAT:
        return cycles / cyclesPerMicrosecond;
    case HERTZ_FORMAT:
        return getTimerClkFreq() / cycles;
    default:
        return 0;
    }
}

bool HardwareTimer::setPrescaleFactor(uint32_t factor)
{
    if (isRunning())
    {
        return result(HAL_BUSY);
    }
    if (factor == 0 || factor > 128 || (factor & (factor - 1U)) != 0)
    {
        return result(HAL_ERROR);
    }
    _handle.Init.Prescaler = __builtin_ctz(factor);
    return result(HAL_OK);
}

uint32_t HardwareTimer::getPrescaleFactor() const
{
    return 1U << _handle.Init.Prescaler;
}

uint32_t HardwareTimer::getCount() const
{
    if (_handle.State == HAL_TIM_STATE_RESET)
    {
        return 0;
    }
    const uint32_t interval = _handle.Instance->INTV;
    const uint32_t remaining = _handle.Instance->CUR;
    return remaining <= interval ? interval - remaining : 0;
}

bool HardwareTimer::setOneShot(bool enabled)
{
    if (isRunning())
    {
        return result(HAL_BUSY);
    }
    _handle.Init.Mode = enabled ? TIM_MODE_ONESHOT : TIM_MODE_CONTINUOUS;
    return result(HAL_OK);
}

bool HardwareTimer::attachInterrupt(void (*callback)())
{
    if (isRunning())
    {
        return result(HAL_BUSY);
    }
    _callback = callback;
    _callbackWithContext = nullptr;
    _context = nullptr;
    return result(HAL_OK);
}

bool HardwareTimer::attachInterrupt(void (*callback)(void *), void *context)
{
    if (isRunning())
    {
        return result(HAL_BUSY);
    }
    _callback = nullptr;
    _callbackWithContext = callback;
    _context = callback ? context : nullptr;
    return result(HAL_OK);
}

bool HardwareTimer::detachInterrupt()
{
    return attachInterrupt(nullptr);
}

void HardwareTimer::dispatch(TIM_HandleTypeDef *handle)
{
    auto &timer = *static_cast<Handle *>(handle)->owner;
    if (timer._callback)
    {
        timer._callback();
    }
    else if (timer._callbackWithContext)
    {
        timer._callbackWithContext(timer._context);
    }
}

bool HardwareTimer::resume()
{
    if (isRunning())
    {
        return result(HAL_OK);
    }
    const bool newlyClaimed = _handle.State == HAL_TIM_STATE_RESET;
    auto status = HAL_TIM_Base_Init(&_handle);
    if (status != HAL_OK)
    {
        return result(status);
    }

    // One-shot expiry needs the HAL IRQ even when no application callback is attached.
    const bool withIrq = _callback || _callbackWithContext || _handle.Init.Mode == TIM_MODE_ONESHOT;
    status = withIrq ? HAL_TIM_Base_Start_IT(&_handle) : HAL_TIM_Base_Start(&_handle);
    if (status != HAL_OK && newlyClaimed)
    {
        HAL_TIM_Base_DeInit(&_handle);
    }
    return result(status);
}

bool HardwareTimer::pause()
{
    return result(isRunning() ? HAL_TIM_Base_Stop(&_handle) : HAL_OK);
}

bool HardwareTimer::end()
{
    return result(_handle.State == HAL_TIM_STATE_RESET ? HAL_OK : HAL_TIM_Base_DeInit(&_handle));
}

bool HardwareTimer::isRunning() const
{
    return _handle.State == HAL_TIM_STATE_BUSY;
}
