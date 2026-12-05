#include "batch.h"
#include "xport_trace.h"

/* original LEVEL2P.BIN 8006FE38, full 38-word MIPS and Ghidra reviewed */
uint32 level2p_sub_8006FE38(uint32 controller, uint32 action)
{
    uint32 offset, required, buttons, excluded, matched;
    FUNCTION_MARKER(0x8006FE38u, "LEVEL2P.BIN");
    offset = (controller * 9u + action) * 4u;
    required = r_u32(0x800B6028u + offset);
    buttons = r_u32(0x8008FE5Cu + controller * 4u);
    excluded = r_u32(0x800B6078u + offset);
    matched = buttons & required;
    if (matched != required ||
        (r_u32(0x8008FE64u + controller * 4u) & matched) == matched)
        return 0u;
    return !excluded || (buttons & excluded) != excluded;
}
