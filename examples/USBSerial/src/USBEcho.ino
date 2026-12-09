#include <USBSerial.h>

void setup()
{
    Serial.begin(115200);
    if (!SerialUSB.begin())
    {
        Serial.println(F("USB CDC start failed"));
    }
}

void loop()
{
    if (SerialUSB.available() && SerialUSB.availableForWrite())
    {
        const int value = SerialUSB.read();
        if (value >= 0)
        {
            SerialUSB.write(static_cast<uint8_t>(value));
        }
    }
}
