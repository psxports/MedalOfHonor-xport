#include "batch.h"

void sub_8008C8F4(uint32 index)
{
    uint32 slot;
    FUNCTION_MARKER(0x8008C8F4, "LEVEL.BIN");
    slot = 0x80098D8C + index * 176;
    if (r_u32(slot)) sub_8008A4F8(r_u32(slot), 0);
    w_u32(slot, 0);
}
