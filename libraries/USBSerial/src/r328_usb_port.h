#pragma once
#include "r328.h"
#include <stdbool.h>

#define R328_USB_OTG_IRQn ((IRQn_Type)69)

bool r328_usb_port_enable(void);
void r328_usb_port_disable(void);
bool r328_usb_port_enabled(void);
