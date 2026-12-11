# Arduino APIs and hardware libraries

## Core API

ArduinoCore-API 1.5.2 provides `Print`, `Stream`, `String`, `IPAddress`, `F()`, and common compatibility headers. The core supports `setup()`, `loop()`, GPIO, `millis()`, `micros()`, delays, bit shifting, pulse measurement, and `tone()`. The `tone()` API uses TIM1.

`Arduino.h` exposes `Serial`, `Serial1`, `Serial2`, and `Serial3` as `arduino::HardwareSerial` instances. They support IRQ-driven receive, hardware FIFO transmit, `serialEvent*`, and common frame formats. Starting `Serial` also connects newlib standard input and output to UART0. The bootloader sets the boot parameters and CPU clock. `SystemCoreClock` provides a runtime estimate of the clock frequency.

`SPI` and `SPIFlash` are `SPIClass` instances with controller mode, transactions, modes 0–3, bit ordering, and block transfers. If interrupts are registered for transaction protection, SPI transactions mask CPU0 IRQs. After booting from NOR, the application runs in DDR.

`Wire` supports 7-bit controller mode at up to 400 kHz, 32-byte buffers, separate address and data NACK reporting, repeated starts, and a timeout flag. `endTransmission(false)` holds the bus until the next transfer, `flush()`, or `end()`. Timeout resolution is one millisecond.

`I2SClass` provides block reads and writes on three buses. Its full configuration supports master and slave modes and 16-, 24-, and 32-bit stereo in interleaved `uint32_t` slots. Call `setPins(bclk, lrck, dout, din, mclk)` before `begin()`. You can omit `din` and `mclk`, or pass `PIN_NONE` for unused data lines. Include `LEDStrip.h` to use `LEDStrip` for hardware LEDC output.

## HardwareTimer

Include `<HardwareTimer.h>`. The library provides `Timer0` and `Timer1`. You can also create an instance with `HardwareTimer(TIM0)` or `HardwareTimer(TIM1)`.

```cpp
#include <HardwareTimer.h>

volatile bool due;

void onTick()
{
    due = true;
}

void setup()
{
    Timer0.setOverflow(500000, MICROSEC_FORMAT);
    Timer0.attachInterrupt(onTick);
    Timer0.resume();
}

void loop()
{
    if (due)
    {
        due = false;
        // Run the scheduled work in the foreground.
    }
}
```

- `setOverflow()` accepts timer ticks, microseconds, or hertz. The input clock is 24 MHz. The prescaler supports powers of two from 1 to 128, and microsecond mode selects it automatically. The period rounds up to a hardware tick and can be up to about 6.36 hours.
- `setOneShot()` stops the timer when it expires. Call `resume()` to start it again. In periodic mode, a callback is optional. Use `getCount()` to read how many ticks have elapsed in the current period.
- `pause()` keeps ownership of the timer. The next `resume()` starts a full period. Call `end()` to release the timer for another instance or `tone()`. While `tone()` owns TIM1, `Timer1.resume()` returns `false` and `lastStatus()` returns `HAL_BUSY`.
- Stop the timer before changing the period, prescaler, mode, or callback. Callbacks run in CPU0 IRQ context, where they can set flags or update counters. Use `analogWrite()` for PWM.

See the [HardwareTimer example](../examples/HardwareTimer) for a complete sketch.

## USB CDC and SDIO

- Include `<USBSerial.h>` and call `SerialUSB.begin()` to start the native USB serial port. The framework polls USB when `loop()` returns and from the default `yield()`. Long-running polling loops can call `SerialUSB.poll()` explicitly. `mounted()` checks whether the host has configured the device, and `if (SerialUSB)` also checks whether the host has asserted DTR. Use FEL to upload the firmware. The running sketch then enumerates as a USB CDC device. [USBSerial example](../examples/USBSerial)
- USB provides full-speed CDC ACM. The default VID and PID come from the TinyUSB example. For a released USB product, use `-DR328_USB_VID=...` and `-DR328_USB_PID=...` to set the IDs assigned to the product. The echo example reports USB initialization errors over UART0.
- Include `<SDIO.h>` and call `SDIO.begin()` to enumerate an SDIO I/O card and read its CCCR version. The driver supports 1-bit and 4-bit buses, CMD52 register access, and CMD53 byte and block transfers. It enumerates at 400 kHz, then runs at 12 MHz with an initial bus width of 1 bit. The sketch controls module power and reset for its board. Match the SDIO signal levels to VCC-PG and the module. [SDIOScan example](../examples/SDIOScan)
- Call `enableFunction()` to enable a function. Use `readRegister()` and `writeRegister()` for single-byte register access, and `read()` and `write()` for CMD53 transfers of up to 512 bytes. Set the block size with `setBlockSize()` before calling `readBlocks()` or `writeBlocks()`. On a data transfer failure, the driver releases the controller. Call `begin()` again before retrying.

USB enumeration and SDIO transfers are pending on-board validation. Wi-Fi over SDIO also requires a protocol driver for the specific Wi-Fi chip.

## HAL access and incomplete ports

`SunxiHAL.h` exposes the active chip's HAL. R328 sketches can also use `R328HAL.h` for DMA, GIC, TIM, RCC, CPU1, and interrupt-driven or DMA transfers on UART, SPI, and TWI. CPU1 runs with IRQ/FIQ masked and does not initialize peripherals. HAL handles and Arduino peripheral objects are CPU0-owned; keep each peripheral instance on one core. Use `HAL_CPU1_BSS` for zero-initialized CPU1-private state. Synchronize data shared between cores explicitly.

Porting work remains for USB host, USB HID and MSC, SD card storage and file systems, Wi-Fi, EEPROM, SPI and I²C peripheral modes, LRADC, and audio codecs. Libraries that depend on specific MCU registers, AVR assembly, or another platform's private APIs require adaptation.
