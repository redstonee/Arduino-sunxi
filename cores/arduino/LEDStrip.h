#pragma once

#include "Arduino.h"

class SunxiLEDStrip
{
  public:
    // Caller-owned pixels each contain 0x00GGRRBB. Initialize the frame before show().
    bool begin(uint32_t *pixels, size_t count, uint8_t pin = PIN_LEDC);
    void end();
    bool show();
    void setPixelColor(size_t index, uint8_t red, uint8_t green, uint8_t blue);
    void clear();

  private:
    LEDC_HandleTypeDef _handle{};
    uint32_t *_pixels = nullptr;
    sunxi::AlternatePin _pin{PIN_NONE, 0};
};

extern SunxiLEDStrip LEDStrip;
