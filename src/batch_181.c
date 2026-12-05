#include "batch.h"

static uint32 mpname_text_find_letters(uint32 head)
{
    while (head != 0)
    {
        uint32 offset = 0;
        sint32 comparison = 0;
        if (r_u8(head) != 0)
        {
            for (;;)
            {
                uint32 left = draft_missing_call(0x8001E2AC,
                    (uint32)r_u8(head + offset)) & 255;
                uint32 right = draft_missing_call(0x8001E2AC,
                    (uint32)r_u8(0x8003BBB4 + offset)) & 255;
                if (right < left)
                {
                    comparison = 1;
                    break;
                }
                if (left < right)
                {
                    comparison = -1;
                    break;
                }
                ++offset;
                if (r_u8(head + offset) == 0)
                    break;
            }
        }
        if (r_u8(0x8003BBB4 + offset) != 0)
            comparison = -1;
        if (comparison == 0)
            return head;
        head = r_u32(head + 0xB4);
    }
    return 0;
}

static uint32 mpname_text_find_image(uint32 item, uint32 image_id)
{
    sint32 last_id;
    uint32 image;
    if (item == 0 || (sint32)image_id < 0)
        return 0;
    last_id = (sint32)(r_u32(item + 0x80) - 1);
    if (last_id < (sint32)image_id)
        return 0;
    image = r_u32(item + 0x78);
    while (image != 0)
    {
        if (r_u32(image + 0xD8) == image_id)
            return image;
        image = r_u32(image + 0xD0);
    }
    return 0;
}

static void mpname_input_sound(uint32 data, sint32 sample)
{
    uint32 bank = r_u32(data);
    uint32 voice;
    uint32 table;
    sint32 bank_id;
    uint32 left;
    uint32 right;
    uint32 rate;
    uint32 variation;
    if (bank == 0)
    {
        w_u32(0x8007C218, 0xFFFFFFFE);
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

/* full shell MIPS and Ghidra baseline: 260 words */
void sub_80075F20(uint32 screen)
{
    uint32 selected;
    uint32 selected_image;
    uint32 image_id;
    uint32 cursor;
    uint32 item;
    uint32 slot;
    uint32 group;
    uint32 glyph;
    sint32 character;
    FUNCTION_MARKER(0x80075F20, "SHELL.BIN");
    selected = r_u32(screen + 0x1C);
    selected_image = r_u32(selected + 0x74);
    image_id = r_u32(selected_image + 0xD8);
    if (image_id == 0x12)
    {
        cursor = r_u32(0x8007E9A8);
        if ((sint32)cursor < 9 || r_u8(0x8007E9AC + cursor) == 0)
        {
            cursor = (sint32)cursor > 0 ? cursor - 1 : 0;
            w_u32(0x8007E9A8, cursor);
        }
        cursor = r_u32(0x8007E9A8);
        w_u8(0x8007E9AC + cursor, 0);
        item = mpname_text_find_letters(r_u32(screen + 0x20));
        cursor = r_u32(0x8007E9A8);
        slot = mpname_text_find_image(item, cursor);
        w_u32(slot + 0x1C, 0);
        return;
    }
    if (image_id == 0x1B)
    {
        if (r_u8(0x8007E9AC) == 0)
            return;
        w_u32(0x80039C90, 1);
        draft_missing_call(0x8001AD48, 0x800385D0, 0x8007E9AC);
        shell_sub_8004DE14();
        return;
    }
    group = r_u32(screen + 0x40);
    cursor = r_u32(0x8007E9A8);
    character = r_s16(selected_image + 0x32);
    w_u8(0x8007E9AC + cursor, character);
    glyph = r_u32(group + 0x78);
    while (glyph != 0)
    {
        if (r_s16(glyph + 0x34) == 0x309 && r_s16(glyph + 0x32) == character)
        {
            uint32 binding;
            item = mpname_text_find_letters(r_u32(screen + 0x20));
            cursor = r_u32(0x8007E9A8);
            slot = mpname_text_find_image(item, cursor);
            binding = r_u32(glyph + 0x1C);
            w_u32(slot + 0x1C, binding);
            break;
        }
        glyph = r_u32(glyph + 0xD0);
    }
    cursor = r_u32(0x8007E9A8) + 1;
    w_u32(0x8007E9A8, cursor);
    if ((sint32)cursor >= 10)
        w_u32(0x8007E9A8, 9);
}

/* full shell MIPS and Ghidra baseline: nine words */
void sub_80076330(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80076330, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E1B8(data, 0);
}

/* full recovered shell MIPS and fresh Ghidra baseline: 291 words */
uint32 sub_80076354(uint32 screen)
{
    uint8 active;
    uint32 data;
    FUNCTION_MARKER(0x80076354, "SHELL.BIN");
    active = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (active == 0)
        return 0;
    if ((shell_sub_8005F258(7) & 255) != 0)
    {
        uint32 selected = r_u32(screen + 0x1C);
        uint32 image = r_u32(selected + 0x74);
        uint32 image_id = r_u32(image + 0xD8);
        sint32 sample = image_id == 0x12 ? 17 : image_id == 0x1B ? 24 : 15;
        mpname_input_sound(data, sample);
        return 10;
    }
    if ((shell_sub_8005F258(6) & 255) != 0)
    {
        mpname_input_sound(data, 6);
        return 11;
    }
    if ((shell_sub_8005F258(0) & 255) != 0 || (shell_sub_8005F258(16) & 255) != 0)
    {
        mpname_input_sound(data, 5);
        return 7;
    }
    if ((shell_sub_8005F258(1) & 255) != 0 || (shell_sub_8005F258(17) & 255) != 0)
    {
        mpname_input_sound(data, 5);
        return 8;
    }
    if ((shell_sub_8005F258(2) & 255) != 0 || (shell_sub_8005F258(14) & 255) != 0)
    {
        mpname_input_sound(data, 5);
        return 6;
    }
    if ((shell_sub_8005F258(3) & 255) != 0 || (shell_sub_8005F258(15) & 255) != 0)
    {
        mpname_input_sound(data, 5);
        return 5;
    }
    return 0;
}
