#include "batch.h"

void level2p_sub_8006D634(uint32 owner, uint32 render)
{
    VECTOR rotation, scale;
    uint16 texture[12];
    uint8 color[3];
    uint8 *texture_bytes = (uint8 *)texture;
    uint32 state, kind, ordering_table, group, record, packet, limit, status;
    uint32 blend, texture_x, texture_y, clut_x, clut_y, width, height, mode;
    uint32 x, y, negative_x, negative_y, corners[4], u, right, bottom;
    uint32 flag, value, source, index, component, degenerate, entry, tag, link;
    sint32 depth, angle;

    FUNCTION_MARKER(0x8006D634, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    kind = r_u32(render + 0x221C);
    ordering_table = r_u32(render + 0x2218);
    group = state + 0xC;
    record = r_u32(group + 0x28);
    packet = sub_8005365C(kind, &limit);
    limit -= 40;
    if (limit < packet) return;

    if (!r_u32(state))
    {
        blend = r_u16(group + 0x26);
        texture_x = r_u16(group + 0x18);
        clut_x = r_u16(group + 0x1C);
        texture_y = r_u16(group + 0x1A);
        clut_y = r_u16(group + 0x1E);
        width = r_u16(group + 0x20);
        height = r_u16(group + 0x22);
        mode = ((blend ? blend - 1 : 1) & 3) << 5;
        scale.vx = r_s32(group + 8);
        scale.vy = r_s32(group + 8);
        scale.vz = r_s32(group + 8);
        scale.pad = 0;
        rotation.pad = 0;
        index = 0;
        while ((sint32)index < r_s32(group + 4))
        {
            if ((r_u8(record) & 1) && !r_u8(record + 1))
            {
                x = r_u16(record + 0x30);
                y = r_u16(record + 0x32);
                negative_x = (0 - x) & 0xFFFF;
                negative_y = (0 - y) & 0xFFFF;
                corners[0] = negative_x | (negative_y << 16);
                corners[1] = x | (negative_y << 16);
                corners[2] = negative_x | (y << 16);
                corners[3] = x | (y << 16);
                rotation.vx = (uint32)(sint32)r_s16(record + 0x1C) << 16;
                rotation.vy = (uint32)(sint32)r_s16(record + 0x1E) << 16;
                rotation.vz = (uint32)(sint32)r_s16(record + 0x20) << 16;
                /* borrow the initialized rotation and scale for the scene builder */
                built_scene_matrix_native_vectors(record + 4, &rotation, &scale);
                xport_gte_write_data(0, corners[0]);
                xport_gte_write_data(1, 0);
                xport_gte_write_data(2, corners[1]);
                xport_gte_write_data(3, 0);
                xport_gte_write_data(4, corners[2]);
                xport_gte_write_data(5, 0);
                xport_gte_execute(0x280030);
                SetPolyFT4((POLY_FT4 *)psx_addr(packet, 40));
                w_u8(packet + 13, texture_y);
                u = (texture_x & 0x3F) << 2;
                w_u8(packet + 12, u);
                w_u8(packet + 21, texture_y);
                w_u8(packet + 28, u);
                right = u + (width & 0xFF);
                w_u8(packet + 20, right);
                w_u8(packet + 36, right);
                bottom = height + (texture_y & 0xFF);
                w_u8(packet + 29, bottom);
                w_u8(packet + 37, bottom);
                flag = xport_gte_read_control(31);
                w_u32(0x1F800190, flag);
                if (r_s32(0x1F800190) < 0) goto next_record;
                value = xport_gte_read_data(12); w_u32(0x1F8001BC, value);
                value = xport_gte_read_data(13); w_u32(0x1F8001C0, value);
                value = xport_gte_read_data(14); w_u32(0x1F8001C4, value);
                value = xport_gte_read_data(19); w_u32(0x1F800198, value);
                xport_gte_write_data(0, corners[3]);
                xport_gte_write_data(1, 0);
                xport_gte_execute(0x180001);
                value = GetClut(clut_x, clut_y);
                w_u16(packet + 14, value);
                if (blend) SetSemiTrans((POLY_FT4 *)psx_addr(packet, 40), 1);
                depth = r_s32(0x1F800198);
                if (depth < 0 || (depth >> 4) >= 512) goto next_record;
                value = mode | ((texture_y & 0x100) >> 4)
                    | ((texture_x & 0x3C0) >> 6) | ((texture_y & 0x200) << 2);
                w_u16(packet + 22, value);
                (void)xport_gte_read_control(31);
                value = xport_gte_read_data(14); w_u32(0x1F8001C8, value);
                degenerate = r_u8(record + 3);
                for (component = 0; component < 8; ++component)
                {
                    source = 0x1F8001BC + component * 2;
                    if (degenerate && component >= 6) source -= 4;
                    value = r_u16(source);
                    w_u16(packet + 8 + (component >> 1) * 8 + (component & 1) * 2, value);
                }
                value = r_u8(record + 0x2C); w_u8(packet + 4, value);
                value = r_u8(record + 0x2D); w_u8(packet + 5, value);
                value = r_u8(record + 0x2E); w_u8(packet + 6, value);
                value = r_u32(0x1F800198) - 160;
                w_u32(0x1F800198, value);
                if ((sint32)value < 0) w_u32(0x1F800198, 0);
                value = r_u32(0x1F800198);
                tag = r_u32(packet);
                entry = ordering_table + ((uint32)((sint32)value >> 4) << 2);
                link = r_u32(entry);
                w_u32(packet, (tag & 0xFF000000) | (link & 0xFFFFFF));
                value = r_u32(0x1F800198);
                entry = ordering_table + ((uint32)((sint32)value >> 4) << 2);
                link = r_u32(entry);
                value = packet & 0xFFFFFF;
                packet += 40;
                w_u32(entry, (link & 0xFF000000) | value);
                if (limit < packet) goto commit;
            }
next_record:
            ++index;
            record += 0x34;
        }
    }
    if (limit < packet) goto commit;
    group = state + 0x38;
    status = r_u32(state + 4);
    record = r_u32(group + 0x28);
    if (!status)
    {
        texture[0] = 0;
        texture[3] = r_u16(group + 0x18);
        texture[4] = r_u16(group + 0x1A);
        texture[5] = r_u16(group + 0x24);
        texture[6] = r_u16(group + 0x1C);
        texture[7] = r_u16(group + 0x1E);
        texture[8] = r_u16(group + 0x20);
        texture[9] = r_u16(group + 0x22);
        value = r_u8(group + 0x26);
        texture_bytes[21] = 1;
        texture_bytes[22] = 0;
        texture_bytes[23] = 0;
        texture_bytes[20] = value;
        index = 0;
        while ((sint32)index < r_s32(group + 4))
        {
            if ((r_u8(record) & 1) && !r_u8(record + 1))
            {
                value = r_u8(record + 2) << 1;
                color[2] = value; color[1] = value; color[0] = value;
                texture[1] = r_u16(record + 0x30);
                texture[2] = r_u16(record + 0x32);
                value = r_u32(group + 8);
                angle = r_s16(record + 0x20);
                if (effect_quad_native_texture(record + 4, (sint32)value >> 4,
                    angle, color, texture_bytes, render, packet, 4, 0, 0, 1))
                {
                    packet += 40;
                    if (limit < packet) break;
                }
            }
            ++index;
            record += 0x34;
        }
    }
commit:
    sub_8005367C(packet);
}
