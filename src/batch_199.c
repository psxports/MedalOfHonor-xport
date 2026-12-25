#include "batch.h"

uint32 level2p_sub_80074A2C(uint32 owner)
{
    uint32 state;
    uint32 source;
    uint32 source_state;
    uint32 handle;
    uint32 value;
    uint32 flags;
    uint32 clock;
    uint32 other;
    uint32 other_state;
    uint32 random;
    uint32 port;
    uint32 choice;

    FUNCTION_MARKER(0x80074A2C, "LEVEL2P.BIN");
    if ((r_u32(owner + 0x38) & 0x4000) == 0)
        return 0;
    state = r_u32(owner + 0x388);
    handle = r_u32(state + 0xA0);
    source = 0;
    if (handle != 0)
        source = r_u32(0x80099460 + (handle & 0xFFFF) * 4);
    source_state = r_u32(source + 0x388);
    w_u32(source_state + 0x9C, 0x1000);
    w_u32(source_state + 0x10, 0);
    value = r_u32(owner + 0x20C);
    w_u32(source + 0x20C, value);
    value = r_u32(owner + 0x210);
    w_u32(source + 0x210, value);
    value = r_u32(owner + 0x214);
    w_u32(source + 0x214, value);
    state = r_u32(owner + 0x388);
    w_u32(owner + 0x36C, 0x80074648);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0x37C, 0);
    flags = r_u32(state);
    w_u32(state, (flags | 0x1000) & 0xBFDFBE9F);
    flags = r_u32(owner + 0xC);
    w_u32(owner + 0xC, flags | 0x20);
    flags = r_u32(owner + 0x10);
    w_u32(owner + 0x218, 0);
    w_u32(owner + 0x21C, 0);
    w_u32(owner + 0x200, 0);
    w_u32(owner + 0x234, 0);
    w_u32(owner + 0x238, 0);
    w_u32(owner + 0x23C, 0);
    w_u32(owner + 0x10, flags & 0xFFFFFFEF);
    w_u32(state + 0x70, 0);
    flags = r_u32(owner + 0xC);
    clock = r_u32(0x800968E4);
    w_u32(owner + 0xC, flags | 0x20);
    w_u32(state + 0x8DC, clock + 300);
    level2p_sub_80075438(owner, state);
    level2p_sub_8008175C(owner);
    sub_8004D148(owner, 0xFFFFFFFF, 7, 0, 0);
    level2p_sub_8007D0DC(owner, state);
    other = r_u32(0x8009943C);
    if (owner == other)
        other = r_u32(0x80099440);
    other_state = r_u32(other + 0x388);
    if (r_u32(other_state + 0x7D0) != 0)
        level2p_sub_8007D0DC(other, other_state);
    level2p_sub_80082270(other);
    random = random_next();
    choice = ((sint32)(random << 1) >> 15) + 3;
    port = r_u8(state + 0x726);
    multiplayer_play_voice(port + 4, choice, owner, 0x20000, 0, 0x8000, 0x1999, 0, 0, 0, 0);
    return 1;
}

void level2p_sub_80082270(uint32 owner)
{
    uint32 state;
    uint32 counter;
    uint32 entry;
    uint32 changed;
    uint16 raw;
    sint32 value;
    sint32 count;
    sint32 index;

    FUNCTION_MARKER(0x80082270, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    counter = 0;
    changed = 0;
    count = r_s16(state + 0x760);
    if (count > 0) {
        do {
            index = (sint16)counter;
            entry = state + (uint32)index * 12 + 0x734;
            value = r_s16(entry);
            raw = r_u16(entry);
            if (value > 0) {
                w_u16(entry, 0u - raw);
                changed = 1;
            }
            counter += 1;
            count = r_s16(state + 0x760);
        } while ((sint16)counter < count);
    }
    if (changed != 0)
        level2p_sub_80081A70(owner);
}
