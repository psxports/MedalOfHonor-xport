#include "batch.h"

uint32 sub_800741AC(uint32 effect, uint32 view, uint32 scratch)
{
    uint32 width, height, orders, vertical, value, index, record, offset, packet;
    uint32 count, first, second, depth, dx, dy, flags, order;
    sint32 matrix, x, y, z;
    FUNCTION_MARKER(0x800741AC, "LEVEL.BIN");
    width = r_u16(effect + 0xB4C);
    matrix = r_s16(view + 0x21E4);
    orders = r_u32(view + 0x2218);
    height = r_u16(effect + 0xB4E);
    w_u16(scratch + 0x5C, (uint32)(((sint32)width * matrix) >> 12));
    matrix = r_s16(view + 0x21E6);
    w_u16(scratch + 0x5E, (uint32)(((sint32)width * matrix) >> 12));
    matrix = r_s16(view + 0x21E8);
    vertical = (uint32)(((uint64)(height * 0x600) * 0x88888889u) >> 41) & 0xFFFF;
    w_u16(scratch + 0x60, (uint32)(((sint32)width * matrix) >> 12));
    matrix = r_s16(view + 0x21EA);
    value = r_u16(scratch + 0x5C);
    w_u16(scratch + 0x5C, value + (uint32)(((sint32)vertical * matrix) >> 12));
    matrix = r_s16(view + 0x21EC);
    value = r_u16(scratch + 0x5E);
    w_u16(scratch + 0x5E, value + (uint32)(((sint32)vertical * matrix) >> 12));
    matrix = r_s16(view + 0x21EE);
    w_u8(0x8009E279, 0);
    value = r_u16(scratch + 0x60);
    w_u16(scratch + 0x60, value + (uint32)(((sint32)vertical * matrix) >> 12));
    offset = 0x508;
    for (index = 0; index < 20; ++index, offset += 0x50)
    {
        record = effect + 0x3C + index * 0x38;
        if (!(r_u32(record) & 1))
            continue;
        x = r_s16(record + 0x12);
        y = r_s16(record + 0x16);
        z = r_s16(record + 0x1A);
        count = r_u8(0x8009E279);
        w_u16(scratch + 0x3C, (uint32)x);
        w_u16(scratch + 0x3E, (uint32)y);
        w_u16(scratch + 0x40, (uint32)z);
        first = r_u16(scratch + 0x5C);
        w_u8(0x8009E279, count + 1);
        second = r_u16(scratch + 0x5E);
        w_u16(scratch + 0x64, first + (uint32)x);
        first = r_u16(scratch + 0x60);
        w_u16(scratch + 0x66, second + (uint32)y);
        w_u16(scratch + 0x68, first + (uint32)z);
        xport_gte_write_data(0, r_u32(scratch + 0x3C));
        xport_gte_write_data(1, r_u32(scratch + 0x40));
        xport_gte_write_data(2, r_u32(scratch + 0x64));
        xport_gte_write_data(3, r_u32(scratch + 0x68));
        xport_gte_write_data(4, r_u32(scratch + 0x64));
        xport_gte_write_data(5, r_u32(scratch + 0x68));
        xport_gte_execute(0x280030);
        packet = effect + offset + r_u32(view + 0x2204) * 40;
        if (r_u16(effect + 0x4DC) > 1)
        {
            if (r_u16(record + 0x2E) < 2 || r_u32(0x8009A5E0))
            {
                first = r_u16(record + 0x2C);
                second = r_u16(effect + 0xB50);
                w_u16(0x800B7468, second + (first << 3));
                w_u8(packet + 0xC, (r_u8(0x800B7468) & 63) << 2);
                w_u8(packet + 0xD, r_u8(effect + 0xB52));
                w_u8(packet + 0x14, ((r_u8(0x800B7468) & 63) << 2) + 31);
                w_u8(packet + 0x15, r_u8(effect + 0xB52));
                w_u8(packet + 0x1C, (r_u8(0x800B7468) & 63) << 2);
                w_u8(packet + 0x1D, r_u8(effect + 0xB52) + 31);
                w_u8(packet + 0x24, ((r_u8(0x800B7468) & 63) << 2) + 31);
                w_u8(packet + 0x25, r_u8(effect + 0xB52) + 31);
                if (r_u32(0x8009A5E0))
                    goto animation_done;
            }
            value = r_u16(record + 0x2E) + 1;
            w_u16(record + 0x2E, value);
            if ((value & 0xFFFF) >= r_u16(effect + 0x4DE))
            {
                value = r_u16(record + 0x2C);
                w_u16(record + 0x2E, 0);
                ++value;
                w_u16(record + 0x2C, value);
                if ((value & 0xFFFF) >= r_u16(effect + 0x4DC))
                    w_u16(record + 0x2C, 0);
            }
        }
animation_done:
        if ((sint32)xport_gte_read_flag() < 0)
            continue;
        w_u32(scratch + 8, xport_gte_read_data(19));
        w_u32(scratch + 8, r_u32(scratch + 8) - 128);
        w_u32(scratch + 0x2C, xport_gte_read_data(12));
        w_u32(scratch + 0x30, xport_gte_read_data(13));
        w_u32(scratch + 0x34, xport_gte_read_data(14));
        depth = r_u32(scratch + 8);
        if ((sint32)depth < 0 || ((sint32)depth >> 4) >= 512)
            continue;
        dx = r_u16(scratch + 0x30);
        first = r_u16(scratch + 0x2C);
        dy = r_u16(scratch + 0x32);
        value = r_u32(record + 0x28);
        second = r_u16(scratch + 0x2E);
        dy -= second;
        w_u8(packet + 4, value << 4);
        w_u8(packet + 5, value << 4);
        w_u8(packet + 6, value << 4);
        flags = r_u16(effect + 0xB5E);
        dx -= first;
        switch (flags)
        {
        case 0:
            w_u16(packet + 8, r_u16(scratch + 0x2C) - dx);
            w_u16(packet + 10, r_u16(scratch + 0x2E) - dy);
            w_u16(packet + 16, r_u16(scratch + 0x2C) + dx);
            w_u16(packet + 18, r_u16(scratch + 0x2E) - dy);
            w_u16(packet + 24, r_u16(scratch + 0x2C) - dx);
            w_u16(packet + 26, r_u16(scratch + 0x2E) + dy);
            w_u16(packet + 32, r_u16(scratch + 0x2C) + dx);
            w_u16(packet + 34, r_u16(scratch + 0x2E) + dy);
            break;
        case 1:
            w_u16(packet + 8, r_u16(scratch + 0x2C) + dx);
            w_u16(packet + 10, r_u16(scratch + 0x2E) - dy);
            w_u16(packet + 16, r_u16(scratch + 0x2C) + dx);
            w_u16(packet + 18, r_u16(scratch + 0x2E) + dy);
            w_u16(packet + 24, r_u16(scratch + 0x2C) - dx);
            w_u16(packet + 26, r_u16(scratch + 0x2E) - dy);
            w_u16(packet + 32, r_u16(scratch + 0x2C) - dx);
            w_u16(packet + 34, r_u16(scratch + 0x2E) + dy);
            break;
        case 2:
            w_u16(packet + 8, r_u16(scratch + 0x2C) - dx);
            w_u16(packet + 10, r_u16(scratch + 0x2E) + dy);
            w_u16(packet + 16, r_u16(scratch + 0x2C) - dx);
            w_u16(packet + 18, r_u16(scratch + 0x2E) - dy);
            w_u16(packet + 24, r_u16(scratch + 0x2C) + dx);
            w_u16(packet + 26, r_u16(scratch + 0x2E) + dy);
            w_u16(packet + 32, r_u16(scratch + 0x2C) + dx);
            w_u16(packet + 34, r_u16(scratch + 0x2E) - dy);
            break;
        case 3:
            w_u16(packet + 8, r_u16(scratch + 0x2C) + dx);
            w_u16(packet + 10, r_u16(scratch + 0x2E) + dy);
            w_u16(packet + 16, r_u16(scratch + 0x2C) - dx);
            w_u16(packet + 18, r_u16(scratch + 0x2E) + dy);
            w_u16(packet + 24, r_u16(scratch + 0x2C) + dx);
            w_u16(packet + 26, r_u16(scratch + 0x2E) - dy);
            w_u16(packet + 32, r_u16(scratch + 0x2C) - dx);
            w_u16(packet + 34, r_u16(scratch + 0x2E) - dy);
            break;
        }
        depth = r_u32(scratch + 8);
        first = r_u32(packet);
        order = orders + ((uint32)((sint32)depth >> 4) << 2);
        second = r_u32(order);
        w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
        depth = r_u32(scratch + 8);
        order = orders + ((uint32)((sint32)depth >> 4) << 2);
        first = r_u32(order);
        w_u32(order, (first & 0xFF000000) | (packet & 0xFFFFFF));
    }
    return r_u8(0x8009E279);
}

void sub_800747CC(uint32 object, uint32 view)
{
    uint32 effect, x, y, z, matrix, first, second, third;
    FUNCTION_MARKER(0x800747CC, "LEVEL.BIN");
    effect = r_u32(object + 0x388);
    x = r_u16(object + 0x20E);
    y = r_u16(object + 0x212);
    z = r_u16(object + 0x216);
    w_u16(0x1F8001CC, x);
    w_u16(0x1F8001CE, y);
    w_u16(0x1F8001D0, z);
    matrix = view + 0x21E4;
    first = r_u32(matrix);
    second = r_u32(matrix + 4);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    first = r_u32(matrix + 8);
    second = r_u32(matrix + 12);
    third = r_u32(matrix + 16);
    xport_gte_write_control(2, first);
    xport_gte_write_control(3, second);
    xport_gte_write_control(4, third);
    first = r_u32(matrix + 20);
    second = r_u32(matrix + 24);
    xport_gte_write_control(5, first);
    third = r_u32(matrix + 28);
    xport_gte_write_control(6, second);
    xport_gte_write_control(7, third);
    sub_800741AC(effect, view, 0x1F800190);
}
