#include "batch.h"
#include "xport_trace.h"

void sub_80053CF0(uint32 index)
{
    uint32 slot = 0x80098970 + (index << 2);
    FUNCTION_MARKER(0x80053CF0, "LEVEL.BIN");
    if (r_u32(slot) != 0xFFFFFFFF) sub_8008C8F4(index);
    w_u32(slot, 0xFFFFFFFF);
}

void sub_80053D40(uint32 owner)
{
    uint32 index = 0, count;
    FUNCTION_MARKER(0x80053D40, "LEVEL.BIN");
    count = r_u32(0x80098984);
    if ((sint32)count > 0)
    {
        do
        {
            sub_80053CF0(index); count = r_u32(0x80098984); ++index;
        } while ((sint32)index < (sint32)count);
    }
    sub_800496D4();
    sub_8006A318(owner);
}
