#pragma once

#if defined(SUNXI_R328S3)
#include "r328/R328HAL.h"
#ifdef __cplusplus
#include "r328/SunxiDevice.h"
#endif
#else
#error "Select a supported Sunxi device through the board's compiler definitions."
#endif
