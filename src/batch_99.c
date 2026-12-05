#include "batch.h"
#include "xport_trace.h"

void sub_80069F6C(void)
{
    uint32 index, first, second;
    FUNCTION_MARKER(0x80069F6C, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    w_u32(0x8009D5A8, index - 2);
    first = r_u32(0x800AD264 + ((index - 1) << 3));
    second = r_u32(0x800AD264 + (index << 3));
    sub_8005392C(first, second);
}
