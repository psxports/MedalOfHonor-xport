#include "batch.h"
#include "xport_trace.h"

/* full original MIPS and complete Ghidra for both recovered LEVEL table callbacks */
uint32 sub_800539A8(uint32 owner)
{
    FUNCTION_MARKER(0x800539A8, "LEVEL.BIN");
    return r_u32(owner + 0x0C) & 1;
}

uint32 sub_800539B4(uint32 owner)
{
    FUNCTION_MARKER(0x800539B4, "LEVEL.BIN");
    return (r_u32(owner + 0x0C) & 0x20000000) != 0;
}
