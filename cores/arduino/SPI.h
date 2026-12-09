#pragma once

#include "Arduino.h"
#include "api/HardwareSPI.h"

namespace arduino
{

class SPIClass : public HardwareSPI
{
  public:
    SPIClass(SPI_TypeDef *instance, sunxi::AlternatePin sck, sunxi::AlternatePin miso,
             sunxi::AlternatePin mosi);
    void begin() override;
    void end() override;
    bool setPins(uint8_t sck, uint8_t miso, uint8_t mosi);
    void beginTransaction(SPISettings settings) override;
    void endTransaction() override;
    uint8_t transfer(uint8_t value) override;
    uint16_t transfer16(uint16_t value) override;
    void transfer(void *buffer, size_t count) override;
    void transfer(const void *tx, void *rx, size_t count);
    void usingInterrupt(int irq) override;
    void notUsingInterrupt(int irq) override;
    void attachInterrupt() override
    {
        usingInterrupt(NOT_AN_INTERRUPT);
    }
    void detachInterrupt() override
    {
        notUsingInterrupt(NOT_AN_INTERRUPT);
    }

    HAL_StatusTypeDef status() const
    {
        return _status;
    }

  private:
    void configure(const SPISettings &settings);

    SPI_HandleTypeDef _handle{};
    sunxi::AlternatePin _sck, _miso, _mosi;
    SPISettings _settings;
    HAL_StatusTypeDef _status = HAL_ERROR;
    bool _begun = false, _protected = false, _globalProtection = false, _usable = false;
    uint32_t _irqState = 0;
    uint32_t _interrupts[(NUM_DIGITAL_PINS + 31) / 32]{};
};

} // namespace arduino

using arduino::SPIClass;
using SunxiSPI = SPIClass;

extern SPIClass SPI;
extern SPIClass SPIFlash;
