#include "batch.h"

static void debug_wire_vertices(uint32 positions)
{
    uint32 first, second, third;
    first = positions + r_u16(0x1F8003EE) * 8;
    second = positions + r_u16(0x1F8003F0) * 8;
    third = positions + r_u16(0x1F8003F2) * 8;
    xport_gte_write_data(0, r_u32(first));
    xport_gte_write_data(1, r_u32(first + 4));
    xport_gte_write_data(2, r_u32(second));
    xport_gte_write_data(3, r_u32(second + 4));
    xport_gte_write_data(4, r_u32(third));
    xport_gte_write_data(5, r_u32(third + 4));
}

static uint32 debug_wire_outcode(sint32 x, sint32 y, sint32 width, sint32 height)
{
    uint32 code = x < 0 ? 1 : (x >= width ? 2 : 0);
    if (y < 0) code += 4;
    else if (y >= height) code += 8;
    return code;
}

uint32 level_sub_80089D68(uint32 packet, uint32 end, uint32 object, uint32 ordering_table, uint32 channel)
{
    uint32 group_count, group_cursor = 0x800AA1A0, group_index = 0;
    uint32 scene, camera, near_plane, positions, model, vertex_data, width, height;
    uint32 triangle, word, flag, next_positions, draw, depth, threshold, near_flags;
    uint32 z0, z1, z2, minimum, maximum, eligible, code0, code1, code2;
    uint32 counter, i0, i1, i2, sxy0, sxy1, sxy2, color0, color1, color2;
    uint32 mode, mask, target, found, bit, selected, quotient, remainder, color, slot, header, head;
    sint32 fog, halfword, remaining, x0, y0, x1, y1, x2, y2;
    FUNCTION_MARKER(0x80089D68, "LEVEL.BIN");
    group_count = r_u32(0x800AA19C);
    scene = r_u32(0x8009CC64);
    camera = r_u32(0x8009D650);
    near_plane = r_u32(0x800AA168);
    positions = r_u32(object + 0x2C);
    model = r_u32(object + 8);
    fog = r_s16(scene + 0xCC);
    vertex_data = r_u32(model + 0x18);
    w_u32(0x1F8003BC, ordering_table);
    width = r_u32(0x8009C828);
    height = r_u32(0x8009C82C);
    w_u32(0x1F8003C8, scene + 0xDC);
    w_u32(0x1F8003CC, 0x7FF98000);
    w_u32(0x1F8003F4, 0);
    w_u32(0x1F8003F8, 0);
    w_u32(0x1F8003FC, camera);
    w_u32(0x1F800398, width);
    w_u32(0x1F80039C, height);
    w_u32(0x1F80038C, near_plane);
    w_u32(0x1F8003C4, fog);
    while (group_index < group_count && packet < end) {
        triangle = r_u32(r_u32(group_cursor) + 0x18);
        word = resource_lwl_lwr(triangle);
        halfword = r_s16(triangle + 4);
        resource_swl_swr(0x1F8003EE, word);
        w_u16(0x1F8003F2, halfword);
        (void)xport_gte_read_control(31);
        debug_wire_vertices(positions);
        remaining = r_u32(r_u32(group_cursor) + 0xC);
        w_u32(0x1F8003F8, r_u32(0x1F8003F8) + (uint32)remaining);
        xport_gte_execute(0x280030);
        while (remaining > 0 && packet < end) {
            --remaining;
            word = resource_lwl_lwr(0x1F8003EE);
            halfword = r_s16(0x1F8003F2);
            resource_swl_swr(0x1F8003E8, word);
            w_u16(0x1F8003EC, halfword);
            if (remaining > 0) triangle += 16;
            next_positions = r_u32(object + 0x2C);
            flag = xport_gte_read_control(31);
            xport_gte_execute(0x1400006);
            word = resource_lwl_lwr(triangle);
            halfword = r_s16(triangle + 4);
            resource_swl_swr(0x1F8003EE, word);
            w_u16(0x1F8003F2, halfword);
            debug_wire_vertices(next_positions);
            draw = 0;
            if ((sint32)flag >= 0 || !(flag & r_u32(0x1F8003CC))) {
                if ((sint32)xport_gte_read_data(24) > 0) {
                    w_u32(0x1F8003A0, xport_gte_read_data(12));
                    w_u32(0x1F8003A4, xport_gte_read_data(13));
                    w_u32(0x1F8003A8, xport_gte_read_data(14));
                    z0 = xport_gte_read_data(17);
                    z1 = xport_gte_read_data(18);
                    z2 = xport_gte_read_data(19);
                    minimum = z0 < z1 ? z0 : z1;
                    if (z2 < minimum) minimum = z2;
                    maximum = z0 > z1 ? z0 : z1;
                    if (z2 > maximum) maximum = z2;
                    depth = (minimum + maximum * 3) >> 4;
                    threshold = r_u32(0x1F80038C);
                    w_u32(0x1F800380, z0);
                    w_u32(0x1F800384, z1);
                    threshold <<= 2;
                    w_u32(0x1F800388, z2);
                    near_flags = 0;
                    if ((sint32)z0 < (sint32)threshold) near_flags |= z0 < 200 ? 9 : 1;
                    if ((sint32)z1 < (sint32)threshold) near_flags |= z1 < 200 ? 0x12 : 2;
                    if ((sint32)z2 < (sint32)threshold) near_flags |= z2 < 200 ? 0x24 : 4;
                    eligible = 1;
                    if (depth < 16) {
                        z0 = xport_gte_read_data(17);
                        z1 = xport_gte_read_data(18);
                        z2 = xport_gte_read_data(19);
                        maximum = z0 > z1 ? z0 : z1;
                        if (z2 > maximum) maximum = z2;
                        eligible = maximum >= 10;
                    }
                    if (eligible && (depth >> 2) < 512) {
                        x0 = r_s16(0x1F8003A0);
                        y0 = r_s16(0x1F8003A2);
                        x1 = r_s16(0x1F8003A4);
                        w_u32(0x1F80037C, depth);
                        y1 = r_s16(0x1F8003A6);
                        x2 = r_s16(0x1F8003A8);
                        y2 = r_s16(0x1F8003AA);
                        width = r_u32(0x1F800398);
                        height = r_u32(0x1F80039C);
                        code0 = debug_wire_outcode(x0, y0, (sint32)width, (sint32)height);
                        code1 = debug_wire_outcode(x1, y1, (sint32)width, (sint32)height);
                        code2 = debug_wire_outcode(x2, y2, (sint32)width, (sint32)height);
                        if (!(code0 & code1 & code2)) draw = near_flags ? near_flags << 1 : 1;
                    }
                }
            }
            if (draw) {
                counter = r_u32(0x1F8003F4);
                i0 = r_u16(0x1F8003E8);
                i1 = r_u16(0x1F8003EA);
                sxy1 = r_u32(0x1F8003A4);
                sxy2 = r_u32(0x1F8003A8);
                w_u32(0x1F8003F4, counter + 1);
                i2 = r_u16(0x1F8003EC);
                color0 = r_u32(vertex_data + i0 * 4);
                color1 = r_u32(vertex_data + i1 * 4);
                color2 = r_u32(vertex_data + i2 * 4);
                sxy0 = r_u32(0x1F8003A0);
                w_u32(0x1F8003B0, color0);
                w_u32(0x1F8003B4, color1);
                w_u32(0x1F8003B8, color2);
                w_u32(packet + 8, sxy0);
                w_u32(packet + 32, sxy0);
                w_u32(packet + 16, sxy1);
                w_u32(packet + 24, sxy2);
                mode = r_u32(0x800AA174);
                if (mode == 1) {
                    w_u32(packet + 4, 0);
                    w_u32(packet + 12, 0);
                    w_u32(packet + 20, 0);
                    w_u32(packet + 28, 0);
                    if (channel == 0 || channel == 3) {
                        w_u8(packet + 4, 255); w_u8(packet + 12, 255);
                        w_u8(packet + 20, 255); w_u8(packet + 28, 255);
                    }
                    if (channel == 1 || channel == 3) {
                        w_u8(packet + 5, 255); w_u8(packet + 13, 255);
                        w_u8(packet + 21, 255); w_u8(packet + 29, 255);
                    }
                    if (channel == 2) {
                        w_u8(packet + 6, 255); w_u8(packet + 14, 255);
                        w_u8(packet + 22, 255); w_u8(packet + 30, 255);
                    }
                } else {
                    mask = r_u32(r_u32(group_cursor) + (mode == 2 ? 0x10 : 0x14));
                    if (!mask) color = 0xFFFFFF00;
                    else {
                        target = ((r_u32(0x8009A5DC) >> 5) & 31) + 1;
                        found = 0; bit = 0; selected = 0;
                        do {
                            if (mask & (1u << bit)) { ++found; selected = bit; }
                            bit = (bit + 1) & 31;
                        } while (found < target);
                        quotient = (selected + 1) / 6;
                        remainder = (selected + 1) % 6;
                        w_u8(packet + 4, selected);
                        w_u8(packet + 7, 0);
                        w_u8(packet + 6, quotient * 51);
                        w_u8(packet + 5, remainder * 51);
                        color = r_u32(packet + 4);
                        if (color != selected + remainder * 0x3300 + quotient * 0x330000)
                            printf_no_arguments_guest(0x8003D528, 17);
                    }
                    w_u32(packet + 4, color);
                    w_u32(packet + 12, color);
                    w_u32(packet + 20, color);
                    w_u32(packet + 28, color);
                }
                depth = r_u32(0x1F80037C);
                slot = r_u32(0x1F8003BC);
                slot += ((uint32)((sint32)depth >> 2)) << 2;
                header = r_u32(packet);
                head = r_u32(slot);
                w_u32(packet, (header & 0xFF000000) | head);
                w_u32(slot, packet & 0xFFFFFF);
                xport_gte_execute(0x280030);
                w_u8(packet + 3, 9);
                w_u8(packet + 7, 0x5C);
                w_u32(packet + 36, 0x55555555);
                w_u8(packet + 23, 0);
                w_u8(packet + 31, 0);
                packet += 40;
            } else {
                xport_gte_execute(0x280030);
            }
        }
        group_cursor += 4;
        ++group_index;
    }
    return packet;
}
