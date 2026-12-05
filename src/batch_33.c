#include "batch.h"

void sub_8004EBC0(uint32 index, uint32 x, uint32 y)
{
    uint32 base, buffer, packet, count, item, expanded, delta_x, delta_y, value;
    FUNCTION_MARKER(0x8004EBC0, "LEVEL.BIN");
    base = 0x80096E60 + index * 0x1EC;
    for (buffer = 0; buffer < 2; ++buffer)
    {
        packet = base + buffer * 0x18;
        delta_x = x - (uint32)r_s16(packet + 8);
        delta_y = y - (uint32)r_s16(packet + 10);
        expanded = r_u8(base + 0x1E2) != 0;
        count = r_u16(base + 0x1E0) * (expanded ? 5 : 1);
        item = 0;
        if (!count) continue;
        do
        {
            packet = base + buffer * 0x18 + item * 0x30;
            value = r_u16(packet + 8); w_u16(packet + 8, value + delta_x);
            value = r_u16(packet + 10); w_u16(packet + 10, value + delta_y);
            value = r_u16(packet + 12); w_u16(packet + 12, value + delta_x);
            value = r_u16(packet + 14); w_u16(packet + 14, value + delta_y);
            value = r_u16(packet + 16); w_u16(packet + 16, value + delta_x);
            value = r_u16(packet + 18); w_u16(packet + 18, value + delta_y);
            value = r_u16(packet + 20); w_u16(packet + 20, value + delta_x);
            value = r_u16(packet + 22); w_u16(packet + 22, value + delta_y);
            count = r_u16(base + 0x1E0) * (expanded ? 5 : 1); ++item;
        } while ((sint32)item < (sint32)count);
    }
}

void sub_8004EE0C(uint32 index, uint32 width, uint32 height)
{
    uint32 base, border, buffer, item, count, packet, origin, value, stage;
    uint32 x, y, right, bottom, left_outer, top_outer, right_outer, bottom_outer;
    FUNCTION_MARKER(0x8004EE0C, "LEVEL.BIN");
    base = 0x80096E60 + index * 0x1EC; border = r_u8(base + 0x1E2);
    if (!border)
    {
        for (buffer = 0; buffer < 2; ++buffer)
        {
            origin = base + buffer * 0x18; item = 0; count = r_u16(base + 0x1E0);
            if (!count) continue;
            do
            {
                packet = origin + item * 0x30;
                value = r_u16(origin + 8); w_u16(packet + 8, value);
                value = r_u16(origin + 10); w_u16(packet + 10, value);
                value = r_u16(origin + 8); w_u16(packet + 12, value + width);
                value = r_u16(origin + 10); w_u16(packet + 14, value);
                value = r_u16(origin + 8); w_u16(packet + 16, value);
                value = r_u16(origin + 10); w_u16(packet + 18, value + height);
                value = r_u16(origin + 8); w_u16(packet + 20, value + width);
                value = r_u16(origin + 10); w_u16(packet + 22, value + height);
                count = r_u16(base + 0x1E0); ++item;
            } while ((sint32)item < (sint32)count);
        }
        return;
    }
    x = (uint32)r_s16(base + 8); y = (uint32)r_s16(base + 10);
    left_outer = x - border * 2; top_outer = y - border;
    right = x + width; right_outer = right + border * 2;
    bottom = y + height; bottom_outer = bottom + border;
    for (buffer = 0; buffer < 2; ++buffer)
    {
        item = 0; count = r_u16(base + 0x1E0);
        for (stage = 0; stage < 5; ++stage)
        {
            /* reload before the second group only after a nonempty first group */
            if (stage >= 2 || (stage == 1 && item != 0)) count = r_u16(base + 0x1E0);
            if ((sint32)item >= (sint32)(count * (stage + 1))) continue;
            do
            {
                packet = base + buffer * 0x18 + item * 0x30;
                if (stage == 0)
                {
                    w_u16(packet + 8, x); w_u16(packet + 10, y); w_u16(packet + 12, right); w_u16(packet + 14, y);
                    w_u16(packet + 16, x); w_u16(packet + 18, bottom); w_u16(packet + 20, right); w_u16(packet + 22, bottom);
                }
                else if (stage == 1)
                {
                    w_u16(packet + 8, left_outer); w_u16(packet + 10, top_outer); w_u16(packet + 12, right_outer); w_u16(packet + 14, top_outer);
                    w_u16(packet + 16, x); w_u16(packet + 18, y); w_u16(packet + 20, right); w_u16(packet + 22, y);
                }
                else if (stage == 2)
                {
                    w_u16(packet + 8, left_outer); w_u16(packet + 10, top_outer); w_u16(packet + 12, x); w_u16(packet + 14, y);
                    w_u16(packet + 16, left_outer); w_u16(packet + 18, bottom_outer); w_u16(packet + 20, x); w_u16(packet + 22, bottom);
                }
                else if (stage == 3)
                {
                    w_u16(packet + 8, right); w_u16(packet + 10, y); w_u16(packet + 12, right_outer); w_u16(packet + 14, top_outer);
                    w_u16(packet + 16, right); w_u16(packet + 18, bottom); w_u16(packet + 20, right_outer); w_u16(packet + 22, bottom_outer);
                }
                else
                {
                    w_u16(packet + 8, x); w_u16(packet + 10, bottom); w_u16(packet + 12, right); w_u16(packet + 14, bottom);
                    w_u16(packet + 16, left_outer); w_u16(packet + 18, bottom_outer); w_u16(packet + 20, right_outer); w_u16(packet + 22, bottom_outer);
                }
                count = r_u16(base + 0x1E0); ++item;
            } while ((sint32)item < (sint32)(count * (stage + 1)));
        }
    }
}

void sub_8004F21C(uint32 index, uint32 red, uint32 green, uint32 blue)
{
    uint32 base, border, count, item = 0, buffer, stage, packet, r, g, b;
    FUNCTION_MARKER(0x8004F21C, "LEVEL.BIN");
    base = 0x80096E60 + index * 0x1EC; border = r_u8(base + 0x1E2);
    w_u8(base + 0x1E5, red); w_u8(base + 0x1E6, green); w_u8(base + 0x1E7, blue);
    count = r_u16(base + 0x1E0);
    if (count)
    {
        do
        {
            for (buffer = 0; buffer < 2; ++buffer)
            {
                packet = base + item * 0x30 + buffer * 0x18;
                w_u8(packet + 4, red); w_u8(packet + 5, green); w_u8(packet + 6, blue);
            }
            count = r_u16(base + 0x1E0); ++item;
        } while ((sint32)item < (sint32)count);
    }
    if (!border) return;
    for (stage = 0; stage < 2; ++stage)
    {
        r = (uint32)((sint32)red >> 1); g = (uint32)((sint32)green >> 1); b = (uint32)((sint32)blue >> 1);
        if (!stage) { r += red; g += green; b += blue; }
        count = r_u16(base + 0x1E0) * (stage ? 5 : 3);
        if ((sint32)item >= (sint32)count) continue;
        do
        {
            for (buffer = 0; buffer < 2; ++buffer)
            {
                packet = base + item * 0x30 + buffer * 0x18;
                w_u8(packet + 4, r); w_u8(packet + 5, g); w_u8(packet + 6, b);
            }
            count = r_u16(base + 0x1E0) * (stage ? 5 : 3); ++item;
        } while ((sint32)item < (sint32)count);
    }
}

