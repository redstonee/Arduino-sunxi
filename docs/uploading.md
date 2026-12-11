# Building and uploading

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

Put code in `src/main.cpp` and include `Arduino.h`, or put an `.ino` sketch in `src/`. PlatformIO places ELF, BIN, and map files under `.pio/build/<environment>/`. Building alone requires only the source and toolchain.

## USB FEL upload

Add `xfel` to your PATH or set `custom_xfel` in PlatformIO. DRAM upload and NOR image packaging use the original 32 KiB R328 boot0 bundled with the framework. To use another copy of the original image, set `custom_boot0` in PlatformIO or pass `--boot0` to `upload.py`. The tools verify its SHA-256 hash to match the DDR parameters and boot ABI. [xfel](https://github.com/xboot/xfel) · [Bundled boot0](../system/r328/prebuilt/r328/boot0-spinand.bin)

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
- You can run `upload.py` directly with `--flash-size 16MB`, or pass explicit paths to the ELF, BIN, boot0 image, xfel, and GNU Arm tools. [upload.py](../tools/upload.py)

```sh
python3 tools/upload.py dram run --build-dir /path/to/.pio/build/r328s3 --dry-run
python3 tools/upload.py nor flash --build-dir /path/to/.pio/build/r328s3 --dry-run
```
