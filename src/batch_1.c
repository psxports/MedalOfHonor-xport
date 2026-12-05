#include "batch.h"

void sub_800467EC(uint32 owner)
{
    uint32 data, field;
    sint32 index, total, kind, current;
    FUNCTION_MARKER(0x800467EC, "LEVEL.BIN");
    data = r_u32(owner + 0x388);
    index = r_s8(data + 0x54);
    field = data + ((uint32)index << 1);
    total = r_s16(field + 0x66);
    kind = r_s8(0x8009E878 + (uint32)index);
    current = r_s16(field + 0x56);
    if (kind == 7) {
        w_u32(data + 0x108, 0);
        w_u32(data + 0x10C, 0);
    } else {
        level_sub_80046700(data + 0x108, total, 0, 2);
        level_sub_80046700(data + 0x10C, current, 0, 3);
    }
}
