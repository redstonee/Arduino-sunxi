#include "I2S.h"
#include "LEDStrip.h"
#include "SPI.h"
#include "Wire.h"
#include "variant_pinmux.h"

arduino::HardwareSerial Serial(UART0, r328s3::uart0Pins.tx, r328s3::uart0Pins.rx);
arduino::HardwareSerial &Serial0 = Serial;
arduino::HardwareSerial Serial1(UART1, r328s3::uart1Pins.tx, r328s3::uart1Pins.rx);
arduino::HardwareSerial Serial2(UART2, r328s3::uart2Pins.tx, r328s3::uart2Pins.rx);
arduino::HardwareSerial Serial3(UART3, r328s3::uart3Pins.tx, r328s3::uart3Pins.rx);

SPIClass SPI(SPI1, r328s3::spi1Pins.sck, r328s3::spi1Pins.miso, r328s3::spi1Pins.mosi);
SPIClass SPIFlash(SPI0, r328s3::spi0Pins.sck, r328s3::spi0Pins.miso, r328s3::spi0Pins.mosi);

TwoWire Wire(I2C1, r328s3::i2c1Pins.sda, r328s3::i2c1Pins.scl);
TwoWire Wire1(I2C0, r328s3::i2c0Pins.sda, r328s3::i2c0Pins.scl);

I2SClass I2S(I2S0, r328s3::i2s0Pins);
I2SClass I2SAudio1(I2S1, r328s3::i2s1Pins);
I2SClass I2SAudio2(I2S2, r328s3::i2s2Pins);
SunxiLEDStrip LEDStrip;
