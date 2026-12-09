#pragma once
#include <Arduino.h>

class USBSerial : public Stream
{
  public:
    bool begin(unsigned long baud = 115200);
    void end();
    void poll();
    bool mounted() const;
    operator bool() const;

    int available() override;
    int availableForWrite() override;
    int peek() override;
    int read() override;
    void flush() override;
    using Print::write;
    size_t write(uint8_t value) override;
    size_t write(const uint8_t *data, size_t size) override;

  private:
    bool _active = false;
};

using R328USBSerial = USBSerial;

extern USBSerial SerialUSB;
