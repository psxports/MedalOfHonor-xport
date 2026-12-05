#include "batch.h"

static void trail_packet_fields(uint32 packet)
{
    w_u8(packet + 3u, 9u);
    w_u8(packet + 7u, 0x2Cu);
    w_u8(packet + 4u, 0x40u);
    w_u16(packet + 14u, 0x3EFEu);
    w_u8(packet + 5u, 0u);
    w_u8(packet + 6u, 0u);
    w_u8(packet + 12u, 128u);
    w_u8(packet + 13u, 0u);
    w_u8(packet + 20u, 159u);
    w_u8(packet + 21u, 0u);
    w_u8(packet + 28u, 128u);
    w_u8(packet + 29u, 31u);
    w_u8(packet + 36u, 159u);
    w_u8(packet + 37u, 31u);
    w_u16(packet + 22u, 15u);
}

/* original: LEVEL.BIN 0x800729c0, 331 words */
void sub_800729C0(uint32 effects, uint32 view)
{
    uint32 packet, end, orders, record, flags, index, matrix, first, second;
    uint32 xy, z, depth, a, b, c, d, slot, tag, head, link, left, right;
    uint32 endpoint_x, endpoint_y, endpoint_z, dx, dy;
    sint32 direction_x, direction_y, direction_z, x, y, x_other, y_other;

    FUNCTION_MARKER(0x800729C0u, "LEVEL.BIN");
    packet = sub_80053BD4(r_u32(view + 0x221Cu), &end);
    end -= 40u;
    orders = r_u32(view + 0x2218u);
    if (end < packet + 600u) return;

    matrix = view + 0x21E4u;
    first = r_u32(matrix);
    second = r_u32(matrix + 4u);
    xport_gte_write_control(0u, first);
    xport_gte_write_control(1u, second);
    first = r_u32(matrix + 8u);
    second = r_u32(matrix + 12u);
    a = r_u32(matrix + 16u);
    xport_gte_write_control(2u, first);
    xport_gte_write_control(3u, second);
    xport_gte_write_control(4u, a);
    first = r_u32(matrix + 20u);
    second = r_u32(matrix + 24u);
    xport_gte_write_control(5u, first);
    a = r_u32(matrix + 28u);
    xport_gte_write_control(6u, second);
    xport_gte_write_control(7u, a);

    for (index = 0u; index < 15u; ++index) {
        record = effects + index * 116u;
        flags = r_u32(record);
        if (!(flags & 1u)) continue;
        if (flags & 8u) {
            xport_gte_write_data(0u, r_u32(record + 0x50u));
            xport_gte_write_data(1u, r_u32(record + 0x54u));
            xport_gte_write_data(2u, r_u32(record + 0x58u));
            xport_gte_write_data(3u, r_u32(record + 0x5Cu));
            xport_gte_write_data(4u, r_u32(record + 0x60u));
            xport_gte_write_data(5u, r_u32(record + 0x64u));
            xport_gte_execute(0x280030u);
            if ((sint32)xport_gte_read_control(31u) < 0) continue;
            w_u32(0x1F8001BCu, xport_gte_read_data(12u));
            w_u32(0x1F8001C0u, xport_gte_read_data(13u));
            w_u32(0x1F8001C4u, xport_gte_read_data(14u));
            w_u32(0x1F800198u, xport_gte_read_data(19u));
            depth = r_u32(0x1F800198u) - 128u;
            w_u32(0x1F800198u, depth);
            if ((sint32)depth < 0 || ((sint32)depth >> 4) >= 512) continue;
            xport_gte_write_data(0u, r_u32(record + 0x68u));
            xport_gte_write_data(1u, r_u32(record + 0x6Cu));
            xport_gte_execute(0x180001u);
            a = r_u32(0x1F8001BCu);
            b = r_u32(0x1F8001C0u);
            c = r_u32(0x1F8001C4u);
            w_u32(packet + 8u, a);
            w_u32(packet + 16u, b);
            w_u32(packet + 24u, c);
            w_u32(packet + 32u, xport_gte_read_data(14u));
            trail_packet_fields(packet);
        } else {
            if (!(flags & 4u)) continue;
            direction_x = r_s16(record + 0x42u);
            direction_y = r_s16(record + 0x46u);
            direction_z = r_s16(record + 0x4Au);
            first = r_u32(record + 0x34u);
            second = r_u32(record + 0x40u);
            endpoint_x = (uint16)((sint32)(second + ((first - second) << 1)) >> 16);
            first = r_u32(record + 0x38u);
            second = r_u32(record + 0x44u);
            endpoint_y = (uint16)((sint32)(second + ((first - second) << 1)) >> 16);
            first = r_u32(record + 0x3Cu);
            second = r_u32(record + 0x48u);
            endpoint_z = (uint16)((sint32)(second + ((first - second) << 1)) >> 16);
            xy = endpoint_x | (endpoint_y << 16);
            z = endpoint_z;
            xport_gte_write_data(0u, xy);
            xport_gte_write_data(1u, z);
            xport_gte_write_data(2u, xy);
            xport_gte_write_data(3u, z);
            xport_gte_write_data(4u, (uint16)direction_x | ((uint32)(uint16)direction_y << 16));
            xport_gte_write_data(5u, (uint16)direction_z);
            xport_gte_execute(0x280030u);
            w_u8(record + 0x70u, 12u);
            w_u8(record + 0x71u, 12u);
            flags = xport_gte_read_control(31u);
            trail_packet_fields(packet);
            if ((sint32)flags < 0) continue;
            w_u32(0x1F8001BCu, xport_gte_read_data(12u));
            w_u32(0x1F8001C0u, xport_gte_read_data(13u));
            w_u32(0x1F8001C4u, xport_gte_read_data(14u));
            w_u32(0x1F800198u, xport_gte_read_data(19u));
            depth = r_u32(0x1F800198u) - 800u;
            w_u32(0x1F800198u, depth);
            if ((sint32)depth < 0 || ((sint32)depth >> 4) >= 512) continue;
            x = r_u16(0x1F8001BCu);
            (void)resource_lwl_lwr(0x1F8001BCu);
            x_other = r_s16(0x1F8001C4u);
            y = r_u16(0x1F8001BEu);
            x = (sint16)x - x_other;
            y_other = r_s16(0x1F8001C6u);
            y = (sint16)y - y_other;
            if (x <= 0) {
                left = resource_lwl_lwr(0x1F8001BCu);
                right = resource_lwl_lwr(0x1F8001C4u);
            } else {
                left = resource_lwl_lwr(0x1F8001C4u);
                right = resource_lwl_lwr(0x1F8001BCu);
            }
            dx = x < 0 ? (uint32)-x : (uint32)x;
            dy = y < 0 ? (uint32)-y : (uint32)y;
            if (dx >= 6u) dx >>= 1;
            w_u16(0x1F8001BCu, (uint16)left - dx);
            w_u16(0x1F8001BEu, (left >> 16) - dy);
            w_u16(0x1F8001C0u, (uint16)right + dx);
            w_u16(0x1F8001C2u, (right >> 16) - dy);
            w_u16(0x1F8001C4u, (uint16)left - dx);
            w_u16(0x1F8001C6u, (left >> 16) + dy);
            w_u16(0x1F8001C8u, (uint16)right + dx);
            a = r_u32(0x1F8001BCu);
            w_u16(0x1F8001CAu, (right >> 16) + dy);
            b = r_u32(0x1F8001C0u);
            c = r_u32(0x1F8001C4u);
            d = r_u32(0x1F8001C8u);
            w_u32(packet + 8u, a);
            w_u32(packet + 16u, b);
            w_u32(packet + 24u, c);
            w_u32(packet + 32u, d);
        }
        depth = r_u32(0x1F800198u);
        tag = r_u32(packet);
        slot = orders + ((uint32)((sint32)depth >> 4) << 2);
        head = r_u32(slot);
        w_u32(packet, (tag & 0xFF000000u) | (head & 0xFFFFFFu));
        depth = r_u32(0x1F800198u);
        link = packet & 0xFFFFFFu;
        slot = orders + ((uint32)((sint32)depth >> 4) << 2);
        head = r_u32(slot);
        packet += 40u;
        w_u32(slot, (head & 0xFF000000u) | link);
    }
    sub_80053BF4(packet);
}
