#include "batch.h"
#include "xport_trace.h"

/* lowercase matching retains the SDK calls and final raw right-byte read */
static uint32 mission_screen_group(uint32 node, uint32 name)
{
    while (node != 0u) {
        uint32 left = node;
        uint32 offset = 0u;
        sint32 order = 0;
        while (r_u8(left) != 0u) {
            uint32 input = r_u8(left);
            uint32 a = draft_missing_call(0x8001E2ACu, input) & 0xFFu;
            uint32 other = r_u8(name + offset);
            uint32 b = draft_missing_call(0x8001E2ACu, other) & 0xFFu;
            if (b < a) {
                order = 1;
                break;
            }
            if (a < b) {
                order = -1;
                break;
            }
            order = 0;
            ++left;
            ++offset;
        }
        if (r_u8(name + offset) != 0u)
            order = -1;
        if (order == 0)
            return node;
        node = r_u32(node + 0xB4u);
    }
    return 0u;
}

static uint32 mission_screen_image(uint32 group, uint32 index)
{
    uint32 node;
    if (group == 0u || (sint32)index < 0)
        return 0u;
    if ((sint32)index > (sint32)(r_u32(group + 0x80u) - 1u))
        return 0u;
    node = r_u32(group + 0x78u);
    while (node != 0u) {
        if (r_u32(node + 0xD8u) == index)
            return node;
        node = r_u32(node + 0xD0u);
    }
    return 0u;
}

/* original snapshot tail reads 80040000/4, rather than the Ghidra table tail */
void sub_80051568(uint32 screen, uint32 show)
{
    FUNCTION_MARKER(0x80051568u, "SHELL.BIN");
    uint32 positions[14];
    uint32 group;
    uint32 hidden;
    uint32 i;
    for (i = 0u; i < 12u; i += 4u) {
        uint32 source = 0x8003A5ECu + i * 4u;
        uint32 a = r_u32(source);
        uint32 b = r_u32(source + 4u);
        uint32 c = r_u32(source + 8u);
        uint32 d = r_u32(source + 12u);
        positions[i] = a;
        positions[i + 1u] = b;
        positions[i + 2u] = c;
        positions[i + 3u] = d;
    }
    {
        uint32 x = r_u32(0x8003A61Cu);
        uint32 y = r_u32(0x8003A620u);
        positions[12] = x;
        positions[13] = y;
    }
    group = mission_screen_group(r_u32(screen + 0x20u), 0x8003A4A0u);
    hidden = (show & 0xFFu) == 0u;
    for (i = 0u; i < 14u; ++i) {
        uint32 image = mission_screen_image(group, i);
        uint32 available = sub_80050C38((i >> 1) + 1u, 1u) & 0xFFu;
        w_u8(image + 0x39u, available != 0u ? hidden : 1u);
    }
    group = mission_screen_group(r_u32(screen + 0x20u), 0x8003A428u);
    if ((show & 0xFFu) != 0u)
        w_u32(screen + 0x1Cu, group);
    for (i = 0u; i < 7u; ++i) {
        uint32 image = mission_screen_image(group, i);
        uint32 available = sub_80050C38(i + 1u, 1u) & 0xFFu;
        uint32 value = available != 0u ? hidden : 1u;
        w_u8(image + 0x39u, value);
        w_u8(image + 0x3Au, value);
    }
    for (i = 0u; i < 7u; ++i) {
        uint32 image = mission_screen_image(r_u32(screen + 0x40u), i + 15u);
        uint32 bit = i == 6u ? 7u : i;
        uint32 unlocked = r_u32(0x8003869Cu) & (1u << bit);
        if (unlocked == 0u) {
            w_u8(image + 0x39u, 1u);
        } else {
            uint32 available = sub_80050C38(i + 1u, 1u) & 0xFFu;
            if (available != 0u) {
                w_u8(image + 0x39u, hidden);
                w_u16(image + 0x2Eu, positions[i * 2u]);
                w_u16(image + 0x30u, positions[i * 2u + 1u]);
            }
        }
    }
}

void sub_800519EC(uint32 screen, uint32 mode, uint32 mission)
{
    FUNCTION_MARKER(0x800519ECu, "SHELL.BIN");
    sub_800506A4(screen);
    if (mode == 1u)
        sub_80051568(screen, 1u);
    else
        sub_80050D20(screen, mission, 1u);
}

void sub_80051A50(uint32 screen)
{
    FUNCTION_MARKER(0x80051A50u, "SHELL.BIN");
    shell_sub_8004E1B8(r_u32(screen + 0x50u), 0u);
}
