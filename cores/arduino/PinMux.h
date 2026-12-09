#pragma once

#include "SunxiHAL.h"
#include "pins_arduino.h"

namespace sunxi
{

struct Pin
{
    GPIO_TypeDef *port;
    uint32_t mask;
    uint8_t interruptMux = PIN_NONE;
};

struct AlternatePin
{
    uint8_t pin;
    uint8_t mux;
};

struct UartPins
{
    AlternatePin tx, rx;
};

struct SpiPins
{
    AlternatePin sck, miso, mosi;
};

struct I2cPins
{
    AlternatePin sda, scl;
};

struct I2sPins
{
    AlternatePin bclk, lrck, dout, din, mclk;
};

struct PwmPin
{
    AlternatePin pin;
    uint8_t channel;
};

struct SdioPin
{
    AlternatePin pin;
    uint32_t pull;
};

// The selected variant supplies the GPIO layout and peripheral routes.
Pin gpio(uint8_t pin);
const UartPins *uartPins(UART_TypeDef *instance, uint8_t rx, uint8_t tx);
const SpiPins *spiPins(SPI_TypeDef *instance, uint8_t sck, uint8_t miso, uint8_t mosi);
const I2cPins *i2cPins(I2C_TypeDef *instance, uint8_t sda, uint8_t scl);
const I2sPins *i2sPins(I2S_TypeDef *instance, uint8_t bclk, uint8_t lrck, uint8_t dout, uint8_t din,
                       uint8_t mclk);
const PwmPin *pwmPin(uint8_t pin);
const AlternatePin *ledcPin(uint8_t pin);
extern const uint8_t adcPins[NUM_ANALOG_INPUTS];
extern const SdioPin sdioPins[6];

bool alternate(AlternatePin pin, uint32_t pull = GPIO_NOPULL);
void release(AlternatePin pin);
void disablePWM(uint8_t pin);

} // namespace sunxi
