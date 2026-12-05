#include "batch.h"

uint32 level2p_sub_8006E544(uint32 owner, uint32 render, uint32 work)
{
    uint32 width, height, ordering_table, coefficient, product, value, vertical;
    uint32 index, record, x, y, z, count, base, packet, frame, ticks, threshold;
    uint32 dx, dy, brightness, mode, vertex, add_x, add_y, tag, link, entry;
    sint32 depth;

    FUNCTION_MARKER(0x8006E544, "LEVEL2P.BIN");
    width = r_u16(owner + 0xB4C);
    coefficient = r_s16(render + 0x21E4);
    product = width * coefficient;
    ordering_table = r_u32(render + 0x2218);
    height = r_u16(owner + 0xB4E);
    w_u16(work + 0x5C, (sint32)product >> 12);
    coefficient = r_s16(render + 0x21E6);
    product = width * coefficient;
    vertical = height * 1536;
    vertical = ((uint64)vertical * 0x88888889 >> 41) & 0xFFFF;
    w_u16(work + 0x5E, (sint32)product >> 12);
    coefficient = r_s16(render + 0x21E8);
    product = width * coefficient;
    w_u16(work + 0x60, (sint32)product >> 12);
    coefficient = r_s16(render + 0x21EA);
    product = vertical * coefficient;
    value = r_u16(work + 0x5C);
    w_u16(work + 0x5C, value + ((sint32)product >> 12));
    coefficient = r_s16(render + 0x21EC);
    product = vertical * coefficient;
    value = r_u16(work + 0x5E);
    w_u16(work + 0x5E, value + ((sint32)product >> 12));
    coefficient = r_s16(render + 0x21EE);
    product = vertical * coefficient;
    w_u8(0x8009A068, 0);
    value = r_u16(work + 0x60);
    w_u16(work + 0x60, value + ((sint32)product >> 12));

    for (index = 0; index < 20; ++index)
    {
        record = owner + 0x3C + index * 0x38;
        if (!(r_u32(record) & 1)) continue;
        x = r_s16(record + 0x12);
        y = r_s16(record + 0x16);
        z = r_s16(record + 0x1A);
        count = r_u8(0x8009A068);
        w_u16(work + 0x3C, x);
        w_u16(work + 0x3E, y);
        w_u16(work + 0x40, z);
        value = r_u16(work + 0x5C);
        w_u8(0x8009A068, count + 1);
        base = r_u16(work + 0x5E);
        w_u16(work + 0x64, value + x);
        value = r_u16(work + 0x60);
        w_u16(work + 0x66, base + y);
        w_u16(work + 0x68, value + z);
        value = r_u32(work + 0x3C); xport_gte_write_data(0, value);
        value = r_u32(work + 0x40); xport_gte_write_data(1, value);
        value = r_u32(work + 0x64); xport_gte_write_data(2, value);
        value = r_u32(work + 0x68); xport_gte_write_data(3, value);
        value = r_u32(work + 0x64); xport_gte_write_data(4, value);
        value = r_u32(work + 0x68); xport_gte_write_data(5, value);
        xport_gte_execute(0x280030);
        value = r_u32(render + 0x2204);
        packet = owner + 0x508 + index * 0x50 + value * 40;
        if (r_u16(owner + 0x4DC) >= 2)
        {
            ticks = r_u16(record + 0x2E);
            if (ticks < 2 || r_u32(0x800968E8))
            {
                frame = r_u16(record + 0x2C);
                value = r_u16(owner + 0xB50);
                w_u16(0x800B5D00, value + (frame << 3));
                value = r_u8(0x800B5D00);
                w_u8(packet + 12, (value & 0x3F) << 2);
                value = r_u8(owner + 0xB52); w_u8(packet + 13, value);
                value = r_u8(0x800B5D00);
                w_u8(packet + 20, ((value & 0x3F) << 2) + 31);
                value = r_u8(owner + 0xB52); w_u8(packet + 21, value);
                value = r_u8(0x800B5D00);
                w_u8(packet + 28, (value & 0x3F) << 2);
                value = r_u8(owner + 0xB52); w_u8(packet + 29, value + 31);
                value = r_u8(0x800B5D00);
                w_u8(packet + 36, ((value & 0x3F) << 2) + 31);
                value = r_u8(owner + 0xB52); w_u8(packet + 37, value + 31);
                if (r_u32(0x800968E8)) goto projected;
            }
            ticks = r_u16(record + 0x2E) + 1;
            w_u16(record + 0x2E, ticks);
            threshold = r_u16(owner + 0x4DE);
            if ((ticks & 0xFFFF) >= threshold)
            {
                frame = r_u16(record + 0x2C);
                w_u16(record + 0x2E, 0);
                ++frame;
                w_u16(record + 0x2C, frame);
                threshold = r_u16(owner + 0x4DC);
                if ((frame & 0xFFFF) >= threshold) w_u16(record + 0x2C, 0);
            }
        }
projected:
        if ((sint32)xport_gte_read_control(31) < 0) continue;
        value = xport_gte_read_data(19); w_u32(work + 8, value);
        value = r_u32(work + 8) - 128; w_u32(work + 8, value);
        value = xport_gte_read_data(12); w_u32(work + 0x2C, value);
        value = xport_gte_read_data(13); w_u32(work + 0x30, value);
        value = xport_gte_read_data(14); w_u32(work + 0x34, value);
        depth = r_s32(work + 8);
        if (depth < 0 || (depth >> 4) >= 512) continue;
        dx = r_u16(work + 0x30);
        base = r_u16(work + 0x2C);
        dy = r_u16(work + 0x32);
        brightness = r_u32(record + 0x28) << 4;
        value = r_u16(work + 0x2E);
        dy -= value;
        w_u8(packet + 4, brightness);
        w_u8(packet + 5, brightness);
        w_u8(packet + 6, brightness);
        mode = r_u16(owner + 0xB5E);
        dx -= base;
        if (mode < 4)
        {
            for (vertex = 0; vertex < 4; ++vertex)
            {
                switch (mode)
                {
                case 0: add_x = vertex & 1; add_y = vertex >= 2; break;
                case 1: add_x = vertex < 2; add_y = vertex & 1; break;
                case 2: add_x = vertex >= 2; add_y = !(vertex & 1); break;
                default: add_x = !(vertex & 1); add_y = vertex < 2; break;
                }
                value = r_u16(work + 0x2C);
                w_u16(packet + 8 + vertex * 8, add_x ? value + dx : value - dx);
                value = r_u16(work + 0x2E);
                w_u16(packet + 10 + vertex * 8, add_y ? value + dy : value - dy);
            }
        }
        value = r_u32(work + 8);
        tag = r_u32(packet);
        entry = ordering_table + ((uint32)((sint32)value >> 4) << 2);
        link = r_u32(entry);
        w_u32(packet, (tag & 0xFF000000) | (link & 0xFFFFFF));
        value = r_u32(work + 8);
        entry = ordering_table + ((uint32)((sint32)value >> 4) << 2);
        link = r_u32(entry);
        w_u32(entry, (link & 0xFF000000) | (packet & 0xFFFFFF));
    }
    return r_u8(0x8009A068);
}
