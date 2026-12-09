#include "Arduino.h"
#include "PinMux.h"

namespace
{

struct Interrupt
{
    voidFuncPtr simple;
    voidFuncPtrParam withArgument;
    void *argument;
};
Interrupt handlers[NUM_DIGITAL_PINS];
bool openDrain[NUM_DIGITAL_PINS];

void configure(sunxi::Pin pin, uint32_t mode, uint32_t pull)
{
    GPIO_InitTypeDef config{pin.mask, mode, pull, GPIO_DRIVE_LEVEL1, 0};
    HAL_GPIO_Init(pin.port, &config);
}

void dispatch(void *context)
{
    auto &handler = *static_cast<Interrupt *>(context);
    if (handler.simple)
    {
        handler.simple();
    }
    else if (handler.withArgument)
    {
        handler.withArgument(handler.argument);
    }
}

void configureInterrupt(pin_size_t number, Interrupt handler, PinStatus mode)
{
    const auto pin = sunxi::gpio(number);
    if (pin.interruptMux == PIN_NONE)
    {
        return;
    }
    uint32_t trigger;
    switch (mode)
    {
    case RISING:
        trigger = GPIO_EXTI_RISING;
        break;
    case FALLING:
        trigger = GPIO_EXTI_FALLING;
        break;
    case CHANGE:
        trigger = GPIO_EXTI_BOTH;
        break;
    case HIGH:
        trigger = GPIO_EXTI_HIGH;
        break;
    case LOW:
        trigger = GPIO_EXTI_LOW;
        break;
    default:
        return;
    }
    const uint32_t state = sunxi::saveInterrupts();
    const uint32_t pull = HAL_GPIO_GetPull(pin.port, pin.mask);
    detachInterrupt(number);
    const GPIO_EXTI_InitTypeDef config{pin.mask, trigger, pull};
    if (HAL_GPIO_EXTI_InitMux(pin.port, &config, pin.interruptMux) == HAL_OK)
    {
        handlers[number] = handler;
        HAL_GPIO_EXTI_SetCallback(pin.port, pin.mask, dispatch, &handlers[number]);
    }
    sunxi::restoreInterrupts(state);
}

} // namespace

bool sunxi::alternate(AlternatePin pin, uint32_t pull)
{
    if (pin.pin == PIN_NONE)
    {
        return true;
    }
    const auto io = gpio(pin.pin);
    if (!io.port)
    {
        return false;
    }
    pinMode(pin.pin, INPUT);
    const GPIO_InitTypeDef config{io.mask, GPIO_MODE_AF_PP, pull, GPIO_DRIVE_LEVEL1, pin.mux};
    return HAL_GPIO_Init(io.port, &config) == HAL_OK;
}

void sunxi::release(AlternatePin pin)
{
    if (pin.pin != PIN_NONE)
    {
        pinMode(pin.pin, INPUT);
    }
}

void pinMode(pin_size_t number, PinMode mode)
{
    const auto pin = sunxi::gpio(number);
    if (!pin.port || mode < INPUT || mode > OUTPUT_OPENDRAIN)
    {
        return;
    }
    const uint32_t state = sunxi::saveInterrupts();
    detachInterrupt(number);
    sunxi::disablePWM(number);
    openDrain[number] = mode == OUTPUT_OPENDRAIN;
    if (openDrain[number])
    {
        HAL_GPIO_WritePin(pin.port, pin.mask, GPIO_PIN_RESET);
    }
    const uint32_t pull = mode == INPUT_PULLUP     ? GPIO_PULLUP
                          : mode == INPUT_PULLDOWN ? GPIO_PULLDOWN
                                                   : GPIO_NOPULL;
    configure(pin, mode == OUTPUT ? GPIO_MODE_OUTPUT_PP : GPIO_MODE_INPUT, pull);
    sunxi::restoreInterrupts(state);
}

void digitalWrite(pin_size_t number, PinStatus status)
{
    const auto pin = sunxi::gpio(number);
    if (!pin.port || (status != HIGH && status != LOW))
    {
        return;
    }
    const uint32_t state = sunxi::saveInterrupts();
    sunxi::disablePWM(number);
    if (openDrain[number])
    {
        configure(pin, status == HIGH ? GPIO_MODE_INPUT : GPIO_MODE_OUTPUT_PP, GPIO_NOPULL);
    }
    else if (HAL_GPIO_GetMux(pin.port, pin.mask) == GPIO_MODE_INPUT)
    {
        configure(pin, GPIO_MODE_INPUT, status == HIGH ? GPIO_PULLUP : GPIO_NOPULL);
    }
    else
    {
        HAL_GPIO_WritePin(pin.port, pin.mask, status == HIGH ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
    sunxi::restoreInterrupts(state);
}

PinStatus digitalRead(pin_size_t number)
{
    const auto pin = sunxi::gpio(number);
    return pin.port && HAL_GPIO_ReadPin(pin.port, pin.mask) == GPIO_PIN_SET ? HIGH : LOW;
}

int digitalPinToInterrupt(pin_size_t number)
{
    const auto pin = sunxi::gpio(number);
    return pin.interruptMux != PIN_NONE ? number : NOT_AN_INTERRUPT;
}

void attachInterrupt(pin_size_t number, voidFuncPtr callback, PinStatus mode)
{
    if (callback)
    {
        configureInterrupt(number, {callback, nullptr, nullptr}, mode);
    }
    else
    {
        detachInterrupt(number);
    }
}

void attachInterruptParam(pin_size_t number, voidFuncPtrParam callback, PinStatus mode, void *arg)
{
    if (callback)
    {
        configureInterrupt(number, {nullptr, callback, arg}, mode);
    }
    else
    {
        detachInterrupt(number);
    }
}

void detachInterrupt(pin_size_t number)
{
    if (digitalPinToInterrupt(number) == NOT_AN_INTERRUPT)
    {
        return;
    }
    const uint32_t state = sunxi::saveInterrupts();
    if (handlers[number].simple || handlers[number].withArgument)
    {
        const auto pin = sunxi::gpio(number);
        const uint32_t pull = HAL_GPIO_GetPull(pin.port, pin.mask);
        HAL_GPIO_EXTI_DeInit(pin.port, pin.mask);
        handlers[number] = {};
        configure(pin, GPIO_MODE_INPUT, pull);
    }
    sunxi::restoreInterrupts(state);
}
