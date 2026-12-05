#include "batch.h"
#include "xport_trace.h"

/* full eight-word LEVEL MIPS and complete Ghidra; original A0 remains the callee argument */
void sub_80052DA4(uint32 owner)
{
    FUNCTION_MARKER(0x80052DA4, "LEVEL.BIN");
    level_sub_8006B8F0(owner);
}
