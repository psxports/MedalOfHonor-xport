#include "batch.h"

void sub_80054378(uint32 value)
{
    FUNCTION_MARKER(0x80054378, "LEVEL.BIN");
    w_u32(0x80099070, value);
    level_update_compartments();
}

void sub_8006149C(void)
{
    uint32 instance, flags, current, value;
    FUNCTION_MARKER(0x8006149C, "LEVEL.BIN");
    instance = r_u32(0x8009A5B8);
    if (!instance) return;
    flags = r_u32(instance);
    w_u32(0x8009A5B8, 0);
    if (!(flags & 1)) return;
    current = r_u32(0x8009D64C);
    /* the original object list assumes no cycles */
    while (current) {
        value = r_u32(current + 0x1C);
        if (value == instance) {
            level_sub_8006B8F0(current);
            return;
        }
        current = r_u32(current + 4);
    }
}

void sub_80061518(uint32 instance)
{
    uint32 previous;
    FUNCTION_MARKER(0x80061518, "LEVEL.BIN");
    previous = r_u32(0x8009A5B8);
    if (previous == instance) return;
    if (previous) {
        sub_8006149C();
        w_u32(0x8009A5B8, 0);
    }
    w_u32(0x8009A5B8, instance);
}
