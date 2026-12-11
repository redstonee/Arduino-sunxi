# Arduino-sunxi

Arduino-sunxi is a bare-metal Arduino framework for Allwinner Sunxi SoCs, used with the [Sunxi PlatformIO platform](https://github.com/redstonee/platform-sunxi). The framework currently supports the Allwinner R328-S3.

## Quick start

Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/index.html), then create a project with this `platformio.ini`:

```ini
[env:r328s3]
platform = https://github.com/redstonee/platform-sunxi.git
board = r328s3
framework = arduino
upload_protocol = fel-dram
monitor_speed = 115200
```

Create `src/main.cpp`:

```cpp
#include <Arduino.h>

void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
}

void loop()
{
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(500);
}
```

Build with `pio run` and upload with `pio run -t upload`. The board must be in FEL mode for upload. See the [upload guide](docs/uploading.md) for board preparation, DRAM download, and SPI NOR flashing.

## Documentation

- [Supported board, variants, and pin assignments](docs/boards-and-pins.md)
- [Arduino APIs and hardware libraries](docs/arduino-apis.md)
- [Build outputs, FEL upload, and SPI NOR flashing](docs/uploading.md)
- [Framework layout, HAL integration, and code style](docs/development.md)
- [Bundled examples](examples)

The PlatformIO platform installs this framework from its Git repository. The [platform manifest](https://github.com/redstonee/platform-sunxi) contains the framework package configuration.
