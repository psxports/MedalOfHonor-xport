#include "batch.h"

/* shell uniform selection callbacks, original mips and ghidra reviewed */
static uint32 uniform_group(uint32 screen, uint32 name)
{
    uint32 group = r_u32(screen + 0x20);
    uint32 offset, equal;
    uint8 left, right;
    while (group != 0) {
        offset = 0;
        equal = 1;
        while (r_u8(group + offset) != 0) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(group + offset));
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + offset));
            if (left != right) {
                equal = 0;
                break;
            }
            ++offset;
        }
        if (r_u8(name + offset) != 0) equal = 0;
        if (equal != 0) return group;
        group = r_u32(group + 0xB4);
    }
    return 0;
}

static uint32 uniform_image(uint32 group, sint32 choice)
{
    uint32 item;
    if (group == 0 || choice < 0) return 0;
    if ((sint32)(r_u32(group + 0x80) - 1) < choice) return 0;
    for (item = r_u32(group + 0x78); item != 0; item = r_u32(item + 0xD0)) {
        if (r_u32(item + 0xD8) == (uint32)choice) return item;
    }
    return 0;
}

void sub_8005ACA4(uint32 group)
{
    uint32 item = r_u32(group + 0x78), index = 0, hidden;
    FUNCTION_MARKER(0x8005ACA4, "SHELL.BIN");
    while (item != 0) {
        hidden = (r_u32(0x80038644) & (1u << (index & 31))) == 0;
        w_u8(item + 0x3A, hidden);
        w_u8(item + 0x39, hidden);
        item = r_u32(item + 0xD0);
        ++index;
    }
    item = r_u32(group + 0x74);
    if (r_u8(item + 0x3A) == 1) {
        for (item = r_u32(group + 0x7C); item != 0; item = r_u32(item + 0xCC)) {
            if (r_u8(item + 0x3A) == 0) w_u32(group + 0x74, item);
        }
    }
}

void sub_8005A99C(uint32 screen)
{
    uint32 player, group, object, image;
    sint32 choice;
    FUNCTION_MARKER(0x8005A99C, "SHELL.BIN");
    shell_sub_8004E0BC(r_u32(screen + 0x50), 0x8003A82C);
    for (player = 0; player < 2; ++player) {
        group = uniform_group(screen, player == 0 ? 0x8003A840 : 0x8003A854);
        object = r_u32(group + 0x70);
        w_u8(group + 0x58, 1);
        w_u32(object + 0xBC, 10);
        choice = r_s32(player == 0 ? 0x80039C78 : 0x80039C7C);
        image = uniform_image(group, choice);
        w_u32(group + 0x74, image);
        sub_8005ACA4(group);
    }
    w_u8(0x8007BBDC, 0);
    w_u8(0x8007BBDD, 0);
    w_u32(0x8007BBE0, 0);
    w_u32(0x8007BBE4, 0);
}

void sub_8005AD4C(uint32 screen)
{
    FUNCTION_MARKER(0x8005AD4C, "SHELL.BIN");
    shell_sub_8004E16C(r_u32(screen + 0x50));
}

void sub_8005AD70(uint32 screen)
{
    FUNCTION_MARKER(0x8005AD70, "SHELL.BIN");
    sub_8005AD4C(screen);
    shell_sub_80045328(r_u32(screen + 0x50));
}

void sub_8005BE70(uint32 screen)
{
    FUNCTION_MARKER(0x8005BE70, "SHELL.BIN");
    shell_sub_8004E1B8(r_u32(screen + 0x50), 0);
}
