#include "batch.h"

void level2p_sub_8007D74C(uint32 unused_owner, uint32 state)
{
    uint32 port, input, choice, flags, other;
    FUNCTION_MARKER(0x8007D74C, "LEVEL2P.BIN");

    port = r_u8(state + 0x726);
    input = r_u32(0x8008FE5C + port * 4);
    if (input & 0x8000) choice = 4;
    else if (input & 0x2000) choice = 3;
    else if (input & 0x1000) choice = 1;
    else if (input & 0x4000) choice = 5;
    else choice = 2;
    switch (choice) {
    case 1:
        port = r_u8(state + 0x726); flags = r_u32(state);
        other = (port ^ 1) + 4;
        w_u32(state, flags + 0x02000000);
        level2p_sub_8004285C(0, other, 5, 0, 0x20000, 0, 0x16666, 0, 0, 0, 0, 0);
        break;
    case 2:
        flags = r_u32(state); w_u32(state, flags + 0x04000000);
        level2p_sub_8004285C(0, 0, 0x35, 0, 0x20000, 0, 0x7333, 0, 0, 0, 0, 0);
        level2p_sub_8004285C(0xFFFFFFE3, 0, 0x35, 0, 0x20000, 0, 0x8CCC, 0x666, 0, 0, 0, 0);
        break;
    case 3:
        port = r_u8(state + 0x726); flags = r_u32(state);
        other = (port ^ 1) + 4;
        w_u32(state, flags + 0x06000000);
        level2p_sub_8004285C(0, other, 5, 0, 0x20000, 0, 0x11999, 0, 0, 0, 0, 0);
        level2p_sub_8004285C(3, 0, 12, 0, 0x20000, 0, 0x14CCC, 0, 0, 0, 0, 0);
        level2p_sub_8004285C(0xFFFFFFFC, 0, 13, 0, 0x20000, 0, 0x14CCC, 0, 0, 0, 0, 0);
        level2p_sub_8004285C(2, 0, 13, 0, 0x20000, 0, 0x18000, 0, 0, 0, 0, 0);
        break;
    case 4:
        port = r_u8(state + 0x726); flags = r_u32(state);
        other = (port ^ 1) + 4;
        w_u32(state, flags + 0x04000000);
        level2p_sub_8004285C(0, other, 5, 0, 0x20000, 0, 0x11999, 0, 0, 0, 0, 0);
        level2p_sub_8004285C(6, 0, 0x35, 0, 0x20000, 0, 0x7333, 0, 0, 0, 0, 0);
        level2p_sub_8004285C(0xFFFFFFE2, 0, 0x35, 0, 0x20000, 0, 0x8CCC, 0x666, 0, 0, 0, 0);
        break;
    case 5:
        port = r_u8(state + 0x726); flags = r_u32(state);
        other = (port ^ 1) + 4;
        w_u32(state, flags + 0x02000000);
        level2p_sub_8004285C(0, other, 5, 0, 0x20000, 0, 0xB333, 0, 0, 0, 0, 0);
        break;
    }
    flags = r_u32(state);
    w_u32(state, flags & 0xF7FFFFFF);
}
