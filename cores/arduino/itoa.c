#include "api/itoa.h"

#include <limits.h>

/* This Arm EABI uses the same integer width for int and long. Newlib
 * supplies itoa/utoa, while ArduinoCore-API also uses their long variants. */
_Static_assert(LONG_MAX == INT_MAX && ULONG_MAX == UINT_MAX, "Expected 32-bit Arm integers");

char *ltoa(long value, char *string, int radix)
{
    return itoa((int)value, string, radix);
}

char *ultoa(unsigned long value, char *string, int radix)
{
    return utoa((unsigned int)value, string, radix);
}
