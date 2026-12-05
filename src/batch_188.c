#include "batch.h"
#include <stdlib.h>

static uint32 mission_detail_group(uint32 screen, uint32 name)
{
    uint32 group = r_u32(screen + 0x20);
    while (group)
    {
        uint32 index = 0, equal = 1, left, right;
        while (r_u8(group + index))
        {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(group + index)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + index)) & 255;
            if (left != right)
            {
                equal = 0;
                break;
            }
            ++index;
        }
        right = r_u8(name + index);
        if (equal && right == 0) return group;
        group = r_u32(group + 0xB4);
    }
    return 0;
}

static uint32 mission_detail_image(uint32 group, uint32 id)
{
    uint32 image;
    if (!group || (sint32)id < 0) return 0;
    if ((sint32)(r_u32(group + 0x80) - 1) < (sint32)id) return 0;
    image = r_u32(group + 0x78);
    while (image)
    {
        if (r_u32(image + 0xD8) == id) return image;
        image = r_u32(image + 0xD0);
    }
    return 0;
}

void sub_80050D20(uint32 screen, uint32 mission, uint32 show)
{
    uint32 counts[7], coordinates[56], unlocked[14];
    uint32 index, a, b, c, d, group, image, next;
    uint32 chapter, base, id, level, image_id, counts_offset, offset;
    uint32 x, y, hidden, mask, bit;
    sint32 medals, mark;
    FUNCTION_MARKER(0x80050D20, "SHELL.BIN");
    for (index = 0; index < 6; index += 3)
    {
        a = r_u32(0x8003A4B8 + index * 4);
        b = r_u32(0x8003A4BC + index * 4);
        c = r_u32(0x8003A4C0 + index * 4);
        counts[index] = a;
        counts[index + 1] = b;
        counts[index + 2] = c;
    }
    counts[6] = r_u32(0x8003A4D0);
    for (index = 0; index < 56; index += 4)
    {
        a = r_u32(0x8003A4D4 + index * 4);
        b = r_u32(0x8003A4D8 + index * 4);
        c = r_u32(0x8003A4DC + index * 4);
        d = r_u32(0x8003A4E0 + index * 4);
        coordinates[index] = a;
        coordinates[index + 1] = b;
        coordinates[index + 2] = c;
        coordinates[index + 3] = d;
    }
    for (index = 0; index < 12; index += 4)
    {
        a = r_u32(0x8003A5B4 + index * 4);
        b = r_u32(0x8003A5B8 + index * 4);
        c = r_u32(0x8003A5BC + index * 4);
        d = r_u32(0x8003A5C0 + index * 4);
        unlocked[index] = a;
        unlocked[index + 1] = b;
        unlocked[index + 2] = c;
        unlocked[index + 3] = d;
    }
    a = r_u32(0x8003A5E4);
    b = r_u32(0x8003A5E8);
    unlocked[12] = a;
    unlocked[13] = b;

    hidden = (show & 255) == 0;
    group = mission_detail_group(screen, 0x8003A46C);
    image = mission_detail_image(group, (mission << 1) - 2);
    next = r_u32(image + 0xD0);
    w_u8(image + 0x39, hidden);
    w_u8(next + 0x39, hidden);

    group = mission_detail_group(screen, 0x8003A488);
    chapter = mission - 1;
    base = chapter << 3;
    counts_offset = chapter << 2;
    image_id = 3;
    for (id = base; (sint32)id < (sint32)(base + 8); ++id)
    {
        image = mission_detail_image(group, id);
        level = ((sint32)(id - base) >> 1) + 1;
        /* reject only offsets outside the initialized private table */
        if (counts_offset > 24) abort();
        if ((sint32)counts[counts_offset >> 2] < (sint32)level)
        {
            w_u8(image + 0x39, 1);
            continue;
        }
        if ((sub_80050C38(mission, level) & 255) == 0)
        {
            w_u8(image + 0x39, 1);
            continue;
        }
        w_u8(image + 0x39, hidden);
        if ((id & 1) == 0) continue;
        medals = sub_80050CAC(mission, level);
        offset = ((chapter << 2) - 1 + level) << 3;
        if (offset > 216) abort();
        x = coordinates[offset >> 2];
        y = coordinates[(offset >> 2) + 1];
        for (mark = 0; mark < medals; ++mark)
        {
            image = mission_detail_image(r_u32(screen + 0x40), image_id);
            ++image_id;
            w_u16(image + 0x2E, x);
            x += 20;
            w_u16(image + 0x30, y);
            w_u8(image + 0x39, hidden);
        }
    }

    group = mission_detail_group(screen, 0x8003A454);
    w_u8(group + 0x50, hidden);
    w_u8(group + 0x51, hidden);
    image = mission_detail_image(group, 0);
    w_u32(group + 0x74, image);
    for (index = 0; index < 4; ++index)
    {
        image = mission_detail_image(group, index);
        if (sub_80050C38(mission, index + 1) & 255)
        {
            w_u8(image + 0x39, hidden);
            w_u8(image + 0x3A, hidden);
        }
        else
        {
            w_u8(image + 0x39, 1);
            w_u8(image + 0x3A, 1);
        }
    }
    image = mission_detail_image(group, 3);
    if (counts_offset > 24) abort();
    if ((sint32)counts[counts_offset >> 2] < 4)
    {
        w_u8(image + 0x39, 1);
        w_u8(image + 0x3A, 1);
    }
    if (show & 255) w_u32(screen + 0x1C, group);

    image = mission_detail_image(r_u32(screen + 0x40), mission + 14);
    bit = (mission == 7 ? 8 : mission) - 1;
    mask = r_u32(0x8003869C);
    if (mask & (1u << (bit & 31)))
    {
        w_u8(image + 0x39, hidden);
        offset = chapter << 3;
        if (offset > 48) abort();
        w_u16(image + 0x2E, unlocked[offset >> 2]);
        w_u16(image + 0x30, unlocked[(offset >> 2) + 1]);
    }
    else
        w_u8(image + 0x39, 1);
}
