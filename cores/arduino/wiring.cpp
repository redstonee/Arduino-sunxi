#include "Arduino.h"
#include "USBPoll.h"

__attribute__((weak)) void sunxi::pollUSB() {}

__attribute__((weak)) void yield()
{
    sunxi::pollUSB();
}

uint8_t shiftIn(pin_size_t data, pin_size_t clock, BitOrder order)
{
    uint8_t value = 0;
    for (unsigned int i = 0; i < 8; ++i)
    {
        digitalWrite(clock, HIGH);
        if (digitalRead(data) == HIGH)
        {
            value |= 1U << (order == LSBFIRST ? i : 7 - i);
        }
        digitalWrite(clock, LOW);
    }
    return value;
}

void shiftOut(pin_size_t data, pin_size_t clock, BitOrder order, uint8_t value)
{
    for (unsigned int i = 0; i < 8; ++i)
    {
        digitalWrite(data, value & (1U << (order == LSBFIRST ? i : 7 - i)) ? HIGH : LOW);
        digitalWrite(clock, HIGH);
        digitalWrite(clock, LOW);
    }
}

void randomSeed(unsigned long seed)
{
    if (seed != 0)
    {
        srandom(seed);
    }
}

long random(long upper)
{
    return upper > 0 ? ::random() % upper : 0;
}

long random(long lower, long upper)
{
    if (upper <= lower)
    {
        return lower;
    }
    const auto span = static_cast<unsigned long>(upper) - static_cast<unsigned long>(lower);
    return static_cast<long>(static_cast<unsigned long>(lower) + ::random() % span);
}
