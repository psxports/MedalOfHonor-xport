#include "batch.h"

void level2p_sub_8006A9D4(uint32 owner, uint32 render)
{
    uint32 state, kind, table, packet, limit, texture_x, texture_y, mode, width, height, clut_x, clut_y;
    uint32 u, v, end_v, page, index, record, first_xy, first_z, second_xy, second_z;
    uint32 value, depth, center, first_screen, second_screen, end_screen, axis, link, slot, tag;
    sint32 dx, dy, end_x, end_y;
    FUNCTION_MARKER(0x8006A9D4, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    kind = r_u32(render + 0x221C);
    table = r_u32(render + 0x2218);
    packet = sub_8005365C(kind, &limit);
    limit -= 40;
    if (limit < packet) return;
    texture_x = r_u16(state + 6);
    texture_y = r_u16(state + 8);
    mode = r_u16(state + 14);
    width = r_u16(state + 2);
    height = r_u16(state + 4);
    clut_x = r_u16(state + 10);
    clut_y = r_u16(state + 12);
    u = (texture_x & 0x3F) << 2;
    v = texture_y & 0xFF;
    end_v = v + height - 1;
    page = (((mode ? mode - 1 : 1) & 3) << 5) | ((texture_y & 0x100) >> 4)
        | ((texture_x & 0x3C0) >> 6) | ((texture_y & 0x200) << 2);
    bone_install_controls(render + 0x21E4);
    for (index = 0; index < r_u8(state); ++index)
    {
        record = state + 16 + index * 36;
        first_xy = r_u16(record + 6);
        value = r_u16(record + 10); first_xy |= value << 16;
        first_z = r_u16(record + 14);
        second_xy = r_u16(record + 18);
        value = r_u16(record + 22); second_xy |= value << 16;
        second_z = r_u16(record + 26);
        xport_gte_write_data(0, first_xy); xport_gte_write_data(1, first_z);
        xport_gte_write_data(2, first_xy); xport_gte_write_data(3, first_z);
        xport_gte_write_data(4, second_xy); xport_gte_write_data(5, second_z);
        xport_gte_execute(0x280030);
        w_u8(packet + 3, 9); w_u8(packet + 7, 0x34);
        w_u8(packet + 24, width + u - 1);
        w_u8(packet + 13, end_v); w_u8(packet + 25, end_v);
        w_u8(packet + 36, (width >> 1) + u); w_u8(packet + 37, v);
        w_u8(packet + 12, u); w_u16(packet + 26, page);
        if ((sint32)xport_gte_read_control(31) < 0) continue;
        value = xport_gte_read_data(12); w_u32(0x1F8001BC, value);
        value = xport_gte_read_data(13); w_u32(0x1F8001C0, value);
        value = xport_gte_read_data(14); w_u32(0x1F8001C4, value);
        value = xport_gte_read_data(19); w_u32(0x1F800198, value);
        depth = r_u32(0x1F800198) - 150; w_u32(0x1F800198, depth);
        if ((sint32)depth < 0) continue;
        depth = r_u32(0x1F800198);
        if (((sint32)depth >> 4) >= 512) continue;
        center = resource_lwl_lwr(0x1F8001BC);
        end_x = r_s16(0x1F8001C4); end_y = r_s16(0x1F8001C6);
        dx = ((sint16)center - end_x) >> 4;
        dy = ((sint16)(center >> 16) - end_y) >> 4;
        w_u16(0x1F8001BC, (uint16)center + dy);
        w_u16(0x1F8001BE, (uint16)(center >> 16) - dx);
        first_screen = r_u32(0x1F8001BC);
        w_u16(0x1F8001C0, (uint16)center - dy);
        end_screen = r_u32(0x1F8001C4);
        w_u16(0x1F8001C2, (uint16)(center >> 16) + dx);
        second_screen = r_u32(0x1F8001C0);
        w_u32(packet + 32, end_screen); w_u32(packet + 8, first_screen); w_u32(packet + 20, second_screen);
        for (axis = 0; axis < 3; ++axis) w_u8(packet + 4 + axis, r_u8(record + 28 + axis));
        for (axis = 0; axis < 3; ++axis) w_u8(packet + 16 + axis, r_u8(record + 28 + axis));
        for (axis = 0; axis < 3; ++axis) w_u8(packet + 28 + axis, r_u8(record + 32 + axis));
        link = packet & 0xFFFFFF;
        if (mode) { value = r_u8(packet + 7); w_u8(packet + 7, value | 2); }
        w_u16(packet + 14, (clut_y << 6) | ((clut_x >> 4) & 0x3F));
        depth = r_u32(0x1F800198); tag = r_u32(packet);
        slot = table + ((uint32)((sint32)depth >> 4) << 2); value = r_u32(slot);
        w_u32(packet, (tag & 0xFF000000) | (value & 0xFFFFFF));
        packet += 40;
        depth = r_u32(0x1F800198); slot = table + ((uint32)((sint32)depth >> 4) << 2);
        value = r_u32(slot); w_u32(slot, (value & 0xFF000000) | link);
        if (limit < packet) break;
    }
    sub_8005367C(packet);
}

void level2p_sub_8006AE08(uint32 owner, uint32 render)
{
    uint32 state, kind, table, shift, packet, limit, texture_x[2], texture_y[2], mode[2];
    uint32 width[2], height[2], clut_x[2], clut_y[2], u[2], page[2];
    uint32 index, offset, record, selected, shape_flags, first_xy, first_z, second_xy, second_z;
    uint32 value, depth, center, endpoint, screen0, screen1, screen2, screen3, axis, link, slot, tag;
    sint32 dx, dy, end_x, end_y;
    FUNCTION_MARKER(0x8006AE08, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    kind = r_u32(render + 0x221C);
    table = r_u32(render + 0x2218);
    shift = r_u32(state + 8);
    packet = sub_8005365C(kind, &limit);
    limit -= 52;
    if (limit < packet) return;
    bone_install_controls(render + 0x21E4);
    texture_x[0] = r_u16(state + 0x10); texture_y[0] = r_u16(state + 0x12);
    mode[0] = r_u16(state + 0x18);
    clut_x[0] = r_u16(state + 0xC); clut_y[0] = r_u16(state + 0xE);
    width[0] = r_u16(state + 0x14); height[0] = r_u16(state + 0x16);
    texture_x[1] = r_u16(state + 0x20); texture_y[1] = r_u16(state + 0x22);
    mode[1] = r_u16(state + 0x28);
    clut_x[1] = r_u16(state + 0x1C); clut_y[1] = r_u16(state + 0x1E);
    width[1] = r_u16(state + 0x24); height[1] = r_u16(state + 0x26);
    for (index = 0; index < 2; ++index)
    {
        u[index] = (texture_x[index] & 0x3F) << 2;
        page[index] = (((mode[index] ? mode[index] - 1 : 1) & 3) << 5) | ((texture_y[index] & 0x100) >> 4)
            | ((texture_x[index] & 0x3C0) >> 6) | ((texture_y[index] & 0x200) << 2);
    }
    for (index = 0, offset = 0; (sint32)index < r_s32(state); ++index, offset += 36)
    {
        value = r_u32(state + 0x2C); record = value + offset;
        first_xy = r_u16(record + 6); shape_flags = r_u32(record);
        value = r_u16(record + 10); first_xy |= value << 16;
        first_z = r_u16(record + 14);
        second_xy = r_u16(record + 18);
        value = r_u16(record + 22); second_xy |= value << 16;
        second_z = r_u16(record + 26);
        selected = (shape_flags & 3) == 1 ? 0 : 1;
        xport_gte_write_data(0, first_xy); xport_gte_write_data(1, first_z);
        xport_gte_write_data(2, first_xy); xport_gte_write_data(3, first_z);
        xport_gte_write_data(4, second_xy); xport_gte_write_data(5, second_z);
        xport_gte_execute(0x280030);
        w_u8(packet + 3, 12); w_u8(packet + 7, 0x3C);
        w_u8(packet + 12, u[selected]);
        w_u8(packet + 13, height[selected] + (texture_y[selected] & 0xFF) - 1);
        w_u8(packet + 25, height[selected] + (texture_y[selected] & 0xFF) - 1);
        w_u8(packet + 36, u[selected]);
        w_u8(packet + 37, texture_y[selected] & 0xFF); w_u8(packet + 49, texture_y[selected] & 0xFF);
        w_u8(packet + 24, width[selected] + u[selected] - 1);
        w_u8(packet + 48, width[selected] + u[selected] - 1);
        w_u16(packet + 26, page[selected]);
        if ((sint32)xport_gte_read_control(31) < 0) continue;
        value = xport_gte_read_data(12); w_u32(0x1F8001BC, value);
        value = xport_gte_read_data(13); w_u32(0x1F8001C0, value);
        value = xport_gte_read_data(14); w_u32(0x1F8001C4, value);
        value = xport_gte_read_data(19); w_u32(0x1F800198, value);
        depth = r_u32(0x1F800198) - 128; w_u32(0x1F800198, depth);
        if ((sint32)depth < 0) continue;
        depth = r_u32(0x1F800198);
        if (((sint32)depth >> 4) >= 512) continue;
        center = resource_lwl_lwr(0x1F8001BC);
        end_x = r_s16(0x1F8001C4); end_y = r_s16(0x1F8001C6);
        dx = ((sint16)center - end_x) >> (shift & 31);
        dy = ((sint16)(center >> 16) - end_y) >> (shift & 31);
        w_u16(0x1F8001BC, (uint16)center + dy);
        w_u16(0x1F8001BE, (uint16)(center >> 16) - dx);
        w_u16(0x1F8001C0, (uint16)center - dy);
        w_u16(0x1F8001C2, (uint16)(center >> 16) + dx);
        endpoint = resource_lwl_lwr(0x1F8001C4);
        w_u16(0x1F8001C4, (uint16)endpoint + dy);
        w_u16(0x1F8001C6, (uint16)(endpoint >> 16) - dx);
        w_u16(0x1F8001C8, (uint16)endpoint - dy);
        screen0 = r_u32(0x1F8001BC);
        w_u16(0x1F8001CA, (uint16)(endpoint >> 16) + dx);
        screen1 = r_u32(0x1F8001C0); screen2 = r_u32(0x1F8001C4); screen3 = r_u32(0x1F8001C8);
        w_u32(packet + 8, screen0); w_u32(packet + 20, screen1);
        w_u32(packet + 32, screen2); w_u32(packet + 44, screen3);
        for (axis = 0; axis < 3; ++axis) w_u8(packet + 4 + axis, r_u8(record + 28 + axis));
        for (axis = 0; axis < 3; ++axis) w_u8(packet + 16 + axis, r_u8(record + 28 + axis));
        for (axis = 0; axis < 3; ++axis) w_u8(packet + 28 + axis, r_u8(record + 32 + axis));
        for (axis = 0; axis < 3; ++axis) w_u8(packet + 40 + axis, r_u8(record + 32 + axis));
        if (mode[selected]) { value = r_u8(packet + 7); w_u8(packet + 7, value | 2); }
        w_u16(packet + 14, (clut_y[selected] << 6) | ((clut_x[selected] >> 4) & 0x3F));
        link = packet & 0xFFFFFF;
        depth = r_u32(0x1F800198); tag = r_u32(packet);
        slot = table + ((uint32)((sint32)depth >> 4) << 2); value = r_u32(slot);
        w_u32(packet, (tag & 0xFF000000) | (value & 0xFFFFFF));
        packet += 52;
        depth = r_u32(0x1F800198); slot = table + ((uint32)((sint32)depth >> 4) << 2);
        value = r_u32(slot); w_u32(slot, (value & 0xFF000000) | link);
        if (limit < packet) break;
    }
    sub_8005367C(packet);
}

void level2p_sub_8006B3F4(uint32 owner)
{
    uint32 state, life, index, record, first, second;
    FUNCTION_MARKER(0x8006B3F4, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); life = r_u8(state + 1);
    if (!life) { level2p_sub_80066C64(owner); return; }
    life = (life - 1) & 0xFF; w_u8(state + 1, life);
    if (life >= 3 || !r_u8(state)) return;
    index = 0; record = state + 16;
    do
    {
        first = r_u8(record + 28); second = r_u8(record + 29); w_u8(record + 28, first >> 1);
        first = r_u8(record + 30); w_u8(record + 29, second >> 1);
        second = r_u8(record + 32); w_u8(record + 30, first >> 1);
        first = r_u8(record + 33); w_u8(record + 32, second >> 1);
        second = r_u8(record + 34); w_u8(record + 33, first >> 1); w_u8(record + 34, second >> 1);
        ++index; record += 36;
    } while (index < r_u8(state));
}

void level2p_sub_8006B4BC(uint32 owner)
{
    uint32 state, life;
    FUNCTION_MARKER(0x8006B4BC, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); life = r_u32(state + 4) - 1;
    w_u32(state + 4, life);
    if ((sint32)life <= 0) level2p_sub_80066C64(owner);
}
