#include "batch.h"

uint16 upload_palette_256(const uint8 *pixels, sint32 x, sint32 y)
{
    PSX_RECT rectangle = {(sint16)x, (sint16)y, 256, 1};
    FUNCTION_MARKER(0x8001E1CC, "SLUS_009.74");
    if (gpu_load_image_span(&rectangle, pixels, 512) < 0)
        xport_unimplemented_failfast();
    return GetClut(x, y);
}

uint16 upload_palette_16(const uint8 *pixels, sint32 x, sint32 y)
{
    PSX_RECT rectangle = {(sint16)x, (sint16)y, 16, 1};
    FUNCTION_MARKER(0x8001E23C, "SLUS_009.74");
    if (gpu_load_image_span(&rectangle, pixels, 32) < 0)
        xport_unimplemented_failfast();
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
