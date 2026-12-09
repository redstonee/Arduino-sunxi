#pragma once

#include "SunxiSerial.h"

namespace arduino
{
class SPIClass;
}

class I2SClass;
class SunxiLEDStrip;

using R328Serial = SunxiSerial;
using R328SPI = arduino::SPIClass;
using R328I2S = I2SClass;
using R328LEDStrip = SunxiLEDStrip;
namespace r328 = sunxi;
