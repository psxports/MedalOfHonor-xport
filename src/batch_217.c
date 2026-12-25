#include "batch.h"

/* full ghidra baseline and full original mips reviewed */
void level2p_sub_80087880(uint32 object)
{
    uint32 state, lifetime, random, pitch;
    FUNCTION_MARKER(0x80087880, "LEVEL2P.BIN");
    state = r_u32(object + 0x388);
    lifetime = r_u32(state) - 1;
    w_u32(state, lifetime);
    if (!lifetime) {
        random = random_next();
        pitch = r_u32(state + 8);
        multiplayer_play_voice(0, (random & 1) | 0x10, object, 0xCCCC, 0, pitch, 0x199B, 0, 0, 0, 0);
        w_u32(0x8009DFA0, r_u32(0x8009DFA0) - 1);
        level2p_sub_80066C64(object);
    }
}
