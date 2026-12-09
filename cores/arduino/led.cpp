#include "LEDStrip.h"

bool SunxiLEDStrip::begin(uint32_t *pixels, size_t count, uint8_t pin)
{
    if (!pixels || count == 0 || count > LEDC_MAX_LEDS)
    {
        return false;
    }
    const auto *route = sunxi::ledcPin(pin);
    if (!route)
    {
        return false;
    }

    end();
    _pin = *route;
    _handle.Instance = LEDC_INSTANCE;
    _handle.Init = {count, 7, 23, 23, 7, 300, 50};
    if (!sunxi::alternate(_pin) || HAL_LEDC_Init(&_handle) != HAL_OK)
    {
        sunxi::release(_pin);
        return false;
    }
    _pixels = pixels;
    return true;
}

void SunxiLEDStrip::end()
{
    if (!_pixels)
    {
        return;
    }
    HAL_LEDC_DeInit(&_handle);
    sunxi::release(_pin);
    _pixels = nullptr;
}

bool SunxiLEDStrip::show()
{
    if (!_pixels)
    {
        return false;
    }
    if (_handle.State == HAL_LEDC_STATE_RESET && HAL_LEDC_Init(&_handle) != HAL_OK)
    {
        return false;
    }
    return HAL_LEDC_Transmit(&_handle, _pixels, _handle.Init.LEDCount) == HAL_OK;
}

void SunxiLEDStrip::setPixelColor(size_t index, uint8_t red, uint8_t green, uint8_t blue)
{
    if (_pixels && index < _handle.Init.LEDCount)
    {
        _pixels[index] = HAL_LEDC_ColorRGB(red, green, blue);
    }
}

void SunxiLEDStrip::clear()
{
    if (_pixels)
    {
        memset(_pixels, 0, _handle.Init.LEDCount * sizeof(*_pixels));
    }
}
