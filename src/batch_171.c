#include "batch.h"
#include <stdlib.h>

static uint32 dev_find_named_item(uint32 screen, uint32 name)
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

static uint32 dev_find_image(uint32 group, uint32 id)
{
    uint32 last, image;
    if (!group) return 0;
    last = r_u32(group + 0x80) - 1;
    if ((sint32)last < (sint32)id) return 0;
    image = r_u32(group + 0x78);
    while (image) {
        if (r_u32(image + 0xD8) == id) return image;
        image = r_u32(image + 0xD0);
    }
    return 0;
}

static void dev_input_play_sample(uint32 data, uint32 sample)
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

void sub_800700E8(uint32 screen)
{
    uint32 group, image, index;
    FUNCTION_MARKER(0x800700E8, "SHELL.BIN");
    group = r_u32(screen + 0x40);
    image = dev_find_image(group, 3);
    for (index = 0; index < 16; ++index) {
        w_u8(image + 0x39, 0);
        image = r_u32(image + 0xD0);
    }
}

void sub_80070178(uint32 screen, uint32 category)
{
    uint32 group, image, skip, index;
    FUNCTION_MARKER(0x80070178, "SHELL.BIN");
    sub_8007006C(screen);
    group = r_u32(screen + 0x40);
    image = dev_find_image(group, 19);
    skip = category * 10;
    if ((sint32)skip > 0) {
        for (index = 0; index < skip; ++index) image = r_u32(image + 0xD0);
    }
    for (index = 0; index < 10; ++index) {
        w_u8(image + 0x39, 0);
        image = r_u32(image + 0xD0);
    }
}

void sub_80070260(uint32 screen, uint32 mode, uint32 category)
{
    uint32 first, item, index, selected, last, offset;
    uint32 enabled_words[8];
    sint32 saved_id;
    FUNCTION_MARKER(0x80070260, "SHELL.BIN");
    first = dev_find_named_item(screen, 0x8003B8B4);
    w_u32(screen + 0x1C, first);
    item = first;
    for (index = 0; index < 12; ++index) {
        w_u8(item + 0x51, 1);
        item = r_u32(item + 0xB4);
    }
    sub_8007006C(screen);
    if (!mode) {
        item = first;
        for (index = 0; index < 8; ++index) {
            w_u8(item + 0x51, 0);
            item = r_u32(item + 0xB4);
        }
        sub_800700E8(screen);
        w_u32(screen + 0x2C, 0x8007E898);
        saved_id = r_s32(0x8007E8A4);
        selected = 0;
        if (screen && saved_id >= 0) {
            last = r_u32(screen + 0x28) - 1;
            if ((sint32)last >= saved_id) {
                selected = r_u32(screen + 0x20);
                while (selected) {
                    if (r_u32(selected + 0x38) == saved_id) break;
                    selected = r_u32(selected + 0xB4);
                }
            }
        }
        w_u32(screen + 0x1C, selected);
        return;
    }
    for (index = 0; index < 8; ++index)
        enabled_words[index] = r_u32(0x8003B8C0 + index * 4);
    item = first;
    for (index = 0; index < 8; ++index) {
        w_u8(item + 0x51, 1);
        item = r_u32(item + 0xB4);
    }
    item = dev_find_named_item(screen, 0x8003B8E0);
    w_u32(screen + 0x1C, item);
    offset = category << 2;
    /* the reviewed menu has eight four-byte category rows */
    if (offset > 28) abort();
    for (index = 0; index < 4; ++index) {
        w_u8(item + 0x51, ((const uint8 *)enabled_words)[offset + index] == 0);
        item = r_u32(item + 0xB4);
    }
    sub_80070178(screen, category);
    w_u32(screen + 0x2C, 0);
}

uint32 sub_80070644(uint32 screen)
{
    uint8 active;
    uint32 data, category, group, stage;
    FUNCTION_MARKER(0x80070644, "SHELL.BIN");
    active = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!active) return 0;
    if ((uint8)shell_sub_8005F258(7)) {
        dev_input_play_sample(data, 6);
        if (r_u32(0x8007E8A0)) {
            category = r_u32(0x8007E898);
            group = r_u32(0x80038D90 + category * 12);
            stage = r_u32(0x8007E89C);
            w_u32(0x80038664, stage);
            w_u32(0x80038660, group);
            shell_sub_80062108(3);
            return 5;
        }
        category = r_u32(0x8007E898);
        w_u32(0x8007E8A0, 1);
        w_u32(0x8007E8A4, category);
        sub_80070260(screen, 1, category);
    }
    if ((uint8)shell_sub_8005F258(6)) {
        dev_input_play_sample(data, 7);
        if (r_u32(0x8007E8A0) != 1) return 6;
        w_u32(0x8007E8A0, 0);
        sub_80070260(screen, 0, 0);
    }
    if ((uint8)shell_sub_8005F258(0) || (uint8)shell_sub_8005F258(16)) {
        dev_input_play_sample(data, 5);
        return 3;
    }
    if ((uint8)shell_sub_8005F258(1) || (uint8)shell_sub_8005F258(17)) {
        dev_input_play_sample(data, 5);
        return 4;
    }
    return 0;
}
