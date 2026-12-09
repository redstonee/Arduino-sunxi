#include "Arduino.h"
#include "SunxiHAL.h"

namespace
{

constexpr uint32_t cyclesPerMicrosecond = sunxi::counterFrequency / 1000000;
uint64_t epoch;

unsigned long measurePulse(pin_size_t pin, uint8_t state, unsigned long timeout)
{
    if (state != LOW && state != HIGH)
    {
        return 0;
    }
    const uint64_t start = sunxi::readCounter();
    const uint64_t limit = static_cast<uint64_t>(timeout) * cyclesPerMicrosecond;
    auto expired = [=] { return sunxi::readCounter() - start >= limit; };

    while (digitalRead(pin) == state)
    {
        if (expired())
        {
            return 0;
        }
    }
    while (digitalRead(pin) != state)
    {
        if (expired())
        {
            return 0;
        }
    }
    const uint64_t leading = sunxi::readCounter();
    while (digitalRead(pin) == state)
    {
        if (expired())
        {
            return 0;
        }
    }
    const uint64_t trailing = sunxi::readCounter();
    return trailing - start < limit ? (trailing - leading) / cyclesPerMicrosecond : 0;
}

} // namespace

void init()
{
    if (HAL_Init() != HAL_OK || sunxi::initBusClock() != HAL_OK)
    {
        sunxi::disableInterrupts();
        for (;;)
        {
            sunxi::waitForInterrupt();
        }
    }
    SystemCoreClockUpdate();
    epoch = sunxi::readCounter();
}

unsigned long millis()
{
    return (sunxi::readCounter() - epoch) / (cyclesPerMicrosecond * 1000);
}

unsigned long micros()
{
    return (sunxi::readCounter() - epoch) / cyclesPerMicrosecond;
}

void delay(unsigned long milliseconds)
{
    const uint64_t start = sunxi::readCounter();
    const uint64_t limit = static_cast<uint64_t>(milliseconds) * cyclesPerMicrosecond * 1000;
    while (sunxi::readCounter() - start < limit)
    {
        yield();
    }
}

void delayMicroseconds(unsigned int microseconds)
{
    const uint64_t start = sunxi::readCounter();
    const uint64_t limit = static_cast<uint64_t>(microseconds) * cyclesPerMicrosecond;
    while (sunxi::readCounter() - start < limit)
    {
    }
}

void interrupts()
{
    sunxi::enableInterrupts();
}
void noInterrupts()
{
    sunxi::disableInterrupts();
}

unsigned long pulseIn(pin_size_t pin, uint8_t state, unsigned long timeout)
{
    return measurePulse(pin, state, timeout);
}

unsigned long pulseInLong(pin_size_t pin, uint8_t state, unsigned long timeout)
{
    return measurePulse(pin, state, timeout);
}
