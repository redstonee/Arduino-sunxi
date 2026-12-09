# Arduino-sunxi

Arduino-sunxi provides a bare-metal Arduino framework for Allwinner Sunxi SoCs in PlatformIO. [Sunxi PlatformIO platform](https://github.com/redstonee/platform-sunxi)

## Supported chips

| SoC | PlatformIO board ID | Arduino variant | Sketch CPU | Board boot configuration |
| --- | --- | --- | --- | --- |
| Allwinner R328-S3 | `r328s3` | [`r328s3`](variants/r328s3) | Cortex-A7, CPU0 | 128 MiB DDR, 8 MiB SPI NOR by default |

FEL download and SPI NOR cold boot use the same firmware, linked at `0x40000000`. CPU0 and CPU1 each have a 64 MiB DDR partition. A sketch can start CPU1 through the HAL.

## Build and installation

Use PlatformIO Core 6.x. PlatformIO installs the GNU Arm toolchain and fetches Arduino-sunxi from Git when you select `framework = arduino`. The bundled examples use the same configuration.

```ini
[env:r328s3]
platform = https://github.com/redstonee/platform-sunxi.git
board = r328s3
framework = arduino
upload_protocol = fel-dram
monitor_speed = 115200
; custom_xfel = /absolute/path/to/xfel
```

Build the BringUp example from the framework repository root.

```sh
pio run -d examples/BringUp
```

Put your code in `src/main.cpp` and include `Arduino.h`, or put an `.ino` sketch in `src/`. PlatformIO builds the ELF, BIN, and map files in `.pio/build/<environment>/`. Building alone requires only the source and toolchain.

## USB FEL upload

Add `xfel` to your PATH or set `custom_xfel` in PlatformIO. DRAM upload and NOR image packaging use the original 32 KiB R328 boot0 bundled with the framework. To use another copy of the original image, set `custom_boot0` in PlatformIO or pass `--boot0` to `upload.py`. The tools verify the SHA-256 hash to match the DDR parameters and boot ABI. [xfel](https://github.com/xboot/xfel) · [Bundled boot0](system/r328/prebuilt/r328/boot0-spinand.bin)

Hold the FEL button while resetting the board, then release it immediately. The device stays in BROM FEL. Keep the button released during uploads, probes, verification, and flash operations.

```sh
# Build and validate the upload inputs locally
pio run -d examples/BringUp -e dram -t fel-dry-run
pio run -d examples/BringUp -e nor -t fel-dry-run

# Initialize DDR, upload and verify the firmware, then run it
pio run -d examples/BringUp -e dram -t upload

# Probe the SPI NOR device
pio run -d examples/BringUp -e nor -t nor-probe

# Erase, program, and read back the SPI NOR device
pio run -d examples/BringUp -e nor -t upload
```

- `fel-dram` uses an SRAM loader to initialize 128 MiB of DDR, writes and reads back the complete firmware BIN, then starts the sketch. It leaves SPI NOR contents intact. Re-enter FEL for the next upload.
- **`fel-nor` erases and replaces the entire SPI NOR device at the configured capacity.** The default is W25Q64 (8 MiB). Set `board_upload.flash_size = 16MB` in the PlatformIO environment for a 16 MiB chip. Supported values are `1MB`, `2MB`, `4MB`, `8MB`, and `16MB`, interpreted as MiB. The uploader checks the Winbond JEDEC ID (`EF 40 xx` or `EF 70 xx`) and capacity before erasing. The application package starts at offset `0x10000`. At the default capacity, about 7.94 MiB is available for `firmware.bin`. Use `nor-verify` to read back and verify the flash independently. After verification, reset or power-cycle the board to start the sketch through boot0.
- `dram-image` packages the DRAM upload files. `nor-image` generates `firmware-nor.bin` and its verification manifest. Both targets run on the host. Set `custom_boot_uart = PB8_PB9` to route NOR boot0 logs to PB8/PB9. The default is `PH0_PH1`. The sketch configures its own UART.
- You can run `upload.py` directly with `--flash-size 16MB`, or pass explicit paths to the ELF, BIN, boot0 image, xfel, and GNU Arm tools. [upload.py](tools/upload.py)

```sh
python3 tools/upload.py dram run --build-dir /path/to/.pio/build/r328s3 --dry-run
python3 tools/upload.py nor flash --build-dir /path/to/.pio/build/r328s3 --dry-run
```

## Core, chip support, and board variants

- The Arduino core implements digital and analog I/O, timing, UART, SPI, Wire, I²S, and the sketch entry point and loop. It also handles pin selection, resolution, and buffering. [cores/arduino](cores/arduino)
- The R328 system layer contains the HAL, register definitions, startup code, linker configuration, and FEL helpers. The platform board definition uses `build.mcu` to select the system directory. `SunxiHAL.h` uses `SUNXI_R328S3` to select the HAL headers. [system/r328](system/r328) · [Board definition](https://github.com/redstonee/platform-sunxi/blob/HEAD/boards/r328s3.json) · [SunxiHAL.h](system/SunxiHAL.h)
- The board variant defines peripheral instances and defaults. The default instances and `setPins()` share the same GPIO and pin-mux tables. [Variant](variants/r328s3) · [Pin numbers and aliases](variants/r328s3/pins_arduino.h) · [Pin mux](variants/r328s3/pinmux.cpp)

## Pins and peripherals

GPIO names follow the SoC port names, such as `PB6`. The original HAL example uses PB6 and PB7 for `LED_BUILTIN` and `LED_BUILTIN_2`. Check your board for exposed pins, LED polarity, and voltage levels. Consult the table for pin conflicts when using multiple peripherals.

| Interface | Default pins and capabilities |
| --- | --- |
| `Serial` / `Serial0` | UART0, PH0 TX / PH1 RX. Alternate pins PB8 TX / PB9 RX. |
| `Serial1` | UART1, PG6 TX / PG7 RX. |
| `Serial2` | UART2, PE3 TX / PE4 RX. Alternate pins PB0 TX / PB1 RX. |
| `Serial3` | UART3, PH4 TX / PH5 RX. |
| `SPI` | SPI1, PH5 SCK / PH6 MOSI / PH7 MISO. PH4 is the default software SS. Alternate pins PH1 SCK / PH0 MOSI / PH3 MISO. The sketch can select another software SS pin. |
| `SPIFlash` | SPI0, PC0 SCK / PC2 MOSI / PC4 MISO. PC3 is CS0 for the onboard flash. |
| `Wire` | TWI1, PB8 SCL / PB9 SDA. Alternate pins PH2 SCL / PH3 SDA. |
| `Wire1` | TWI0, PH0 SCL / PH1 SDA. |
| `I2S` | I²S0, PB3 BCLK / PB2 LRCK / PB4 DOUT / PB5 DIN / PB13 MCLK. |
| `I2SAudio1` | I²S1, PB9 BCLK / PB8 LRCK / PB10 DOUT / PB11 DIN / PB12 MCLK. Alternate pins PE4 / PE3 / PE5 / PE6 / PE0 in the same order. |
| `I2SAudio2` | I²S2, PG12 BCLK / PG11 LRCK / PG13 DOUT / PG14 DIN / PG10 MCLK. |
| `LEDStrip` | LEDC WS2812 output on PE2, PB0, PH2, or PH8. The caller supplies the frame buffer. |
| `A0`–`A3` | Dedicated GPADC0–3 inputs. The reference is 1.8 V and the input range depends on AVCC. |
| `analogWrite` | PWM0–7 on PB0–PB7 at 500 Hz, with 8-bit resolution by default. Other valid GPIOs use digital output. |
| `attachInterrupt` | GPIO interrupts on ports B, E, G, and H. Callbacks run in IRQ context. |
| `HardwareTimer` | TIM0 and TIM1 with periodic and one-shot modes and counter reads. |
| `SerialUSB` | Full-speed USB CDC ACM device on the native USB0 DP/DM pins. |
| `SDIO` | SMHC1, PG0 CLK / PG1 CMD / PG2–PG5 D0–D3. |

Sketches control SPI chip-select pins in software. When sharing `SPIFlash` with another peripheral, give that peripheral its own CS and keep PC3 high to deselect the onboard NOR. I²C requires external pull-ups.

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

The API names follow the basic STM32duino timer API. [HardwareTimer example](examples/HardwareTimer) · [STM32duino HardwareTimer](https://stm32duino.github.io/latest/HardwareTimer-library/)

## USB CDC and SDIO

- Include `<USBSerial.h>` and call `SerialUSB.begin()` to start the native USB serial port. The framework polls USB when `loop()` returns and from the default `yield()`. Long-running polling loops can call `SerialUSB.poll()` explicitly. `mounted()` checks whether the host has configured the device, and `if (SerialUSB)` also checks whether the host has asserted DTR. Use FEL to upload the firmware. The running sketch then enumerates as a USB CDC device. [USBSerial example](examples/USBSerial)
- USB provides full-speed CDC ACM. The default VID and PID come from the TinyUSB example. For a released USB product, use `-DR328_USB_VID=...` and `-DR328_USB_PID=...` to set the IDs assigned to the product. The echo example reports USB initialization errors over UART0.
- Include `<SDIO.h>` and call `SDIO.begin()` to enumerate an SDIO I/O card and read its CCCR version. The driver supports 1-bit and 4-bit buses, CMD52 register access, and CMD53 byte and block transfers. It enumerates at 400 kHz, then runs at 12 MHz with an initial bus width of 1 bit. The sketch controls module power and reset for its board. Match the SDIO signal levels to VCC-PG and the module. [SDIOScan example](examples/SDIOScan)
- Call `enableFunction()` to enable a function. Use `readRegister()` and `writeRegister()` for single-byte register access, and `read()` and `write()` for CMD53 transfers of up to 512 bytes. Set the block size with `setBlockSize()` before calling `readBlocks()` or `writeBlocks()`. On a data transfer failure, the driver releases the controller. Call `begin()` again before retrying.

USB enumeration and SDIO transfers are pending on-board validation. Wi-Fi over SDIO also requires a protocol driver for the specific Wi-Fi chip.

## Code style

Project C, C++, and sketch files use ClangFormat 19 with 4-space indentation, Allman braces, and a 100-column limit. Use braces for all conditional and loop bodies. The Python build and upload scripts use Ruff with 4-space indentation, double quotes, and a 100-column limit. The HAL snapshot, ArduinoCore-API, and TinyUSB retain their original formatting through the exclusions in `.clang-format-ignore`.

Run these commands from the framework repository root with `platform-sunxi` checked out alongside it.

```sh
find cores system variants libraries examples -type d -name .pio -prune -o \
  -type f \( -name '*.c' -o -name '*.cpp' -o -name '*.h' -o -name '*.ino' \) -print0 \
  | xargs -0 clang-format --dry-run --Werror
ruff format --check --config ruff.toml tools ../platform-sunxi/builder
ruff check --config ruff.toml tools ../platform-sunxi/builder
```

To apply formatting, use `clang-format -i` and `ruff format` in place of the respective checks.

## API coverage

- ArduinoCore-API 1.5.2 provides `Print`, `Stream`, `String`, `IPAddress`, `F()`, and common compatibility headers. The core supports `setup()`, `loop()`, GPIO, `millis()`, `micros()`, delays, bit shifting, pulse measurement, and `tone()`. The `tone()` API uses TIM1.
- `Arduino.h` exposes `Serial`, `Serial1`, `Serial2`, and `Serial3` as `arduino::HardwareSerial` instances. They support IRQ-driven receive, hardware FIFO transmit, `serialEvent*`, and common frame formats. Starting `Serial` also connects newlib standard input and output to UART0. The bootloader sets the boot parameters and CPU clock. `SystemCoreClock` provides a runtime estimate of the clock frequency.
- `SPI` and `SPIFlash` are `SPIClass` instances with controller mode, transactions, modes 0–3, bit ordering, and block transfers. If interrupts are registered for transaction protection, SPI transactions mask CPU0 IRQs. After booting from NOR, the application runs in DDR.
- `Wire` supports 7-bit controller mode at up to 400 kHz, 32-byte buffers, separate address and data NACK reporting, repeated starts, and a timeout flag. `endTransmission(false)` holds the bus until the next transfer, `flush()`, or `end()`. Timeout resolution is one millisecond.
- `I2SClass` provides block reads and writes on three buses. Its full configuration supports master and slave modes and 16-, 24-, and 32-bit stereo in interleaved `uint32_t` slots. Call `setPins(bclk, lrck, dout, din, mclk)` before `begin()`. You can omit `din` and `mclk`, or pass `PIN_NONE` for unused data lines.
- Include `LEDStrip.h` to use `LEDStrip` for hardware LEDC output.
- `SunxiHAL.h` exposes the active chip's HAL. R328 sketches can also use `R328HAL.h` for DMA, GIC, TIM, RCC, CPU1, and interrupt-driven or DMA transfers on UART, SPI, and TWI. CPU0 owns HAL handles. For each peripheral instance, use a single owner, either the Arduino wrapper or the native HAL.
- Porting work remains for USB host, USB HID and MSC, SD card storage and file systems, Wi-Fi, EEPROM, SPI and I²C peripheral modes, LRADC, and audio codecs. Libraries that depend on specific MCU registers, AVR assembly, or another platform's private APIs require adaptation.

The R328 HAL is vendored in `system/r328/`. The core vendors ArduinoCore-API 1.5.2 code and its license, with local adaptations for the concrete `HardwareSerial` and `SPIClass` implementations. [HAL source and adaptations](system/r328/README.md) · [ArduinoCore-API 1.5.2](https://github.com/arduino/ArduinoCore-API/releases/tag/1.5.2) · [PlatformIO platform manifest](https://docs.platformio.org/en/latest/platforms/creating_platform.html)
