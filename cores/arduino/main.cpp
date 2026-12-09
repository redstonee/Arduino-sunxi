#include "Arduino.h"
#include "USBPoll.h"

using Constructor = void (*)();
extern "C"
{
    extern Constructor __preinit_array_start[], __preinit_array_end[];
    extern Constructor __init_array_start[], __init_array_end[];
    void *__dso_handle = &__dso_handle;
}

__attribute__((weak)) void initVariant() {}

int main()
{
    init();
    for (auto ctor = __preinit_array_start; ctor != __preinit_array_end; ++ctor)
    {
        (*ctor)();
    }
    for (auto ctor = __init_array_start; ctor != __init_array_end; ++ctor)
    {
        (*ctor)();
    }
    initVariant();
    setup();

    for (;;)
    {
        loop();
        sunxi::pollUSB();
        if (arduino::serialEventRun)
        {
            arduino::serialEventRun();
        }
    }
}
