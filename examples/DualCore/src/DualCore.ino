void setup()
{
    Serial.begin(115200);
}

void loop()
{
    Serial.println("CPU0 loop");
    delay(1000);
}

void setup1()
{
    pinMode(LED_BUILTIN, OUTPUT);
}

void loop1()
{
    static unsigned long previousMillis = 0;
    const unsigned long now = millis();
    if (now - previousMillis >= 500)
    {
        previousMillis = now;
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    }
}
