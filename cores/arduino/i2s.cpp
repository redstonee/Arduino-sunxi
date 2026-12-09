#include "I2S.h"

I2SClass::I2SClass(I2S_TypeDef *instance, Pins pins) : _pins(pins)
{
    _handle.Instance = instance;
}

bool I2SClass::setPins(Pins pins)
{
    if (_begun)
    {
        return false;
    }
    _pins = pins;
    return true;
}

bool I2SClass::setPins(uint8_t bclk, uint8_t lrck, uint8_t dout, uint8_t din, uint8_t mclk)
{
    const auto *route = sunxi::i2sPins(_handle.Instance, bclk, lrck, dout, din, mclk);
    if (!route)
    {
        return false;
    }
    auto pins = *route;
    pins.dout.pin = dout;
    pins.din.pin = din;
    pins.mclk.pin = mclk;
    return setPins(pins);
}

bool I2SClass::begin(I2SMode mode, uint32_t rate, uint32_t bits)
{
    if (mode != I2S_PHILIPS_MODE && mode != I2S_LEFT_JUSTIFIED_MODE)
    {
        return false;
    }
    return begin({I2S_MODE_MASTER_TX, static_cast<uint32_t>(mode), bits, 32, rate,
                  I2S_MCLKOUTPUT_DISABLE, 256});
}

bool I2SClass::begin(const I2S_InitTypeDef &config)
{
    end();
    if (!config.AudioFreq || config.Mode > I2S_MODE_SLAVE_TX_RX)
    {
        return false;
    }
    const uint32_t family =
        config.AudioFreq % 11025 == 0 ? RCC_AUDIO_FAMILY_44K1 : RCC_AUDIO_FAMILY_48K;
    _status = HAL_RCC_AudioPLL_Config(family);
    if (_status != HAL_OK)
    {
        return false;
    }

    _handle.Init = config;
    _tx = config.Mode != I2S_MODE_MASTER_RX && config.Mode != I2S_MODE_SLAVE_RX;
    _rx = config.Mode != I2S_MODE_MASTER_TX && config.Mode != I2S_MODE_SLAVE_TX;
    _mclk = config.MCLKOutput != I2S_MCLKOUTPUT_DISABLE;
    if (_pins.bclk.pin == PIN_NONE || _pins.lrck.pin == PIN_NONE ||
        (_tx && _pins.dout.pin == PIN_NONE) || (_rx && _pins.din.pin == PIN_NONE) ||
        (_mclk && _pins.mclk.pin == PIN_NONE))
    {
        _status = HAL_ERROR;
        return false;
    }
    if (!sunxi::alternate(_pins.bclk) || !sunxi::alternate(_pins.lrck) ||
        (_tx && !sunxi::alternate(_pins.dout)) || (_rx && !sunxi::alternate(_pins.din)) ||
        (_mclk && !sunxi::alternate(_pins.mclk)))
    {
        releasePins();
        _status = HAL_ERROR;
        return false;
    }
    _status = HAL_I2S_Init(&_handle);
    if (_status != HAL_OK)
    {
        HAL_I2S_DeInit(&_handle);
        releasePins();
        return false;
    }
    _begun = true;
    return true;
}

void I2SClass::releasePins()
{
    sunxi::release(_pins.bclk);
    sunxi::release(_pins.lrck);
    if (_tx)
    {
        sunxi::release(_pins.dout);
    }
    if (_rx)
    {
        sunxi::release(_pins.din);
    }
    if (_mclk)
    {
        sunxi::release(_pins.mclk);
    }
}

void I2SClass::end()
{
    if (!_begun)
    {
        return;
    }
    _status = HAL_I2S_DeInit(&_handle);
    if (_status == HAL_OK)
    {
        releasePins();
        _begun = false;
    }
}

size_t I2SClass::write(const uint32_t *samples, size_t count)
{
    if (!_begun || !_tx || !samples)
    {
        return 0;
    }
    _status = HAL_I2S_Transmit(&_handle, samples, count);
    return _status == HAL_OK ? count : 0;
}

size_t I2SClass::read(uint32_t *samples, size_t count)
{
    if (!_begun || !_rx || !samples)
    {
        return 0;
    }
    _status = HAL_I2S_Receive(&_handle, samples, count);
    return _status == HAL_OK ? count : 0;
}

size_t I2SClass::transfer(const uint32_t *tx, uint32_t *rx, size_t count)
{
    if (!_begun || !_tx || !_rx || !tx || !rx)
    {
        return 0;
    }
    _status = HAL_I2S_TransmitReceive(&_handle, tx, rx, count);
    return _status == HAL_OK ? count : 0;
}
