#include "batch.h"
#include "xport_trace.h"

uint32 sub_8006949C(uint32 offset, uint32 alignment)
{
    uint32 remainder;
    FUNCTION_MARKER(0x8006949C, "LEVEL.BIN");
    remainder = (sint32)alignment < 2 ? 0 : offset & (alignment - 1);
    if (remainder) offset += alignment - remainder;
    return offset;
}
