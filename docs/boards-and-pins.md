# Supported boards and pins

## Supported chips

| SoC | PlatformIO board ID | Arduino variant | Sketch CPU | Board boot configuration |
| --- | --- | --- | --- | --- |
| Allwinner R328-S3 | `r328s3` | [`r328s3`](../variants/r328s3) | Cortex-A7, CPU0 | 128 MiB DDR, 8 MiB SPI NOR by default |

FEL download and SPI NOR cold boot use the same firmware, linked at `0x40000000`. CPU0 and CPU1 each have a 64 MiB DDR partition. To run a secondary sketch task on CPU1, define `setup1()` and/or `loop1()`. CPU1 calls `setup1()` once and then calls `loop1()` continuously while CPU0 runs the regular `setup()` and `loop()`.

CPU1 starts with IRQ/FIQ masked and does not initialize peripherals. HAL handles and Arduino peripheral objects are CPU0-owned; keep each peripheral instance on one core. Synchronize data shared between cores explicitly. Use `HAL_CPU1_BSS` for zero-initialized CPU1-private state.

## Variant and pin tables

GPIO names follow the SoC port names, such as `PB6`. The original HAL example uses PB6 and PB7 for `LED_BUILTIN` and `LED_BUILTIN_2`. Check your board for exposed pins, LED polarity, and voltage levels. The [variant](../variants/r328s3) defines peripheral instances and defaults; the default instances and `setPins()` share the same GPIO and pin-mux tables.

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
