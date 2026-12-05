#include "batch.h"

/* shell war screen lifecycle and visibility, original mips and ghidra reviewed */
static uint32 war_image(uint32 group, sint32 identifier)
{
    uint32 item;
    if (group == 0) return 0;
    if ((sint32)(r_u32(group + 0x80) - 1) < identifier) return 0;
    for (item = r_u32(group + 0x78); item != 0; item = r_u32(item + 0xD0)) {
        if (r_u32(item + 0xD8) == (uint32)identifier) return item;
    }
    return 0;
}

void sub_8005C454(uint32 screen, uint8 visible, uint8 primary)
{
    uint32 group = r_u32(screen + 0x40);
    uint32 first = 0, second, third, item;
    FUNCTION_MARKER(0x8005C454, "SHELL.BIN");
    if (group == 0) {
        group = r_u32(screen + 0x40);
    } else if ((sint32)(r_u32(group + 0x80) - 1) >= 3) {
        for (item = r_u32(group + 0x78); item != 0; item = r_u32(item + 0xD0)) {
            if (r_u32(item + 0xD8) == 3) {
                first = item;
                break;
            }
        }
        group = r_u32(screen + 0x40);
    }
    second = war_image(group, 4);
    third = war_image(r_u32(screen + 0x40), 5);
    if (visible == 0) {
        w_u8(first + 0x39, 1);
        w_u8(second + 0x39, 1);
        w_u8(third + 0x39, 1);
        return;
    }
    w_u8(first + 0x39, 0);
    if (primary != 0) {
        w_u8(second + 0x39, 0);
        w_u8(third + 0x39, 1);
    } else {
        w_u8(second + 0x39, 1);
        w_u8(third + 0x39, 0);
    }
}

void sub_8005C39C(uint32 screen)
{
    uint32 data = r_u32(screen + 0x50);
    FUNCTION_MARKER(0x8005C39C, "SHELL.BIN");
    shell_sub_8004E0BC(data, 0x8003A888);
    w_u8(data + 0x14, 0);
    w_u8(0x8007BBF0, 0);
    w_u32(0x8007BBEC, 4);
    sub_8005C454(screen, 0, 1);
}

void sub_8005C400(uint32 screen)
{
    FUNCTION_MARKER(0x8005C400, "SHELL.BIN");
    shell_sub_8004E16C(r_u32(screen + 0x50));
}

void sub_8005C424(uint32 screen)
{
    FUNCTION_MARKER(0x8005C424, "SHELL.BIN");
    sub_8005C400(screen);
    shell_sub_80045328(r_u32(screen + 0x50));
}

void sub_8005CDA8(uint32 screen)
{
    FUNCTION_MARKER(0x8005CDA8, "SHELL.BIN");
    shell_sub_8004E1B8(r_u32(screen + 0x50), 0);
}
