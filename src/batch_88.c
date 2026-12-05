#include "batch.h"

void sub_80062358(void)
{
    static const uint32 destinations[4] = {
        0x8009A649, 0x8009A701, 0x8009A6A5, 0x8009A75D
    };
    uint32 scene, index, value;
    FUNCTION_MARKER(0x80062358, "LEVEL.BIN");
    scene = r_u32(0x8009CC64);
    if (r_u32(scene + 0xA0))
        return;
    for (index = 0; index < 4; ++index) {
        value = r_u8(scene + 0xCE);
        w_u8(destinations[index], value);
        value = r_u8(scene + 0xCF);
        w_u8(destinations[index] + 1, value);
        value = r_u8(scene + 0xD0);
        w_u8(destinations[index] + 2, value);
    }
}

uint32 sub_800624AC(void)
{
    FUNCTION_MARKER(0x800624AC, "LEVEL.BIN");
    level_sub_80061E14();
    return 0;
}
