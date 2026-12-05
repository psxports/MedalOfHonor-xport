#include "batch.h"

void sub_800715D4(uint32 object)
{
    uint8 start_color[3] = {64, 64, 64};
    uint8 end_color[3] = {32, 32, 32};
    uint32 state, timer, player, first, second, scale, flags;
    uint32 counter, value, square, red, green, blue;
    sint32 dx, dy, dz, swap, distance, strength, radius;
    FUNCTION_MARKER(0x800715D4, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    timer = r_u32(state + 0x14);
    if (timer)
    {
        --timer;
        w_u32(state + 0x14, timer);
        if ((sint32)timer <= 0)
        {
            player = r_u32(0x8009D654);
            first = r_u32(object + 0x20C);
            second = r_u32(player + 0x20C);
            dx = (sint16)((second - first) >> 16);
            second = r_u32(player + 0x214);
            first = r_u32(object + 0x214);
            dz = (sint16)((second - first) >> 16);
            dy = 0;
            scale = level_sub_8005CBA8(0, object);
            level_particle_burst_native_colors(object + 0x20C, object + 0x364, scale, 5, 3, 2,
                start_color, end_color);
            w_u32(state + 0x14, 0);
            if (dx < 0) dx = -dx;
            if (dz < 0) dz = -dz;
            if (dy < 0) dy = -dy;
            if (dx < dy)
            {
                swap = dx;
                dx = dy;
                dy = swap;
            }
            if (dx < dz)
            {
                swap = dx;
                dx = dz;
                dz = swap;
            }
            distance = dx + ((dy + dz) >> 2);
            if (distance < 3000)
            {
                strength = (3000 - distance) >> 4;
                sub_80046C50(r_u32(0x8009D638), (uint32)strength, 10);
                sub_8004D8DC(0, 0, (uint32)strength, 10, 1);
            }
        }
    }
    if (r_s16(state + 0x12) <= 0)
    {
        flags = r_u32(object + 0x10);
        w_u16(object + 0x2E8, 0);
        w_u16(object + 0x36, 0);
        w_u32(object + 0x10, flags & 0xFFFFFFFD);
    }
    if (r_u32(state + 0xC) != 2)
    {
        sub_800712A0(object, state + 0xC);
        if (r_u32(state + 0xC) == 2)
            w_u32(state, 1);
    }
    if (r_u32(state + 0x38) == 2)
        w_u32(state + 4, 1);
    else
        sub_800712A0(object, state + 0x38);
    if (r_u32(state + 4) && r_u32(state))
        level_sub_8006B8F0(object);
    if (r_u32(0x8009D650) == object)
    {
        counter = r_u8(0x8009E278);
        if (counter < 8)
        {
            value = r_u16(0x800AA18C) + 175;
            radius = (sint16)value;
            square = (uint32)(radius * radius);
            red = r_u8(0x800AA188);
            w_u8(0x8009E278, counter + 1);
            w_u8(0x800AA188, red + 8);
            green = r_u8(0x800AA189);
            blue = r_u8(0x800AA18A);
            w_u16(0x800AA18C, value);
            w_u8(0x800AA189, green + 3);
            w_u8(0x800AA18A, blue + 1);
            w_u32(0x800AA190, square);
        }
        else
        {
            red = r_u8(0x800AA188);
            w_u8(0x800AA188, red - 4);
            green = r_u8(0x800AA189);
            blue = r_u8(0x800AA18A);
            w_u8(0x800AA189, green - 3);
            if (blue)
                w_u8(0x800AA18A, blue - 1);
            value = r_u16(0x800AA18C) - 75;
            radius = (sint16)value;
            square = (uint32)(radius * radius);
            w_u16(0x800AA18C, value);
            w_u32(0x800AA190, square);
            if (r_u32(state))
            {
                w_u32(0x8009D650, 0);
                w_u8(0x8009E278, 0);
            }
        }
    }
}
