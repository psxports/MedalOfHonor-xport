#include "batch.h"
#include <string.h>

static uint32 gallery_event_find(uint32 node, uint32 name, uint32 next_offset)
{
    uint32 offset, left, right;
    sint32 comparison;
    while (node)
    {
        offset = 0;
        comparison = 0;
        while (r_u8(node + offset))
        {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(name + offset)) comparison = -1;
        if (!comparison) return node;
        node = r_u32(node + next_offset);
    }
    return 0;
}

static void gallery_event_advance_group(uint32 screen, uint32 node, uint32 forward)
{
    uint32 attempts = 0, disabled, binding;
    do
    {
        node = r_u32(node + (forward ? 0xB4 : 0xB0));
        if (!node) node = r_u32(screen + (forward ? 0x20 : 0x24));
        disabled = r_u8(node + 0x51);
        ++attempts;
        if (!disabled)
        {
            binding = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, node);
            if (binding) w_u32(binding, r_u32(node + 0x38));
            return;
        }
    } while ((sint32)attempts < r_s32(screen + 0x28));
}

static void gallery_event_play_sample(uint32 data, sint32 sample)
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

static uint32 gallery_event_mission_available(uint32 selected)
{
    uint32 mission, available;
    if ((sint32)selected < 8)
    {
        if (selected == 6)
        {
            mission = r_u32(0x80038DE4);
            available = r_u32(0x800387C0 + mission * 152);
            if (available) return available;
            return r_u32(0x80038B78);
        }
        mission = r_u32(0x80038D90 + selected * 12);
        return r_u32(0x800387E8 + mission * 152);
    }
    if (selected == 8) return r_u32(0x8003869C) & 0x800;
    return r_u32(0x8003869C) & 0x100;
}

void sub_8004E9D4(uint32 screen, uint32 event)
{
    uint32 data, node, selected, target, forward, attempts;
    sint32 count;
    char name[64];
    FUNCTION_MARKER(0x8004E9D4, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    if (!r_u8(0x8007BB10)) return;
    if (r_u32(0x8007BB14) == 2)
    {
        w_u8(screen + 0x75, 1);
        if (r_u8(data + 0x18))
        {
            node = gallery_event_find(r_u32(0x8007BA6C), 0x8003A394, 0x80);
            w_u32(0x8007BA68, node);
            return;
        }
        node = r_u32(screen + 0x1C);
        if (r_u32(node + 0x38) != 1)
        {
            target = r_u32(node + 0x3C);
            w_u32(0x8007BA68, target);
            return;
        }
        selected = r_u32(data + 0x14);
        if ((sint32)selected < 8)
        {
            memset(name, 0, sizeof(name));
            selected = r_u32(data + 0x14);
            snprintf(name, sizeof(name), (const char *)draft_guest_pointer(0x8003A39C, 12), (sint32)(selected + 1u));
            node = shell_title_find_screen(0, name);
            w_u32(0x8007BA68, node);
            return;
        }
        if (selected == 8)
        {
            w_u8(0x8007C007, 1);
            node = gallery_event_find(r_u32(0x8007BA6C), 0x8003A3A8, 0x80);
        }
        else
        {
            w_u8(0x8007C007, 2);
            node = gallery_event_find(r_u32(0x8007BA6C), 0x8003A3BC, 0x80);
        }
        w_u32(0x8007BA68, node);
        w_u8(0x8007C006, 1);
        return;
    }
    if (event == 7)
    {
        w_u8(data + 0x18, 1);
        shell_sub_8004DE14();
        return;
    }
    if (event == 8 || event == 9)
    {
        target = event == 8 ? 0x8003A380 : 0x8003A3D0;
        node = gallery_event_find(r_u32(screen + 0x20), target, 0xB4);
        w_u32(screen + 0x1C, node);
        return;
    }
    if (event == 10)
    {
        node = r_u32(screen + 0x1C);
        forward = r_u32(node + 0x38) == 1;
        if (screen && r_u32(screen + (forward ? 0x20 : 0x24)))
        {
            count = r_s32(screen + 0x28);
            if (count > 0) gallery_event_advance_group(screen, node, forward);
        }
        return;
    }
    if (event == 2)
    {
        node = r_u32(screen + 0x1C);
        target = r_u32(node + 0x38);
        if (!target) return;
        if (target == 2 && r_u32(data + 0x14) - 7 < 3)
        {
            gallery_event_play_sample(data, 23);
            return;
        }
        gallery_event_play_sample(data, 26);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3 || event == 4)
    {
        forward = event == 4;
        if (screen && r_u32(screen + (forward ? 0x20 : 0x24)))
        {
            count = r_s32(screen + 0x28);
            node = r_u32(screen + 0x1C);
            if (count > 0) gallery_event_advance_group(screen, node, forward);
        }
        return;
    }
    if (event == 5 || event == 6)
    {
        for (attempts = 0; attempts < 10; ++attempts)
        {
            selected = r_u32(data + 0x14);
            if (event == 5)
            {
                ++selected;
                w_u32(data + 0x14, selected);
                if ((sint32)selected >= 10) w_u32(data + 0x14, 0);
            }
            else
            {
                --selected;
                w_u32(data + 0x14, selected);
                if ((sint32)selected < 0) w_u32(data + 0x14, 9);
            }
            w_u32(0x8007E86C, 1);
            selected = r_u32(data + 0x14);
            w_u32(0x8007E868, selected + 1);
            if (gallery_event_mission_available(selected)) return;
        }
    }
}
