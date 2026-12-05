#include "batch.h"

void sub_800660F4(uint32 flags, uint32 object)
{
    uint32 value;
    FUNCTION_MARKER(0x800660F4, "LEVEL.BIN");
    value = r_u32(object + 0x40);
    w_u32(object + 0x40, value | flags);
}
