#pragma once

#include "Arduino.h"

enum I2SMode
{
    I2S_PHILIPS_MODE,
    I2S_LEFT_JUSTIFIED_MODE
};

class I2SClass
{
  public:
    using Pins = sunxi::I2sPins;

    I2SClass(I2S_TypeDef *instance, Pins pins);
    bool setPins(Pins pins);
    bool setPins(uint8_t bclk, uint8_t lrck, uint8_t dout, uint8_t din = PIN_NONE,
                 uint8_t mclk = PIN_NONE);
    bool begin(I2SMode mode, uint32_t sampleRate, uint32_t sampleBits);
    bool begin(const I2S_InitTypeDef &config);
    void end();

    // Count is the number of 32-bit slots, interleaved left/right.
    size_t write(const uint32_t *samples, size_t count);
    size_t read(uint32_t *samples, size_t count);
    size_t transfer(const uint32_t *tx, uint32_t *rx, size_t count);
    HAL_StatusTypeDef status() const
    {
        return _status;
    }

  private:
    void releasePins();

    I2S_HandleTypeDef _handle{};
    Pins _pins;
    HAL_StatusTypeDef _status = HAL_ERROR;
    bool _begun = false, _tx = false, _rx = false, _mclk = false;
};

using SunxiI2S = I2SClass;

extern I2SClass I2S;
extern I2SClass I2SAudio1;
extern I2SClass I2SAudio2;
