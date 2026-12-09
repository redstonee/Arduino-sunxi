#include "tusb.h"

// TinyUSB demonstration identifiers. Set project-specific values for distribution.
#ifndef R328_USB_VID
#define R328_USB_VID 0xCAFE
#endif
#ifndef R328_USB_PID
#define R328_USB_PID 0x4001
#endif

static const tusb_desc_device_t device = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = R328_USB_VID,
    .idProduct = R328_USB_PID,
    .bcdDevice = 0x0100,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 0,
    .bNumConfigurations = 1,
};

static const uint8_t configuration[] = {
    TUD_CONFIG_DESCRIPTOR(1, 2, 0, TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN, 0, 100),
    TUD_CDC_DESCRIPTOR(0, 0, 0x81, 16, 0x02, 0x82, 64),
};

uint8_t const *tud_descriptor_device_cb(void)
{
    return (const uint8_t *)&device;
}

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    return index == 0 ? configuration : NULL;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    static uint16_t descriptor[32];
    const char *const names[] = {"Arduino-sunxi", "R328 USB Serial"};
    if (index == 0)
    {
        descriptor[0] = (TUSB_DESC_STRING << 8) | 4;
        descriptor[1] = 0x0409;
    }
    else
    {
        if (index > TU_ARRAY_SIZE(names) || langid != 0x0409)
        {
            return NULL;
        }
        const char *name = names[index - 1];
        const size_t size = strlen(name);
        descriptor[0] = (TUSB_DESC_STRING << 8) | (2 * size + 2);
        for (size_t i = 0; i < size; ++i)
        {
            descriptor[i + 1] = (uint8_t)name[i];
        }
    }
    return descriptor;
}
