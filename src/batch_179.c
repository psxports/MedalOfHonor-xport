#include "batch.h"

static uint32 pmeval_event_find_screen(uint32 head, uint32 name)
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
                    (uint32)r_u8(name + offset)) & 255;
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
        if (r_u8(name + offset) != 0)
            comparison = -1;
        if (comparison == 0)
            return head;
        head = r_u32(head + 0x80);
    }
    return 0;
}

static void pmeval_event_cycle_item(uint32 screen, uint32 forward)
{
    uint32 head_offset = forward ? 0x20 : 0x24;
    uint32 link_offset = forward ? 0xB4 : 0xB0;
    uint32 selected;
    uint32 visited = 0;
    sint32 count;
    if (screen == 0)
        return;
    if (r_u32(screen + head_offset) == 0)
        return;
    count = r_s32(screen + 0x28);
    selected = r_u32(screen + 0x1C);
    if (count <= 0)
        return;
    for (;;)
    {
        uint8 disabled;
        selected = r_u32(selected + link_offset);
        if (selected == 0)
            selected = r_u32(screen + head_offset);
        disabled = r_u8(selected + 0x51);
        ++visited;
        if (disabled == 0)
        {
            uint32 binding = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, selected);
            if (binding != 0)
                w_u32(binding, r_u32(selected + 0x38));
            return;
        }
        count = r_s32(screen + 0x28);
        if ((sint32)visited >= count)
            return;
    }
}

static void pmeval_input_play_sample(uint32 bank, sint32 sample)
{
    uint32 voice = shell_sub_8006349C();
    uint32 table = r_u32(bank + 0x0C);
    sint32 bank_id;
    uint32 left;
    uint32 right;
    uint32 rate;
    uint32 variation;
    w_u32(0x8007C374, voice);
    w_u32(table + sample * 4, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

/* full shell MIPS and Ghidra baseline: 347 words */
void sub_8007452C(uint32 screen, uint32 event)
{
    uint8 active;
    uint32 data;
    FUNCTION_MARKER(0x8007452C, "SHELL.BIN");
    active = r_u8(0x8007BB10);
    data = r_u32(screen + 0x50);
    if (active == 0)
        return;
    if (r_u32(0x8007BB14) == 2)
    {
        uint32 next;
        uint8 classification;
        w_u8(screen + 0x75, 1);
        if (r_u8(data + 0x18) != 0 || r_u32(0x80039D1C) == 3)
        {
            next = pmeval_event_find_screen(r_u32(0x8007BA6C), 0x8003BB48);
            w_u32(0x8007BA68, next);
            return;
        }
        classification = r_u8(0x8007C007);
        if (classification == 0)
        {
            uint32 selected = r_u32(screen + 0x1C);
            next = r_u32(selected + 0x3C);
            w_u32(0x8007BA68, next);
            return;
        }
        if (classification == 2)
            next = pmeval_event_find_screen(r_u32(0x8007BA6C), 0x8003BB50);
        else
            next = pmeval_event_find_screen(r_u32(0x8007BA6C), 0x8003BB64);
        w_u32(0x8007BA68, next);
        w_u8(0x8007C006, 0);
        return;
    }
    if (event == 2)
    {
        shell_sub_8004DE14();
        return;
    }
    if (event == 7)
    {
        w_u8(data + 0x18, 1);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3)
        pmeval_event_cycle_item(screen, 0);
    else if (event == 4)
        pmeval_event_cycle_item(screen, 1);
}

/* full shell MIPS and Ghidra baseline: 13 words */
void sub_80074A98(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80074A98, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    sub_80074ACC(screen);
    shell_sub_8004E1B8(data + 4, 0);
}

/* full shell MIPS and Ghidra baseline: 65 words */
void sub_80074ACC(uint32 screen)
{
    uint32 frame;
    uint32 data;
    uint32 frame_offset;
    uint32 row;
    FUNCTION_MARKER(0x80074ACC, "SHELL.BIN");
    frame = r_u8(0x8007BF90);
    data = r_u32(screen + 0x50);
    frame_offset = frame * 0xE10;
    for (row = 0; row < 15; ++row)
    {
        uint32 work = r_u32(data);
        uint32 character = 0;
        uint32 packet_offset = 0;
        while (r_u8(work + 0x1C20 + row * 7 + character) != 0)
        {
            uint32 packet = work + frame_offset + row * 0xF0 + packet_offset;
            uint32 renderer = r_u32(0x8007BF4C);
            uint32 ordering_table = r_u32(renderer + 0x74);
            uint32 tag = r_u32(packet);
            uint32 link = r_u32(ordering_table + 0xFF0);
            uint32 current_packet;
            w_u32(packet, (tag & 0xFF000000) | (link & 0x00FFFFFF));
            renderer = r_u32(0x8007BF4C);
            ordering_table = r_u32(renderer + 0x74);
            work = r_u32(data);
            ++character;
            current_packet = work + frame_offset + row * 0xF0 + packet_offset;
            link = r_u32(ordering_table + 0xFF0);
            w_u32(ordering_table + 0xFF0,
                (link & 0xFF000000) | (current_packet & 0x00FFFFFF));
            work = r_u32(data);
            packet_offset += 0x28;
        }
    }
}

/* full shell MIPS and Ghidra baseline: 83 words */
uint32 sub_80074BD0(uint32 screen)
{
    uint32 data;
    uint32 bank;
    sint32 sample = 6;
    FUNCTION_MARKER(0x80074BD0, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    if (r_u8(0x8007BA88) == 0)
        return 0;
    if ((shell_sub_8005F258(12) & 255) == 0)
    {
        if ((shell_sub_8005F258(7) & 255) == 0)
        {
            if ((shell_sub_8005F258(6) & 255) == 0)
                return 0;
            sample = 7;
        }
    }
    bank = r_u32(data + 4);
    if (bank != 0)
        pmeval_input_play_sample(bank, sample);
    else
        w_u32(0x8007C218, 0xFFFFFFFE);
    return 2;
}
