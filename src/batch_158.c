#include "batch.h"

void sub_80067A9C(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80067A9C, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E0BC(data, 0x8003B410);
    w_u8(data + 0x14, 0);
    sub_80067B38(screen);
}

void sub_80067AE4(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80067AE4, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

void sub_80067B08(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80067B08, "SHELL.BIN");
    sub_80067AE4(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_80067B38(uint32 screen)
{
    uint32 item, id, available, enabled, count, image;
    FUNCTION_MARKER(0x80067B38, "SHELL.BIN");
    item = r_u32(screen + 0x20);
    while (item) {
        id = r_u32(item + 0x38);
        available = r_u32(0x800386A0);
        if (available & (1u << (id & 31))) {
            id = r_u32(item + 0x38);
            w_u8(item + 0x50, 0);
            w_u8(item + 0x51, 0);
            enabled = r_u32(0x800386A4);
            enabled = (enabled & (1u << (id & 31))) != 0;
            count = r_u32(item + 0x80) - 1;
            image = 0;
            if ((enabled && (sint32)count > 0) ||
                (!enabled && (sint32)count >= 0)) {
                image = r_u32(item + 0x78);
                while (image) {
                    if (r_u32(image + 0xD8) == enabled) break;
                    image = r_u32(image + 0xD0);
                }
            }
            w_u32(item + 0x74, image);
        } else {
            w_u8(item + 0x50, 1);
            w_u8(item + 0x51, 1);
        }
        item = r_u32(item + 0xB4);
    }
    item = r_u32(screen + 0x24);
    while (item) {
        if (!r_u8(item + 0x51)) w_u32(screen + 0x1C, item);
        item = r_u32(item + 0xB0);
    }
}

void sub_800684C0(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x800684C0, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E1B8(data, 0);
}
