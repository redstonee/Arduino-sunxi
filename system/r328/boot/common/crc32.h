#ifndef R328_BOOT_CRC32_H
#define R328_BOOT_CRC32_H

#include <stdint.h>

static inline uint32_t crc_update(uint32_t crc, uint8_t byte)
{
    crc ^= byte;
    for (uint32_t i = 0U; i < 8U; ++i)
    {
        crc = (crc >> 1) ^ ((0U - (crc & 1U)) & 0xEDB88320U);
    }
    return crc;
}

#endif
