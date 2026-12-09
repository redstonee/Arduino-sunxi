#include "Arduino.h"
#include "PinMux.h"

namespace
{

constexpr uint32_t pwmFrequency = 500;
constexpr uint32_t pwmCycles = HAL_PWM_CLOCK_HZ / pwmFrequency;

uint32_t pwmEnabled;
int inputBits = 10;
int outputBits = 8;

} // namespace

bool digitalPinHasPWM(pin_size_t pin)
{
    return sunxi::pwmPin(pin) != nullptr;
}

void sunxi::disablePWM(uint8_t pin)
{
    const auto *route = pwmPin(pin);
    if (!route)
    {
        return;
    }
    const auto channel = route->channel;
    const uint32_t mask = 1U << channel;
    if (!(pwmEnabled & mask))
    {
        return;
    }
    pwmEnabled &= ~mask;
    HAL_PWM_Stop(channel);
    const auto io = gpio(pin);
    const GPIO_InitTypeDef config{io.mask, GPIO_MODE_OUTPUT_PP, GPIO_NOPULL, GPIO_DRIVE_LEVEL1, 0};
    HAL_GPIO_Init(io.port, &config);
}

void analogWriteResolution(int bits)
{
    if (bits >= 1 && bits <= 16)
    {
        outputBits = bits;
    }
}

void analogWrite(pin_size_t pin, int value)
{
    if (!sunxi::gpio(pin).port)
    {
        return;
    }
    const int fullScale = (1U << outputBits) - 1;
    const auto *route = sunxi::pwmPin(pin);
    if (!route || value <= 0 || value >= fullScale)
    {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, value > fullScale / 2 ? HIGH : LOW);
        return;
    }
    const uint32_t state = sunxi::saveInterrupts();
    const auto channel = route->channel;
    const uint32_t mask = 1U << channel;
    if ((pwmEnabled & mask) == 0 && !sunxi::alternate(route->pin))
    {
        sunxi::restoreInterrupts(state);
        return;
    }
    const uint32_t active = (static_cast<uint64_t>(value) * pwmCycles + fullScale / 2) / fullScale;
    if (HAL_PWM_Start(channel, pwmCycles, active) == HAL_OK)
    {
        pwmEnabled |= mask;
    }
    else if ((pwmEnabled & mask) == 0)
    {
        sunxi::release(route->pin);
    }
    sunxi::restoreInterrupts(state);
}

pin_size_t analogInputToDigitalPin(int channel)
{
    return channel >= 0 && channel < NUM_ANALOG_INPUTS ? sunxi::adcPins[channel]
                                                       : static_cast<pin_size_t>(PIN_NONE);
}

void analogReadResolution(int bits)
{
    if (bits >= 1 && bits <= 16)
    {
        inputBits = bits;
    }
}

void analogReference(uint8_t)
{
    // The HAL uses the device's fixed ADC reference.
}

int analogRead(pin_size_t pin)
{
    if (pin < NUM_ANALOG_INPUTS)
    {
        pin = analogInputToDigitalPin(pin);
    }
    uint8_t channel = 0;
    while (channel < NUM_ANALOG_INPUTS && sunxi::adcPins[channel] != pin)
    {
        ++channel;
    }
    if (pin == PIN_NONE || channel == NUM_ANALOG_INPUTS)
    {
        return 0;
    }

    uint16_t sample;
    if (HAL_ADC_ReadChannel(channel, &sample) != HAL_OK)
    {
        return 0;
    }
    return inputBits < ADC_RESOLUTION ? sample >> (ADC_RESOLUTION - inputBits)
                                      : sample << (inputBits - ADC_RESOLUTION);
}
