#include "batch.h"
#include "xport_trace.h"

void sub_80056AEC(uint32 owner)
{
    uint32 flags;
    FUNCTION_MARKER(0x80056AEC, "LEVEL.BIN");
    flags = r_u32(owner + 0x3C); w_u32(owner + 0x3C, flags | 0x8000);
}
