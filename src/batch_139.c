#include "batch.h"

static uint32 gallery_update_image(uint32 group, uint32 index)
{
    uint32 node;
    sint32 last;
    if (!group) return 0;
    last = (sint32)(r_u32(group + 0x80) - 1);
    if (last < (sint32)index) return 0;
    node = r_u32(group + 0x78);
    while (node)
    {
        if (r_u32(node + 0xD8) == index) return node;
        node = r_u32(node + 0xD0);
    }
    return 0;
}

static void gallery_input_play_sample(uint32 data, sint32 sample)
{
    uint32 bank, voice, table, left, right, rate, variation;
    sint32 bank_id;
    bank = r_u32(data);
    if (!bank)
    {
        w_u32(0x8007C218, (uint32)-2);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0x0C);
    w_u32(0x8007C374, voice);
    w_u32(table + (uint32)sample * 4, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

void sub_8004F5A8(uint32 screen)
{
    uint32 group, data, node, index, selected, hidden, next, text_value;
    FUNCTION_MARKER(0x8004F5A8, "SHELL.BIN");
    group = r_u32(screen + 0x40);
    data = r_u32(screen + 0x50);
    node = gallery_update_image(group, 3);
    for (index = 0; index < 10; ++index)
    {
        selected = r_u32(data + 0x14);
        hidden = 1;
        if (selected != 0xFFFFFFFF && r_u32(node + 0xD8) == selected + 3)
            hidden = 0;
        w_u8(node + 0x39, hidden);
        node = r_u32(node + 0xD0);
    }
    node = gallery_update_image(group, 13);
    selected = r_u32(screen + 0x1C);
    if (r_u32(selected + 0x38) == 0 && r_u32(data + 0x14) != 0xFFFFFFFF)
        text_value = 10;
    else
        text_value = 0xFFFFFFFF;
    next = r_u32(node + 0xD0);
    w_u32(node + 0xBC, text_value);
    w_u32(next + 0xBC, text_value);
    shell_sub_8004E1B8(data, 0);
}

uint32 sub_8004F72C(uint32 screen)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x8004F72C, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    if (!r_u8(0x8007BA88)) return 0;
    if (shell_sub_8005F258(6) & 255)
    {
        selected = r_u32(screen + 0x1C);
        if (!r_u32(selected + 0x38))
        {
            gallery_input_play_sample(data, 7);
            return 7;
        }
        gallery_input_play_sample(data, 5);
        return 8;
    }
    if (((shell_sub_8005F258(12) & 255) || (shell_sub_8005F258(7) & 255)) &&
        r_u32(data + 0x14) != 0xFFFFFFFF)
    {
        selected = r_u32(screen + 0x1C);
        if (!r_u32(selected + 0x38))
        {
            gallery_input_play_sample(data, 5);
            return 9;
        }
        return 2;
    }
    if (((shell_sub_8005F258(1) & 255) || (shell_sub_8005F258(17) & 255) ||
        (shell_sub_8005F258(3) & 255) || (shell_sub_8005F258(15) & 255)) &&
        r_u32(data + 0x14) != 0xFFFFFFFF)
    {
        gallery_input_play_sample(data, 5);
        selected = r_u32(screen + 0x1C);
        return r_u32(selected + 0x38) ? 10 : 6;
    }
    if (((shell_sub_8005F258(0) & 255) || (shell_sub_8005F258(16) & 255) ||
        (shell_sub_8005F258(2) & 255) || (shell_sub_8005F258(14) & 255)) &&
        r_u32(data + 0x14) != 0xFFFFFFFF)
    {
        gallery_input_play_sample(data, 5);
        selected = r_u32(screen + 0x1C);
        return r_u32(selected + 0x38) ? 10 : 5;
    }
    return 0;
}
