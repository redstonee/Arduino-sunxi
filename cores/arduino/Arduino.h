#pragma once

#include "api/ArduinoAPI.h"
#include "pins_arduino.h"

#define NOT_AN_INTERRUPT (-1)
#define NOT_A_PIN PIN_NONE
#define DEFAULT 0
#define AR_DEFAULT DEFAULT

#ifdef __cplusplus
extern "C"
{
#endif
    void interrupts(void);
    void noInterrupts(void);
    void analogReadResolution(int bits);
    void analogWriteResolution(int bits);
    int digitalPinToInterrupt(pin_size_t pin);
    bool digitalPinHasPWM(pin_size_t pin);
    pin_size_t analogInputToDigitalPin(int channel);
    void setup1(void);
    void loop1(void);
#ifdef __cplusplus
}
#include "api/HardwareSerial.h"
#include "variant.h"
using namespace arduino;
#endif
