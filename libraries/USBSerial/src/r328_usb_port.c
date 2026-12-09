#include "r328_hal.h"
#include "r328_usb_port.h"

#define PHY_CLOCK R328_CCU_REG(0x0A70)
#define USB_BUS R328_CCU_REG(0x0A8C)
#define AHB3_CLOCK R328_CCU_REG(0x051C)
#define PSI_CLOCK R328_CCU_REG(0x0510)
#define OTG_CONTROL R328_REG32(0x05100420)
#define PHY_PMU R328_REG32(0x05101810)
#define PHY_RESET_RELEASE (1U << 30)
#define PHY_GATE (1U << 29)
#define PHY_CLOCK_BYPASS (1U << 16)
#define OTG_RESET_RELEASE (1U << 24)
#define OTG_GATE (1U << 8)

static bool enabled;

static uint32_t divided_clock(uint32_t source, uint32_t config)
{
    return source / ((config & 3U) + 1U) >> ((config >> 8) & 3U);
}

static uint32_t peri0_rate(void)
{
    const uint32_t pll = RCC_PLL_PERI0_CTRL;
    const uint32_t ready = (1U << 31) | (1U << 28) | (1U << 27);
    if ((pll & ready) != ready)
    {
        return 0;
    }
    return (uint64_t)R328_OSC24M_HZ * (((pll >> 8) & 0xFFU) + 1U) / ((pll & 1U) + 1U) /
           (((pll >> 1) & 1U) + 1U) / 2U;
}

static uint32_t ahb3_rate(void)
{
    const uint32_t config = AHB3_CLOCK;
    switch ((config >> 24) & 3U)
    {
    case 0:
        return divided_clock(R328_OSC24M_HZ, config);
    case 2:
    {
        const uint32_t psi = PSI_CLOCK;
        const uint32_t source = (psi >> 24) & 3U;
        const uint32_t rate = source == 3 ? peri0_rate() : source == 0 ? R328_OSC24M_HZ : 0;
        return divided_clock(divided_clock(rate, psi), config);
    }
    case 3:
        return divided_clock(peri0_rate(), config);
    default:
        return 0;
    }
}

bool r328_usb_port_enable(void)
{
    if (enabled)
    {
        return true;
    }
    // OTG needs AHB3 above 30 MHz. Preserve the loader's setting when sufficient.
    if (ahb3_rate() <= 30000000U)
    {
        if (HAL_RCC_EnablePeriphPLL0() != HAL_OK)
        {
            return false;
        }
        const uint32_t clockFields = (3U << 24) | (3U << 8) | 3U;
        AHB3_CLOCK = (AHB3_CLOCK & ~clockFields) | (3U << 24) | (2U << 8) | 1U; // 75 MHz.
        R328_DSB();
    }

    USB_BUS = (USB_BUS | OTG_GATE) & ~OTG_RESET_RELEASE;
    PHY_CLOCK = (PHY_CLOCK | PHY_GATE | PHY_CLOCK_BYPASS) & ~(PHY_RESET_RELEASE | (1U << 17));
    R328_DSB();
    HAL_Delay(20);
    PHY_CLOCK |= PHY_RESET_RELEASE;
    USB_BUS |= OTG_RESET_RELEASE;
    R328_DSB();

    PHY_PMU &= ~(1U << 1); // Deassert H3/V3s-style PHY SIDDQ.
    OTG_CONTROL |= 1U;     // Route the shared PHY to MUSB in peripheral mode.
    R328_DSB();
    enabled = true;
    return true;
}

void r328_usb_port_disable(void)
{
    if (!enabled)
    {
        return;
    }
    USB_BUS &= ~(OTG_GATE | OTG_RESET_RELEASE);
    PHY_CLOCK &= ~(PHY_GATE | PHY_RESET_RELEASE);
    R328_DSB();
    enabled = false;
}

bool r328_usb_port_enabled(void)
{
    return enabled;
}
