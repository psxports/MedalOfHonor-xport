#include "batch.h"
#include <string.h>

void sub_80022480(uint32 destination, uint32 words)
{
    uint32 bytes;
    void *native_destination;
    FUNCTION_MARKER(0x80022480, "SLUS_009.74");
    if (!words)
        return;
    if (words > 0x3FFFFFFF || (destination & 3))
        xport_unimplemented_failfast();
    bytes = words * 4;
    native_destination = psx_addr(destination, bytes);
    if (!native_destination)
        xport_unimplemented_failfast();
    memset(native_destination, 0, bytes);
}

void sub_800224B0(uint32 text)
{
    FUNCTION_MARKER(0x800224B0, "SLUS_009.74");
    if (!text)
        text = 0x80014F8C;
    for (;;)
    {
        sint8 character = r_s8(text);
        ++text;
        if (!character)
            break;
        sub_8002AD00((uint32)(sint32)character);
    }
    sub_8002ADFC();
}
