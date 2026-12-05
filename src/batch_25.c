#include "batch.h"

void sub_8004A868(uint32 target)
{
    uint32 index = 0, offset = 0, kind, count;
    FUNCTION_MARKER(0x8004A868, "LEVEL.BIN");
    if (!(r_u32(target + 0x10) & 0x20000)) return;
    if (!r_u16(target + 0x36)) return;
    do
    {
        kind = r_u32(r_u32(target + 0x304) + offset + 8);
        if (kind == 9 || kind == 5 || kind == 6)
            w_u32(r_u32(target + 0x304) + offset + 8, 8);
        count = r_u16(target + 0x36);
        ++index;
        offset += 72;
    } while ((sint32)index < (sint32)count);
}
