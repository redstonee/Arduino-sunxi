#pragma once

#include "api/HardwareSerial.h"

namespace arduino
{
class SPIClass;
}

class I2SClass;

using R328SPI = arduino::SPIClass;
using R328I2S = I2SClass;
namespace r328 = sunxi;
