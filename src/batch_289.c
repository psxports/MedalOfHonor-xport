#include "batch.h"

void sub_8006FBF0(uint32 object, uint32 render)
{
    uint32 state, buffer, orders, shift, packet, end, index, offset, record, kind, texture;
    uint32 texture_x[2], texture_y[2], mode[2], clut_x[2], clut_y[2], width[2], height[2];
    uint32 left[2], top[2], page[2], first, second, first_xy, first_z, second_xy, second_z;
    uint32 origin, endpoint, third_xy, fourth_xy, depth, link, slot;
    sint32 x, y, end_x, end_y, dx, dy;
    FUNCTION_MARKER(0x8006FBF0, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    buffer = r_u32(render + 0x221C);
    orders = r_u32(render + 0x2218);
    shift = r_u32(state + 8);
    packet = sub_80053BD4(buffer, &end);
    end -= 52;
    if (packet > end)
        return;
    bone_install_controls(render + 0x21E4);
    texture_x[0] = r_u16(state + 0x10);
    texture_y[0] = r_u16(state + 0x12);
    mode[0] = r_u16(state + 0x18);
    clut_x[0] = r_u16(state + 0xC);
    clut_y[0] = r_u16(state + 0xE);
    width[0] = r_u16(state + 0x14);
    height[0] = r_u16(state + 0x16);
    texture_x[1] = r_u16(state + 0x20);
    texture_y[1] = r_u16(state + 0x22);
    mode[1] = r_u16(state + 0x28);
    clut_x[1] = r_u16(state + 0x1C);
    clut_y[1] = r_u16(state + 0x1E);
    width[1] = r_u16(state + 0x24);
    height[1] = r_u16(state + 0x26);
    for (index = 0; index < 2; ++index)
    {
        left[index] = (texture_x[index] & 63) << 2;
        top[index] = texture_y[index] & 255;
        page[index] = (((mode[index] ? mode[index] - 1 : 1) & 3) << 5)
            | ((texture_y[index] & 0x100) >> 4) | ((texture_x[index] & 0x3C0) >> 6)
            | ((texture_y[index] & 0x200) << 2);
    }
    offset = 0;
    for (index = 0; (sint32)index < r_s32(state); ++index, offset += 36)
    {
        record = r_u32(state + 0x2C) + offset;
        first = r_u16(record + 6);
        kind = r_u32(record) & 3;
        second = r_u16(record + 10);
        first_xy = first | (second << 16);
        first_z = r_u16(record + 14);
        first = r_u16(record + 18);
        second = r_u16(record + 22);
        second_xy = first | (second << 16);
        second_z = r_u16(record + 26);
        /* high halves of VZ registers are not vector components */
        xport_gte_write_data(0, first_xy);
        xport_gte_write_data(1, first_z);
        xport_gte_write_data(2, first_xy);
        xport_gte_write_data(3, first_z);
        xport_gte_write_data(4, second_xy);
        xport_gte_write_data(5, second_z);
        xport_gte_execute(0x280030);
        w_u8(packet + 3, 12);
        w_u8(packet + 7, 0x3C);
        texture = kind == 1 ? 0 : 1;
        w_u8(packet + 12, left[texture]);
        w_u8(packet + 13, height[texture] + top[texture] - 1);
        w_u8(packet + 25, height[texture] + top[texture] - 1);
        w_u8(packet + 36, left[texture]);
        w_u8(packet + 37, top[texture]);
        w_u8(packet + 49, top[texture]);
        w_u8(packet + 24, width[texture] + left[texture] - 1);
        w_u8(packet + 48, width[texture] + left[texture] - 1);
        w_u16(packet + 26, page[texture]);
        if ((sint32)xport_gte_read_flag() < 0)
            continue;
        w_u32(0x1F8001BC, xport_gte_read_data(12));
        w_u32(0x1F8001C0, xport_gte_read_data(13));
        w_u32(0x1F8001C4, xport_gte_read_data(14));
        w_u32(0x1F800198, xport_gte_read_data(19));
        depth = r_u32(0x1F800198) - 128;
        w_u32(0x1F800198, depth);
        if ((sint32)depth < 0 || ((sint32)depth >> 4) >= 512)
            continue;
        origin = resource_lwl_lwr(0x1F8001BC);
        x = (sint16)origin;
        end_x = r_s16(0x1F8001C4);
        y = (sint16)(origin >> 16);
        end_y = r_s16(0x1F8001C6);
        dx = (x - end_x) >> (shift & 31);
        dy = (y - end_y) >> (shift & 31);
        w_u16(0x1F8001BC, (uint32)(uint16)origin + (uint32)dy);
        w_u16(0x1F8001BE, (origin >> 16) - (uint32)dx);
        w_u16(0x1F8001C0, (uint32)(uint16)origin - (uint32)dy);
        w_u16(0x1F8001C2, (origin >> 16) + (uint32)dx);
        endpoint = resource_lwl_lwr(0x1F8001C4);
        w_u16(0x1F8001C4, (uint32)(uint16)endpoint + (uint32)dy);
        w_u16(0x1F8001C6, (endpoint >> 16) - (uint32)dx);
        w_u16(0x1F8001C8, (uint32)(uint16)endpoint - (uint32)dy);
        first_xy = r_u32(0x1F8001BC);
        w_u16(0x1F8001CA, (endpoint >> 16) + (uint32)dx);
        second_xy = r_u32(0x1F8001C0);
        third_xy = r_u32(0x1F8001C4);
        fourth_xy = r_u32(0x1F8001C8);
        w_u32(packet + 8, first_xy);
        w_u32(packet + 20, second_xy);
        w_u32(packet + 32, third_xy);
        w_u32(packet + 44, fourth_xy);
        w_u8(packet + 4, r_u8(record + 28));
        w_u8(packet + 5, r_u8(record + 29));
        w_u8(packet + 6, r_u8(record + 30));
        w_u8(packet + 16, r_u8(record + 28));
        w_u8(packet + 17, r_u8(record + 29));
        w_u8(packet + 18, r_u8(record + 30));
        w_u8(packet + 28, r_u8(record + 32));
        w_u8(packet + 29, r_u8(record + 33));
        w_u8(packet + 30, r_u8(record + 34));
        w_u8(packet + 40, r_u8(record + 32));
        w_u8(packet + 41, r_u8(record + 33));
        w_u8(packet + 42, r_u8(record + 34));
        if (mode[texture])
            w_u8(packet + 7, r_u8(packet + 7) | 2);
        w_u16(packet + 14, (clut_y[texture] << 6) | ((clut_x[texture] >> 4) & 63));
        link = packet & 0xFFFFFF;
        depth = r_u32(0x1F800198);
        first = r_u32(packet);
        slot = orders + ((uint32)((sint32)depth >> 4) << 2);
        second = r_u32(slot);
        w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
        packet += 52;
        depth = r_u32(0x1F800198);
        slot = orders + ((uint32)((sint32)depth >> 4) << 2);
        first = r_u32(slot);
        w_u32(slot, (first & 0xFF000000) | link);
        if (end < packet)
            break;
    }
    sub_80053BF4(packet);
}
