/*
  Button

  Turns on and off a light emitting diode(LED) connected to LED_BUILTIN,
  when pressing a pushbutton attached to pin PB13.

  The circuit:
  - LED attached from LED_BUILTIN to ground through 220 ohm resistor
  - pushbutton attached to pin PB13 from the GPIO bank supply
  - 10K resistor attached to pin PB13 from ground

  - Note: on most Arduinos there is already an LED on the board
    attached to LED_BUILTIN.

  created 2005
  by DojoDave <http://www.0j0.org>
  modified 30 Aug 2011
  by Tom Igoe

  This example code is in the public domain.

  https://docs.arduino.cc/built-in-examples/digital/Button/
*/

// constants won't change. They're used here to set pin numbers:
const int buttonPin = PB13;     // the number of the pushbutton pin
const int ledPin = LED_BUILTIN; // the number of the LED pin

// variables will change:
int buttonState = 0; // variable for reading the pushbutton status

void setup()
{
    // initialize the LED pin as an output:
    pinMode(ledPin, OUTPUT);
    // initialize the pushbutton pin as an input:
    pinMode(buttonPin, INPUT);
}

void loop()
{
    // read the state of the pushbutton value:
    buttonState = digitalRead(buttonPin);

    // check if the pushbutton is pressed. If it is, the buttonState is HIGH:
    if (buttonState == HIGH)
    {
        // turn LED on:
        digitalWrite(ledPin, HIGH);
    }
    else
    {
        // turn LED off:
        digitalWrite(ledPin, LOW);
    }
}
