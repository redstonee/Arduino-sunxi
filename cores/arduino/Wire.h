#pragma once

#include "Arduino.h"

#define BUFFER_LENGTH 32
#define WIRE_HAS_TIMEOUT 1

class TwoWire : public Stream
{
  public:
    TwoWire(I2C_TypeDef *instance, sunxi::AlternatePin sda, sunxi::AlternatePin scl);
    void begin();
    void end();
    bool setPins(uint8_t sda, uint8_t scl);
    void setClock(uint32_t frequency);
    void setWireTimeout(uint32_t microseconds = 25000, bool reset = false);
    bool getWireTimeoutFlag() const
    {
        return _timeoutFlag;
    }
    void clearWireTimeoutFlag()
    {
        _timeoutFlag = false;
    }

    void beginTransmission(uint8_t address);
    uint8_t endTransmission(bool stop = true);
    size_t requestFrom(uint8_t address, size_t count, bool stop = true);
    int available() override;
    int read() override;
    int peek() override;
    void flush() override;
    using Print::write;
    size_t write(uint8_t byte) override;
    size_t write(const uint8_t *buffer, size_t size) override;

  private:
    uint8_t transfer(uint8_t address, const uint8_t *tx, uint8_t *rx, size_t count, bool stop);
    void releaseBus();

    I2C_HandleTypeDef _handle{};
    sunxi::AlternatePin _sda, _scl;
    uint32_t _timeout = 100;
    bool _reset = true, _timeoutFlag = false, _begun = false;
    uint8_t _address = 0;
    size_t _txCount = 0, _rxCount = 0, _readAt = 0;
    bool _transmitting = false, _overflow = false;
    uint8_t _tx[BUFFER_LENGTH], _rx[BUFFER_LENGTH];
};

extern TwoWire Wire;
extern TwoWire Wire1;
