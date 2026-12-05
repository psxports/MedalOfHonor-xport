#include "batch.h"

static uint32 mission_hide_find_group(uint32 node, uint32 name)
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
        node = r_u32(node + 0xB4);
    }
    return 0;
}

static void mission_hide_images(uint32 node)
{
    while (node)
    {
        w_u8(node + 0x39, 1);
        node = r_u32(node + 0xD0);
    }
}

static uint32 mission_record_address(uint32 mission, uint32 level)
{
    uint32 group;
    if (mission == 7) mission = 8;
    group = r_u32(0x80038D90 + (mission - 1) * 12);
    return 0x80038772 + group * 152 + (level - 1) * 36;
}

void sub_800506A4(uint32 screen)
{
    static const uint32 names[5] = {
        0x8003A428, 0x8003A454, 0x8003A46C, 0x8003A488, 0x8003A4A0
    };
    uint32 index, group, node = 0;
    FUNCTION_MARKER(0x800506A4, "SHELL.BIN");
    for (index = 0; index < 5; ++index)
    {
        group = mission_hide_find_group(r_u32(screen + 0x20), names[index]);
        mission_hide_images(r_u32(group + 0x78));
    }
    group = r_u32(screen + 0x40);
    if (group && (sint32)(r_u32(group + 0x80) - 1) >= 3)
    {
        node = r_u32(group + 0x78);
        while (node && r_u32(node + 0xD8) != 3)
            node = r_u32(node + 0xD0);
    }
    mission_hide_images(node);
}

uint32 sub_80050C38(uint32 mission, uint32 level)
{
    uint32 record;
    FUNCTION_MARKER(0x80050C38, "SHELL.BIN");
    record = mission_record_address(mission, level);
    return r_u32(record + 6);
}

sint32 sub_80050CAC(uint32 mission, uint32 level)
{
    uint32 record;
    FUNCTION_MARKER(0x80050CAC, "SHELL.BIN");
    record = mission_record_address(mission, level);
    return r_s16(record) + 1;
}
