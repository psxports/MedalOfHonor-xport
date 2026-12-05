#include "batch.h"

static uint32 commend_find_item(uint32 screen, uint32 name)
{
    uint32 item, offset, equal;
    uint8 left, right;
    item = r_u32(screen + 0x20);
    while (item) {
        offset = 0;
        equal = 1;
        while (r_u8(item + offset)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(item + offset));
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + offset));
            if (left != right) {
                equal = 0;
                break;
            }
            ++offset;
        }
        right = r_u8(name + offset);
        if (equal && !right) return item;
        item = r_u32(item + 0xB4);
    }
    return 0;
}

static uint32 commend_find_image(uint32 group, sint32 id)
{
    uint32 last, image;
    if (!group || id < 0) return 0;
    last = r_u32(group + 0x80) - 1;
    if ((sint32)last < id) return 0;
    image = r_u32(group + 0x78);
    while (image) {
        if (r_u32(image + 0xD8) == id) return image;
        image = r_u32(image + 0xD0);
    }
    return 0;
}

static void commend_cycle_item(uint32 screen, uint32 reverse)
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

static void commend_play_sample(uint32 data, uint32 sample)
{
    uint32 bank, voice, table, left, right, rate, variation;
    sint32 bank_id;
    bank = r_u32(data);
    if (!bank) {
        w_u32(0x8007C218, -2);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0x0C);
    w_u32(0x8007C374, voice);
    w_u32(table + sample * 4, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

void sub_800722C8(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x800722C8, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E0BC(data, 0x8003B9B8);
    w_u8(data + 0x14, 0);
    sub_80072364(screen);
}

void sub_80072310(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80072310, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

void sub_80072334(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80072334, "SHELL.BIN");
    sub_80072310(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_80072364(uint32 screen)
{
    uint32 selected, id, name, item;
    FUNCTION_MARKER(0x80072364, "SHELL.BIN");
    selected = r_u32(screen + 0x1C);
    id = r_u32(selected + 0x38);
    name = id == 0 ? 0x8003B9D0 : 0x8003B9E4;
    item = commend_find_item(screen, name);
    sub_80072554(screen, item);
}

void sub_80072554(uint32 screen, uint32 group)
{
    uint32 id, mask = 1, flags, image;
    FUNCTION_MARKER(0x80072554, "SHELL.BIN");

    for (id = 0; id < 11; ++id) {
        if (id == 6) mask <<= 1;
        image = commend_find_image(group, id);
        flags = r_u32(0x8003869C);
        w_u8(image + 0x39, (flags & mask) == 0);
        mask <<= 1;
    }
    flags = r_u32(0x8003869C);
    if (flags & 0x800) {
        image = commend_find_image(group, 8);
        w_u8(image + 0x39, 1);
        image = commend_find_image(group, 9);
        w_u8(image + 0x39, 1);
    } else if (flags & 0x400) {
        image = commend_find_image(group, 8);
        w_u8(image + 0x39, 1);
    }
}

void sub_80072754(uint32 screen, uint32 event)
{
    uint8 active;
    uint32 data, selected, id, sample;
    FUNCTION_MARKER(0x80072754, "SHELL.BIN");
    active = r_u8(0x8007BB10);
    data = r_u32(screen + 0x50);
    if (!active) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (r_u8(data + 0x14)) {
            selected = shell_title_find_screen(0x8003B9F4, NULL);
        } else {
            selected = r_u32(screen + 0x1C);
            selected = r_u32(selected + 0x3C);
        }
        w_u32(0x8007BA68, selected);
        return;
    }
    if (event == 2) {
        selected = r_u32(screen + 0x1C);
        id = r_u32(selected + 0x38);
        sample = id == 0 ? 6 : 31;
        commend_play_sample(data, sample);
        shell_sub_8004DE14();
        return;
    }
    if (event == 7) {
        w_u8(data + 0x14, 1);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3) {
        commend_cycle_item(screen, 1);
        sub_80072364(screen);
    }
    if (event == 4) {
        commend_cycle_item(screen, 0);
        sub_80072364(screen);
    }
}

void sub_80072AE4(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80072AE4, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E1B8(data, 0);
}
