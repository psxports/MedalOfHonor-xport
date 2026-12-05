#include "batch.h"

uint32 sub_800712A0(uint32 object, uint32 group)
{
    uint32 array, index, record, value, raw_delay, acceleration, vx, vy, vz;
    uint32 x, y, z, damping, magnitude, delta, limit, kind, random, step;
    sint32 delay;
    FUNCTION_MARKER(0x800712A0, "LEVEL.BIN");

    array = r_u32(group + 0x28);
    w_u32(group, 2);
    for (index = 0; (sint32)index < r_s16(group + 4); ++index)
    {
        record = array + index * 60;
        delay = r_s16(record + 6);
        raw_delay = r_u16(record + 6);
        if (delay)
        {
            w_u16(record + 6, raw_delay - 1);
            w_u32(group, 1);
            continue;
        }
        acceleration = r_u32(group + 0x14);
        if (acceleration)
            w_u32(record + 0x34, r_u32(record + 0x34) + acceleration);
        x = r_u32(record + 0x24);
        vx = r_u32(record + 0x30);
        vy = r_u32(record + 0x34);
        vz = r_u32(record + 0x38);
        w_u32(record + 0x24, x + vx);
        y = r_u32(record + 0x28);
        z = r_u32(record + 0x2C);
        w_u32(record + 0x2C, z + vz);
        w_u32(record + 0x28, y + vy);
        damping = r_u32(group + 0x10);
        magnitude = (sint32)vz < 0 ? 0 - vz : vz;
        if ((sint32)damping < (sint32)magnitude)
            w_u32(record + 0x38, (sint32)vz > 0 ? vz - damping : vz + damping);
        else
            w_u32(record + 0x38, 0);
        vx = r_u32(record + 0x30);
        damping = r_u32(group + 0x10);
        magnitude = (sint32)vx < 0 ? 0 - vx : vx;
        if ((sint32)damping < (sint32)magnitude)
            w_u32(record + 0x30, (sint32)vx > 0 ? vx - damping : vx + damping);
        else
            w_u32(record + 0x30, 0);
        value = r_u16(record + 10);
        delta = r_u16(record + 8);
        w_u16(record + 10, value + delta);
        kind = r_u8(record);
        switch (kind)
        {
        case 3:
            value = r_u32(record + 0x20);
            delta = r_u32(record + 0x10);
            limit = r_u32(record + 0x18);
            value += delta;
            w_u32(record + 0x20, value);
            if ((sint32)value >= (sint32)limit)
            {
                w_u8(record, 4);
                w_u32(record + 0x20, r_u32(record + 0x18));
            }
            w_u32(group, 1);
            break;
        case 4:
            value = (r_u8(record + 2) - 1) & 255;
            w_u8(record + 2, value);
            if (!value)
            {
                w_u8(record, 5);
                if (r_u16(record + 4) & 1)
                {
                    w_u16(group + 6, r_u16(group + 6) - 1);
                    random = sub_8001552C();
                    delta = (uint32)((sint32)(random * 20) >> 15) - 10;
                    w_u16(record + 12, r_u16(record + 12) + delta);
                    random = sub_8001552C();
                    delta = (uint32)((sint32)(random * 20) >> 15) - 10;
                    w_u16(record + 14, r_u16(record + 14) + delta);
                }
            }
            w_u32(group, 1);
            break;
        case 5:
            value = r_u32(record + 0x20);
            delta = r_u32(record + 0x1C);
            value -= delta;
            w_u32(record + 0x20, value);
            if ((sint32)value <= 0)
            {
                w_u8(record, 6);
                w_u32(record + 0x20, 0);
            }
            if (r_u16(record + 4) & 1)
                w_u32(record + 0x34, r_u32(record + 0x34) - 0x8000);
            w_u32(group, 1);
            break;
        }
        if (r_u16(record + 4) & 1)
        {
            kind = r_u8(record);
            if (kind != 6 && kind != 5)
            {
                random = sub_8001552C();
                step = (uint32)((sint32)(random << 2) >> 15) + 12;
                value = r_u16(record + 12);
                if (value < 170)
                    w_u16(record + 12, value + step);
                value = r_u16(record + 14);
                if (value < 170)
                    w_u16(record + 14, value + step);
            }
        }
    }
    return 1;
}
