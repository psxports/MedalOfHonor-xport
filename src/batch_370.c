#include "batch.h"

/* original LEVEL callback at 0x800476e8, full nine-word MIPS and Ghidra reviewed */
uint32 sub_800476E8(uint32 object, uint32 flags)
{
    uint32 object_flags;

    FUNCTION_MARKER(0x800476E8, "LEVEL.BIN");
    if (flags & 1) {
        object_flags = r_u32(object + 0x38);
        w_u32(object + 0x200, 0);
        w_u32(object + 0x38, object_flags | 2);
    }
    return 0;
}
