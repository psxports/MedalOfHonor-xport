#include "batch.h"
#include "xport_trace.h"

void sub_8004131C(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8004131Cu, "LEVEL.BIN");
    for (index = 1u; index < 24u; ++index)
        level_sub_800425C4(index);
    w_u32(0x80090FC8u, 0u);
    for (index = 0u; index < 8u; ++index)
        sub_800418B8(index);
    w_u32(0x800A0130u, 0xB010u);
}

void sub_800418B8(uint32 index)
{
    uint32 field;
    FUNCTION_MARKER(0x800418B8u, "LEVEL.BIN");
    field = 0x80091128u + (index << 2);
    if (r_u32(field)) w_u32(field, 0u);
}
