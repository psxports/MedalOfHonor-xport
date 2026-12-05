#include "batch.h"

uint32 sub_8001BB28(uint32 environment, sint32 x, sint32 y, sint32 width, sint32 height)
{
    DRAWENV *native_environment;
    FUNCTION_MARKER(0x8001BB28, "SLUS_009.74");
    native_environment = psx_addr(environment, 28);
    if (!native_environment || (environment & 3))
        xport_unimplemented_failfast();
    SetDefDrawEnv(native_environment, x, y, width, height);
    return environment;
}

void sub_8001C748(uint32 packet)
{
    void *native_packet;
    FUNCTION_MARKER(0x8001C748, "SLUS_009.74");
    native_packet = psx_addr(packet, 8);
    if (!native_packet)
        xport_unimplemented_failfast();
    setSprt(native_packet);
}
