#pragma once

#include "api/HardwareSerial.h"
#include "PinMux.h"

class SunxiSerial : public arduino::HardwareSerial
{
  public:
    SunxiSerial(UART_TypeDef *port, sunxi::AlternatePin tx, sunxi::AlternatePin rx);
    void begin(unsigned long baud) override
    {
        begin(baud, SERIAL_8N1);
    }
    void begin(unsigned long baud, uint16_t config) override;
    void end() override;

    int available() override;
    int availableForWrite() override;
    int peek() override;
    int read() override;
    void flush() override;
    void flushReceiveBuffer();

    using arduino::HardwareSerial::write;
    size_t write(uint8_t byte) override;
    size_t write(const uint8_t *data, size_t size) override;
    operator bool() override
    {
        return _active;
    }
    bool setPins(uint8_t rx, uint8_t tx);

  private:
    static void receive(UART_HandleTypeDef *handle);
    static void recover(UART_HandleTypeDef *handle);
    static constexpr uint16_t capacity = 256;

    UART_HandleTypeDef _handle{};
    sunxi::AlternatePin _tx, _rx;
    volatile bool _active = false;
    uint8_t _next = 0;
    uint8_t _buffer[capacity];
    volatile uint8_t _head = 0, _tail = 0;
};

extern SunxiSerial Serial;
extern SunxiSerial &Serial0;
extern SunxiSerial Serial1;
extern SunxiSerial Serial2;
extern SunxiSerial Serial3;
