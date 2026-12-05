#include "batch.h"

static uint32 eval_find_named_item(uint32 screen, uint32 name)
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

static uint32 eval_find_image(uint32 group, sint32 id)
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

static void eval_cycle_item(uint32 screen, uint32 reverse)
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

void sub_80070BDC(uint32 screen)
{
    uint32 data, work, group, image, resource, length;
    FUNCTION_MARKER(0x80070BDC, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    work = shell_sub_80045260(0x18BC);
    w_u32(data, work);
    shell_sub_8004E0BC(data + 4, 0x8003B910);
    w_u8(data + 0x18, 0);
    sub_800713C8(screen);
    sub_80071694(screen);
    sub_800711B0(screen);
    sub_80070D30(screen);
    group = r_u32(screen + 0x40);
    image = eval_find_image(group, 3);
    resource = r_u32(data);
    length = draft_missing_call(0x8001AC88, resource + 0x186E);
    w_u16(image + 0x2E, (length << 3) + 0xA7);
}

void sub_80070CBC(uint32 screen)
{
    uint32 data, work;
    FUNCTION_MARKER(0x80070CBC, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data + 4);
    work = r_u32(data);
    if (work) {
        shell_sub_80045328(work);
        w_u32(data, 0);
    }
}

void sub_80070D00(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80070D00, "SHELL.BIN");
    sub_80070CBC(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_80070D30(uint32 screen)
{
    uint32 counts[5], left, right, extra, extra2, index, maximum = 0, best = 0;
    uint32 item, image;
    sint32 id, random;
    FUNCTION_MARKER(0x80070D30, "SHELL.BIN");
    counts[0] = r_u32(0x800385F0);
    counts[1] = r_u32(0x800385F4);
    counts[2] = r_u32(0x800385F8);
    left = r_u32(0x800385FC);
    right = r_u32(0x80038604);
    extra = r_u32(0x80038600);
    extra2 = r_u32(0x80038608);
    counts[3] = left + right;
    counts[4] = extra + extra2;
    for (index = 0; index < 5; ++index) {
        if (counts[index] >= maximum) {
            maximum = counts[index];
            best = index;
        }
    }
    item = eval_find_named_item(screen, 0x8003B924);
    if (!maximum) {
        w_u8(item + 0x50, 1);
        return;
    }
    if (!r_u32(0x8003866C)) {
        item = eval_find_named_item(screen, 0x8003B924);
        w_u8(item + 0x50, 0);
        id = r_s32(0x80038670);
        image = eval_find_image(item, id);
        w_u32(item + 0x74, image);
        return;
    }
    w_u32(0x8003866C, 0);
    switch (best) {
    case 0:
        random = sub_8001552C();
        id = random % 5 + 13;
        break;
    case 1:
        random = sub_8001552C();
        id = random % 4 + 5;
        break;
    case 2:
        random = sub_8001552C();
        id = random % 4 + 9;
        break;
    case 3:
        random = sub_8001552C();
        id = random % 3 + 2;
        break;
    case 4:
        random = sub_8001552C();
        id = random % 2;
        break;
    default:
        id = 13;
        break;
    }
    w_u32(0x80038670, id);
    w_u8(item + 0x50, 0);
    image = eval_find_image(item, id);
    w_u32(item + 0x74, image);
}

void sub_80071B00(uint32 screen, uint32 event)
{
    uint8 active;
    uint32 data, selected;
    FUNCTION_MARKER(0x80071B00, "SHELL.BIN");
    active = r_u8(0x8007BB10);
    data = r_u32(screen + 0x50);
    if (!active) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (r_u8(data + 0x18)) {
            selected = shell_title_find_screen(0x8003B984, NULL);
        } else {
            selected = r_u32(screen + 0x1C);
            selected = r_u32(selected + 0x3C);
        }
        w_u32(0x8007BA68, selected);
        return;
    }
    if (event == 2 || event == 7) {
        if (event == 7) w_u8(data + 0x18, 1);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3) eval_cycle_item(screen, 1);
    if (event == 4) eval_cycle_item(screen, 0);
}

void sub_80071DB0(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80071DB0, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    sub_80071DE4(screen);
    shell_sub_8004E1B8(data + 4, 0);
}
