#include "batch.h"
#include "xport_trace.h"

void sub_80046304(uint32 owner, uint32 context)
{
    uint32 matrix, data, ordering, first, second, third, index, record, packet;
    uint32 x, y, z, screen, depth, factor, color, bucket, tag, head;
    sint32 numerator, divisor, quotient, size;
    FUNCTION_MARKER(0x80046304, "LEVEL.BIN");
    matrix = context + 0x21E4;
    data = r_u32(owner + 0x388);
    ordering = r_u32(context + 0x2218);
    data = r_u32(data);
    first = r_u32(matrix); second = r_u32(matrix + 4);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    first = r_u32(matrix + 8); second = r_u32(matrix + 12); third = r_u32(matrix + 16);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
    first = r_u32(matrix + 20); second = r_u32(matrix + 24);
    xport_gte_write_control(5, first);
    third = r_u32(matrix + 28);
    xport_gte_write_control(6, second); xport_gte_write_control(7, third);
    for (index = 0; index < 20; ++index)
    {
        record = data + 0x3C + index * 56;
        if (!(r_u32(record) & 1)) continue;
        x = r_u16(record + 0x12);
        first = r_u32(context + 0x221C);
        y = r_u16(record + 0x16); z = r_u16(record + 0x1A);
        packet = data + 0x508 + index * 80 + first * 40;
        xport_gte_write_data(0, x | (y << 16));
        /* vz0 discards the original vector padding halfword */
        xport_gte_write_data(1, z);
        xport_gte_execute(0x180001);
        w_u32(0x1F800190, xport_gte_read_control(31));
        if (r_s32(0x1F800190) < 0) continue;
        screen = xport_gte_read_data(14);
        w_u32(0x1F800198, xport_gte_read_data(19));
        depth = r_u32(0x1F800198);
        if ((sint32)depth < 0 || ((sint32)depth >> 4) >= 512) continue;
        numerator = depth << 2;
        divisor = r_s32(context + 8);
        if (!divisor)
        {
            draft_fail_fast("Original particle size division BREAK 0x1C00", 0x80046430);
            return;
        }
        if (divisor == -1 && numerator == (-2147483647 - 1))
        {
            draft_fail_fast("Original particle size division BREAK 0x1800", 0x80046448);
            return;
        }
        quotient = numerator / divisor;
        first = r_u32(record + 0x28);
        factor = (sint32)((64u - quotient) << 16) >> 5;
        size = (sint32)((10u - first) * factor) >> 16;
        x = screen & 0xFFFF; y = screen >> 16;
        w_u16(packet + 8, x - size); w_u16(packet + 10, y - size);
        w_u16(packet + 16, x + size); w_u16(packet + 18, y - size);
        w_u16(packet + 24, x - size); w_u16(packet + 26, y);
        w_u16(packet + 32, x + size); w_u16(packet + 34, y);
        color = (r_u32(record + 0x28) << 1) + 10;
        w_u8(packet + 4, color); w_u8(packet + 5, color); w_u8(packet + 6, color);
        first = r_u32(0x1F800198);
        tag = r_u32(packet);
        bucket = ordering + (uint32)((sint32)first >> 4) * 4;
        head = r_u32(bucket);
        w_u32(packet, (tag & 0xFF000000) | (head & 0xFFFFFF));
        bucket = ordering + (uint32)(r_s32(0x1F800198) >> 4) * 4;
        head = r_u32(bucket);
        w_u32(bucket, (head & 0xFF000000) | (packet & 0xFFFFFF));
    }
}
