#include "batch.h"

void sub_80083E6C(uint32 owner, uint32 descriptor)
{
    uint32 data, pointer, count, message;
    FUNCTION_MARKER(0x80083E6C, "LEVEL.BIN");
    data = r_u32(descriptor + 4); pointer = r_u32(data + 0x40);
    if (!pointer) return;
    /* the original count and message list span are unchecked */
    count = r_u32(pointer); pointer += 4;
    while (count) {
        --count;
        message = r_u32(pointer); pointer += 4;
        sub_800662CC(message, 0, descriptor, owner);
    }
}
