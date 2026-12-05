#include "batch.h"
#include <string.h>

void sub_80026980(uint32 destination, uint32 words)
{
    uint32 bytes;
    void *native_destination;
    FUNCTION_MARKER(0x80026980, "SLUS_009.74");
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
