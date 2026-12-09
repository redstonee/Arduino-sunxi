# USBSerial for R328

This library includes the CDC device subset of TinyUSB 0.21.0 under the MIT license. The Sunxi MUSB port is adapted for the R328 register base, PHY routing, reset/clock control and HAL GIC. The variant uses the R328-S3 full-speed device port and exposes an Arduino `Stream` as `SerialUSB`. [TinyUSB release](https://github.com/hathach/tinyusb/releases/tag/0.21.0)

The USB descriptors use the TinyUSB demonstration VID and CDC PID by default. A deployed product can select its assigned VID/PID through the `R328_USB_VID` and `R328_USB_PID` build macros. `SerialUSB.begin()` makes the port available to the host, and `SerialUSB.end()` disconnects it. The port and stream are operated from the CPU0 foreground.
