#include "Arduino.h"
#include "SunxiHAL.h"
#include "USBPoll.h"

using Constructor = void (*)();
extern "C"
{
    extern Constructor __preinit_array_start[], __preinit_array_end[];
    extern Constructor __init_array_start[], __init_array_end[];
    void *__dso_handle = &__dso_handle;
}

__attribute__((weak)) void initVariant() {}

extern "C"
{
    void setup1() __attribute__((weak));
    void loop1() __attribute__((weak));
}

namespace
{

void runSecondaryCore(void *)
{
    if (setup1 != nullptr)
    {
        setup1();
    }
    if (loop1 != nullptr)
    {
        for (;;)
        {
            loop1();
        }
    }
}

} // namespace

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

    if (setup1 != nullptr || loop1 != nullptr)
    {
        sunxi::startSecondaryCore(runSecondaryCore, nullptr);
    }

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
