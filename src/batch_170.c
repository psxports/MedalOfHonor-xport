#include "batch.h"

static void dev_cycle_item(uint32 screen, uint32 reverse)
{
    uint32 item, binding, id;
    uint8 disabled;
    sint32 count, steps = 0;
    uint32 head_offset = reverse ? 0x24 : 0x20;
    uint32 next_offset = reverse ? 0xB0 : 0xB4;
    if (!screen || !r_u32(screen + head_offset)) return;
    count = r_s32(screen + 0x28);
    item = r_u32(screen + 0x1C);
    if (count <= 0) return;
    do {
        item = r_u32(item + next_offset);
        if (!item) item = r_u32(screen + head_offset);
        disabled = r_u8(item + 0x51);
        ++steps;
        if (!disabled) {
            binding = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, item);
            if (binding) {
                id = r_u32(item + 0x38);
                w_u32(binding, id);
            }
            return;
        }
    } while (steps < r_s32(screen + 0x28));
}

void sub_8006FCC4(uint32 screen)
{
    uint32 data, mode;
    FUNCTION_MARKER(0x8006FCC4, "SHELL.BIN");
    w_u32(0x8007E898, 0);
    data = r_u32(screen + 0x50);
    w_u32(0x8007E89C, 0);
    w_u32(0x8007E8A0, 0);
    sub_8007006C(screen);
    mode = r_u32(0x8007E8A0);
    sub_80070260(screen, mode, 0);
    shell_sub_8004E0BC(data, 0x8003B898);
    w_u8(0x8007E8A8, 0);
}

void sub_8006FD3C(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006FD3C, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

void sub_8006FD60(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006FD60, "SHELL.BIN");
    sub_8006FD3C(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_8006FD90(uint32 screen, uint32 event)
{
    uint32 selected, id;
    FUNCTION_MARKER(0x8006FD90, "SHELL.BIN");
    if (!r_u8(0x8007BB10)) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (!r_u8(0x8007E8A8)) {
            w_u8(0x8007BFFD, 1);
        } else {
            selected = shell_title_find_screen(0x8003B8AC, NULL);
            w_u32(0x8007BA68, selected);
        }
        return;
    }
    if (event == 2 || event == 5 || event == 6) {
        if (event == 6) w_u8(0x8007E8A8, 1);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3) dev_cycle_item(screen, 1);
    if (event == 4) dev_cycle_item(screen, 0);
    if (r_u32(0x8007E8A0) == 1) {
        selected = r_u32(screen + 0x1C);
        id = r_u32(selected + 0x38);
        w_u32(0x8007E89C, id - 8);
    }
}

void sub_8007006C(uint32 screen)
{
    uint32 group, last, image;
    FUNCTION_MARKER(0x8007006C, "SHELL.BIN");
    group = r_u32(screen + 0x40);
    if (!group) return;
    last = r_u32(group + 0x80) - 1;
    if ((sint32)last < 3) return;
    image = r_u32(group + 0x78);
    while (image) {
        if (r_u32(image + 0xD8) == 3) break;
        image = r_u32(image + 0xD0);
    }
    while (image) {
        w_u8(image + 0x39, 1);
        image = r_u32(image + 0xD0);
    }
}

void sub_80070620(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80070620, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E1B8(data, 0);
}
