#include "batch.h"

uint32 sub_8004BCD8(uint32 screen, uint32 descriptor)
{
    uint32 group, item;
    FUNCTION_MARKER(0x8004BCD8, "SHELL.BIN");
    group = r_u32(screen + 0x40);
    if (!screen) return (uint32)-2;
    if (!group) return 1;
    item = r_u32(group + 0xA4);
    while (item)
    {
        if (descriptor)
            draft_missing_call(0x800154EC, item + 0x24, descriptor, (uint32)40);
        else
        {
            w_u32(item + 0x34, 0x7FFFFFFF);
            w_u16(item + 0x24, 0);
            w_u16(item + 0x28, 320);
            w_u16(item + 0x2A, 0);
            w_u16(item + 0x2C, 0);
            w_u16(item + 0x2E, 320);
            w_u16(item + 0x30, 240);
            w_u32(item + 0x38, 0);
            w_u16(item + 0x3C, 127);
            w_u32(item + 0x40, 0);
            w_u8(item + 0x44, 0);
            w_u16(item + 0x46, 0);
            w_u16(item + 0x48, 0);
        }
        item = r_u32(item + 0x54);
    }
    return 0;
}
