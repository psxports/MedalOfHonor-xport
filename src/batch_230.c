#include "batch.h"

uint32 level2p_sub_8006C4B8(uint32 owner, uint32 group)
{
    uint32 record, index, value, first, second, vx, vy, vz, magnitude, damping, flags, kind, random, step;
    sint32 delay;
    FUNCTION_MARKER(0x8006C4B8, "LEVEL2P.BIN");

    record = r_u32(group + 0x28);
    w_u32(group, 2);
    for (index = 0; (sint32)index < r_s16(group + 4); ++index, record += 60)
    {
        delay = r_s16(record + 6); value = r_u16(record + 6);
        if (delay)
        {
            w_u16(record + 6, value - 1);
            w_u32(group, 1);
            continue;
        }
        value = r_u32(group + 0x14);
        if (value) { first = r_u32(record + 52); w_u32(record + 52, first + value); }
        value = r_u32(record + 36);
        vx = r_u32(record + 48); vy = r_u32(record + 52); vz = r_u32(record + 56);
        w_u32(record + 36, value + vx);
        first = r_u32(record + 40); second = r_u32(record + 44);
        w_u32(record + 44, second + vz); w_u32(record + 40, first + vy);
        damping = r_u32(group + 0x10);
        magnitude = (sint32)vz < 0 ? 0 - vz : vz;
        if ((sint32)damping < (sint32)magnitude)
            w_u32(record + 56, (sint32)vz > 0 ? vz - damping : vz + damping);
        else w_u32(record + 56, 0);
        vx = r_u32(record + 48); damping = r_u32(group + 0x10);
        magnitude = (sint32)vx < 0 ? 0 - vx : vx;
        if ((sint32)damping < (sint32)magnitude)
            w_u32(record + 48, (sint32)vx > 0 ? vx - damping : vx + damping);
        else w_u32(record + 48, 0);
        first = r_u16(record + 10); second = r_u16(record + 8); w_u16(record + 10, first + second);
        kind = r_u8(record);
        switch (kind)
        {
        case 3:
            value = r_u32(record + 32); first = r_u32(record + 16); second = r_u32(record + 24);
            value += first; w_u32(record + 32, value);
            if ((sint32)value >= (sint32)second) { w_u8(record, 4); value = r_u32(record + 24); w_u32(record + 32, value); }
            w_u32(group, 1);
            break;
        case 4:
            value = r_u8(record + 2) - 1; w_u8(record + 2, value);
            if (!(value & 0xFF))
            {
                w_u8(record, 5);
                flags = r_u16(record + 4);
                if (flags & 1)
                {
                    value = r_u16(record + 20); w_u16(record + 20, value - 1);
                    random = sub_8001552C();
                    step = (uint32)((sint32)(random * 20) >> 15) - 10;
                    value = r_u16(record + 12); w_u16(record + 12, value + step);
                    random = sub_8001552C();
                    step = (uint32)((sint32)(random * 20) >> 15) - 10;
                    value = r_u16(record + 14); w_u16(record + 14, value + step);
                }
            }
            w_u32(group, 1);
            break;
        case 5:
            value = r_u32(record + 32); first = r_u32(record + 28); value -= first;
            w_u32(record + 32, value);
            if ((sint32)value <= 0) { w_u8(record, 6); w_u32(record + 32, 0); }
            flags = r_u16(record + 4);
            if (flags & 1) { value = r_u32(record + 52); w_u32(record + 52, value - 0x8000); }
            w_u32(group, 1);
            break;
        default:
            break;
        }
        flags = r_u16(record + 4);
        if (!(flags & 1)) continue;
        kind = r_u8(record);
        if (kind == 6 || kind == 5) continue;
        random = sub_8001552C(); step = (uint32)((sint32)(random << 2) >> 15) + 12;
        value = r_u16(record + 12);
        if (value < 170) w_u16(record + 12, value + step);
        value = r_u16(record + 14);
        if (value < 170) w_u16(record + 14, value + step);
    }
    return 1;
}
