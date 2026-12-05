#include <string.h>
#include "batch.h"
#include "game_draft_signatures.h"
#include "game_level_signatures.h"
#include "xport_trace.h"
#include "psx.h"

uint32 level_sub_80078BCC(uint32 plane, uint32 position, uint32 height, uint32 radius)
{
    uint32 x, y, z, nx, ny, nz, offset, result;
    FUNCTION_MARKER(0x80078BCCu, "LEVEL.BIN");
    x = r_u32(position); nx = r_s16(plane);
    result = nx * ((sint32)x >> 15);
    z = r_u32(position + 8u); nz = r_s16(plane + 4u);
    result += nz * ((sint32)z >> 15);
    ny = r_s16(plane + 2u);
    y = (sint32)r_u32(position + 4u) >> 15;
    if ((sint32)ny >= 0) y -= height << 1;
    ny = r_s16(plane + 2u);
    offset = (uint32)r_s16(plane + 6u) << 16;
    return result + ny * y + offset - (radius << 16);
}

uint32 level_sub_80073960(uint32 object, uint32 group)
{
    uint32 record, count, index, value, velocity, magnitude, limit, acceleration, x, y, z, vx, vy, vz, first, second, third;
    FUNCTION_MARKER(0x80073960u, "LEVEL.BIN");
    record = r_u32(group + 40u); count = r_u32(group + 4u); w_u32(group, 2u);
    if ((sint32)count <= 0) return 1u;
    index = 0u;
    do {
        if (!(r_u8(record) & 2u)) {
            value = r_u8(record + 2u);
            if (value) w_u8(record + 2u, value - 1u); else w_u8(record, 2u);
            value = r_u8(record + 1u);
            if (value) w_u8(record + 1u, value - 1u);
            else {
                velocity = r_u32(record + 20u); limit = r_u32(group + 20u);
                magnitude = (sint32)velocity < 0 ? 0u - velocity : velocity;
                if ((sint32)limit < 0) limit = 0u - limit;
                if ((sint32)magnitude < (sint32)limit) {
                    acceleration = r_u32(group + 16u);
                    if (acceleration) w_u32(record + 20u, velocity + acceleration);
                }
                x = r_u32(record + 4u); vx = r_u32(record + 16u); vy = r_u32(record + 20u); vz = r_u32(record + 24u);
                w_u32(record + 4u, x + vx); y = r_u32(record + 8u); z = r_u32(record + 12u);
                w_u32(record + 12u, z + vz); w_u32(record + 8u, y + vy);
                limit = r_u32(group + 12u); magnitude = (sint32)vz < 0 ? 0u - vz : vz;
                if ((sint32)limit < (sint32)magnitude) w_u32(record + 24u, (sint32)vz > 0 ? vz - limit : vz + limit);
                else w_u32(record + 24u, 0u);
                vx = r_u32(record + 16u); limit = r_u32(group + 12u); magnitude = (sint32)vx < 0 ? 0u - vx : vx;
                if ((sint32)limit < (sint32)magnitude) w_u32(record + 16u, (sint32)vx > 0 ? vx - limit : vx + limit);
                else w_u32(record + 16u, 0u);
                value = r_u16(record + 28u); first = r_u16(record + 36u); second = r_u16(record + 38u); third = r_u16(record + 40u);
                w_u16(record + 28u, value + first); value = r_u16(record + 30u); first = r_u16(record + 32u);
                w_u16(record + 30u, value + second); w_u16(record + 32u, first + third);
            }
            w_u32(group, 1u);
        }
        ++index; record += 52u;
    } while ((sint32)index < (sint32)r_u32(group + 4u));
    return 1u;
}

void level_sub_80073B08(uint32 object)
{
    uint32 state;
    FUNCTION_MARKER(0x80073B08u, "LEVEL.BIN");
    state = r_u32(object + 0x388u);
    if (r_u32(state + 0xCu) == 2u) w_u32(state, 1u);
    else level_sub_80073960(object, state + 0xCu);
    if (r_u32(state + 0x38u) == 2u) w_u32(state + 4u, 1u);
    else level_sub_80073960(object, state + 0x38u);
    if (r_u32(state + 4u) && r_u32(state)) level_sub_8006B8F0(object);
}

void level_sub_800701DC(uint32 object)
{
    uint32 state, lifetime, index, record, first, second;
    FUNCTION_MARKER(0x800701DCu, "LEVEL.BIN");
    state = r_u32(object + 0x388u); lifetime = r_u8(state + 1u);
    if (!lifetime) { level_sub_8006B8F0(object); return; }
    lifetime = (lifetime - 1u) & 255u; w_u8(state + 1u, lifetime);
    if (lifetime >= 3u || !r_u8(state)) return;
    index = 0u; record = state + 16u;
    do {
        first = r_u8(record + 28u); second = r_u8(record + 29u); w_u8(record + 28u, first >> 1);
        first = r_u8(record + 30u); w_u8(record + 29u, second >> 1);
        second = r_u8(record + 32u); w_u8(record + 30u, first >> 1);
        first = r_u8(record + 33u); w_u8(record + 32u, second >> 1);
        second = r_u8(record + 34u); w_u8(record + 33u, first >> 1); w_u8(record + 34u, second >> 1);
        ++index; record += 36u;
    } while (index < r_u8(state));
}

void level_scene_matrix_refs_native(uint32 position, XportMemoryRef rotation, XportMemoryRef scale)
{
    MATRIX matrix, *scene;
    VECTOR input, translated;
    uint32 ty, tz;
    memset(&matrix, 0, sizeof(matrix));
    scaled_matrix_refs_native(xport_guest_ref(position), rotation, scale, xport_host_ref(&matrix));
    scene = (MATRIX *)psx_addr(0x8009C804, sizeof(MATRIX));
    input.vx = matrix.t[0];
    input.vy = matrix.t[1];
    input.vz = matrix.t[2];
    input.pad = 0;
    ApplyMatrixLV(scene, &input, &translated);
    MulMatrix2(scene, &matrix);
    matrix.t[0] = (sint32)((uint32)translated.vx + r_u32(0x8009C804 + 20));
    ty = r_u32(0x8009C804 + 24);
    tz = r_u32(0x8009C804 + 28);
    matrix.t[1] = (sint32)((uint32)translated.vy + ty);
    matrix.t[2] = (sint32)((uint32)translated.vz + tz);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
}

void level_sub_8008D9D8(uint32 position, uint32 rotation, uint32 scale)
{
    FUNCTION_MARKER(0x8008D9D8, "LEVEL.BIN");
    level_scene_matrix_refs_native(position, xport_guest_ref(rotation), xport_guest_ref(scale));
}

void level_sub_800732F8(uint32 object, uint32 render)
{
    VECTOR rotation = { 0 }, scales = { 0 };
    SVECTOR vertices[4] = { 0 };
    uint16 texture[12] = { 0 };
    uint8 color[3];
    uint32 state, buffer, ordering_table, group, record, packet, end, index, axis;
    uint32 mode, texture_x, texture_y, width, height, clut_x, clut_y, abr, u;
    uint32 value, depth, slot, tag, head, link, position;
    uint32 vertex, last_vertex, raw_scale, raw_width, raw_height, scale_x, scale_y, scale_z;
    sint32 angle;

    FUNCTION_MARKER(0x800732F8u, "LEVEL.BIN");
    state = r_u32(object + 0x388u);
    buffer = r_u32(render + 0x221Cu);
    ordering_table = r_u32(render + 0x2218u);
    group = state + 12u;
    record = r_u32(group + 40u);
    packet = sub_80053BD4(buffer, &end);
    end -= 40u;
    if (end < packet) return;

    if (!r_u32(state)) {
        mode = r_u16(group + 38u);
        texture_x = r_u16(group + 24u);
        clut_x = r_u16(group + 28u);
        texture_y = r_u16(group + 26u);
        clut_y = r_u16(group + 30u);
        width = r_u16(group + 32u);
        height = r_u16(group + 34u);
        abr = ((mode ? mode - 1u : 1u) & 3u) << 5;
        scale_x = r_u32(group + 8u);
        scale_y = r_u32(group + 8u);
        scale_z = r_u32(group + 8u);
        scales.vx = (sint32)scale_x;
        scales.vy = (sint32)scale_y;
        scales.vz = (sint32)scale_z;
        for (index = 0u; (sint32)index < r_s32(group + 4u); ++index, record += 52u) {
            if (!(r_u8(record) & 1u)) continue;
            if (r_u8(record + 1u)) continue;
            raw_width = r_u16(record + 48u);
            raw_height = r_u16(record + 50u);
            vertices[0].vx = (sint16)(0u - raw_width);
            vertices[0].vy = (sint16)(0u - raw_height);
            vertices[1].vx = (sint16)raw_width;
            vertices[1].vy = (sint16)(0u - raw_height);
            vertices[2].vx = (sint16)(0u - raw_width);
            vertices[2].vy = (sint16)raw_height;
            vertices[3].vx = (sint16)raw_width;
            vertices[3].vy = (sint16)raw_height;
            rotation.vx = (sint32)((uint32)r_s16(record + 28u) << 16);
            rotation.vy = (sint32)((uint32)r_s16(record + 30u) << 16);
            rotation.vz = (sint32)((uint32)r_s16(record + 32u) << 16);
            level_scene_matrix_refs_native(record + 4u,
                xport_host_ref(&rotation), xport_host_ref(&scales));
            for (axis = 0u; axis < 3u; ++axis) {
                value = (uint16)vertices[axis].vx | ((uint32)(uint16)vertices[axis].vy << 16);
                xport_gte_write_data(axis * 2u, value);
                xport_gte_write_data(axis * 2u + 1u, (uint16)vertices[axis].vz);
            }
            xport_gte_execute(0x280030u);
            sub_8001B9F8(packet);
            w_u8(packet + 13u, texture_y);
            u = (texture_x & 63u) << 2;
            w_u8(packet + 12u, u);
            w_u8(packet + 21u, texture_y);
            w_u8(packet + 28u, u);
            w_u8(packet + 20u, u + (uint8)width);
            w_u8(packet + 36u, u + (uint8)width);
            w_u8(packet + 29u, height + (uint8)texture_y);
            w_u8(packet + 37u, height + (uint8)texture_y);
            w_u32(0x1F800190u, xport_gte_read_control(31u));
            if (r_s32(0x1F800190u) < 0) continue;
            w_u32(0x1F8001BCu, xport_gte_read_data(12u));
            w_u32(0x1F8001C0u, xport_gte_read_data(13u));
            w_u32(0x1F8001C4u, xport_gte_read_data(14u));
            w_u32(0x1F800198u, xport_gte_read_data(19u));
            value = (uint16)vertices[3].vx | ((uint32)(uint16)vertices[3].vy << 16);
            xport_gte_write_data(0u, value);
            xport_gte_write_data(1u, (uint16)vertices[3].vz);
            xport_gte_execute(0x180001u);
            value = sub_8001BA18(clut_x, clut_y);
            w_u16(packet + 14u, value);
            if (mode) sub_8001BA38(packet, 1u);
            depth = r_u32(0x1F800198u);
            if ((sint32)depth < 0 || ((sint32)depth >> 4) >= 512) continue;
            w_u16(packet + 22u, abr | ((texture_y & 0x100u) >> 4)
                | ((texture_x & 0x3C0u) >> 6) | ((texture_y & 0x200u) << 2));
            (void)xport_gte_read_control(31u);
            w_u32(0x1F8001C8u, xport_gte_read_data(14u));
            last_vertex = r_u8(record + 3u) ? 2u : 3u;
            for (axis = 0u; axis < 4u; ++axis) {
                vertex = 0x1F8001BCu + (axis == 3u ? last_vertex : axis) * 4u;
                w_u16(packet + 8u + axis * 8u, r_u16(vertex));
                w_u16(packet + 10u + axis * 8u, r_u16(vertex + 2u));
            }
            w_u8(packet + 4u, r_u8(record + 44u));
            w_u8(packet + 5u, r_u8(record + 45u));
            w_u8(packet + 6u, r_u8(record + 46u));
            depth = r_u32(0x1F800198u) - 160u;
            w_u32(0x1F800198u, depth);
            if ((sint32)depth < 0) w_u32(0x1F800198u, 0u);
            depth = r_u32(0x1F800198u);
            tag = r_u32(packet);
            slot = ordering_table + ((uint32)((sint32)depth >> 4) << 2);
            head = r_u32(slot);
            w_u32(packet, (tag & 0xFF000000u) | (head & 0xFFFFFFu));
            depth = r_u32(0x1F800198u);
            link = packet & 0xFFFFFFu;
            slot = ordering_table + ((uint32)((sint32)depth >> 4) << 2);
            head = r_u32(slot);
            packet += 40u;
            w_u32(slot, (head & 0xFF000000u) | link);
            if (end < packet) goto finish;
        }
    }
    if (end < packet) goto finish;
    group = state + 56u;
    value = r_u32(state + 4u);
    record = r_u32(group + 40u);
    if (!value) {
        texture[0] = 0u;
        texture[3] = r_u16(group + 24u);
        texture[4] = r_u16(group + 26u);
        texture[5] = r_u16(group + 36u);
        texture[6] = r_u16(group + 28u);
        texture[7] = r_u16(group + 30u);
        texture[8] = r_u16(group + 32u);
        texture[9] = r_u16(group + 34u);
        value = r_u8(group + 38u);
        ((uint8 *)texture)[21] = 1u;
        ((uint8 *)texture)[22] = 0u;
        ((uint8 *)texture)[23] = 0u;
        ((uint8 *)texture)[20] = (uint8)value;
        for (index = 0u; (sint32)index < r_s32(group + 4u); ++index, record += 52u) {
            if (!(r_u8(record) & 1u)) continue;
            if (r_u8(record + 1u)) continue;
            position = record + 4u;
            value = r_u8(record + 2u) << 1;
            color[2] = (uint8)value;
            color[1] = (uint8)value;
            color[0] = (uint8)value;
            texture[1] = r_u16(record + 48u);
            texture[2] = r_u16(record + 50u);
            raw_scale = r_u32(group + 8u);
            angle = r_s16(record + 32u);
            value = level_effect_quad_native_texture(position, (uint32)((sint32)raw_scale >> 4),
                angle, color, (const uint8 *)texture, render, packet, 4u, 0u, 0u, 1u);
            if (value) {
                packet += 40u;
                if (end < packet) break;
            }
        }
    }
finish:
    sub_80053BF4(packet);
}

void level_sub_8006F7BC(uint32 object, uint32 render)
{
    uint32 state, buffer, ordering_table, packet, end, texture_x, texture_y, width, height;
    uint32 clut_x, clut_y, mode, abr, left, bottom, index, record, matrix, first, second, third;
    uint32 first_xy, first_z, second_xy, second_z, origin, depth, link, slot;
    sint32 x, y, end_x, end_y, dx, dy;
    FUNCTION_MARKER(0x8006F7BCu, "LEVEL.BIN");
    state = r_u32(object + 0x388u);
    buffer = r_u32(render + 0x221Cu);
    ordering_table = r_u32(render + 0x2218u);
    packet = sub_80053BD4(buffer, &end);
    end -= 40u;
    if (packet > end) return;
    texture_x = r_u16(state + 6u);
    left = (texture_x & 63u) << 2;
    texture_y = r_u16(state + 8u);
    mode = r_u16(state + 14u);
    width = r_u16(state + 2u);
    height = r_u16(state + 4u);
    clut_x = r_u16(state + 10u);
    clut_y = r_u16(state + 12u);
    abr = ((mode ? mode - 1u : 1u) & 3u) << 5;
    matrix = render + 0x21E4u;
    first = r_u32(matrix); second = r_u32(matrix + 4u);
    xport_gte_write_control(0u, first); xport_gte_write_control(1u, second);
    first = r_u32(matrix + 8u); second = r_u32(matrix + 12u); third = r_u32(matrix + 16u);
    xport_gte_write_control(2u, first); xport_gte_write_control(3u, second); xport_gte_write_control(4u, third);
    first = r_u32(matrix + 20u); second = r_u32(matrix + 24u);
    xport_gte_write_control(5u, first);
    third = r_u32(matrix + 28u);
    xport_gte_write_control(6u, second); xport_gte_write_control(7u, third);
    bottom = (texture_y & 255u) + height - 1u;
    for (index = 0u; index < r_u8(state); ++index)
    {
        record = state + 16u + index * 36u;
        first = r_u16(record + 6u);
        second = r_u16(record + 10u);
        first_xy = first | (second << 16);
        first_z = r_u16(record + 14u);
        first = r_u16(record + 18u);
        second = r_u16(record + 22u);
        second_xy = first | (second << 16);
        second_z = r_u16(record + 26u);
        /* unused high halves of GTE VZ inputs carry no vector component */
        xport_gte_write_data(0u, first_xy); xport_gte_write_data(1u, first_z);
        xport_gte_write_data(2u, first_xy); xport_gte_write_data(3u, first_z);
        xport_gte_write_data(4u, second_xy); xport_gte_write_data(5u, second_z);
        xport_gte_execute(0x280030u);
        w_u8(packet + 3u, 9u);
        w_u8(packet + 7u, 0x34u);
        w_u8(packet + 24u, width + left - 1u);
        w_u8(packet + 13u, bottom);
        w_u8(packet + 25u, bottom);
        w_u8(packet + 36u, (width >> 1) + left);
        w_u8(packet + 37u, texture_y & 255u);
        w_u8(packet + 12u, left);
        w_u16(packet + 26u, abr | ((texture_y & 0x100u) >> 4)
            | ((texture_x & 0x3C0u) >> 6) | ((texture_y & 0x200u) << 2));
        if ((sint32)xport_gte_read_flag() < 0) continue;
        w_u32(0x1F8001BCu, xport_gte_read_data(12u));
        w_u32(0x1F8001C0u, xport_gte_read_data(13u));
        w_u32(0x1F8001C4u, xport_gte_read_data(14u));
        w_u32(0x1F800198u, xport_gte_read_data(19u));
        depth = r_u32(0x1F800198u) - 150u;
        w_u32(0x1F800198u, depth);
        if ((sint32)depth < 0 || ((sint32)depth >> 4) >= 512) continue;
        origin = resource_lwl_lwr(0x1F8001BCu);
        x = (sint16)origin;
        end_x = r_s16(0x1F8001C4u);
        y = (sint16)(origin >> 16);
        end_y = r_s16(0x1F8001C6u);
        dx = (x - end_x) >> 4;
        dy = (y - end_y) >> 4;
        w_u16(0x1F8001BCu, (uint32)(uint16)origin + (uint32)dy);
        w_u16(0x1F8001BEu, (origin >> 16) - (uint32)dx);
        first_xy = r_u32(0x1F8001BCu);
        w_u16(0x1F8001C0u, (uint32)(uint16)origin - (uint32)dy);
        third = r_u32(0x1F8001C4u);
        w_u16(0x1F8001C2u, (origin >> 16) + (uint32)dx);
        second_xy = r_u32(0x1F8001C0u);
        w_u32(packet + 32u, third);
        w_u32(packet + 8u, first_xy);
        w_u32(packet + 20u, second_xy);
        w_u8(packet + 4u, r_u8(record + 28u));
        w_u8(packet + 5u, r_u8(record + 29u));
        w_u8(packet + 6u, r_u8(record + 30u));
        w_u8(packet + 16u, r_u8(record + 28u));
        w_u8(packet + 17u, r_u8(record + 29u));
        w_u8(packet + 18u, r_u8(record + 30u));
        w_u8(packet + 28u, r_u8(record + 32u));
        w_u8(packet + 29u, r_u8(record + 33u));
        w_u8(packet + 30u, r_u8(record + 34u));
        link = packet & 0xFFFFFFu;
        if (mode) w_u8(packet + 7u, r_u8(packet + 7u) | 2u);
        w_u16(packet + 14u, (clut_y << 6) | ((clut_x >> 4) & 63u));
        depth = r_u32(0x1F800198u);
        first = r_u32(packet);
        slot = ordering_table + ((uint32)((sint32)depth >> 4) << 2);
        second = r_u32(slot);
        w_u32(packet, (first & 0xFF000000u) | (second & 0xFFFFFFu));
        packet += 40u;
        depth = r_u32(0x1F800198u);
        slot = ordering_table + ((uint32)((sint32)depth >> 4) << 2);
        first = r_u32(slot);
        w_u32(slot, (first & 0xFF000000u) | link);
        if (end < packet) break;
    }
    sub_80053BF4(packet);
}

void level_sub_80044BE4(uint32 object)
{
    uint32 data, handle, related, current, channel;
    FUNCTION_MARKER(0x80044BE4, "LEVEL.BIN");
    data = r_u32(object + 0x388);
    if (r_u32(data + 0x2C)) return;
    handle = r_u32(object + 0x30);
    related = handle ? r_u32(0x8009D678 + (handle & 0xFFFF) * 4) : 0;
    handle = r_u32(object + 0x30);
    current = handle ? r_u32(0x8009D678 + (handle & 0xFFFF) * 4) : 0;
    if (current)
    {
        
        if (object_handle_equals_refs_native(related + 0x30, xport_host_ref(&object), 0)) level_sub_8006D84C(related + 0x30, 0);
    }
    channel = r_u32(data + 0x30);
    w_u32(data + 0x2C, 1);
    if ((sint32)channel > 0) { level_sub_800425C4(channel); w_u32(data + 0x30, 0); }
    if (r_u16(data + 0x38) & 0x80) sub_8006A318(object);
    else sub_8006A37C(object);
    if (r_u32(0x8009D650) == object) w_u32(0x8009D650, 0);
}

uint32 fixed_particle_direction_refs_native(uint32 peer_overlay, uint32 x, uint32 y, uint32 z, XportMemoryRef direction, uint32 red, uint32 green, uint32 blue, uint32 unused_red, uint32 unused_green, uint32 unused_blue, sint32 count, uint32 lifetime)
{
    SVECTOR vector = {0};
    MATRIX matrix = {0};
    uint32 owner, data, offset, record, random, scale, first, second, third, end_z;
    sint32 index;
    uint8 first_red = red, first_green = green, first_blue = blue;
    (void)unused_red; (void)unused_green; (void)unused_blue;
    owner = peer_overlay
        ? level2p_sub_80066934(0, 0x130, 0xFFFFFFFF, 0, 0, 0, 0, 0)
        : level_sub_8006B5B8(0, 0x130, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner) return 0;
    data = r_u32(owner + 0x388);
    w_u8(data + 1, lifetime);
    w_u8(data, count);
    w_u32(owner + 8, 0x23);
    w_u32(owner + 0x10, 0x203);
    w_u32(owner + 0x36C, peer_overlay ? 0x8006B3F4 : 0x800701DC);
    w_u32(owner + 0x370, peer_overlay ? 0x8006A9D4 : 0x8006F7BC);
    w_u32(owner + 0x14, 0);
    w_u32(owner + 0xC, 0);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0x384, peer_overlay ? 0x800653D8 : 0x8006A318);
    w_u32(owner + 0x20C, x);
    w_u32(owner + 0x210, y);
    w_u32(owner + 0x270, 0x10000);
    w_u32(owner + 0x274, 0x10000);
    w_u32(owner + 0x278, 0x10000);
    w_u32(owner + 0x228, 0);
    w_u32(owner + 0x22C, 0);
    w_u32(owner + 0x230, 0);
    w_u32(owner + 0x284, 0);
    w_u32(owner + 0x214, z);
    w_u16(data + 6, 0x3FF);
    w_u16(data + 2, 1);
    w_u16(data + 4, 1);
    w_u16(data + 0xA, 0x3E0);
    w_u16(data + 8, 0);
    w_u16(data + 0xC, 0xFD);
    w_u16(data + 0xE, 4);
    offset = 0x10;
    for (index = 0; index < count; ++index, offset += 36) {
        record = data + offset;
        random = sub_8001552C();
        w_u32(record + 4, x + (((random & 15) - 8) << 16));
        w_u32(record + 8, y + ((((random >> 4) & 15) - 8) << 16));
        w_u32(record + 0xC, z + ((((random >> 8) & 15) - 8) << 16));
        random = sub_8001552C();
        scale = (random & 0x4B) + 0x10;
        random = sub_8001552C();
        vector.vx = ((sint32)(random & 31) - 16) * 32;
        vector.vy = ((sint32)((random >> 5) & 31) - 16) * 32;
        vector.vz = ((sint32)((random >> 10) & 31) - 16) * 32;
        RotMatrix(&vector, &matrix);
        if (direction.kind != XPORT_MEMORY_REF_GUEST &&
            (direction.kind != XPORT_MEMORY_REF_HOST || !xport_memory_readable(direction.host_pointer, sizeof(SVECTOR))))
            draft_fail_fast("Invalid native fixed particle direction", peer_overlay ? 0x8006B4F8 : 0x800702E0);
        ApplyMatrixSV(&matrix, direction.kind == XPORT_MEMORY_REF_GUEST
            ? (SVECTOR *)psx_addr(direction.guest_address, sizeof(SVECTOR))
            : (SVECTOR *)direction.host_pointer, &vector);
        xport_gte_write_data(8, scale);
        xport_gte_write_data(9, (uint16)vector.vx);
        xport_gte_write_data(10, (uint16)vector.vy);
        xport_gte_write_data(11, (uint16)vector.vz);
        xport_gte_execute(0x198003D);
        first = xport_gte_read_data(9);
        second = xport_gte_read_data(10);
        third = xport_gte_read_data(11);
        vector.vx = first;
        vector.vy = second;
        vector.vz = third;
        w_u32(record + 0x10, r_u32(record + 4) + ((uint32)vector.vx << 16));
        w_u32(record + 0x14, r_u32(record + 8) + ((uint32)vector.vy << 16));
        end_z = r_u32(record + 0xC);
        w_u8(record + 0x1C, first_red);
        w_u8(record + 0x1E, first_blue);
        w_u8(record + 0x1D, first_green);
        w_u8(record + 0x20, first_red);
        w_u8(record + 0x22, first_blue);
        w_u32(record + 0x18, end_z + ((uint32)vector.vz << 16));
        w_u8(record + 0x21, first_green);
    }
    return owner;
}

uint32 level_sub_800702E0(uint32 x, uint32 y, uint32 z, uint32 direction, uint32 red, uint32 green, uint32 blue, uint32 unused_red, uint32 unused_green, uint32 unused_blue, sint32 count, uint32 lifetime, uint32 unused)
{
    FUNCTION_MARKER(0x800702E0, "LEVEL.BIN");

    return fixed_particle_direction_refs_native(0, x, y, z, xport_guest_ref(direction),
        red, green, blue, unused_red, unused_green, unused_blue, count, lifetime);
}

uint32 fixed_particle_burst_refs_native(uint32 peer_overlay, uint32 position, uint32 normal, uint32 strength, XportMemoryRef start_color, XportMemoryRef end_color)
{
    SVECTOR vector = {0};
    uint32 first, second, third, x, y, z, owner, index;
    XportMemoryRef color;
    sint8 component;
    sint32 colors[6];
    vector.vx = r_s16(normal);
    vector.vy = r_s16(normal + 2);
    vector.vz = r_s16(normal + 4);
    attachment_normalize_native(&vector);
    xport_gte_write_data(8, strength);
    xport_gte_write_data(9, (uint16)vector.vx);
    xport_gte_write_data(10, (uint16)vector.vy);
    xport_gte_write_data(11, (uint16)vector.vz);
    xport_gte_execute(0x198003D);
    first = xport_gte_read_data(9);
    second = xport_gte_read_data(10);
    third = xport_gte_read_data(11);
    vector.vx = first;
    vector.vy = second;
    vector.vz = third;
    for (index = 0; index < 6; ++index) {
        color = index < 3 ? start_color : end_color;
        if (color.kind == XPORT_MEMORY_REF_GUEST) component = r_s8(color.guest_address + index % 3);
        else {
            if (color.kind != XPORT_MEMORY_REF_HOST || !xport_memory_readable(color.host_pointer, 3))
                draft_fail_fast("Invalid native fixed particle color", peer_overlay ? 0x8006B804 : 0x800705EC);
            memcpy(&component, (const uint8 *)color.host_pointer + index % 3, sizeof(component));
        }
        colors[index] = component;
    }
    x = r_u32(position);
    y = r_u32(position + 4);
    z = r_u32(position + 8);
    owner = fixed_particle_direction_refs_native(peer_overlay, x, y, z, xport_host_ref(&vector),
        colors[0], colors[1], colors[2], colors[3], colors[4], colors[5], 8, 4);
    if (owner) {
        if (peer_overlay) level2p_sub_80066BA8(owner);
        else level_sub_8006B834(owner);
    }
    return owner;
}

uint32 level_sub_800705EC(uint32 position, uint32 normal, uint32 strength, uint32 start_color, uint32 end_color)
{
    FUNCTION_MARKER(0x800705EC, "LEVEL.BIN");
    return fixed_particle_burst_refs_native(0, position, normal, strength,
        xport_guest_ref(start_color), xport_guest_ref(end_color));
}

void level_sub_80043140(uint32 object)
{
    uint8 first[3] = { 0xF0, 0x48, 0 }, second[3] = { 0x40, 0x10, 0 };
    uint32 random;
    sint32 sample;
    FUNCTION_MARKER(0x80043140, "LEVEL.BIN");
    random = sub_8001552C(); sample = (sint32)(random * 7) >> 15;
    level_sub_80041CE8(0, sample, object, 0x30000, 0, 0x10000, 0x7FFF, 0, 0, 3, 0);
    fixed_particle_burst_refs_native(0, object + 0x20C, object + 0x364, 0xC00,
        xport_host_ref(first), xport_host_ref(second));
}

uint32 level_sub_80073BA8(uint32 position, uint32 spread, sint32 count, uint32 velocity_base, uint32 velocity_range, uint32 color, uint32 color_range, uint32 texture_x, uint32 texture_y, uint32 clut_x, uint32 clut_y, uint32 texture_mode, uint32 scale, uint32 smoke_enabled, sint32 smoke_count)
{
    uint32 owner, size, data, item, axis, base, offset, value, x, y, z;
    uint32 raw_count = count, raw_smoke_count = smoke_count;
    uint32 spread2 = spread << 1, velocity2 = velocity_range << 1;
    sint32 index, random, signed_product;
    FUNCTION_MARKER(0x80073BA8, "LEVEL.BIN");
    size = raw_count * 52 + 100;
    if (smoke_enabled) size += raw_smoke_count * 52;
    owner = level_sub_8006B5B8(0, size, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner) return 0;
    w_u32(owner + 8, 0x31);
    w_u32(owner + 0x294, 180);
    w_u32(owner + 0x290, 180);
    w_u32(owner + 0x36C, 0x80073B08);
    w_u32(owner + 0x370, 0x800732F8);
    data = r_u32(owner + 0x388);
    w_u32(owner + 0x38, 0);
    w_u32(owner + 0xC, 0x1028000);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0x384, 0x8006A318);
    value = r_u32(owner + 0x10);
    w_u32(owner + 0x284, 0);
    w_u32(owner + 0x10, value | 0x203);
    x = r_u32(position);
    y = r_u32(position + 4);
    z = r_u32(position + 8);
    w_u32(owner + 0x20C, x);
    w_u32(owner + 0x210, y);
    w_u32(owner + 0x214, z);
    x = r_u32(owner + 0x20C);
    y = r_u32(owner + 0x210);
    z = r_u32(owner + 0x214);
    w_u32(owner + 0x258, x);
    w_u32(owner + 0x25C, y);
    w_u32(owner + 0x260, z);
    item = data + 100;
    w_u32(data, 0);
    w_u32(data + 4, 0);
    w_u32(data + 0x34, item);
    w_u32(data + 0x10, count);
    w_u32(data + 0xC, 1);
    w_u32(data + 0x18, 0x20000);
    w_u32(data + 0x1C, 0x20000);
    w_u32(data + 0x20, 0x4B0000);
    w_u32(data + 0x14, scale);
    w_u16(data + 0x24, texture_x);
    w_u16(data + 0x26, texture_y);
    w_u16(data + 0x28, clut_x);
    w_u16(data + 0x2A, clut_y);
    w_u16(data + 0x2C, texture_mode);
    w_u16(data + 0x2E, texture_mode);
    w_u16(data + 0x30, 8);
    w_u16(data + 0x32, 0);
    for (index = 0; index < count; ++index, item += 52) {
        w_u8(item, 1);
        w_u8(item + 1, 0);
        random = sub_8001552C();
        w_u8(item + 2, (random * 10 >> 15) + 25);
        for (axis = 0; axis < 3; ++axis) {
            base = r_u32(owner + 0x20C + axis * 4);
            offset = (0 - spread) << 16;
            if (spread2) {
                random = sub_8001552C();
                signed_product = random * spread2;
                offset = (0 - spread + (signed_product >> 15)) << 16;
            }
            w_u32(item + 4 + axis * 4, base + offset);
        }
        for (axis = 0; axis < 3; ++axis) {
            offset = (0 - velocity_base) << 16;
            if (velocity2) {
                random = sub_8001552C();
                signed_product = random * velocity2;
                offset = (0 - velocity_base + (signed_product >> 15)) << 16;
            }
            w_u32(item + 0x10 + axis * 4, offset);
        }
        random = sub_8001552C();
        w_u16(item + 0x1C, random >> 3);
        random = sub_8001552C();
        w_u16(item + 0x1E, random >> 3);
        random = sub_8001552C();
        w_u16(item + 0x20, random >> 3);
        w_u16(item + 0x24, 150);
        w_u16(item + 0x26, 100);
        w_u16(item + 0x28, 200);
        value = color & 255;
        if (color_range & 255) {
            random = sub_8001552C();
            value += random * (color_range & 255) >> 15;
        }
        w_u8(item + 0x2E, value);
        w_u8(item + 0x2D, value);
        w_u8(item + 0x2C, value);
        random = sub_8001552C();
        w_u8(item + 3, (random * 100 >> 15) >= 51);
        random = sub_8001552C();
        w_u16(item + 0x30, (random * 7 >> 15) + 5);
        random = sub_8001552C();
        w_u16(item + 0x32, (random * 7 >> 15) + 5);
    }
    if (!smoke_enabled) {
        w_u32(data + 0x3C, 0);
        w_u32(data + 0x60, 0);
        w_u32(data + 0x38, 2);
    } else {
        w_u32(data + 0x3C, smoke_count);
        w_u32(data + 0x60, item);
        w_u32(data + 0x38, 1);
        w_u32(data + 0x40, scale);
        w_u32(data + 0x48, 0xFFFFFFFC);
        w_u32(data + 0x4C, 0x960000);
        w_u16(data + 0x50, 1000);
        w_u16(data + 0x54, 0x3E0);
        w_u16(data + 0x56, 0xFA);
        w_u16(data + 0x58, 0x1F);
        w_u16(data + 0x5A, 0x1F);
        w_u32(data + 0x44, 2);
        w_u16(data + 0x52, 0);
        w_u16(data + 0x5C, 8);
        w_u16(data + 0x5E, 2);
        for (index = 0; index < smoke_count; ++index, item += 52) {
            w_u8(item, 1);
            w_u8(item + 1, index);
            random = sub_8001552C();
            w_u8(item + 2, (random * 2 >> 15) + 20);
            w_u32(item + 4, r_u32(owner + 0x20C));
            w_u32(item + 8, r_u32(owner + 0x210));
            value = r_u32(owner + 0x214);
            w_u32(item + 0x10, 0);
            w_u32(item + 0xC, value);
            random = sub_8001552C();
            signed_product = -random * 2;
            offset = (signed_product >> 15) - 2;
            w_u32(item + 0x14, offset << 16);
            w_u16(item + 0x30, 5);
            w_u32(item + 0x18, 0);
            w_u16(item + 0x1C, 0);
            w_u16(item + 0x1E, 0);
            w_u16(item + 0x20, 0);
            w_u16(item + 0x24, 0);
            w_u16(item + 0x26, 0);
            w_u16(item + 0x28, 0);
            w_u16(item + 0x32, 6);
        }
    }
    level_sub_8006B834(owner);
    return owner;
}

void sub_8004DE80(uint32 first_radius, uint32 second_radius, uint32 vector)
{
    sint32 a, b, c, min_a, max_a, min_b, max_b, span_a, span_b;
    uint32 first_center, second_center, first_high, first_low, second_high, second_low, radius, value;
    FUNCTION_MARKER(0x8004DE80, "LEVEL.BIN");
    a = r_s16(vector + 0x18);
    b = r_s16(vector + 0x10);
    c = r_s16(vector + 0x20);
    min_a = b < a ? b : a;
    if (c < min_a) min_a = c;
    max_a = b < a ? a : b;
    if (max_a < c) max_a = c;
    a = r_s16(vector + 0x1c);
    b = r_s16(vector + 0x14);
    c = r_s16(vector + 0x24);
    min_b = b < a ? b : a;
    if (c < min_b) min_b = c;
    max_b = b < a ? a : b;
    if (max_b < c) max_b = c;
    span_a = max_a - min_a;
    if (span_a < 0) span_a = -span_a;
    span_b = max_b - min_b;
    if (span_b < 0) span_b = -span_b;
    second_center = (uint32)(sint32)r_s16(vector + 0x4);
    first_center = (uint32)(sint32)r_s16(vector + 0x0);
    second_high = second_center + second_radius;
    first_high = first_center + first_radius;
    first_low = first_center - first_radius;
    second_low = second_center - second_radius;
    if (span_a < (sint32)(first_radius << 1)) first_radius = (uint32)(span_a >> 1);
    if (span_b < (sint32)(second_radius << 1)) second_radius = (uint32)(span_b >> 1);
    radius = (sint32)second_radius < (sint32)first_radius ? second_radius : first_radius;
    if (max_b < (sint32)second_high) {
        if ((sint32)second_low < min_b) value = (uint32)min_b + radius;
        else value = r_u16(vector + 0x4) - (second_high - (uint32)max_b);
        w_u16(vector + 0x4, value);
    } else if ((sint32)second_low < min_b) {
        value = r_u16(vector + 0x4) - (second_low - (uint32)min_b);
        w_u16(vector + 0x4, value);
    }
    if (max_a < (sint32)first_high) {
        if ((sint32)first_low < min_a) value = (uint32)min_a + radius;
        else value = r_u16(vector + 0x0) - (first_high - (uint32)max_a);
        w_u16(vector + 0x0, value);
    } else if ((sint32)first_low < min_a) {
        value = r_u16(vector + 0x0) - (first_low - (uint32)min_a);
        w_u16(vector + 0x0, value);
    }
}



void sub_8004E01C(uint32 first_radius, uint32 second_radius, uint32 vector)
{
    sint32 a, b, c, min_a, max_a, min_b, max_b, span_a, span_b;
    uint32 first_center, second_center, first_high, first_low, second_high, second_low, radius, value;
    FUNCTION_MARKER(0x8004E01C, "LEVEL.BIN");
    a = r_s16(vector + 0x1a);
    b = r_s16(vector + 0x12);
    c = r_s16(vector + 0x22);
    min_a = b < a ? b : a;
    if (c < min_a) min_a = c;
    max_a = b < a ? a : b;
    if (max_a < c) max_a = c;
    a = r_s16(vector + 0x1c);
    b = r_s16(vector + 0x14);
    c = r_s16(vector + 0x24);
    min_b = b < a ? b : a;
    if (c < min_b) min_b = c;
    max_b = b < a ? a : b;
    if (max_b < c) max_b = c;
    span_a = max_a - min_a;
    if (span_a < 0) span_a = -span_a;
    span_b = max_b - min_b;
    if (span_b < 0) span_b = -span_b;
    second_center = (uint32)(sint32)r_s16(vector + 0x2);
    first_center = (uint32)(sint32)r_s16(vector + 0x4);
    second_high = second_center + second_radius;
    first_high = first_center + first_radius;
    first_low = first_center - first_radius;
    second_low = second_center - second_radius;
    if (span_b < (sint32)(first_radius << 1)) first_radius = (uint32)(span_b >> 1);
    if (span_a < (sint32)(second_radius << 1)) second_radius = (uint32)(span_a >> 1);
    radius = (sint32)second_radius < (sint32)first_radius ? second_radius : first_radius;
    if (max_a < (sint32)second_high) {
        if ((sint32)second_low < min_a) value = (uint32)min_a + radius;
        else value = r_u16(vector + 0x2) - (second_high - (uint32)max_a);
        w_u16(vector + 0x2, value);
    } else if ((sint32)second_low < min_a) {
        value = r_u16(vector + 0x2) - (second_low - (uint32)min_a);
        w_u16(vector + 0x2, value);
    }
    if (max_b < (sint32)first_high) {
        if ((sint32)first_low < min_b) value = (uint32)min_b + radius;
        else value = r_u16(vector + 0x4) - (first_high - (uint32)max_b);
        w_u16(vector + 0x4, value);
    } else if ((sint32)first_low < min_b) {
        value = r_u16(vector + 0x4) - (first_low - (uint32)min_b);
        w_u16(vector + 0x4, value);
    }
}

void sub_8004E1B8(uint32 first_radius, uint32 second_radius, uint32 vector)
{
    sint32 a, b, c, min_a, max_a, min_b, max_b, span_a, span_b;
    uint32 first_center, second_center, first_high, first_low, second_high, second_low, radius, value;
    FUNCTION_MARKER(0x8004E1B8, "LEVEL.BIN");
    a = r_s16(vector + 0x18);
    b = r_s16(vector + 0x10);
    c = r_s16(vector + 0x20);
    min_a = b < a ? b : a;
    if (c < min_a) min_a = c;
    max_a = b < a ? a : b;
    if (max_a < c) max_a = c;
    a = r_s16(vector + 0x1a);
    b = r_s16(vector + 0x12);
    c = r_s16(vector + 0x22);
    min_b = b < a ? b : a;
    if (c < min_b) min_b = c;
    max_b = b < a ? a : b;
    if (max_b < c) max_b = c;
    span_a = max_a - min_a;
    if (span_a < 0) span_a = -span_a;
    span_b = max_b - min_b;
    if (span_b < 0) span_b = -span_b;
    second_center = (uint32)(sint32)r_s16(vector + 0x2);
    first_center = (uint32)(sint32)r_s16(vector + 0x0);
    second_high = second_center + second_radius;
    first_high = first_center + first_radius;
    first_low = first_center - first_radius;
    second_low = second_center - second_radius;
    if (span_a < (sint32)(first_radius << 1)) first_radius = (uint32)(span_a >> 1);
    if (span_b < (sint32)(second_radius << 1)) second_radius = (uint32)(span_b >> 1);
    radius = (sint32)second_radius < (sint32)first_radius ? second_radius : first_radius;
    if (max_b < (sint32)second_high) {
        if ((sint32)second_low < min_b) value = (uint32)min_b + radius;
        else value = r_u16(vector + 0x2) - (second_high - (uint32)max_b);
        w_u16(vector + 0x2, value);
    } else if ((sint32)second_low < min_b) {
        value = r_u16(vector + 0x2) - (second_low - (uint32)min_b);
        w_u16(vector + 0x2, value);
    }
    if (max_a < (sint32)first_high) {
        if ((sint32)first_low < min_a) value = (uint32)min_a + radius;
        else value = r_u16(vector + 0x0) - (first_high - (uint32)max_a);
        w_u16(vector + 0x0, value);
    } else if ((sint32)first_low < min_a) {
        value = r_u16(vector + 0x0) - (first_low - (uint32)min_a);
        w_u16(vector + 0x0, value);
    }
}

uint32 sub_8004E354(uint32 vector, uint32 output)
{
    SVECTOR angles = {0};
    VECTOR translation = {0};
    MATRIX matrix = {0};
    PsxGteContext context;
    uint32 radius, value, length, square_x, square_z, vertex, offset;
    uint32 vertex_x, vertex_y, vertex_z;
    sint32 x, y, z, maximum;
    FUNCTION_MARKER(0x8004E354, "LEVEL.BIN");
    value = sub_8001552C();
    radius = (uint32)((sint32)(value << 2) >> 15) + 5;
    z = r_s16(vector + 12);
    y = r_s16(vector + 10);
    if (z < 0) z = -z;
    x = r_s16(vector + 8);
    if (y < 0) y = -y;
    if (x < 0) x = -x;
    maximum = x < z ? z : x;
    if (maximum < y) sub_8004DE80(radius, radius, vector);
    else if (z < x) sub_8004E01C(radius, radius, vector);
    else sub_8004E1B8(radius, radius, vector);
    value = 0u - radius;
    w_u16(output + 0x14, value);
    w_u16(output + 4, value);
    w_u16(output + 0xE, value);
    w_u16(output + 6, value);
    w_u16(output + 0x1C, radius);
    w_u16(output + 0xC, radius);
    w_u16(output + 0x1E, radius);
    w_u16(output + 0x16, radius);
    w_u16(output + 0x20, 0);
    w_u16(output + 0x18, 0);
    w_u16(output + 0x10, 0);
    w_u16(output + 8, 0);
    x = r_s16(vector + 8);
    z = r_s16(vector + 12);
    angles.vy = (sint16)((uint32)ratan2(x, z) + 0x800);
    z = r_s16(vector + 12);
    x = r_s16(vector + 8);
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, x);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);
    y = r_s16(vector + 10);
    square_x = xport_gte_read_data(25);
    (void)xport_gte_read_data(26);
    square_z = xport_gte_read_data(27);
    length = SquareRoot0PSX(square_x + square_z, 0x8003440C);
    angles.vx = (sint16)((uint32)ratan2(y, (sint32)length) + 0x1000);
    translation.vx = r_s16(vector);
    translation.vy = r_s16(vector + 2);
    translation.vz = r_s16(vector + 4);
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&context);
    TransMatrix(&matrix, &translation);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    for (offset = 4; offset < 0x24; offset += 8) {
        vertex = output + offset;
        xport_gte_write_data(0, r_u32(vertex));
        xport_gte_write_data(1, r_u32(vertex + 4));
        xport_gte_execute(0x480012);
        vertex_x = xport_gte_read_data(9);
        vertex_y = xport_gte_read_data(10);
        vertex_z = xport_gte_read_data(11);
        w_u16(vertex, vertex_x);
        w_u16(vertex + 2, vertex_y);
        w_u16(vertex + 4, vertex_z);
    }
    return 1;
}

uint32 sub_8004E614(uint32 vector)
{
    uint32 index, slot, flags, alignment, left_first, right_first, left_second, right_second, first, second;
    sint32 center, coordinate;
    FUNCTION_MARKER(0x8004E614, "LEVEL.BIN");
    index = r_u32(0x80093C58);
    center = r_s16(0x800AB918);
    coordinate = r_s16(vector);
    if (center - 16 < coordinate && coordinate < center + 16) {
        center = r_s16(0x800AB918 + 2);
        coordinate = r_s16(vector + 2);
        if (center - 16 < coordinate && coordinate < center + 16) {
            center = r_s16(0x800AB918 + 4);
            coordinate = r_s16(vector + 4);
            if (center - 16 < coordinate && coordinate < center + 16) return 0;
        }
    }
    if (!r_s16(vector + 8) && !r_s16(vector + 10) && !r_s16(vector + 12)) return 0;
    ++index;
    if ((sint32)index >= 100) index = 0;
    slot = 0x80093C5C + (index << 7);
    sub_8004E354(vector, slot);
    w_u16(slot + 0x26, 0xC0);
    w_u16(slot + 0x28, 7);
    w_u16(slot + 0x2A, 0x1F);
    w_u16(slot + 0x2E, 0xFC);
    flags = r_u32(slot);
    w_u16(slot + 0x24, 0x3E0);
    w_u16(slot + 0x2C, 0x3E0);
    w_u32(0x80093C58, index);
    w_u32(slot, flags | 7);
    alignment = vector & 3;
    left_first = r_masked_u32((vector + 3) & ~3u, (1u << (((vector + 3) & 3) + 1)) - 1);
    right_first = r_masked_u32(vector & ~3u, (15u << alignment) & 15);
    left_second = r_masked_u32((vector + 7) & ~3u, (1u << (((vector + 7) & 3) + 1)) - 1);
    right_second = r_masked_u32((vector + 4) & ~3u, (15u << alignment) & 15);
    first = alignment ? (right_first >> (alignment * 8)) | (left_first << ((4 - alignment) * 8)) : right_first;
    second = alignment ? (right_second >> (alignment * 8)) | (left_second << ((4 - alignment) * 8)) : right_second;
    w_masked_u32(0x800AB918, first, 15);
    w_masked_u32(0x800AB918, first, 15);
    w_masked_u32(0x800AB918 + 4, second, 15);
    w_masked_u32(0x800AB918 + 4, second, 15);
    return 1;
}

uint32 sub_80043284(uint32 owner, uint32 events)
{
    FUNCTION_MARKER(0x80043284, "LEVEL.BIN");
    return actor_reaction_native(owner, events, 0);
}
