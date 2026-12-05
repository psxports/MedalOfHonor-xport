#include "batch.h"

void sub_8004E664(uint32 screen)
{
    uint32 data, node, offset, left, right, selected, mission, valid = 0;
    sint32 comparison, index;
    FUNCTION_MARKER(0x8004E664, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E0BC(data, 0x8003A36C);
    w_u8(data + 0x18, 0);
    node = r_u32(screen + 0x20);
    while (node)
    {
        offset = 0;
        comparison = 0;
        while (r_u8(node + offset))
        {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(0x8003A380 + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(0x8003A380 + offset)) comparison = -1;
        if (!comparison) break;
        node = r_u32(node + 0xB4);
    }
    w_u32(screen + 0x1C, node);
    selected = r_u32(data + 0x14);
    if (selected < 10)
    {
        if (selected == 9 && (r_u32(0x8003869C) & 0x100))
            valid = 1;
        else if (selected == 8 && (r_u32(0x8003869C) & 0x800))
            valid = 1;
        else
        {
            selected = r_u32(data + 0x14);
            if (selected == 6)
            {
                mission = r_u32(0x80038DE4);
                if (r_u32(0x800387C0 + mission * 152) || r_u32(0x80038B78))
                    valid = 1;
            }
            if (!valid)
            {
                selected = r_u32(data + 0x14);
                mission = r_u32(0x80038D90 + selected * 12);
                if (r_u32(0x800387E8 + mission * 152)) valid = 1;
            }
        }
    }
    if (valid) return;
    w_u32(data + 0x14, (uint32)-1);
    if (r_u32(0x8003869C) & 0x100) w_u32(data + 0x14, 9);
    if (r_u32(0x8003869C) & 0x800) w_u32(data + 0x14, 8);
    for (index = 7; index >= 0; --index)
    {
        if (index == 6)
        {
            mission = r_u32(0x80038DE4);
            if (r_u32(0x800387C0 + mission * 152) || r_u32(0x80038B78))
                w_u32(data + 0x14, index);
        }
        else
        {
            mission = r_u32(0x80038D90 + (uint32)index * 12);
            if (r_u32(0x800387E8 + mission * 152))
                w_u32(data + 0x14, index);
        }
    }
}

void sub_8004E980(uint32 screen)
{
    FUNCTION_MARKER(0x8004E980, "SHELL.BIN");
    shell_sub_8004E16C(r_u32(screen + 0x50));
}

void sub_8004E9A4(uint32 screen)
{
    FUNCTION_MARKER(0x8004E9A4, "SHELL.BIN");
    sub_8004E980(screen);
    shell_sub_80045328(r_u32(screen + 0x50));
}
