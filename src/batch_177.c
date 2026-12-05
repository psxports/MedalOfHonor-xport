#include "batch.h"

/* inline searches retain the original guest access and case-fold call order */
static uint32 pmeval_stats_find_item(uint32 head, uint32 name)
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
        head = r_u32(head + 0xB4);
    }
    return 0;
}

/* callers establish nonnegative image ids before this search */
static uint32 pmeval_stats_find_image(uint32 item, uint32 image_id)
{
    uint32 image;
    sint32 last_id;
    if (item == 0)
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

/* full shell MIPS and Ghidra baseline: 197 words */
void sub_80073690(uint32 screen)
{
    uint32 counts[5];
    uint32 special_count;
    uint32 total_count;
    uint32 maximum = 0;
    uint32 best = 0;
    uint32 index;
    uint32 item;
    uint32 remainder = 0;
    uint32 first_image = 13;
    uint32 image_id;
    uint32 image;
    FUNCTION_MARKER(0x80073690, "SHELL.BIN");
    counts[0] = r_u32(0x80039CC0);
    special_count = r_u32(0x80039CEC);
    counts[3] = r_u32(0x80039CCC);
    counts[4] = r_u32(0x80039CC8);
    total_count = r_u32(0x80039CC4);
    counts[1] = total_count - special_count;
    counts[2] = special_count;
    for (index = 0; index < 5; ++index)
    {
        if (counts[index] >= maximum)
        {
            maximum = counts[index];
            best = index;
        }
    }
    item = pmeval_stats_find_item(r_u32(screen + 0x20), 0x8003BAD4);
    if (maximum == 0)
    {
        w_u8(item + 0x50, 1);
        return;
    }
    /* the existing RNG boundary returns a value in 0..32767 */
    switch (best)
    {
    case 0:
        remainder = sub_8001552C() % 5;
        first_image = 13;
        break;
    case 1:
        remainder = sub_8001552C() % 4;
        first_image = 5;
        break;
    case 2:
        remainder = sub_8001552C() % 4;
        first_image = 9;
        break;
    case 3:
        remainder = sub_8001552C() % 3;
        first_image = 2;
        break;
    case 4:
        remainder = sub_8001552C() % 2;
        first_image = 0;
        break;
    }
    w_u8(item + 0x50, 0);
    image_id = remainder + first_image;
    image = pmeval_stats_find_image(item, image_id);
    w_u32(item + 0x74, image);
}

/* full shell MIPS and Ghidra baseline: 94 words */
void sub_800739A4(uint32 screen)
{
    uint32 head;
    uint32 mission;
    uint32 stage;
    uint32 item;
    uint32 image;
    FUNCTION_MARKER(0x800739A4, "SHELL.BIN");
    head = r_u32(screen + 0x20);
    mission = r_u32(0x80039C88) + 1;
    stage = r_u32(0x80039C84) + 1;
    item = pmeval_stats_find_item(head, 0x8003BAFC);
    image = r_u32(item + 0x78);
    while (image != 0)
    {
        uint8 hidden = 1;
        if ((uint32)r_s16(image + 0x32) == mission)
        {
            if ((uint32)r_s16(image + 0x34) == stage)
                hidden = 0;
        }
        w_u8(image + 0x39, hidden);
        image = r_u32(image + 0xD0);
    }
}

/* full shell MIPS and Ghidra baseline: 116 words */
void sub_80073B1C(uint32 screen)
{
    uint16 maximum = 0;
    uint32 best = 0;
    uint32 index;
    uint32 item;
    uint32 image;
    FUNCTION_MARKER(0x80073B1C, "SHELL.BIN");
    for (index = 0; index < 14; ++index)
    {
        uint32 address = 0x80038D5E + index * 4;
        sint16 count = r_s16(address);
        sint32 greater = (sint16)maximum < count;
        uint16 raw_count = r_u16(address);
        if (greater)
        {
            maximum = raw_count;
            best = index;
        }
    }
    item = pmeval_stats_find_item(r_u32(screen + 0x20), 0x8003BB10);
    if ((sint32)((uint32)maximum << 16) <= 0)
    {
        w_u8(item + 0x50, 1);
        return;
    }
    w_u8(item + 0x50, 0);
    image = pmeval_stats_find_image(item, best);
    w_u32(item + 0x74, image);
}
