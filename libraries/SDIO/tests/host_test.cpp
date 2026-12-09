#include "SDIO.h"
#include "PinMux.h"

#include <cassert>
#include <sys/mman.h>

namespace
{

uint32_t registers[0x204 / 4]{};
uint8_t cccr[0x800]{};
uint32_t argument, response, dataCount, dataOffset;
uint8_t sent[8];
unsigned long now;
bool rejectTransfer;
bool responseTimeout;

} // namespace

unsigned long millis()
{
    return now++;
}
void delay(unsigned long ms)
{
    now += ms;
}
void delayMicroseconds(unsigned) {}
bool sunxi::alternate(AlternatePin, uint32_t)
{
    return true;
}
void sunxi::release(AlternatePin) {}

uint32_t r328_sdio_test_read(uint32_t offset)
{
    if (offset == 0x20)
    {
        return response;
    }
    if (offset == 0x200)
    {
        dataOffset += 4;
        if (dataOffset >= dataCount)
        {
            registers[0x38 / 4] |= 8;
        }
        return 0x44332211;
    }
    return registers[offset / 4];
}

void r328_sdio_test_write(uint32_t offset, uint32_t value)
{
    if (offset == 0x38)
    {
        registers[offset / 4] &= ~value;
        return;
    }
    if (offset == 0x200)
    {
        for (unsigned byte = 0; byte < 4 && dataOffset < dataCount; ++byte)
        {
            sent[dataOffset++] = value >> (byte * 8);
        }
        if (dataOffset == dataCount)
        {
            registers[0x38 / 4] |= 8;
        }
        return;
    }
    registers[offset / 4] = value;
    if (offset == 0)
    {
        registers[0] &= ~7U;
    }
    if (offset == 0x1c)
    {
        argument = value;
    }
    if (offset != 0x18)
    {
        return;
    }

    registers[offset / 4] &= ~(1U << 31);
    if (value & (1U << 21))
    {
        return;
    }
    registers[0x38 / 4] |= 4;
    response = 0;
    switch (value & 0x3f)
    {
    case 0:
        assert(value & (1U << 15));
        break;
    case 5:
        assert(!(value & (1U << 8)));
        if (responseTimeout)
        {
            registers[0x38 / 4] |= 1U << 8;
        }
        response = 0x20FF8000;
        if (argument)
        {
            response |= 1U << 31;
        }
        break;
    case 3:
        response = 0x11110000;
        break;
    case 7:
        assert(argument == 0x11110000);
        break;
    case 52:
    {
        const uint32_t address = (argument >> 9) & 0x1FFFF;
        assert(address < sizeof(cccr));
        if (argument & (1U << 31))
        {
            cccr[address] = argument & 0xff;
            if (address == 2)
            {
                cccr[3] = cccr[2];
            }
        }
        else
        {
            response = cccr[address];
        }
        break;
    }
    case 53:
        assert(((argument >> 28) & 7U) == 1 && ((argument >> 9) & 0x1FFFF) == 0x20);
        assert(value & (1U << 9));
        assert((value & (1U << 10)) == ((argument & (1U << 31)) ? (1U << 10) : 0));
        dataCount = registers[0x14 / 4];
        dataOffset = 0;
        if (rejectTransfer)
        {
            response = 1U << 11;
        }
        break;
    default:
        assert(false);
    }
}

int main()
{
    auto *ccu = reinterpret_cast<void *>(0x03001000);
    assert(mmap(ccu, 4096, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) == ccu);
    assert(SDIO.begin() && SDIO.functions() == 2);
    R328SDIO other;
    assert(!other.begin() && other.status() == HAL_BUSY);
    assert(SDIO.clock() == 12000000 && SDIO.setClock(400000) && SDIO.clock() == 400000);
    assert(SDIO.enableFunction(1) && (cccr[3] & 2));
    assert(SDIO.setBusWidth(4) && registers[0x0c / 4] == 1);
    assert(SDIO.setBlockSize(1, 4) && cccr[0x110] == 4);
    uint8_t bytes[8]{};
    assert(SDIO.read(1, 0x20, bytes, 3));
    assert(bytes[0] == 0x11 && bytes[1] == 0x22 && bytes[2] == 0x33 && bytes[3] == 0);
    assert(SDIO.write(1, 0x20, bytes, 3, false));
    assert(!(argument & (1U << 26)) && sent[0] == 0x11 && sent[2] == 0x33);
    assert(SDIO.readBlocks(1, 0x20, bytes, 2));
    assert((argument & (1U << 27)) && (argument & 0x1ff) == 2 && bytes[7] == 0x44);
    rejectTransfer = true;
    assert(!SDIO.read(1, 0x20, bytes, 3) && SDIO.status() == HAL_ERROR);
    responseTimeout = true;
    assert(!other.begin() && other.status() == HAL_TIMEOUT);
    responseTimeout = false;
    assert(SDIO.begin());
    SDIO.end();
}
