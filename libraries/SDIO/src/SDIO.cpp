#include "SDIO.h"
#include "PinMux.h"

#ifdef R328_SDIO_HOST_TEST
uint32_t r328_sdio_test_read(uint32_t offset);
void r328_sdio_test_write(uint32_t offset, uint32_t value);
#endif

namespace
{

// R328 User Manual 3.3.5.40–41 and 6.1.6.
constexpr uintptr_t smhc [[maybe_unused]] = 0x04021000;
enum Register : uint32_t
{
    Control = 0x00,
    Clock = 0x04,
    Timeout = 0x08,
    Width = 0x0c,
    BlockSize = 0x10,
    ByteCount = 0x14,
    Command = 0x18,
    Argument = 0x1c,
    Response = 0x20,
    InterruptMask = 0x30,
    RawInterrupt = 0x38,
    Status = 0x3c,
    Timing = 0x5c,
    Fifo = 0x200
};
constexpr uint32_t resetController = 7U;
constexpr uint32_t ahbFifo = 1U << 31;
constexpr uint32_t cardClockOn = 1U << 16;
constexpr uint32_t maskData0 = 1U << 31;
constexpr uint32_t respond = 1U << 6;
constexpr uint32_t checkCrc = 1U << 8;
constexpr uint32_t data = 1U << 9;
constexpr uint32_t writeData = 1U << 10;
constexpr uint32_t waitPrevious = 1U << 13;
constexpr uint32_t initClocks = 1U << 15;
constexpr uint32_t updateClock = 1U << 21;
constexpr uint32_t start = 1U << 31;
constexpr uint32_t commandDone = 1U << 2;
constexpr uint32_t dataDone = 1U << 3;
constexpr uint32_t timeoutEvents = (1U << 8) | (1U << 9) | (1U << 10);
constexpr uint32_t commandErrors = (1U << 1) | (1U << 6) | (1U << 8) | (1U << 12);
constexpr uint32_t dataErrors =
    commandErrors | timeoutEvents | (1U << 7) | (1U << 11) | (1U << 13) | (1U << 15);
constexpr uint32_t clearTransferEvents = 0xFFFE; // Keep the independent SDIO interrupt pending.
constexpr uint32_t fifoEmpty = 1U << 2;
constexpr uint32_t fifoFull = 1U << 3;
constexpr uint32_t cardBusy = 1U << 9;
constexpr uint32_t defaultClock = 12000000;
constexpr uint32_t ccuReset = 1U << 17;
constexpr uint32_t ccuGate = 1U << 1;
constexpr uint32_t maxAddress = 0x1FFFF;
constexpr uint32_t r5ErrorMask = 0xCB00;
constexpr uint32_t r1ErrorMask = 0xFDF9A000;

R328SDIO *owner;

uint32_t readReg(Register offset)
{
#ifdef R328_SDIO_HOST_TEST
    return r328_sdio_test_read(offset);
#else
    return R328_REG32(smhc + offset);
#endif
}

void writeReg(Register offset, uint32_t value)
{
#ifdef R328_SDIO_HOST_TEST
    r328_sdio_test_write(offset, value);
#else
    R328_REG32(smhc + offset) = value;
#endif
}

bool waitClear(Register offset, uint32_t bits, unsigned long milliseconds)
{
    const unsigned long since = millis();
    while (readReg(offset) & bits)
    {
        if (millis() - since >= milliseconds)
        {
            return false;
        }
    }
    return true;
}

HAL_StatusTypeDef eventError(uint32_t events)
{
    return events & timeoutEvents ? HAL_TIMEOUT : HAL_ERROR;
}

} // namespace

R328SDIO SDIO;

bool R328SDIO::fail(HAL_StatusTypeDef status)
{
    _status = status;
    return false;
}

bool R328SDIO::configureClock(uint32_t hz)
{
    if (!hz || hz > defaultClock)
    {
        return fail(HAL_ERROR);
    }
    uint32_t bestDivider = 129, setting = 0;
    for (uint32_t n = 0; n < 4; ++n)
    {
        for (uint32_t m = 1; m <= 16; ++m)
        {
            const uint32_t divisor = m << n;
            if (uint64_t{hz} * divisor >= defaultClock && divisor < bestDivider)
            {
                bestDivider = divisor;
                setting = (n << 8) | (m - 1);
            }
        }
    }
    if (bestDivider > 128)
    {
        return fail(HAL_ERROR);
    }

    auto latch = []
    {
        writeReg(RawInterrupt, clearTransferEvents);
        writeReg(Command, start | updateClock | waitPrevious);
        return waitClear(Command, start, 100) && !(readReg(RawInterrupt) & commandErrors);
    };
    writeReg(Clock, maskData0);
    if (!latch())
    {
        return fail(HAL_TIMEOUT);
    }
    R328_CCU_REG(0x0834) = 0;
    // The R328 MMC1 module clock has a fixed /2 after the CCU M/N divider.
    R328_CCU_REG(0x0834) = (1U << 31) | setting;
    R328_DSB();
    writeReg(Timing, readReg(Timing) | (1U << 31));
    writeReg(Clock, maskData0 | cardClockOn);
    if (!latch())
    {
        return fail(HAL_TIMEOUT);
    }
    writeReg(Clock, cardClockOn);
    _clock = defaultClock / bestDivider;
    return true;
}

bool R328SDIO::waitBus()
{
    return waitClear(Status, cardBusy, 500) || fail(HAL_TIMEOUT);
}

bool R328SDIO::exchange(uint32_t cmd, uint32_t arg)
{
    if (!waitClear(Command, start, 100))
    {
        return fail(HAL_TIMEOUT);
    }
    writeReg(RawInterrupt, clearTransferEvents);
    writeReg(Argument, arg);
    writeReg(Command, start | waitPrevious | cmd);
    const unsigned long since = millis();
    for (;;)
    {
        const uint32_t events = readReg(RawInterrupt);
        if (events & commandErrors)
        {
            return fail(eventError(events));
        }
        if (events & commandDone)
        {
            _response = (cmd & respond) ? readReg(Response) : 0;
            _status = HAL_OK;
            return true;
        }
        if (millis() - since >= 100)
        {
            return fail(HAL_TIMEOUT);
        }
    }
}

bool R328SDIO::begin(uint32_t voltageMask)
{
    if (owner && owner != this)
    {
        return fail(HAL_BUSY);
    }
    end();
    voltageMask &= 0x00FFFF80;
    if (!voltageMask)
    {
        return fail(HAL_ERROR);
    }
    owner = this;
    _powered = true;
    for (const auto &route : sunxi::sdioPins)
    {
        sunxi::alternate(route.pin, route.pull);
    }

    R328_CCU_REG(0x084C) = (R328_CCU_REG(0x084C) | ccuGate) & ~ccuReset;
    R328_DSB();
    delayMicroseconds(2);
    R328_CCU_REG(0x084C) |= ccuReset;
    R328_CCU_REG(0x0834) = 1U << 31;
    R328_DSB();

    auto cleanup = [this]
    {
        end();
        return false;
    };
    writeReg(Control, resetController);
    if (!waitClear(Control, resetController, 100))
    {
        fail(HAL_TIMEOUT);
        return cleanup();
    }
    writeReg(Control, ahbFifo);
    writeReg(InterruptMask, 0);
    writeReg(Timeout, UINT32_MAX);
    writeReg(Width, 0);
    if (!configureClock(400000) || !exchange(initClocks, 0) || !exchange(5 | respond, 0))
    {
        return cleanup();
    }
    _functions = (_response >> 28) & 7U;
    const uint32_t voltage = _response & voltageMask;
    if (!_functions || !voltage)
    {
        fail(HAL_ERROR);
        return cleanup();
    }

    const unsigned long since = millis();
    do
    {
        if (!exchange(5 | respond, voltage))
        {
            return cleanup();
        }
        _ocr = _response;
        if (_ocr & (1U << 31))
        {
            break;
        }
        if (millis() - since >= 1000)
        {
            fail(HAL_TIMEOUT);
            return cleanup();
        }
        delay(10);
    } while (true);

    if (!exchange(3 | respond | checkCrc, 0))
    {
        return cleanup();
    }
    const uint32_t rca = _response & 0xFFFF0000;
    if (!rca || (_response & 0xE000))
    {
        fail(HAL_ERROR);
        return cleanup();
    }
    if (!exchange(7 | respond | checkCrc, rca))
    {
        return cleanup();
    }
    if (_response & r1ErrorMask)
    {
        fail(HAL_ERROR);
        return cleanup();
    }
    if (!waitBus() || !configureClock(defaultClock))
    {
        return cleanup();
    }
    _selected = true;
    return true;
}

void R328SDIO::end()
{
    if (!_powered)
    {
        return;
    }
    R328_CCU_REG(0x084C) &= ~(ccuReset | ccuGate);
    R328_CCU_REG(0x0834) = 0;
    R328_DSB();
    for (const auto &route : sunxi::sdioPins)
    {
        sunxi::release(route.pin);
    }
    _powered = _selected = false;
    _clock = _functions = 0;
    _ocr = 0;
    for (auto &size : _blockSize)
    {
        size = 0;
    }
    owner = nullptr;
}

bool R328SDIO::setClock(uint32_t hz)
{
    if (!_selected)
    {
        return fail(HAL_ERROR);
    }
    if (!hz || hz < defaultClock / 128 || hz > defaultClock)
    {
        return fail(HAL_ERROR);
    }
    if (waitBus() && configureClock(hz))
    {
        _status = HAL_OK;
        return true;
    }
    end();
    return false;
}

bool R328SDIO::ioDirect(bool writing, uint8_t function, uint32_t address, uint8_t &value)
{
    if (!_selected || function > _functions || address > maxAddress)
    {
        return fail(HAL_ERROR);
    }
    const uint32_t argument = (writing ? 1U << 31 : 0U) | (uint32_t{function} << 28) |
                              (address << 9) | (writing ? value : 0);
    if (!exchange(52 | respond | checkCrc, argument))
    {
        return false;
    }
    if (_response & r5ErrorMask)
    {
        return fail(HAL_ERROR);
    }
    if (!writing)
    {
        value = _response & 0xFF;
    }
    return true;
}

bool R328SDIO::readRegister(uint8_t function, uint32_t address, uint8_t &value)
{
    return ioDirect(false, function, address, value);
}

bool R328SDIO::writeRegister(uint8_t function, uint32_t address, uint8_t value)
{
    return ioDirect(true, function, address, value);
}

bool R328SDIO::enableFunction(uint8_t function)
{
    if (!function || function > _functions)
    {
        return fail(HAL_ERROR);
    }
    uint8_t enabled;
    const uint8_t bit = 1U << function;
    if (!readRegister(0, 2, enabled) || !writeRegister(0, 2, enabled | bit))
    {
        return false;
    }
    const unsigned long startTime = millis();
    do
    {
        uint8_t ready;
        if (!readRegister(0, 3, ready))
        {
            return false;
        }
        if (ready & bit)
        {
            return true;
        }
        delay(1);
    } while (millis() - startTime < 1000);
    return fail(HAL_TIMEOUT);
}

bool R328SDIO::setBusWidth(uint8_t width)
{
    if (width != 1 && width != 4)
    {
        return fail(HAL_ERROR);
    }
    uint8_t capabilities, config;
    if (!readRegister(0, 8, capabilities))
    {
        return false;
    }
    if (width == 4 && (capabilities & 0x40) && !(capabilities & 0x80))
    {
        return fail(HAL_ERROR);
    }
    if (!readRegister(0, 7, config))
    {
        return false;
    }
    if (!writeRegister(0, 7, (config & ~3U) | (width == 4 ? 2U : 0U)))
    {
        return false;
    }
    writeReg(Width, width == 4 ? 1U : 0U);
    return true;
}

bool R328SDIO::setBlockSize(uint8_t function, uint16_t bytes)
{
    if (!function || function > _functions || !bytes || bytes > 2048)
    {
        return fail(HAL_ERROR);
    }
    const uint32_t address = (uint32_t{function} << 8) + 0x10;
    _blockSize[function] = 0;
    if (!writeRegister(0, address, bytes) || !writeRegister(0, address + 1, bytes >> 8))
    {
        return false;
    }
    _blockSize[function] = bytes;
    return true;
}

bool R328SDIO::transfer(uint8_t function, uint32_t address, void *rx, const void *tx, size_t count,
                        bool increment, bool blockMode)
{
    if (!_selected || !function || function > _functions || address > maxAddress || !count ||
        count > (blockMode ? 511U : 512U) || (!rx && !tx))
    {
        return fail(HAL_ERROR);
    }
    const uint32_t block = blockMode ? _blockSize[function] : count;
    const uint32_t bytes = blockMode ? block * count : count;
    if (!block || (increment && bytes > maxAddress + 1U - address))
    {
        return fail(HAL_ERROR);
    }
    if (!waitBus())
    {
        return false;
    }

    const bool writing = tx != nullptr;
    writeReg(BlockSize, block);
    writeReg(ByteCount, bytes);
    const uint32_t argument = (writing ? 1U << 31 : 0U) | (uint32_t{function} << 28) |
                              (blockMode ? 1U << 27 : 0U) | (increment ? 1U << 26 : 0U) |
                              (address << 9) | (count & 0x1FF);
    auto resetTransfer = [this](HAL_StatusTypeDef status)
    {
        // A partial CMD53 can leave the function in data state. Restart enumeration before reuse.
        fail(status);
        end();
        return false;
    };
    if (!exchange(53 | respond | checkCrc | data | (writing ? writeData : 0), argument))
    {
        return resetTransfer(_status);
    }
    if (_response & r5ErrorMask)
    {
        return resetTransfer(HAL_ERROR);
    }

    const auto *out = static_cast<const uint8_t *>(tx);
    auto *in = static_cast<uint8_t *>(rx);
    const unsigned long since = millis();
    for (uint32_t offset = 0; offset < bytes;)
    {
        const uint32_t events = readReg(RawInterrupt);
        if (events & dataErrors)
        {
            return resetTransfer(eventError(events));
        }
        if (readReg(Status) & (writing ? fifoFull : fifoEmpty))
        {
            if (millis() - since >= 1000)
            {
                return resetTransfer(HAL_TIMEOUT);
            }
            continue;
        }

        uint32_t word = writing ? 0 : readReg(Fifo);
        for (unsigned shift = 0; shift < 32 && offset < bytes; shift += 8, ++offset)
        {
            if (writing)
            {
                word |= uint32_t{out[offset]} << shift;
            }
            else
            {
                in[offset] = word >> shift;
            }
        }
        if (writing)
        {
            writeReg(Fifo, word);
        }
    }
    for (;;)
    {
        const uint32_t events = readReg(RawInterrupt);
        if (events & dataErrors)
        {
            return resetTransfer(eventError(events));
        }
        if (events & dataDone)
        {
            break;
        }
        if (millis() - since >= 1000)
        {
            return resetTransfer(HAL_TIMEOUT);
        }
    }
    if (writing && !waitBus())
    {
        return resetTransfer(_status);
    }
    writeReg(RawInterrupt, clearTransferEvents);
    return true;
}

bool R328SDIO::read(uint8_t function, uint32_t address, void *data, size_t bytes, bool increment)
{
    return transfer(function, address, data, nullptr, bytes, increment, false);
}

bool R328SDIO::write(uint8_t function, uint32_t address, const void *data, size_t bytes,
                     bool increment)
{
    return transfer(function, address, nullptr, data, bytes, increment, false);
}

bool R328SDIO::readBlocks(uint8_t function, uint32_t address, void *data, uint16_t blocks,
                          bool increment)
{
    return transfer(function, address, data, nullptr, blocks, increment, true);
}

bool R328SDIO::writeBlocks(uint8_t function, uint32_t address, const void *data, uint16_t blocks,
                           bool increment)
{
    return transfer(function, address, nullptr, data, blocks, increment, true);
}
