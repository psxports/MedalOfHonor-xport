#include "batch.h"

void sub_800816BC(uint32 geometry, uint32 state)
{
    uint32 entry, index, candidate;
    sint32 count, type;
    FUNCTION_MARKER(0x800816BC, "LEVEL2P.BIN");

    index = r_u32(state + 4);
    w_u32(state + 0x10, 0);
    w_u32(state + 0x14, 0xFFFFFFFF);
    entry = 0x8009ABF8 + index * 52;
    count = r_s32(0x8009A664);
    type = (sint8)r_u8(entry + 0xC);
    if (count <= 0) return;
    index = 0;
    do {
        candidate = r_u8(0x8009AB8C + index);
        ++index;
        if ((sint32)candidate == type) {
            uint32 value = r_u16(entry + 0xE);
            w_u16(0x8008F920 + candidate * 68 + 6, value);
            return;
        }
    } while ((sint32)index < count);
}

void level2p_pickup_initialize_native(uint32 callback, uint8 geometry[100], uint32 state)
{
    /* all admitted initializers ignore the descriptor */

    switch (callback) {
    case 0x8008142C: sub_8008142C(0, state); return;
    case 0x80081474: sub_80081474(0, state); return;
    case 0x80081514: sub_80081514(0, state); return;
    case 0x8008151C: sub_8008151C(0, state); return;
    case 0x80081554: sub_80081554(0, state); return;
    case 0x80081560: sub_80081560(0, state); return;
    case 0x8008156C: sub_8008156C(0, state); return;
    case 0x800815A4: sub_800815A4(0, state); return;
    case 0x800815DC: sub_800815DC(0, state); return;
    case 0x80081614: sub_80081614(0, state); return;
    case 0x8008161C: sub_8008161C(0, state); return;
    case 0x80081628: sub_80081628(0, state); return;
    case 0x80081660: sub_80081660(0, state); return;
    case 0x8008166C: sub_8008166C(0, state); return;
    case 0x80081678: sub_80081678(0, state); return;
    case 0x800816B0: sub_800816B0(0, state); return;
    case 0x800816BC: sub_800816BC(0, state); return;
    default: draft_fail_fast("LEVEL2P pickup initializer unavailable", callback);
    }
}
