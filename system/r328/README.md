# R328 HAL 来源

此目录保留本仓库 `r328-HAL` 工作树中编译和 FEL 启动需要的文件，底层 Git HEAD 为 `f8f0f73033296ca42464fc78fa245750b1eea378`，同时含该工作树未提交的 CPU1 和打包更新。保存源码快照可以让 `Arduino-sunxi` 独立编译和打包。

平台侧修改包括设备头的 C++ 静态断言、链接脚本的 C++ 初始化数组，以及 EXTI 单引脚回调与 variant mux 配置、UART FIFO 接口与帧格式、I²C 可保留总线的轮询传输、TIM 停止及单次完成时释放中断。SPI 与 USB 使用同一个 PLL_PERI0 启用接口。原 HAL 的应用入口和示例 MSP 由 Arduino core 与 variant 提供。FEL DRAM 与 NOR loader、镜像验证、实际下载和烧写仍使用 HAL 的实现。

GPADC 采样、PWM 通道控制和 GPIO 配置读取也由这层 HAL 提供，供 Arduino core 调用。

framework 包自带与 `r328-HAL` 中相同的原厂 R328 `boot0-spinand.bin`。它含有 DDR 初始化和训练程序，原始 SHA-256 为 `7d67bfbfd681b5fe65a5491bba7c357d33fed362a8f37470e06a6f928c8e38ad`。DRAM 下载从它提取初始化代码和参数，NOR 打包则保留 DDR 初始化部分并生成配置后的 boot0。 [boot0](prebuilt/r328/boot0-spinand.bin) · [NOR 镜像配置](prebuilt/r328/spinor.json)
