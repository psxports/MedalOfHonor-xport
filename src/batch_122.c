#include "batch.h"

void sub_80040FBC(uint32 screen)
{
    uint32 group, data, first, second, selected;
    FUNCTION_MARKER(0x80040FBCu, "SHELL.BIN");

    group = r_u32(screen + 0x40u);
    data = r_u32(screen + 0x50u);
    first = 0u;
    if (group) {
        first = r_u32(group + 0x78u);
        while (first && r_s16(first + 0x32u) != 0x378)
            first = r_u32(first + 0xD0u);
    }
    second = 0u;
    if (group) {
        second = r_u32(group + 0x78u);
        while (second && r_s16(second + 0x32u) != 999)
            second = r_u32(second + 0xD0u);
    }
    w_u8(second + 0x39u, 1u);
    w_u8(first + 0x39u, 1u);
    selected = r_u32(screen + 0x1Cu);
    if (r_s32(selected + 0x38u) >= 2) {
        if (!r_u32(0x8007A260u)) {
            w_u8(first + 0x39u, 0u);
            w_u8(second + 0x39u, 1u);
        } else {
            w_u8(second + 0x39u, 0u);
        }
    }
    shell_sub_8004E1B8(data, 0u);
}

