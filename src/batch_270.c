#include "batch.h"

uint16 sub_8001E1CC(uint32 pixels, sint32 x, sint32 y)
{
    PSX_RECT rectangle = {(sint16)x, (sint16)y, 256, 1};
    uint32 *native_pixels;
    FUNCTION_MARKER(0x8001E1CC, "SLUS_009.74");
    native_pixels = psx_addr(pixels, 512);
    if (!native_pixels || (pixels & 3))
        xport_unimplemented_failfast();
    LoadImagePSX(&rectangle, native_pixels);
    return GetClut(x, y);
}

uint16 sub_8001E23C(uint32 pixels, sint32 x, sint32 y)
{
    PSX_RECT rectangle = {(sint16)x, (sint16)y, 16, 1};
    uint32 *native_pixels;
    FUNCTION_MARKER(0x8001E23C, "SLUS_009.74");
    native_pixels = psx_addr(pixels, 32);
    if (!native_pixels || (pixels & 3))
        xport_unimplemented_failfast();
    LoadImagePSX(&rectangle, native_pixels);
    return GetClut(x, y);
}

sint8 sub_8001E2AC(uint32 character)
{
    uint8 value = (uint8)character;
    FUNCTION_MARKER(0x8001E2AC, "SLUS_009.74");
    if (r_u8(0x8002F29D + value) & 1)
        value += 32;
    return (sint8)value;
}

uint32 sub_8001E3FC(uint32 destination, sint32 bytes)
{
    FUNCTION_MARKER(0x8001E3FC, "SLUS_009.74");
    return bzeroPSX(destination, (uint32)bytes);
}
