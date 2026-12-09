#pragma once

#include <stdint.h>

/* GPIO number = 32 * physical bank + pin; GPADC inputs are separate pins. */
enum
{
    PB0 = 32,
    PB1 = 33,
    PB2 = 34,
    PB3 = 35,
    PB4 = 36,
    PB5 = 37,
    PB6 = 38,
    PB7 = 39,
    PB8 = 40,
    PB9 = 41,
    PB10 = 42,
    PB11 = 43,
    PB12 = 44,
    PB13 = 45,
    PC0 = 64,
    PC1 = 65,
    PC2 = 66,
    PC3 = 67,
    PC4 = 68,
    PC15 = 79,
    PC16 = 80,
    PE0 = 128,
    PE1 = 129,
    PE2 = 130,
    PE3 = 131,
    PE4 = 132,
    PE5 = 133,
    PE6 = 134,
    PG0 = 192,
    PG1 = 193,
    PG2 = 194,
    PG3 = 195,
    PG4 = 196,
    PG5 = 197,
    PG6 = 198,
    PG7 = 199,
    PG8 = 200,
    PG9 = 201,
    PG10 = 202,
    PG11 = 203,
    PG12 = 204,
    PG13 = 205,
    PG14 = 206,
    PH0 = 224,
    PH1 = 225,
    PH2 = 226,
    PH3 = 227,
    PH4 = 228,
    PH5 = 229,
    PH6 = 230,
    PH7 = 231,
    PH8 = 232,
    PH9 = 233,
    A0 = 240,
    A1,
    A2,
    A3,
    PIN_NONE = 255
};

#define NUM_DIGITAL_PINS (PH9 + 1)
#define NUM_ANALOG_INPUTS 4
#define ADC_RESOLUTION 12
#define LED_BUILTIN PB6
#define LED_BUILTIN_2 PB7

#define PIN_SERIAL_TX PH0
#define PIN_SERIAL_RX PH1
#define PIN_SERIAL1_TX PG6
#define PIN_SERIAL1_RX PG7
#define PIN_SERIAL2_TX PE3
#define PIN_SERIAL2_RX PE4
#define PIN_SERIAL3_TX PH4
#define PIN_SERIAL3_RX PH5
#define PIN_WIRE_SCL PB8
#define PIN_WIRE_SDA PB9
#define PIN_WIRE1_SCL PH0
#define PIN_WIRE1_SDA PH1
#define PIN_SPI_SS PH4
#define PIN_SPI_SCK PH5
#define PIN_SPI_MOSI PH6
#define PIN_SPI_MISO PH7
#define PIN_LEDC PE2
#define LEDC_INSTANCE LEDC
#define TIMER_TONE TIM1
#define TIMER_TONE_CLOCK R328_OSC24M_HZ

#define SERIAL_PORT_MONITOR Serial
#define SERIAL_PORT_HARDWARE Serial
#define SERIAL_PORT_HARDWARE_OPEN Serial1
#define WIRE_INTERFACES_COUNT 2
#define SPI_INTERFACES_COUNT 2

enum
{
    SS = PIN_SPI_SS,
    SCK = PIN_SPI_SCK,
    MOSI = PIN_SPI_MOSI,
    MISO = PIN_SPI_MISO,
    SDA = PIN_WIRE_SDA,
    SCL = PIN_WIRE_SCL
};
