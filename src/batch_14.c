#include "batch.h"

void sub_80044EF0(uint32 owner, uint32 output)
{
    uint32 first, second, third;
    FUNCTION_MARKER(0x80044EF0, "LEVEL.BIN");
    first = r_u32(owner + 0x228);
    second = r_u32(owner + 0x22C);
    third = r_u32(owner + 0x230);
    w_u32(output, first);
    w_u32(output + 4, second);
    w_u32(output + 8, third);
}
