#include "Arduino.h"
#include "PinMux.h"

namespace
{

TIM_HandleTypeDef timer;
pin_size_t activePin = PIN_NONE;
uint64_t edges;
bool high;

void onTimer(TIM_HandleTypeDef *)
{
    if (edges != UINT64_MAX && edges == 0)
    {
        noTone(activePin);
        return;
    }
    high = !high;
    digitalWrite(activePin, high ? HIGH : LOW);
    if (edges != UINT64_MAX)
    {
        --edges;
    }
}

} // namespace

void tone(uint8_t pin, unsigned int frequency, unsigned long duration)
{
    if (!sunxi::gpio(pin).port)
    {
        return;
    }
    if (!frequency)
    {
        noTone(pin);
        return;
    }
    const uint32_t state = sunxi::saveInterrupts();
    if (activePin != PIN_NONE)
    {
        noTone(activePin);
    }
    timer.Instance = TIMER_TONE;
    timer.Init = {TIM_PRESCALER_1, (TIMER_TONE_CLOCK / 2) / frequency, TIM_MODE_CONTINUOUS};
    // Keep interrupt service time well below the half-period.
    if (timer.Init.Period >= 1200 && HAL_TIM_Base_Init(&timer) == HAL_OK)
    {
        timer.PeriodElapsedCallback = onTimer;
        activePin = pin;
        pinMode(pin, OUTPUT);
        high = false;
        digitalWrite(pin, LOW);
        edges = duration
                    ? max<uint64_t, uint64_t>(1, static_cast<uint64_t>(duration) * frequency / 500)
                    : UINT64_MAX;
        if (HAL_TIM_Base_Start_IT(&timer) != HAL_OK)
        {
            noTone(pin);
        }
    }
    sunxi::restoreInterrupts(state);
}

void noTone(uint8_t pin)
{
    const uint32_t state = sunxi::saveInterrupts();
    if (activePin == pin && activePin != PIN_NONE)
    {
        HAL_TIM_Base_DeInit(&timer);
        digitalWrite(pin, LOW);
        activePin = PIN_NONE;
    }
    sunxi::restoreInterrupts(state);
}
