#include "batch.h"

void sub_8001B9A8(uint32 packet)
{
    void *native_packet;
    FUNCTION_MARKER(0x8001B9A8, "SLUS_009.74");
    native_packet = psx_addr(packet, 8);
    if (!native_packet)
        xport_unimplemented_failfast();
    setPolyF4(native_packet);
}

void sub_8001B9C8(uint32 packet, sint32 dfe, sint32 dtd, uint32 tpage)
{
    void *native_packet;
    FUNCTION_MARKER(0x8001B9C8, "SLUS_009.74");
    native_packet = psx_addr(packet, 8);
    if (!native_packet || (packet & 3))
        xport_unimplemented_failfast();
    setDrawMode1(native_packet, dfe, dtd, tpage);
}

void sub_8001B9F8(uint32 packet)
{
    void *native_packet;
    FUNCTION_MARKER(0x8001B9F8, "SLUS_009.74");
    native_packet = psx_addr(packet, 8);
    if (!native_packet)
        xport_unimplemented_failfast();
    setPolyFT4(native_packet);
}

uint16 sub_8001BA18(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x8001BA18, "SLUS_009.74");
    return GetClut(x, y);
}

void sub_8001BA38(uint32 packet, uint32 enabled)
{
    void *native_packet;
    FUNCTION_MARKER(0x8001BA38, "SLUS_009.74");
    native_packet = psx_addr(packet, 8);
    if (!native_packet)
        xport_unimplemented_failfast();
    setSemiTrans(native_packet, enabled);
}

void sub_8001BA68(sint32 distance)
{
    FUNCTION_MARKER(0x8001BA68, "SLUS_009.74");
    SetGeomScreen(distance);
}

void sub_8001BA78(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x8001BA78, "SLUS_009.74");
    SetGeomOffset(x, y);
}
