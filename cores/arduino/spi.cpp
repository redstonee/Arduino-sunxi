#include "SPI.h"

arduino::SPIClass::SPIClass(SPI_TypeDef *instance, sunxi::AlternatePin sck,
                            sunxi::AlternatePin miso, sunxi::AlternatePin mosi)
    : _sck(sck), _miso(miso), _mosi(mosi)
{
    _handle.Instance = instance;
}

bool arduino::SPIClass::setPins(uint8_t sck, uint8_t miso, uint8_t mosi)
{
    if (_begun)
    {
        return false;
    }
    const auto *pins = sunxi::spiPins(_handle.Instance, sck, miso, mosi);
    if (!pins)
    {
        return false;
    }
    _sck = pins->sck;
    _miso = pins->miso;
    _mosi = pins->mosi;
    return true;
}

void arduino::SPIClass::begin()
{
    if (_begun)
    {
        return;
    }
    if (!sunxi::alternate(_sck) || !sunxi::alternate(_miso) || !sunxi::alternate(_mosi))
    {
        return;
    }
    _begun = true;
    configure(SPISettings{});
    if (!_usable)
    {
        end();
    }
}

void arduino::SPIClass::end()
{
    if (!_begun)
    {
        return;
    }
    HAL_SPI_DeInit(&_handle);
    sunxi::release(_sck);
    sunxi::release(_miso);
    sunxi::release(_mosi);
    _begun = _usable = false;
    endTransaction();
}

void arduino::SPIClass::configure(const SPISettings &settings)
{
    const auto mode = settings.getDataMode();
    const auto order = settings.getBitOrder();
    if (settings.getBusMode() != SPI_CONTROLLER || mode < SPI_MODE0 || mode > SPI_MODE3 ||
        (order != LSBFIRST && order != MSBFIRST))
    {
        _status = HAL_ERROR;
        _usable = false;
        return;
    }
    if (_handle.State == HAL_SPI_STATE_READY && settings == _settings)
    {
        _status = HAL_OK;
    }
    else if (_handle.State == HAL_SPI_STATE_READY && mode == _settings.getDataMode() &&
             order == _settings.getBitOrder())
    {
        _status = HAL_SPI_SetBaudRate(&_handle, settings.getClockFreq());
    }
    else
    {
        _handle.Init = {SPI_MODE_MASTER,
                        SPI_DATASIZE_8BIT,
                        (mode & 2) ? SPI_POLARITY_HIGH : SPI_POLARITY_LOW,
                        (mode & 1) ? SPI_PHASE_2EDGE : SPI_PHASE_1EDGE,
                        SPI_NSS_SOFT,
                        settings.getClockFreq(),
                        order == LSBFIRST ? SPI_FIRSTBIT_LSB : SPI_FIRSTBIT_MSB,
                        0};
        _status = HAL_SPI_Init(&_handle);
    }
    _usable = _status == HAL_OK;
    if (_usable)
    {
        _settings = settings;
    }
}

void arduino::SPIClass::beginTransaction(SPISettings settings)
{
    if (!_begun)
    {
        begin();
    }
    if (!_begun)
    {
        return;
    }
    bool protect = _globalProtection;
    for (const auto mask : _interrupts)
    {
        protect |= mask != 0;
    }
    if (protect && !_protected)
    {
        _irqState = sunxi::saveInterrupts();
        _protected = true;
    }
    configure(settings);
}

void arduino::SPIClass::endTransaction()
{
    if (_protected)
    {
        _protected = false;
        sunxi::restoreInterrupts(_irqState);
    }
}

uint8_t arduino::SPIClass::transfer(uint8_t value)
{
    uint8_t result = 0;
    transfer(&value, &result, 1);
    return result;
}

uint16_t arduino::SPIClass::transfer16(uint16_t value)
{
    if (!_usable)
    {
        return 0;
    }
    const unsigned int high = _settings.getBitOrder() == LSBFIRST ? 1 : 0;
    uint8_t bytes[2];
    bytes[high] = value >> 8;
    bytes[1 - high] = value;
    transfer(bytes, sizeof(bytes));
    return _status == HAL_OK ? static_cast<uint16_t>(bytes[high]) << 8 | bytes[1 - high] : 0;
}

void arduino::SPIClass::transfer(void *buffer, size_t count)
{
    transfer(buffer, buffer, count);
}

void arduino::SPIClass::transfer(const void *tx, void *rx, size_t count)
{
    if (!_usable || !count)
    {
        return;
    }
    const auto *out = static_cast<const uint8_t *>(tx);
    auto *in = static_cast<uint8_t *>(rx);
    if (out && in)
    {
        _status = HAL_SPI_TransmitReceive(&_handle, out, in, count);
    }
    else if (out)
    {
        _status = HAL_SPI_Transmit(&_handle, out, count);
    }
    else if (in)
    {
        _status = HAL_SPI_Receive(&_handle, in, count);
    }
    else
    {
        _status = HAL_ERROR;
    }
    _usable = _handle.State == HAL_SPI_STATE_READY && _status == HAL_OK;
}

void arduino::SPIClass::usingInterrupt(int irq)
{
    if (irq >= 0 && irq < NUM_DIGITAL_PINS)
    {
        _interrupts[irq / 32] |= 1U << (irq % 32);
    }
    else
    {
        _globalProtection = true;
    }
}

void arduino::SPIClass::notUsingInterrupt(int irq)
{
    if (irq >= 0 && irq < NUM_DIGITAL_PINS)
    {
        _interrupts[irq / 32] &= ~(1U << (irq % 32));
    }
    else
    {
        _globalProtection = false;
    }
}
