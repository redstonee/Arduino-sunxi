/*
  Input Pull-up Serial

  This example demonstrates the use of pinMode(INPUT_PULLUP). It reads a digital
  input on pin PB13 and prints the results to the Serial Monitor.

  The circuit:
  - momentary switch attached from pin PB13 to ground
  - built-in LED on LED_BUILTIN

  Unlike pinMode(INPUT), there is no pull-down resistor necessary. An internal
  resistor pulls PB13 up to the GPIO bank supply. This configuration causes the input to read
  HIGH when the switch is open, and LOW when it is closed.

  created 14 Mar 2012
  by Scott Fitzgerald

  This example code is in the public domain.

  https://docs.arduino.cc/built-in-examples/digital/InputPullupSerial/
*/

void setup()
{
    // start serial connection
    Serial.begin(9600);
    // configure pin PB13 as an input and enable the internal pull-up resistor
    pinMode(PB13, INPUT_PULLUP);
    pinMode(LED_BUILTIN, OUTPUT);
}

void loop()
{
    // read the pushbutton value into a variable
    int sensorVal = digitalRead(PB13);
    // print out the value of the pushbutton
    Serial.println(sensorVal);

    // Keep in mind the pull-up means the pushbutton's logic is inverted. It goes
    // HIGH when it's open, and LOW when it's pressed. Turn on LED_BUILTIN when the
    // button's pressed, and off when it's not:
    if (sensorVal == HIGH)
    {
        digitalWrite(LED_BUILTIN, LOW);
    }
    else
    {
        digitalWrite(LED_BUILTIN, HIGH);
    }
}
