#include <Arduino.h>
#include <HardwareTimer.h>

volatile uint32_t periodicEvents;
volatile bool singleEvent;

void onPeriod()
{
    ++periodicEvents;
}

void onOneShot()
{
    singleEvent = true;
}

void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(115200);

    Timer0.setOverflow(2, HERTZ_FORMAT);
    Timer0.attachInterrupt(onPeriod);
    if (!Timer0.resume())
    {
        Serial.println(F("TIM0 start failed"));
    }

    Timer1.setOverflow(2000000, MICROSEC_FORMAT);
    Timer1.setOneShot();
    Timer1.attachInterrupt(onOneShot);
    if (!Timer1.resume())
    {
        Serial.println(F("TIM1 start failed"));
    }
}

void loop()
{
    digitalWrite(LED_BUILTIN, periodicEvents & 1U ? HIGH : LOW);
    if (singleEvent)
    {
        singleEvent = false;
        Timer1.end();
        Serial.println(F("TIM1 one-shot complete"));
    }
}
