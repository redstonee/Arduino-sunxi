#pragma once
#include <Arduino.h>

class R328SDIO
{
  public:
    R328SDIO() = default;
    ~R328SDIO()
    {
        end();
    }
    R328SDIO(const R328SDIO &) = delete;
    R328SDIO &operator=(const R328SDIO &) = delete;

    bool begin(uint32_t voltageMask = 0x00FF8000);
    void end();
    bool setClock(uint32_t hz);
    bool setBusWidth(uint8_t width);
    bool enableFunction(uint8_t function);
    bool setBlockSize(uint8_t function, uint16_t bytes);

    bool readRegister(uint8_t function, uint32_t address, uint8_t &value);
    bool writeRegister(uint8_t function, uint32_t address, uint8_t value);
    bool read(uint8_t function, uint32_t address, void *data, size_t bytes, bool increment = true);
    bool write(uint8_t function, uint32_t address, const void *data, size_t bytes,
               bool increment = true);
    bool readBlocks(uint8_t function, uint32_t address, void *data, uint16_t blocks,
                    bool increment = true);
    bool writeBlocks(uint8_t function, uint32_t address, const void *data, uint16_t blocks,
                     bool increment = true);

    uint8_t functions() const
    {
        return _functions;
    }
    uint32_t cardOcr() const
    {
        return _ocr;
    }
    uint32_t clock() const
    {
        return _clock;
    }
    HAL_StatusTypeDef status() const
    {
        return _status;
    }
    uint32_t lastResponse() const
    {
        return _response;
    }

  private:
    bool fail(HAL_StatusTypeDef status);
    bool exchange(uint32_t cmd, uint32_t arg);
    bool ioDirect(bool writing, uint8_t function, uint32_t address, uint8_t &value);
    bool transfer(uint8_t function, uint32_t address, void *rx, const void *tx, size_t count,
                  bool increment, bool blockMode);
    bool configureClock(uint32_t hz);
    bool waitBus();

    HAL_StatusTypeDef _status = HAL_ERROR;
    uint32_t _response = 0, _ocr = 0, _clock = 0;
    uint16_t _blockSize[8]{};
    uint8_t _functions = 0;
    bool _powered = false, _selected = false;
};

extern R328SDIO SDIO;
