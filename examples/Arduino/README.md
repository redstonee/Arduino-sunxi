# Arduino 官方例程移植

每个子目录是一个独立的 PlatformIO 项目。以不阻塞循环的闪灯例程为例，从仓库根目录执行。

```sh
pio run -d Arduino-sunxi/examples/Arduino/BlinkWithoutDelay
pio run -d Arduino-sunxi/examples/Arduino/BlinkWithoutDelay -t upload
```

例程共用 [PlatformIO 配置](common.ini)，默认使用 `r328s3` 和 `fel-dram`。串口例程保留官方的 9600 波特率，使用 UART0 的 PH0 TX、PH1 RX。`SerialPassthrough` 使用原生 USB CDC 和 UART1，`MultiSerial` 使用 UART0 和 UART1。UART1 的 TX/RX 为 PG6/PG7。

| 类别 | 例程 |
| --- | --- |
| 基础 | [BareMinimum](BareMinimum)、[Blink](Blink)、[DigitalReadSerial](DigitalReadSerial)、[AnalogReadSerial](AnalogReadSerial)、[ReadAnalogVoltage](ReadAnalogVoltage)、[Fade](Fade) |
| 数字输入输出 | [BlinkWithoutDelay](BlinkWithoutDelay)、[Button](Button)、[Debounce](Debounce)、[DigitalInputPullup](DigitalInputPullup)、[StateChangeDetection](StateChangeDetection)、[toneMelody](toneMelody)、[tonePitchFollower](tonePitchFollower) |
| 模拟输入和 PWM | [AnalogInput](AnalogInput)、[AnalogInOutSerial](AnalogInOutSerial)、[Calibration](Calibration)、[Fading](Fading)、[Smoothing](Smoothing) |
| 通信 | [ASCIITable](ASCIITable)、[Dimmer](Dimmer)、[MultiSerial](MultiSerial)、[PhysicalPixel](PhysicalPixel)、[ReadASCIIString](ReadASCIIString)、[SerialEvent](SerialEvent)、[SerialPassthrough](SerialPassthrough)、[Wire Master Writer](master_writer) |
| 控制结构 | [IfStatementConditional](IfStatementConditional)、[switchCase](switchCase)、[switchCase2](switchCase2) |
| 字符串 | [CharacterAnalysis](CharacterAnalysis)、[StringConstructors](StringConstructors)、[StringToInt](StringToInt) |

- 闪灯、渐变和大多数单灯例程使用 `LED_BUILTIN`（PB6），`Calibration` 用 PB7 显示校准状态。`ReadASCIIString` 使用 PB0/PB1/PB2 驱动 RGB LED，`switchCase2` 使用 PE0–PE4。
- 按钮例程使用 PB13。`DigitalInputPullup` 将按钮接向地。其余按钮例程使用外部下拉，按下时接向该 GPIO 所属电源域的数字电平。
- ADC 例程使用专用 GPADC0（`A0`）。输入范围由板卡的 AVCC 决定，R328 ADC 换算参考为 1.8 V。用电位器测试时将两端接 1.8 V 模拟电源和地，滑动端接 A0。
- 音调例程使用 PE2，可接无源压电片。低阻扬声器需要外部驱动电路。
- `master_writer` 使用 PB8 SCL、PB9 SDA，需要总线外部上拉和地址为 `0x08` 的 I²C 接收设备。

内置例程来自 Arduino 官方仓库提交 `50b66a3ce1e4e5e69cd96d3af5ca41a3383b311a`，附带上游 [CC0 许可证](LICENSE-CC0.txt)。Wire Master Writer 来自 Arduino AVR Core，自带公有领域声明。各 sketch 保留原作者和原例程链接。 [Arduino 官方例程源码](https://github.com/arduino/arduino-examples/tree/50b66a3ce1e4e5e69cd96d3af5ca41a3383b311a/examples) · [Wire Master Writer 源码](https://github.com/arduino/ArduinoCore-avr/blob/master/libraries/Wire/examples/master_writer/master_writer.ino)
