# Arduino-sunxi

Arduino-sunxi 是 Allwinner Sunxi 的裸机 Arduino framework，搭配独立的 [Sunxi PlatformIO 平台](https://github.com/redstonee/platform-sunxi) 使用。首个 variant `r328s3` 面向 Allwinner R328-S3、128 MiB DDR 和 W25Q64 SPI NOR。Arduino sketch 在 Cortex-A7 的 CPU0 上运行，FEL 下载与 NOR 冷启动使用同一个链接到 `0x40000000` 的固件。CPU0 和 CPU1 各分配 64 MiB DDR，CPU1 可由 sketch 通过 HAL 启动。

## 编译和安装

需要 PlatformIO Core 6.x。GNU Arm Embedded 由 PlatformIO 安装。仓库里的 [BringUp](examples/BringUp) 默认选择 DRAM 环境。另有 [Arduino 官方例程移植](examples/Arduino) 和用于扫描 I²C 总线的 [WireScan](examples/WireScan)。

```sh
pio run -d Arduino-sunxi/examples/BringUp
```

仓库内的例程直接从 Git 安装 platform 和 framework。自己的项目也可以使用同样的配置。

```ini
[env:r328s3]
platform = https://github.com/redstonee/platform-sunxi.git
platform_packages =
    framework-arduino-sunxi @ https://github.com/redstonee/Arduino-sunxi.git
board = r328s3
framework = arduino
upload_protocol = fel-dram
monitor_speed = 115200
; custom_xfel = /absolute/path/to/xfel
```

可将代码放在 `src/main.cpp` 中并包含 `Arduino.h`，也可以在 `src/` 中使用 `.ino`。构建输出位于项目的 `.pio/build/<环境>/`。普通编译生成 ELF、BIN 和 map 文件，无需 boot0 或 USB 设备。

## USB FEL 下载和烧写

将 `xfel` 加入 PATH 或设置 `custom_xfel`。DRAM 下载和 NOR 镜像制作默认使用 framework 自带的原厂 R328 boot0（32 KiB）。如需指定原始镜像的另一份副本，可在 PlatformIO 设置 `custom_boot0`，或向 `upload.py` 传入 `--boot0`。脚本会校验 SHA-256，以匹配 DDR 参数和启动 ABI。 [xfel](https://github.com/xboot/xfel) · [boot0](system/r328/prebuilt/r328/boot0-spinand.bin)

按住 FEL 键复位，然后立即松开 FEL 键。设备会保持在 BROM FEL；下载、探测、校验、擦写期间都应保持按键松开。

```sh
# 仅在主机上构建、检查上传输入，不访问 USB
pio run -d Arduino-sunxi/examples/BringUp -e dram -t fel-dry-run
pio run -d Arduino-sunxi/examples/BringUp -e nor  -t fel-dry-run

# 初始化 DDR，通过 FEL 下载、完整回读并执行
pio run -d Arduino-sunxi/examples/BringUp -e dram -t upload

# 探测 W25Q64
pio run -d Arduino-sunxi/examples/BringUp -e nor -t nor-probe

# 擦写 W25Q64，随后完整回读校验
pio run -d Arduino-sunxi/examples/BringUp -e nor -t upload
```

- `fel-dram` 复用 SRAM loader 初始化 128 MiB DDR，写入和回读整个 BIN 后启动应用。Flash 保留原有内容。下一次下载需要重新进入 FEL。
- **`fel-nor` 会擦除并覆盖整颗 8 MiB W25Q64。** 支持 JEDEC ID `EF 40 17` 和 `EF 70 17`。运行 `nor-verify` 可以单独完整回读校验。校验完成后松开 FEL 键复位或重新上电，由 boot0 启动 sketch。应用包从 NOR 偏移 `0x10000` 开始，原始 `firmware.bin` 的可用空间约为 7.94 MiB。
- `dram-image` 打包 DRAM 下载文件，`nor-image` 生成 `firmware-nor.bin` 和校验清单。两者都可以在无设备时执行。`custom_boot_uart = PB8_PB9` 可以更改 NOR boot0 日志引脚，默认 `PH0_PH1`。sketch 自己设置 UART 引脚。
- 也可以直接调用 [upload.py](tools/upload.py)。它接受显式的 ELF、BIN、boot0、xfel 和 GNU Arm 工具路径。

```sh
python3 Arduino-sunxi/tools/upload.py dram run --build-dir /path/to/.pio/build/r328s3 --dry-run
python3 Arduino-sunxi/tools/upload.py nor flash --build-dir /path/to/.pio/build/r328s3 --dry-run
```

## Core、芯片和 variant

- [cores/arduino](cores/arduino) 提供 Arduino API 实现，包括数字和模拟 I/O、计时、串口、SPI、Wire、I²S，以及 sketch 的入口和运行循环。引脚选择、分辨率和缓冲逻辑在这一层处理。
- [system/r328](system/r328) 包含 R328 的 HAL、寄存器定义、启动文件、链接配置和 FEL 辅助程序。平台的 [r328s3.json](https://github.com/redstonee/platform-sunxi/blob/HEAD/boards/r328s3.json) 通过 `build.mcu` 选择系统目录，`SUNXI_R328S3` 供 [SunxiHAL.h](system/SunxiHAL.h) 选择 HAL 头。
- [variants/r328s3](variants/r328s3) 定义该板卡的外设实例和默认配置。引脚编号和默认别名见 [pins_arduino.h](variants/r328s3/pins_arduino.h)，GPIO、外设引脚组和 mux 值见 [pinmux.cpp](variants/r328s3/pinmux.cpp)。默认外设实例和 `setPins()` 使用同一组配置。

## 引脚与外设

以芯片端口名表示 GPIO，例如 `PB6`。`LED_BUILTIN` 和 `LED_BUILTIN_2` 是原 HAL 示例使用的 PB6、PB7。引脚是否引出、LED 极性和数字电平按实际电路板确认。需要同时使用多个外设时，检查下面的复用冲突。

| 接口 | 默认引脚和能力 |
| --- | --- |
| `Serial` / `Serial0` | UART0，PH0 TX / PH1 RX，另有 PB8 / PB9 |
| `Serial1` | UART1，PG6 TX / PG7 RX |
| `Serial2` | UART2，PE3 TX / PE4 RX，另有 PB0 / PB1 |
| `Serial3` | UART3，PH4 TX / PH5 RX |
| `SPI` | SPI1，PH5 SCK / PH6 MOSI / PH7 MISO，PH4 为默认软件 SS。另有 PH1 SCK / PH0 MOSI / PH3 MISO，可自行选择软件 SS |
| `SPIFlash` | SPI0，PC0 SCK / PC2 MOSI / PC4 MISO。PC3 是板载 Flash 的 CS0 |
| `Wire` | TWI1，PB8 SCL / PB9 SDA，另有 PH2 SCL / PH3 SDA |
| `Wire1` | TWI0，PH0 SCL / PH1 SDA |
| `I2S` | I²S0，PB3 BCLK / PB2 LRCK / PB4 DOUT / PB5 DIN / PB13 MCLK |
| `I2SAudio1` | I²S1，默认 PB9 BCLK / PB8 LRCK / PB10 DOUT / PB11 DIN / PB12 MCLK。另有 PE4 / PE3 / PE5 / PE6 / PE0 |
| `I2SAudio2` | I²S2，PG12 BCLK / PG11 LRCK / PG13 DOUT / PG14 DIN / PG10 MCLK |
| `LEDStrip` | LEDC 硬件 WS2812，支持 PE2、PB0、PH2、PH8，由调用方提供帧缓冲 |
| `A0`–`A3` | GPADC0–3 专用模拟输入。参考电压为 1.8 V，范围取决于 AVCC |
| `analogWrite` | PB0–PB7 对应 PWM0–7，500 Hz。默认 8 位，其他有效 GPIO 使用数字电平 |
| `attachInterrupt` | PB、PE、PG、PH 支持 GPIO EINT。回调在 IRQ 上下文运行 |
| `HardwareTimer` | TIM0、TIM1 硬件定时器。支持周期、单次和计数读取 |
| `SerialUSB` | 原生 USB0 DP/DM，全速 USB CDC ACM 设备串口 |
| `SDIO` | SMHC1，PG0 CLK / PG1 CMD / PG2–PG5 D0–D3 |

`SPI` 使用软件片选，sketch 负责拉高和拉低所选外设的 CS。用 `SPIFlash` 连接其他器件时应给器件单独分配 CS，并保持板载 NOR 的 PC3 为高电平。I²C 需要外部上拉。

## HardwareTimer

直接包含 `<HardwareTimer.h>`。库随平台安装，提供 `Timer0` 和 `Timer1`，也可以用 `HardwareTimer(TIM0)` 或 `HardwareTimer(TIM1)` 创建实例。

```cpp
#include <HardwareTimer.h>

volatile bool due;
void onTick() { due = true; }

void setup()
{
    Timer0.setOverflow(500000, MICROSEC_FORMAT);
    Timer0.attachInterrupt(onTick);
    Timer0.resume();
}

void loop()
{
    if (due) {
        due = false;
        // 在前台处理定时任务。
    }
}
```

- `setOverflow()` 接受计数 tick、微秒或 Hz。输入时钟为 24 MHz，手动预分频支持 1 到 128 的 2 的幂，微秒模式自动选分频。实际周期按硬件 tick 向上取整，最大约 6.36 小时。
- `setOneShot()` 让定时器到期停止，之后可再调用 `resume()`。周期模式可不注册回调，此时可以用 `getCount()` 查询当前周期已过去的 tick。
- `pause()` 保留定时器，下一次 `resume()` 从完整周期开始。要释放 TIM 给其他实例或 `tone()`，调用 `end()`。若 TIM1 已被 `tone()` 占用，`Timer1.resume()` 返回 `false`，`lastStatus()` 返回 `HAL_BUSY`。
- 停止后再修改周期、分频、模式或回调。回调在 CPU0 IRQ 上下文运行，适合设置标志或更新计数。R328 的 PWM 另用 `analogWrite()`。

可运行 [HardwareTimer 示例](examples/HardwareTimer)。接口名称参考 [STM32duino HardwareTimer](https://stm32duino.github.io/latest/HardwareTimer-library/) 的基础定时功能。

## USB CDC 和 SDIO

- [USBSerial](examples/USBSerial) 使用 `#include <USBSerial.h>` 和 `SerialUSB.begin()` 启动原生 USB 串口。平台在 `loop()` 返回及默认 `yield()` 时处理 USB 事件，长时间轮询时也可显式调用 `SerialUSB.poll()`。`mounted()` 检查主机是否已配置设备，`if (SerialUSB)` 还检查主机是否打开了 DTR。USB 烧录仍通过 FEL，应用 CDC 启动后会以新的 USB 设备枚举。
- USB 当前提供全速 CDC ACM。自行发布 USB 产品时可通过 `-DR328_USB_VID=...` 和 `-DR328_USB_PID=...` 配置分配给产品的标识，默认使用 TinyUSB 示例 VID/PID。供研发验证的回显示例通过原 UART0 报告 USB 初始化错误。
- [SDIOScan](examples/SDIOScan) 使用 `#include <SDIO.h>` 和 `SDIO.begin()` 枚举 SDIO I/O 卡，并读取 CCCR 版本。驱动支持 1/4 位总线、CMD52 寄存器访问、CMD53 字节和块收发。默认先用 400 kHz 枚举，再运行在 12 MHz，初始总线宽度为 1 位。模块电源和复位 GPIO 由 sketch 按具体板卡控制，SDIO 信号电平需与 VCC-PG 和模块匹配。
- SDIO 功能可用 `enableFunction()` 启用。用 `readRegister()` 和 `writeRegister()` 收发单字节，用 `read()` 和 `write()` 做最多 512 字节的 CMD53 传输。设定 `setBlockSize()` 后可用 `readBlocks()` 和 `writeBlocks()`。数据传输失败时驱动释放控制器，重新调用 `begin()` 后再操作。

当前 USB 枚举和 SDIO 实际收发尚待实板验证。SDIO 需要针对具体 Wi-Fi 芯片补上协议驱动。

## 代码风格

平台自有 C、C++ 和 sketch 使用 4 空格缩进、Allman 大括号、100 列和 ClangFormat 19。条件和循环主体使用大括号。Python 构建和烧录入口使用 Ruff 格式化，缩进 4 空格、优先双引号、100 列。HAL 快照、ArduinoCore-API 和移植自 TinyUSB 的源码各自保留原有格式。`.clang-format-ignore` 排除了这些路径。

在 `Arduino-sunxi/` 下运行。

```sh
find cores system variants libraries examples -type d -name .pio -prune -o \
  -type f \( -name '*.c' -o -name '*.cpp' -o -name '*.h' -o -name '*.ino' \) -print0 \
  | xargs -0 clang-format --dry-run --Werror
ruff format --check --config ruff.toml tools ../platform-sunxi/builder
ruff check --config ruff.toml tools ../platform-sunxi/builder
```

应用格式时将 `clang-format --dry-run --Werror` 换成 `clang-format -i`，并将 `ruff format --check` 换成 `ruff format`。

## 接口范围

- 使用 ArduinoCore-API 1.5.2 的 `Print`、`Stream`、`String`、`IPAddress`、`F()` 和常见兼容头。支持 `setup()`、`loop()`、GPIO、`millis()`、`micros()`、延时、移位、脉宽测量和 `tone()`。使用 `tone()` 时会占用 TIM1。
- `Serial`、`Serial1`、`Serial2` 和 `Serial3` 实现 `HardwareSerial` 接口，支持 IRQ 接收、硬件 FIFO 发送、`serialEvent*` 和常用帧格式。打开 `Serial` 后，newlib 标准输入和输出也通过 UART0。启动参数和 CPU 时钟由引导程序决定，`SystemCoreClock` 提供运行时的时钟估算。
- `SPI` 和 `SPIFlash` 是 `SPIClass` 实例，支持控制器模式、事务、模式 0–3、位序和块传输。注册 SPI 事务中需要保护的中断后，事务期间屏蔽 CPU0 IRQ。Flash 路径启动后应用在 DDR 执行。
- `Wire` 支持 7 位控制器模式、最高 400 kHz、32 字节缓冲、地址与数据 NACK 区分、重复起始和超时标志。通过 `endTransmission(false)` 保持总线，直到下一次传输或 `flush()`、`end()`。超时以毫秒为粒度。
- `I2SClass` 提供三路块读写。完整配置支持主从模式和 16/24/32 位立体声，样本存放在交织的 `uint32_t` 数组中。可在 `begin()` 前调用 `setPins(bclk, lrck, dout, din, mclk)`，省略 `din`、`mclk` 或给未使用的音频数据线传 `PIN_NONE`。`R328LED.h` 提供硬件 LEDC。
- `SunxiHAL.h` 提供当前芯片的 HAL，R328 sketch 也可使用 `R328HAL.h`。例如 DMA、GIC、TIM、RCC、CPU1 和串口/SPI/TWI 的 IT 与 DMA 功能。HAL 外设句柄由 CPU0 管理，同一外设实例由 Arduino 包装或原生 HAL 中的一方管理。
- USB Host、USB HID/MSC、SD 卡存储协议与文件系统、Wi-Fi、EEPROM、SPI 外设模式、I²C 外设模式、LRADC、音频编解码器等接口尚未移植。使用特定 MCU 寄存器、AVR 汇编或其他平台私有 API 的库需要适配。

`system/r328/` 的 HAL 源自当前仓库 `r328-HAL` 工作树，其中的 C++ 适配和扩展见 [HAL 来源记录](system/r328/README.md)。通用 Arduino API 代码及其许可证来自 [ArduinoCore-API 1.5.2](https://github.com/arduino/ArduinoCore-API/releases/tag/1.5.2)。本移植在 `HardwareSPI.h` 中前向声明平台实现的 `SPIClass`。PlatformIO 平台按 [自定义平台清单](https://docs.platformio.org/en/latest/platforms/creating_platform.html) 组织。
