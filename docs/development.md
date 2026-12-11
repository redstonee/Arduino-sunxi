# Framework development

## Source layout

- The Arduino core in [`cores/arduino`](../cores/arduino) implements Arduino APIs and the sketch entry point.
- The chip-specific HAL, register definitions, startup code, and linker configuration live under [`system`](../system). The platform board definition uses `build.mcu` to select the system directory, while `SunxiHAL.h` selects HAL headers from the board's compiler definitions.
- Board-specific peripheral instances, aliases, and pin-mux tables live under [`variants`](../variants).
- Arduino libraries and bundled sketches live under [`libraries`](../libraries) and [`examples`](../examples).

The R328 HAL is vendored in [`system/r328`](../system/r328). The core vendors ArduinoCore-API 1.5.2 code and its license, with local adaptations for the concrete `HardwareSerial` and `SPIClass` implementations.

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

## Related references

- [PlatformIO board definition](https://github.com/redstonee/platform-sunxi/blob/HEAD/boards/r328s3.json)
- [PlatformIO platform manifest](https://github.com/redstonee/platform-sunxi)
- [ArduinoCore-API 1.5.2](https://github.com/arduino/ArduinoCore-API/releases/tag/1.5.2)
- [PlatformIO platform documentation](https://docs.platformio.org/en/latest/platforms/creating_platform.html)
