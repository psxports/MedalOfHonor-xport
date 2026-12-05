#include "batch.h"

/* shell multiplayer screen callbacks, original mips and ghidra reviewed */
static uint32 multiplayer_image(uint32 group, sint32 identifier)
{
    uint32 item;
    if (group == 0) return 0;
    if ((sint32)(r_u32(group + 0x80) - 1) < identifier) return 0;
    for (item = r_u32(group + 0x78); item != 0; item = r_u32(item + 0xD0)) {
        if (r_u32(item + 0xD8) == (uint32)identifier) return item;
    }
    return 0;
}

void sub_80057DCC(uint32 screen)
{
    uint32 data = r_u32(screen + 0x50);
    uint32 item, cursor, hidden_left, hidden_right, index;
    FUNCTION_MARKER(0x80057DCC, "SHELL.BIN");
    shell_sub_8004E0BC(data, 0x8003A718);
    item = multiplayer_image(r_u32(screen + 0x40), 3);
    w_u32(data + 0x2C, 0);
    w_u32(data + 0x30, 1);
    cursor = data;
    for (index = 0; index < 6; ++index) {
        w_u32(cursor + 0x14, item);
        item = r_u32(item + 0xD0);
        cursor += 4;
    }
    hidden_left = multiplayer_image(r_u32(screen + 0x40), 10);
    hidden_right = multiplayer_image(r_u32(screen + 0x40), 9);
    w_u8(hidden_left + 0x39, 1);
    w_u8(hidden_right + 0x39, 1);
}

void sub_80057F64(uint32 screen)
{
    FUNCTION_MARKER(0x80057F64, "SHELL.BIN");
    shell_sub_8004E16C(r_u32(screen + 0x50));
}

void sub_80057F88(uint32 screen)
{
    FUNCTION_MARKER(0x80057F88, "SHELL.BIN");
    sub_80057F64(screen);
    shell_sub_80045328(r_u32(screen + 0x50));
}

static void multiplayer_navigate(uint32 screen, uint32 event)
{
    uint32 count, item, index = 0, binding;
    uint32 head = event == 3 ? 0x24 : 0x20;
    uint32 link = event == 3 ? 0xB0 : 0xB4;
    if (screen == 0 || r_u32(screen + head) == 0) return;
    count = r_u32(screen + 0x28);
    item = r_u32(screen + 0x1C);
    if ((sint32)count <= 0) return;
    do {
        item = r_u32(item + link);
        if (item == 0) item = r_u32(screen + head);
        ++index;
        if (r_u8(item + 0x51) == 0) {
            binding = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, item);
            if (binding != 0) w_u32(binding, r_u32(item + 0x38));
            return;
        }
        count = r_u32(screen + 0x28);
    } while ((sint32)index < (sint32)count);
}

static void multiplayer_cycle_tail(uint32 group, uint32 backward)
{
    uint32 item, binding;
    item = r_u32(group + 0x8C);
    if (item != 0) {
        item = r_u32(item + (backward ? 0x134 : 0x138));
        w_u32(group + 0x8C, item);
        if (item == 0) w_u32(group + 0x8C, r_u32(group + (backward ? 0x94 : 0x90)));
    }
    binding = r_u32(group + 0x9C);
    if (binding != 0) {
        item = r_u32(group + 0x8C);
        w_u32(binding, r_u32(item + 0x130));
    }
    item = r_u32(group + 0x60);
    if (item != 0) {
        item = r_u32(item + (backward ? 0x7C : 0x80));
        w_u32(group + 0x60, item);
        if (item == 0) w_u32(group + 0x60, r_u32(group + (backward ? 0x68 : 0x64)));
    }
}

void sub_80057FB8(uint32 screen, uint32 event)
{
    uint32 group, item, binding, count, index;
    FUNCTION_MARKER(0x80057FB8, "SHELL.BIN");
    if (r_u8(0x8007BB10) == 0) return;
    if (r_u32(0x8007BB14) == 2) {
        group = r_u32(screen + 0x1C);
        w_u8(screen + 0x75, 1);
        if (r_u32(group + 0x38) == 0) {
            w_u8(0x8007BFFD, 1);
            shell_sub_80062108(2);
        } else {
            w_u32(0x8007BA68, r_u32(group + 0x3C));
        }
        return;
    }
    if (event == 2) {
        shell_sub_8004DE14();
        return;
    }
    if (event == 3 || event == 4) {
        multiplayer_navigate(screen, event);
        return;
    }
    if (event != 5 && event != 6) return;
    group = r_u32(screen + 0x1C);
    if (group == 0) return;
    if (r_u32(group + (event == 5 ? 0x78 : 0x7C)) != 0) {
        count = r_u32(group + 0x80);
        item = r_u32(group + 0x74);
        index = 0;
        if ((sint32)count > 0) {
            do {
                item = r_u32(item + (event == 5 ? 0xD0 : 0xCC));
                if (item == 0) item = r_u32(group + (event == 5 ? 0x78 : 0x7C));
                ++index;
                if (r_u8(item + 0x3A) == 0) {
                    binding = r_u32(group + 0x84);
                    w_u32(group + 0x74, item);
                    if (binding != 0) w_u32(binding, r_u32(item + 0xD8));
                    return;
                }
                count = r_u32(group + 0x80);
            } while ((sint32)index < (sint32)count);
        }
    }
    if (event == 5) {
        binding = r_u32(group + 0x84);
        if (binding != 0) {
            item = r_u32(group + 0x74);
            w_u32(binding, r_u32(item + 0xD8));
        }
    }
    multiplayer_cycle_tail(group, event == 6);
}

void sub_800583A8(uint32 screen)
{
    uint32 data = r_u32(screen + 0x50);
    uint32 ticks, frame, index, item;
    FUNCTION_MARKER(0x800583A8, "SHELL.BIN");
    ticks = r_u32(data + 0x30) - 1;
    w_u32(data + 0x30, ticks);
    if ((sint32)ticks < 0) {
        frame = r_u32(data + 0x2C);
        w_u32(data + 0x30, 1);
        ++frame;
        w_u32(data + 0x2C, frame);
        if ((sint32)frame >= 6) w_u32(data + 0x2C, 0);
    }
    for (index = 0; index < 6; ++index) {
        item = r_u32(data + index * 4 + 0x14);
        w_u8(item + 0x39, 1);
    }
    frame = r_u32(data + 0x2C);
    item = r_u32(data + (frame << 2) + 0x14);
    w_u8(item + 0x39, 0);
    shell_sub_8004E1B8(data, 0);
}
