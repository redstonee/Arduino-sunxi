#include "Wire.h"

TwoWire::TwoWire(I2C_TypeDef *instance, sunxi::AlternatePin sda, sunxi::AlternatePin scl)
    : _sda(sda), _scl(scl)
{
    _handle.Instance = instance;
    _handle.Init = {100000, I2C_ADDRESSINGMODE_7BIT};
}

bool TwoWire::setPins(uint8_t sda, uint8_t scl)
{
    if (_begun)
    {
        return false;
    }
    const auto *pins = sunxi::i2cPins(_handle.Instance, sda, scl);
    if (!pins)
    {
        return false;
    }
    _sda = pins->sda;
    _scl = pins->scl;
    return true;
}

void TwoWire::begin()
{
    end();
    if (!sunxi::alternate(_sda) || !sunxi::alternate(_scl) || HAL_I2C_Init(&_handle) != HAL_OK)
    {
        sunxi::release(_sda);
        sunxi::release(_scl);
        return;
    }
    _begun = true;
    _timeoutFlag = false;
}

void TwoWire::end()
{
    if (!_begun)
    {
        return;
    }
    releaseBus();
    HAL_I2C_DeInit(&_handle);
    sunxi::release(_sda);
    sunxi::release(_scl);
    _begun = false;
    _transmitting = false;
    _txCount = _rxCount = _readAt = 0;
}

void TwoWire::setClock(uint32_t frequency)
{
    if (frequency == 0 || frequency > 400000 || _handle.BusHeld)
    {
        return;
    }
    const uint32_t oldClock = _handle.Init.ClockSpeed;
    _handle.Init.ClockSpeed = frequency;
    if (_begun && HAL_I2C_Init(&_handle) != HAL_OK)
    {
        _handle.Init.ClockSpeed = oldClock;
        HAL_I2C_Init(&_handle);
    }
}

void TwoWire::setWireTimeout(uint32_t us, bool reset)
{
    _timeout = us ? (us - 1) / 1000 + 1 : HAL_MAX_DELAY;
    _reset = reset;
}

void TwoWire::beginTransmission(uint8_t address)
{
    _address = address;
    _txCount = 0;
    _overflow = false;
    _transmitting = true;
    clearWriteError();
}

size_t TwoWire::write(uint8_t byte)
{
    return write(&byte, 1);
}

size_t TwoWire::write(const uint8_t *data, size_t size)
{
    if (!_transmitting || !data || !size)
    {
        return 0;
    }
    const size_t count = min(size, sizeof(_tx) - _txCount);
    memcpy(_tx + _txCount, data, count);
    _txCount += count;
    if (count != size)
    {
        _overflow = true;
        setWriteError();
    }
    return count;
}

uint8_t TwoWire::endTransmission(bool stop)
{
    if (!_transmitting)
    {
        return 4;
    }
    _transmitting = false;
    if (_overflow)
    {
        releaseBus();
        return 1;
    }
    return transfer(_address, _tx, nullptr, _txCount, stop);
}

size_t TwoWire::requestFrom(uint8_t address, size_t count, bool stop)
{
    _readAt = _rxCount = 0;
    if (count == 0)
    {
        if (stop)
        {
            releaseBus();
        }
        return 0;
    }
    count = min(count, sizeof(_rx));
    if (transfer(address, nullptr, _rx, count, stop) == 0)
    {
        _rxCount = count;
    }
    return _rxCount;
}

uint8_t TwoWire::transfer(uint8_t address, const uint8_t *tx, uint8_t *rx, size_t count, bool stop)
{
    if (!_begun || _handle.State == HAL_I2C_STATE_RESET)
    {
        return 4;
    }
    if (address > 0x7F)
    {
        releaseBus();
        return 4;
    }
    const auto status =
        HAL_I2C_Master_Transfer(&_handle, address << 1, tx, rx, count, stop, _timeout);
    if (status == HAL_OK)
    {
        return 0;
    }
    if (status == HAL_BUSY)
    {
        return 4;
    }
    const uint8_t nack = _handle.NackState;
    if (status == HAL_TIMEOUT || (_handle.ErrorCode & HAL_I2C_ERROR_TIMEOUT))
    {
        _timeoutFlag = true;
        if (_reset)
        {
            HAL_I2C_Init(&_handle);
        }
        return 5;
    }
    if (nack == 0x20 || nack == 0x48)
    {
        return 2;
    }
    if (nack == 0x30)
    {
        return 3;
    }
    return 4;
}

void TwoWire::releaseBus()
{
    if (_begun && HAL_I2C_Master_ReleaseBus(&_handle, _timeout) == HAL_TIMEOUT)
    {
        _timeoutFlag = true;
        if (_reset)
        {
            HAL_I2C_Init(&_handle);
        }
    }
}

int TwoWire::available()
{
    return _rxCount - _readAt;
}
int TwoWire::peek()
{
    return available() ? _rx[_readAt] : -1;
}
int TwoWire::read()
{
    return available() ? _rx[_readAt++] : -1;
}

void TwoWire::flush()
{
    releaseBus();
    _readAt = _rxCount = 0;
}
