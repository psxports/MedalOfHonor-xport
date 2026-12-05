#include "batch.h"
#include <stdlib.h>

void sub_8007344C(uint32 screen)
{
    uint32 thresholds[32];
    uint32 index, first, second, third, fourth, stage, mission, offset, score;
    uint32 rating = 0, bits, comparison, item, equal, left, right, image;
    uint64 widened;
    FUNCTION_MARKER(0x8007344C, "SHELL.BIN");
    for (index = 0; index < 32; index += 4)
    {
        first = r_u32(0x8003BA40 + index * 4);
        second = r_u32(0x8003BA44 + index * 4);
        third = r_u32(0x8003BA48 + index * 4);
        fourth = r_u32(0x8003BA4C + index * 4);
        thresholds[index] = first;
        thresholds[index + 1] = second;
        thresholds[index + 2] = third;
        thresholds[index + 3] = fourth;
    }
    if (r_u32(0x80038D58))
    {
        stage = r_u32(0x80039C84);
        mission = r_u32(0x80039C88);
        offset = (stage << 2) + (mission << 4);
        score = r_u32(0x80039CB8);
        /* fail fast if the wrapped index leaves the copied table */
        if (offset > 124) abort();
        if (score >= thresholds[offset >> 2])
        {
            rating = 1;
            bits = psx_float_bits(__floatsisf(r_s32(0x80038D54)));
            bits = __mulsf3PSX(bits, 0x34000000);
            widened = psx_double_bits(__extendsfdf2(psx_float_value(bits)));
            comparison = draft_missing_call(0x80020E68, (uint32)widened, (uint32)(widened >> 32), (uint32)0, (uint32)0x3FE80000);
            if ((sint32)comparison > 0) rating = 2;
        }
    }
    item = r_u32(screen + 0x20);
    while (item)
    {
        offset = 0;
        equal = 1;
        while (r_u8(item + offset))
        {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(item + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(0x8003BAC0 + offset)) & 255;
            if (left != right)
            {
                equal = 0;
                break;
            }
            ++offset;
        }
        if (r_u8(0x8003BAC0 + offset)) equal = 0;
        if (equal) break;
        item = r_u32(item + 0xB4);
    }
    image = 0;
    if (item && (sint32)(r_u32(item + 0x80) - 1) >= (sint32)rating)
    {
        image = r_u32(item + 0x78);
        while (image)
        {
            if (r_u32(image + 0xD8) == rating) break;
            image = r_u32(image + 0xD0);
        }
    }
    w_u32(item + 0x74, image);
    w_u16(0x8007C004, rating);
}
