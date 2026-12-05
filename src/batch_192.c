#include "batch.h"
#include "xport_trace.h"

/* original LEVEL2P.BIN 8006DE44, full 40-word MIPS and Ghidra reviewed */
void level2p_sub_8006DE44(uint32 owner)
{
    uint32 state;
    FUNCTION_MARKER(0x8006DE44u, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388u);
    if (r_u32(state + 0xCu) == 2u) w_u32(state, 1u);
    else level2p_sub_8006DC9C(owner, state + 0xCu);
    if (r_u32(state + 0x38u) == 2u) w_u32(state + 4u, 1u);
    else level2p_sub_8006DC9C(owner, state + 0x38u);
    if (r_u32(state + 4u) && r_u32(state)) level2p_sub_80066C64(owner);
}
