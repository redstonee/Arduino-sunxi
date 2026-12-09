#include <Arduino.h>
#include <Wire.h>

void setup()
{
    Serial.begin(115200);
    Wire.begin();
    Wire.setClock(100000);
}

void loop()
{
    Serial.println(F("Scanning PB8 (SCL), PB9 (SDA)"));
    for (uint8_t address = 0x08; address <= 0x77; ++address)
    {
        Wire.beginTransmission(address);
        const uint8_t result = Wire.endTransmission();
        if (result == 0)
        {
            Serial.print(F("Device at 0x"));
            Serial.println(address, HEX);
        }
        else if (result != 2)
        {
            Serial.print(F("Bus error "));
            Serial.println(result);
            break;
        }
    }
    delay(3000);
}
