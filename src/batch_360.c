#include "batch.h"

void sub_800805C4(uint32 owner)
{
    uint32 data, count;
    FUNCTION_MARKER(0x800805C4, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    count = r_u32(data + 0xC) - 1;
    w_u32(data + 0xC, count);
    if (count) return;
    w_u32(owner + 0x36C, 0x800804C8);
    w_u32(owner + 0x370, 0x80065698);
    count = r_u32(data + 0x10);
    w_u32(data + 0xC, count);
    w_u32(owner + 0x14, 0x08000001);
}
