#include "variant_pinmux.h"

namespace r328s3
{

constexpr sunxi::UartPins uart0Pins{{PIN_SERIAL_TX, 3}, {PIN_SERIAL_RX, 3}};
constexpr sunxi::UartPins uart1Pins{{PIN_SERIAL1_TX, 2}, {PIN_SERIAL1_RX, 2}};
constexpr sunxi::UartPins uart2Pins{{PIN_SERIAL2_TX, 4}, {PIN_SERIAL2_RX, 4}};
constexpr sunxi::UartPins uart3Pins{{PIN_SERIAL3_TX, 2}, {PIN_SERIAL3_RX, 2}};

constexpr sunxi::SpiPins spi0Pins{{PC0, 4}, {PC4, 4}, {PC2, 4}};
constexpr sunxi::SpiPins spi1Pins{{PIN_SPI_SCK, 3}, {PIN_SPI_MISO, 3}, {PIN_SPI_MOSI, 3}};

constexpr sunxi::I2cPins i2c0Pins{{PIN_WIRE1_SDA, 2}, {PIN_WIRE1_SCL, 2}};
constexpr sunxi::I2cPins i2c1Pins{{PIN_WIRE_SDA, 4}, {PIN_WIRE_SCL, 4}};

constexpr sunxi::I2sPins i2s0Pins{{PB3, 5}, {PB2, 5}, {PB4, 4}, {PB5, 5}, {PB13, 5}};
constexpr sunxi::I2sPins i2s1Pins{{PB9, 2}, {PB8, 2}, {PB10, 2}, {PB11, 4}, {PB12, 2}};
constexpr sunxi::I2sPins i2s2Pins{{PG12, 3}, {PG11, 3}, {PG13, 3}, {PG14, 4}, {PG10, 3}};

} // namespace r328s3

namespace
{

template <typename Peripheral, typename Pins> struct Route
{
    Peripheral *instance;
    Pins pins;
};

const Route<UART_TypeDef, sunxi::UartPins> uartRoutes[] = {
    {UART0, r328s3::uart0Pins}, {UART0, {{PB8, 5}, {PB9, 5}}}, {UART1, r328s3::uart1Pins},
    {UART2, r328s3::uart2Pins}, {UART2, {{PB0, 2}, {PB1, 2}}}, {UART3, r328s3::uart3Pins},
};

const Route<SPI_TypeDef, sunxi::SpiPins> spiRoutes[] = {
    {SPI0, r328s3::spi0Pins},
    {SPI1, r328s3::spi1Pins},
    {SPI1, {{PH1, 4}, {PH3, 4}, {PH0, 4}}},
};

const Route<I2C_TypeDef, sunxi::I2cPins> i2cRoutes[] = {
    {I2C0, r328s3::i2c0Pins},
    {I2C1, r328s3::i2c1Pins},
    {I2C1, {{PH3, 2}, {PH2, 2}}},
};

const Route<I2S_TypeDef, sunxi::I2sPins> i2sRoutes[] = {
    {I2S0, r328s3::i2s0Pins},
    {I2S1, r328s3::i2s1Pins},
    {I2S1, {{PE4, 2}, {PE3, 2}, {PE5, 2}, {PE6, 3}, {PE0, 2}}},
    {I2S2, r328s3::i2s2Pins},
};

constexpr sunxi::PwmPin pwmPins[] = {
    {{PB0, 3}, 0}, {{PB1, 3}, 1}, {{PB2, 3}, 2}, {{PB3, 3}, 3},
    {{PB4, 3}, 4}, {{PB5, 3}, 5}, {{PB6, 3}, 6}, {{PB7, 3}, 7},
};

constexpr sunxi::AlternatePin ledcPins[] = {{PB0, 5}, {PIN_LEDC, 2}, {PH2, 3}, {PH8, 2}};
constexpr uint8_t eintMux = 6;

} // namespace

const uint8_t sunxi::adcPins[NUM_ANALOG_INPUTS] = {A0, A1, A2, A3};

const sunxi::SdioPin sunxi::sdioPins[6] = {
    {{PG0, 2}, GPIO_NOPULL}, // CLK
    {{PG1, 2}, GPIO_PULLUP}, // CMD
    {{PG2, 2}, GPIO_PULLUP}, // D0
    {{PG3, 2}, GPIO_PULLUP}, // D1
    {{PG4, 2}, GPIO_PULLUP}, // D2
    {{PG5, 2}, GPIO_PULLUP}, // D3
};

sunxi::Pin sunxi::gpio(uint8_t pin)
{
    if (pin >= PB0 && pin <= PB13)
    {
        return {GPIOB, 1U << (pin - PB0), eintMux};
    }
    if (pin >= PC0 && (pin <= PC4 || (pin >= PC15 && pin <= PC16)))
    {
        return {GPIOC, 1U << (pin - PC0)};
    }
    if (pin >= PE0 && pin <= PE6)
    {
        return {GPIOE, 1U << (pin - PE0), eintMux};
    }
    if (pin >= PG0 && pin <= PG14)
    {
        return {GPIOG, 1U << (pin - PG0), eintMux};
    }
    if (pin >= PH0 && pin <= PH9)
    {
        return {GPIOH, 1U << (pin - PH0), eintMux};
    }
    return {};
}

const sunxi::UartPins *sunxi::uartPins(UART_TypeDef *instance, uint8_t rx, uint8_t tx)
{
    for (const auto &route : uartRoutes)
    {
        if (route.instance == instance && route.pins.rx.pin == rx && route.pins.tx.pin == tx)
        {
            return &route.pins;
        }
    }
    return nullptr;
}

const sunxi::SpiPins *sunxi::spiPins(SPI_TypeDef *instance, uint8_t sck, uint8_t miso, uint8_t mosi)
{
    for (const auto &route : spiRoutes)
    {
        const auto &pins = route.pins;
        if (route.instance == instance && pins.sck.pin == sck && pins.miso.pin == miso &&
            pins.mosi.pin == mosi)
        {
            return &pins;
        }
    }
    return nullptr;
}

const sunxi::I2cPins *sunxi::i2cPins(I2C_TypeDef *instance, uint8_t sda, uint8_t scl)
{
    for (const auto &route : i2cRoutes)
    {
        if (route.instance == instance && route.pins.sda.pin == sda && route.pins.scl.pin == scl)
        {
            return &route.pins;
        }
    }
    return nullptr;
}

const sunxi::I2sPins *sunxi::i2sPins(I2S_TypeDef *instance, uint8_t bclk, uint8_t lrck,
                                     uint8_t dout, uint8_t din, uint8_t mclk)
{
    for (const auto &route : i2sRoutes)
    {
        const auto &pins = route.pins;
        if (route.instance == instance && pins.bclk.pin == bclk && pins.lrck.pin == lrck &&
            (dout == PIN_NONE || pins.dout.pin == dout) &&
            (din == PIN_NONE || pins.din.pin == din) && (mclk == PIN_NONE || pins.mclk.pin == mclk))
        {
            return &pins;
        }
    }
    return nullptr;
}

const sunxi::PwmPin *sunxi::pwmPin(uint8_t pin)
{
    for (const auto &route : pwmPins)
    {
        if (route.pin.pin == pin)
        {
            return &route;
        }
    }
    return nullptr;
}

const sunxi::AlternatePin *sunxi::ledcPin(uint8_t pin)
{
    for (const auto &route : ledcPins)
    {
        if (route.pin == pin)
        {
            return &route;
        }
    }
    return nullptr;
}
