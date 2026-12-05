#include "batch.h"

/* original LEVEL.BIN, full Ghidra baseline and 39 MIPS instructions reviewed */
uint32 level_sub_800832C0(uint32 object)
{
    uint32 state, kind, message;
    FUNCTION_MARKER(0x800832C0u, "LEVEL.BIN");
    state = r_u32(object + 0x388u);
    kind = r_u32(state);
    switch (kind) {
    case 15u: message = 47u; break;
    case 16u: message = 48u; break;
    case 17u: message = 49u; break;
    case 18u: message = 105u; break;
    case 19u: message = 106u; break;
    default: goto consume;
    }
    sub_800662CC(message, object, 0u, 0u);
consume:
    level_sub_8006B8F0(object);
    return 1u;
}
