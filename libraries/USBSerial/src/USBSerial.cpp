#include "USBSerial.h"
#include "USBPoll.h"
#include "tusb.h"

USBSerial SerialUSB;

extern "C" uint32_t tusb_time_millis_api(void)
{
    return millis();
}

void sunxi::pollUSB()
{
    static bool polling;
    if (!polling && tud_inited() && R328_GetCoreID() == 0)
    {
        polling = true;
        tud_task_ext(0, false);
        polling = false;
    }
}

bool USBSerial::begin(unsigned long baud)
{
    (void)baud; // The host's CDC line coding does not affect USB bus speed.
    if (_active)
    {
        return true;
    }
    if (R328_GetCoreID() != 0)
    {
        return false;
    }
    const tusb_rhport_init_t config{TUSB_ROLE_DEVICE, TUSB_SPEED_FULL};
    _active = tusb_init(0, &config);
    if (!_active && tud_inited())
    {
        tusb_deinit(0);
    }
    return _active;
}

void USBSerial::end()
{
    if (_active && tusb_deinit(0))
    {
        _active = false;
    }
}

void USBSerial::poll()
{
    if (_active)
    {
        sunxi::pollUSB();
    }
}

bool USBSerial::mounted() const
{
    return _active && tud_mounted();
}

USBSerial::operator bool() const
{
    return _active && tud_cdc_connected();
}

int USBSerial::available()
{
    poll();
    return mounted() ? tud_cdc_available() : 0;
}

int USBSerial::availableForWrite()
{
    poll();
    return mounted() ? tud_cdc_write_available() : 0;
}

int USBSerial::peek()
{
    poll();
    uint8_t value;
    return mounted() && tud_cdc_peek(&value) ? value : -1;
}

int USBSerial::read()
{
    poll();
    return mounted() ? tud_cdc_read_char() : -1;
}

void USBSerial::flush()
{
    poll();
    if (mounted())
    {
        tud_cdc_write_flush();
    }
}

size_t USBSerial::write(uint8_t value)
{
    return write(&value, 1);
}

size_t USBSerial::write(const uint8_t *data, size_t size)
{
    poll();
    if (!mounted() || !data || !size)
    {
        return 0;
    }
    const auto written = tud_cdc_write(data, size);
    tud_cdc_write_flush();
    return written;
}
