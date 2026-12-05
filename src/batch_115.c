#include "batch.h"
#include "xport_trace.h"

void sub_8009053C(uint32 owner, uint32 render_context)
{
    FUNCTION_MARKER(0x8009053C, "LEVEL.BIN");
    sub_8006A5B4(owner, render_context);
    sub_8008EFA0(owner, render_context);
}

void sub_80090578(uint32 owner)
{
    uint32 allocation;
    FUNCTION_MARKER(0x80090578, "LEVEL.BIN");
    allocation = r_u32(0x800AB8D8);
    if (allocation) {
        sub_80036E44(allocation);
        w_u32(0x8009D650, 0);
    }
    sub_8006A37C(owner);
}
