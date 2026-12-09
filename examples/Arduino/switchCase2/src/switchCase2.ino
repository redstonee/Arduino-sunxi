/*
  Switch statement with serial input

  Demonstrates the use of a switch statement. The switch statement allows you
  to choose from among a set of discrete values of a variable. It's like a
  series of if statements.

  To see this sketch in action, open the Serial monitor and send any character.
  The characters a, b, c, d, and e, will turn on LEDs. Any other character will
  turn the LEDs off.

  The circuit:
  - five LEDs attached to PE0 through PE4 through 220 ohm resistors

  created 1 Jul 2009
  by Tom Igoe

  This example code is in the public domain.

  https://docs.arduino.cc/built-in-examples/control-structures/SwitchCase2/
*/

void setup()
{
    // initialize serial communication:
    Serial.begin(9600);
    // initialize the LED pins:
    for (int thisPin = PE0; thisPin <= PE4; thisPin++)
    {
        pinMode(thisPin, OUTPUT);
    }
}

void loop()
{
    // read the sensor:
    if (Serial.available() > 0)
    {
        int inByte = Serial.read();
        // do something different depending on the character received.
        // The switch statement expects single number values for each case; in this
        // example, though, you're using single quotes to tell the controller to get
        // the ASCII value for the character. For example 'a' = 97, 'b' = 98,
        // and so forth:

        switch (inByte)
        {
        case 'a':
            digitalWrite(PE0, HIGH);
            break;
        case 'b':
            digitalWrite(PE1, HIGH);
            break;
        case 'c':
            digitalWrite(PE2, HIGH);
            break;
        case 'd':
            digitalWrite(PE3, HIGH);
            break;
        case 'e':
            digitalWrite(PE4, HIGH);
            break;
        default:
            // turn all the LEDs off:
            for (int thisPin = PE0; thisPin <= PE4; thisPin++)
            {
                digitalWrite(thisPin, LOW);
            }
        }
    }
}
