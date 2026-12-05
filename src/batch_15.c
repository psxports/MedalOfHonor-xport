#include "batch.h"

void sub_80045160(uint32 owner, uint32 output)
{
    FUNCTION_MARKER(0x80045160, "LEVEL.BIN");
    w_u32(output, r_u32(owner + 0x20C));
    w_u32(output + 4, r_u32(owner + 0x210));
    w_u32(output + 8, r_u32(owner + 0x214));
}

void sub_80045184(uint32 owner, uint32 origin, uint32 output)
{
    uint32 target;
    FUNCTION_MARKER(0x80045184, "LEVEL.BIN");
    target = r_u32(owner + 0x388);
    level_sub_80044D18(origin, target, output, 0);
}
