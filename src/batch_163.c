#include "batch.h"

static void medal_input_sample(uint32 data, sint32 sample)
{
    uint32 bank, voice, table, left, right, rate, variation;
    sint32 bank_id;
    bank = r_u32(data);
    if (!bank) {
        w_u32(0x8007C218, 0xFFFFFFFE);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0xC);
    w_u32(0x8007C374, voice);
    w_u32(table + sample * 4, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

static uint32 postmis_find_item(uint32 item, uint32 name)
{
    while (item) {
        uint32 index = 0, equal = 1;
        uint8 left, right;
        while (r_u8(item + index)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(item + index));
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + index));
            if (left != right) { equal = 0; break; }
            ++index;
        }
        right = r_u8(name + index);
        if (equal && !right) return item;
        item = r_u32(item + 0xB4);
    }
    return 0;
}

static uint32 postmis_find_image(uint32 group, uint32 id)
{
    uint32 count, image;
    if (!group || (sint32)id < 0) return 0;
    count = r_u32(group + 0x80) - 1;
    if ((sint32)count < (sint32)id) return 0;
    image = r_u32(group + 0x78);
    while (image) {
        if (r_u32(image + 0xD8) == id) return image;
        image = r_u32(image + 0xD0);
    }
    return 0;
}

uint32 sub_8006A600(uint32 screen)
{
    uint32 active, data;
    FUNCTION_MARKER(0x8006A600, "SHELL.BIN");
    active = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!active) return 0;
    if (shell_sub_8005F258(12) || shell_sub_8005F258(7)) {
        medal_input_sample(data, 6);
        return 2;
    }
    if (shell_sub_8005F258(6)) {
        medal_input_sample(data, 7);
        return 2;
    }
    if (shell_sub_8005F258(2) || shell_sub_8005F258(14)) {
        medal_input_sample(data, 5);
        return 3;
    }
    if (shell_sub_8005F258(3) || shell_sub_8005F258(15)) {
        medal_input_sample(data, 5);
        return 4;
    }
    return 0;
}

void sub_8006AB0C(uint32 screen)
{
    uint32 data, group, stage;
    sint32 limit;
    FUNCTION_MARKER(0x8006AB0C, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E0BC(data, 0x8003B540);
    w_u8(data + 0x14, 0);
    w_u8(0x8007E859, 0);
    group = r_u32(0x80039C88);
    stage = r_u32(0x80039C84);
    limit = r_s32(0x80038D98 + group * 12);
    ++stage;
    w_u8(0x8007E860, (sint32)stage >= limit);
    sub_8006AC0C(screen, 0, 0);
}

void sub_8006ABA4(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006ABA4, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

void sub_8006ABC8(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006ABC8, "SHELL.BIN");
    sub_8006ABA4(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_8006ABF8(uint32 screen, uint32 item, uint8 enabled)
{
    uint32 disabled = enabled == 0;
    FUNCTION_MARKER(0x8006ABF8, "SHELL.BIN");

    w_u8(item + 0x51, disabled);
    w_u8(item + 0x50, disabled);
}

void sub_8006AC0C(uint32 screen, uint8 hidden, uint32 mode)
{
    uint32 id, group, image, item, head, continue_prompt, exit_prompt, selected;
    FUNCTION_MARKER(0x8006AC0C, "SHELL.BIN");
    for (id = 3; id < 11; ++id) {
        group = r_u32(screen + 0x40);
        image = postmis_find_image(group, id);
        w_u8(image + 0x39, hidden);
        if (id == 3 || id == 7) {
            if (!r_u32(0x80039C8C)) w_u8(image + 0x39, 1);
        } else if (id == 4 || id == 8) {
            if (!r_u32(0x80038D58) || r_u8(0x8007E860)) w_u8(image + 0x39, 1);
        } else if (id == 5 || id == 9) {
            if (r_u32(0x80038D58) && r_u8(0x8007E858)) w_u8(image + 0x39, 1);
        }
    }
    for (id = 11; id < 14; ++id) {
        group = r_u32(screen + 0x40);
        image = postmis_find_image(group, id);
        w_u8(image + 0x39, hidden == 0);
    }
    head = r_u32(screen + 0x20);
    item = postmis_find_item(head, 0x8003B558);
    sub_8006ABF8(screen, item, hidden == 0);
    if (!r_u32(0x80039C8C)) sub_8006ABF8(screen, item, 0);
    head = r_u32(screen + 0x20);
    item = postmis_find_item(head, 0x8003B568);
    sub_8006ABF8(screen, item, hidden == 0);
    if (!r_u32(0x80038D58) || r_u8(0x8007E860)) sub_8006ABF8(screen, item, 0);
    head = r_u32(screen + 0x20);
    item = postmis_find_item(head, 0x8003B57C);
    sub_8006ABF8(screen, item, hidden == 0);
    if (r_u32(0x80038D58) && r_u8(0x8007E858)) sub_8006ABF8(screen, item, 0);
    head = r_u32(screen + 0x20);
    item = postmis_find_item(head, 0x8003B590);
    sub_8006ABF8(screen, item, hidden == 0);
    head = r_u32(screen + 0x20);
    continue_prompt = postmis_find_item(head, 0x8003B5A4);
    head = r_u32(screen + 0x20);
    exit_prompt = postmis_find_item(head, 0x8003B5B8);
    if (mode == 0) {
        sub_8006ABF8(screen, continue_prompt, 0);
        sub_8006ABF8(screen, exit_prompt, 0);
        selected = r_u32(screen + 0x1C);
        id = r_u32(selected + 0x38);
        if (id == 4 || id == 5) {
            head = r_u32(screen + 0x20);
            item = postmis_find_item(head, id == 4 ? 0x8003B568 : 0x8003B590);
            w_u32(screen + 0x1C, item);
        } else {
            item = r_u32(screen + 0x24);
            while (item) {
                if (!r_u8(item + 0x51)) w_u32(screen + 0x1C, item);
                item = r_u32(item + 0xB0);
            }
        }
        return;
    }
    if (mode == 2) {
        sub_8006ABF8(screen, continue_prompt, 1);
        sub_8006ABF8(screen, exit_prompt, 0);
        w_u32(screen + 0x1C, continue_prompt);
        return;
    }
    sub_8006ABF8(screen, continue_prompt, 0);
    sub_8006ABF8(screen, exit_prompt, 1);
    w_u32(screen + 0x1C, exit_prompt);
    image = postmis_find_image(exit_prompt, 1);
    selected = r_u32(screen + 0x1C);
    w_u32(selected + 0x74, image);
}
