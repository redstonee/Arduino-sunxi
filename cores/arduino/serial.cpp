#include "Arduino.h"

namespace arduino
{

HardwareSerial::HardwareSerial(UART_TypeDef *port, sunxi::AlternatePin tx, sunxi::AlternatePin rx)
    : _tx(tx), _rx(rx)
{
    _handle.Instance = port;
    _handle.RxComplete = receive;
    _handle.OnError = recover;
    _handle.Context = this;
}

bool HardwareSerial::setPins(uint8_t rx, uint8_t tx)
{
    if (_active)
    {
        return false;
    }
    const auto *pins = sunxi::uartPins(_handle.Instance, rx, tx);
    if (!pins)
    {
        return false;
    }
    _tx = pins->tx;
    _rx = pins->rx;
    return true;
}

void HardwareSerial::begin(unsigned long baud, uint16_t config)
{
    const uint32_t data = (config & SERIAL_DATA_MASK) >> 8;
    const uint32_t stop = config & SERIAL_STOP_BIT_MASK;
    if (data < 1 || data > 4 ||
        (stop != SERIAL_STOP_BIT_1 && stop != SERIAL_STOP_BIT_2 && stop != SERIAL_STOP_BIT_1_5) ||
        (data == 1 && stop == SERIAL_STOP_BIT_2) || (data != 1 && stop == SERIAL_STOP_BIT_1_5))
    {
        return;
    }
    uint32_t parity;
    switch (config & SERIAL_PARITY_MASK)
    {
    case SERIAL_PARITY_NONE:
        parity = UART_PARITY_NONE;
        break;
    case SERIAL_PARITY_EVEN:
        parity = UART_PARITY_EVEN;
        break;
    case SERIAL_PARITY_ODD:
        parity = UART_PARITY_ODD;
        break;
    case SERIAL_PARITY_MARK:
        parity = UART_PARITY_MARK;
        break;
    case SERIAL_PARITY_SPACE:
        parity = UART_PARITY_SPACE;
        break;
    default:
        return;
    }
    end();
    _handle.Init = {baud, data - 1, stop == SERIAL_STOP_BIT_1 ? UART_STOPBITS_1 : UART_STOPBITS_2,
                    parity};
    if (!sunxi::alternate(_tx) || !sunxi::alternate(_rx, GPIO_PULLUP) ||
        HAL_UART_Init(&_handle) != HAL_OK)
    {
        sunxi::release(_tx);
        sunxi::release(_rx);
        return;
    }
    _head = _tail = 0;
    HAL_UART_SetAsyncTimeout(&_handle, HAL_MAX_DELAY);
    const uint32_t irq = sunxi::saveInterrupts();
    _active = HAL_UART_Receive_IT(&_handle, &_next, 1) == HAL_OK;
    sunxi::restoreInterrupts(irq);
    if (!_active)
    {
        HAL_UART_DeInit(&_handle);
        sunxi::release(_tx);
        sunxi::release(_rx);
    }
}

void HardwareSerial::end()
{
    if (!_active)
    {
        return;
    }
    flush();
    const uint32_t irq = sunxi::saveInterrupts();
    _active = false;
    HAL_UART_AbortReceive(&_handle);
    HAL_UART_DeInit(&_handle);
    _tail = _head = 0;
    sunxi::restoreInterrupts(irq);
    sunxi::release(_tx);
    sunxi::release(_rx);
}

void HardwareSerial::receive(UART_HandleTypeDef *handle)
{
    auto &port = *static_cast<HardwareSerial *>(handle->Context);
    const uint8_t next = port._head + 1;
    if (next != port._tail)
    {
        port._buffer[port._head] = port._next;
        sunxi::dataSyncBarrier();
        port._head = next;
    }
    recover(handle);
}

void HardwareSerial::recover(UART_HandleTypeDef *handle)
{
    auto &port = *static_cast<HardwareSerial *>(handle->Context);
    if (port._active)
    {
        HAL_UART_Receive_IT(handle, &port._next, 1);
    }
}

int HardwareSerial::available()
{
    return static_cast<uint8_t>(_head - _tail);
}

int HardwareSerial::availableForWrite()
{
    return _active ? HAL_UART_GetTxFifoSpace(&_handle) : 0;
}

int HardwareSerial::peek()
{
    if (!available())
    {
        return -1;
    }
    sunxi::dataSyncBarrier();
    return _buffer[_tail];
}

int HardwareSerial::read()
{
    const int result = peek();
    if (result >= 0)
    {
        ++_tail;
    }
    return result;
}

void HardwareSerial::flush()
{
    if (_active)
    {
        // A full 256-byte FIFO plus the shift register can take longer than 100 ms.
        const auto deadline = 100U + 257U * 12000U / _handle.Init.BaudRate;
        HAL_UART_FlushTxTimeout(&_handle, deadline);
    }
}

void HardwareSerial::flushReceiveBuffer()
{
    _tail = _head;
}

size_t HardwareSerial::write(uint8_t byte)
{
    return write(&byte, 1);
}

size_t HardwareSerial::write(const uint8_t *data, size_t size)
{
    if (!_active || !data)
    {
        return 0;
    }
    size_t sent = 0;
    unsigned long progress = millis();
    const auto stallTimeout = 100U + 12000U / _handle.Init.BaudRate;
    while (sent < size)
    {
        const auto queued = HAL_UART_WriteFifo(&_handle, data + sent, min(size - sent, size_t{16}));
        if (queued)
        {
            sent += queued;
            progress = millis();
        }
        else if (millis() - progress >= stallTimeout)
        {
            setWriteError();
            break;
        }
        else
        {
            yield();
        }
    }
    return sent;
}

} // namespace arduino

__attribute__((weak)) void serialEvent() {}
__attribute__((weak)) void serialEvent1() {}
__attribute__((weak)) void serialEvent2() {}
__attribute__((weak)) void serialEvent3() {}

void arduino::serialEventRun()
{
    if (Serial.available())
    {
        serialEvent();
    }
    if (Serial1.available())
    {
        serialEvent1();
    }
    if (Serial2.available())
    {
        serialEvent2();
    }
    if (Serial3.available())
    {
        serialEvent3();
    }
}
