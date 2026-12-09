# R328 HAL provenance

This directory vendors the R328 HAL sources used for firmware builds and FEL boot. The snapshot is based on commit `f8f0f73033296ca42464fc78fa245750b1eea378` and includes local CPU1 and image packaging changes from the original HAL checkout. The snapshot lets Arduino-sunxi build and package firmware independently.

The port adds C++ static assertions to the device headers and C++ initialization arrays to the linker script. It also adds per-pin EXTI callbacks and variant pin mux selection, UART FIFO operations and frame formats, polled I²C transfers that can hold the bus, and timer IRQ release when stopping or completing a one-shot operation. SPI and USB share the PLL_PERI0 enable function. The Arduino core and variant supply the application entry point and the example MSP setup. The HAL supplies the FEL DRAM and NOR loaders, image verification, and upload and flash implementations.

The Arduino core uses the HAL for GPADC sampling, PWM channel control, and GPIO configuration reads.

The framework includes the same original Allwinner R328 `boot0-spinand.bin` as the R328 HAL checkout. It contains DDR initialization and training code. Its original SHA-256 is `7d67bfbfd681b5fe65a5491bba7c357d33fed362a8f37470e06a6f928c8e38ad`. DRAM upload extracts the initialization code and parameters from this image. NOR image packaging keeps the DDR initialization code and produces a configured copy of boot0. [Bundled boot0](prebuilt/r328/boot0-spinand.bin) · [NOR image profile](prebuilt/r328/spinor.json)
