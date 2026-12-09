#include <Arduino.h>
#include <SDIO.h>

void setup()
{
    Serial.begin(115200);
    // Enable the SDIO card's board-specific power/reset GPIO here, if present.
    if (!SDIO.begin())
    {
        Serial.print(F("SDIO init failed, HAL status "));
        Serial.println(SDIO.status());
        return;
    }
    Serial.print(F("SDIO I/O functions: "));
    Serial.println(SDIO.functions());
    Serial.print(F("OCR: 0x"));
    Serial.println(SDIO.cardOcr(), HEX);
    uint8_t revision;
    if (SDIO.readRegister(0, 0, revision))
    {
        Serial.print(F("CCCR/SDIO revision: 0x"));
        Serial.println(revision, HEX);
    }
}

void loop() {}
