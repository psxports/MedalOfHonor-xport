#include <string.h>
#include "game_draft_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>

extern uint32 native_put_disp_env(uint32 guest_environment);

static void scene_corner(const uint16 bounds[6], const sint32 normal[3])
{
    uint32 x = bounds[normal[0] < 0 ? 0 : 3];
    uint32 y = bounds[normal[1] < 0 ? 1 : 4];
    uint32 z = bounds[normal[2] < 0 ? 2 : 5];
    /* the unused high half of the original Z padding is omitted */
    xport_gte_write_data(0, x | (y << 16)); xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
}

void sub_8008B3E8(uint32 root)
{
    uint32 camera, state, source, width, height, far_limit, mode, mask = 0, visible = 0, nodes[32], count = 0;
    uint32 node, child, index, component, screen, flags, word;
    sint32 normals[6][3], top = 0;
    uint16 bounds[6];
    uint32 output_remaining;
    static const uint32 child_offsets[3] = {24, 32, 28};
    FUNCTION_MARKER(0x8008B3E8, "LEVEL.BIN");
    output_remaining = bsp_require_native_resource(root, 32, 0x800AA1A0);
    camera = r_u32(0x8009D638);
    height = r_u32(0x8009C82C);
    state = r_u32(camera + 0x388);
    width = r_u32(0x8009C828);
    source = r_u32(state + 0xC8);
    for (index = 0; index < 6; ++index)
        for (component = 0; component < 3; ++component)
            normals[index][component] = r_s32(source + 0x50 + index * 28 + component * 4);
    far_limit = r_u32(source + 0x40);
    mode = r_u32(0x800AA180);
    nodes[0] = root;
    if (!mode) {
        visible = r_u32(0x800AA178);
        mask = r_u32(0x800AA17C);
    }
    xport_gte_write_control(26, 400);
    while (top >= 0) {
        node = nodes[top--];
        if (!mode && (!(r_u32(node + 16) & visible) || !(r_u32(node + 20) & mask))) continue;
        word = resource_lwl_lwr(node);
        bounds[2] = (uint16)r_s16(node + 4);
        bounds[0] = (uint16)word;
        bounds[1] = (uint16)(word >> 16);
        word = resource_lwl_lwr(node + 6);
        bounds[5] = (uint16)r_s16(node + 10);
        bounds[3] = (uint16)word;
        bounds[4] = (uint16)(word >> 16);
        scene_corner(bounds, normals[0]);
        flags = xport_gte_read_control(31);
        if (flags & 0x40000) continue;
        scene_corner(bounds, normals[5]);
        flags = xport_gte_read_control(31);
        if ((sint32)(xport_gte_read_data(27) << 16) > (sint32)far_limit || (flags & 0x400000)) continue;
        scene_corner(bounds, normals[2]);
        screen = xport_gte_read_data(14);
        if ((sint16)screen > (sint32)width) continue;
        scene_corner(bounds, normals[1]);
        screen = xport_gte_read_data(14);
        if ((sint16)screen < 0) continue;
        scene_corner(bounds, normals[4]);
        screen = xport_gte_read_data(14);
        if ((sint16)(screen >> 16) > (sint32)height) continue;
        scene_corner(bounds, normals[3]);
        screen = xport_gte_read_data(14);
        if ((sint16)(screen >> 16) < 0) continue;
        if (r_s32(node + 12) > 0) {
            if (!output_remaining) xport_unimplemented_failfast();
            w_u32(0x800AA1A0 + count * 4, node);
            ++count;
            --output_remaining;
        } else {
            for (index = 0; index < 3; ++index) {
                child = r_u32(node + child_offsets[index]);
                if (!child) continue;
                /* resource admission keeps the bounded graph stable through the walk */
                if (top >= 31) draft_fail_fast("Scene traversal overflow", 0x8008B3E8);
                nodes[++top] = child;
            }
        }
    }
    xport_gte_write_control(26, r_u32(0x8009A628));
    w_u32(0x800AB140, 0);
    w_u32(0x800AA19C, count);
}

uint32 level_sub_8008BF00(uint32 region, uint32 ordering_table, uint32 buffer_index, uint32 region_index)
{
    uint32 packet, end;
    FUNCTION_MARKER(0x8008BF00, "LEVEL.BIN");
    packet = sub_80053BD4(buffer_index, &end);
    w_u32(0x800AA194, 0);
    w_u32(0x800AA198, 0);
    w_u32(0x800AA19C, 0);
    w_u32(0x800AB140, 0);
    end -= 40;
    level_sub_8008B3E8(r_u32(r_u32(region + 8) + 20));
    if (r_u32(0x800AA174))
        packet = level_sub_80089D68(packet, end, region, ordering_table, region_index);
    else
        packet = sub_80010B60(packet, end, region, ordering_table);
    sub_80053BF4(packet);
    return r_u32(0x80098958);
}

void sub_8008D850(uint32 object)
{
    MATRIX matrix, *scene;
    VECTOR input, translated;
    uint32 ty, tz;
    FUNCTION_MARKER(0x8008D850, "LEVEL.BIN");
    memcpy(&matrix, psx_addr(object + 0x340, sizeof(matrix)), sizeof(matrix));
    scene = (MATRIX *)psx_addr(0x8009C804, sizeof(MATRIX));
    input.vx = matrix.t[0];
    input.vy = matrix.t[1];
    input.vz = matrix.t[2];
    input.pad = 0;
    ApplyMatrixLV(scene, &input, &translated);
    MulMatrix2(scene, &matrix);
    matrix.t[0] = (sint32)((uint32)translated.vx + r_u32(0x8009C804 + 0x14));
    ty = r_u32(0x8009C804 + 0x18);
    tz = r_u32(0x8009C804 + 0x1C);
    matrix.t[1] = (sint32)((uint32)translated.vy + ty);
    matrix.t[2] = (sint32)((uint32)translated.vz + tz);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
}

static uint32 visibility_contains_refs_native(uint32 node, sint32 x, sint32 y, sint32 z, XportMemoryRef bound_out)
{
    sint32 minimum, bound;
    if (!node || r_s16(node + 8) < y || x < r_s16(node) ||
        r_s16(node + 6) < x || z < r_s16(node + 4) ||
        r_s16(node + 10) < z) return 0;
    minimum = r_s16(node + 2);
    if (bound_out.kind == XPORT_MEMORY_REF_GUEST) bound = r_s32(bound_out.guest_address);
    else memcpy(&bound, bound_out.host_pointer, sizeof(bound));
    return minimum <= bound;
}

uint32 level_sub_8008C964(uint32 node, sint32 x, sint32 y, sint32 z, uint32 bound_out)
{
    FUNCTION_MARKER(0x8008C964, "LEVEL.BIN");
    return visibility_contains_refs_native(node, x, y, z, xport_guest_ref(bound_out));
}

static uint32 visibility_walk_refs_native(uint32 node, sint32 x, sint32 y, sint32 z, XportMemoryRef bound_out, uint32 result, uint32 visible_out)
{
    sint32 bound, current;
    uint32 bits, flags;
    if (!visibility_contains_refs_native(node, x, y, z, bound_out)) return result;
    if (r_s32(node + 12u) > 0) {
        bound = r_s16(node + 8u);
        if (bound_out.kind == XPORT_MEMORY_REF_GUEST) current = r_s32(bound_out.guest_address);
        else memcpy(&current, bound_out.host_pointer, sizeof(current));
        if (bound < current) {
            if (bound_out.kind == XPORT_MEMORY_REF_GUEST) w_u32(bound_out.guest_address, (uint32)bound);
            else memcpy(bound_out.host_pointer, &bound, sizeof(bound));
            bits = r_u32(visible_out); flags = r_u32(node + 16u);
            result = r_u32(node + 20u);
            w_u32(visible_out, bits | flags);
        }
    } else {
        result = visibility_walk_refs_native(r_u32(node + 28u), x, y, z, bound_out, result, visible_out);
        result = visibility_walk_refs_native(r_u32(node + 24u), x, y, z, bound_out, result, visible_out);
        result = visibility_walk_refs_native(r_u32(node + 32u), x, y, z, bound_out, result, visible_out);
    }
    return result;
}

uint32 level_sub_8008C9F0(uint32 node, sint32 x, sint32 y, sint32 z, uint32 bound_out, uint32 result, uint32 visible_out)
{
    FUNCTION_MARKER(0x8008C9F0u, "LEVEL.BIN");
    return visibility_walk_refs_native(node, x, y, z, xport_guest_ref(bound_out), result, visible_out);
}

static uint32 visibility_point_native(uint32 node, sint32 x, sint32 y, sint32 z, uint32 visible_out)
{
    sint32 bound = 0x8001;
    return visibility_walk_refs_native(node, x, y, z, xport_host_ref(&bound), 0, visible_out);
}

uint32 level_sub_8008CB10(uint32 node, uint32 position, uint32 visible_out)
{
    sint32 x, y, z;
    FUNCTION_MARKER(0x8008CB10, "LEVEL.BIN");
    x = r_s16(position);
    y = r_s16(position + 2);
    z = r_s16(position + 4);
    return visibility_point_native(node, x, y, z, visible_out);
}

uint32 level_sub_8008CB58(uint32 region, uint32 visible_out)
{
    uint32 camera, state, source, x, y, z, material, root;
    sint32 point_x, point_y, point_z;
    FUNCTION_MARKER(0x8008CB58, "LEVEL.BIN");
    camera = r_u32(0x8009D638);
    state = r_u32(camera + 0x388);
    source = r_u32(state + 0xC8);
    x = r_u32(source);
    y = r_u32(source + 4);
    z = r_u32(source + 8);
    point_x = (sint16)(x >> 16);
    point_y = (sint16)(y >> 16);
    point_z = (sint16)(z >> 16);
    material = r_u32(region + 8);
    root = r_u32(material + 20);
    return visibility_point_native(root, point_x, point_y, point_z, visible_out);
}

uint32 level_sub_8008CBE4(uint32 visible_out)
{
    uint32 result = 0, index = 0, region = 0x80098D8C, count;
    FUNCTION_MARKER(0x8008CBE4, "LEVEL.BIN");
    count = r_u32(0x80098984);
    if (!count) return 0;
    if ((sint32)(count - 1) > 0) {
        do {
            if (index != r_u32(0x800AA184))
                result |= level_sub_8008CB58(region, visible_out);
            count = r_u32(0x80098984);
            ++index;
            region += 176;
        } while ((sint32)index < (sint32)(count - 1));
    }
    if (index != r_u32(0x800AA184))
        result |= level_sub_8008CB58(0x80098D8C + index * 176, visible_out);
    return result;
}

uint32 sub_80060924(uint32 object, uint32 buffer_index)
{
    MATRIX matrix;
    uint32 packet, state, index, screen[3], projection;
    uint16 base_x, base_y;
    sint32 angle, x, y, dx1, dx2, dy1, dy2, adjusted_x, adjusted_y;
    FUNCTION_MARKER(0x80060924, "LEVEL.BIN");
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[0][0] = 4096;
    matrix.m[1][1] = 4096;
    matrix.m[2][2] = 4096;
    matrix.t[2] = 201;
    packet = 0x800AD170 + buffer_index * 40;
    state = r_u32(object + 0x388);
    angle = -r_s16(state + 0x186);
    RotMatrixZ(angle, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    xport_gte_write_control(26, 400);
    for (index = 0; index < 6; index++)
        xport_gte_write_data(index, r_u32(0x8009A5A0 + index * 4));
    xport_gte_execute(0x280030);
    screen[0] = xport_gte_read_data(12);
    screen[1] = xport_gte_read_data(13);
    screen[2] = xport_gte_read_data(14);
    x = (sint16)screen[0];
    y = (sint16)(screen[0] >> 16);
    dx1 = ((sint16)screen[1] - x) * 2;
    dx2 = ((sint16)screen[2] - x) * 2;
    dy1 = (sint16)(screen[1] >> 16) - y;
    dy2 = (sint16)(screen[2] >> 16) - y;
    adjusted_x = (uint16)screen[0] - 197;
    adjusted_y = (uint16)(screen[0] >> 16) - 76;
    base_x = adjusted_x;
    base_y = adjusted_y;
    w_u16(packet + 8, adjusted_x + dx1);
    w_u16(packet + 16, base_x + dx2);
    w_u16(packet + 24, base_x - dx2);
    w_u16(packet + 32, base_x - dx1);
    w_u16(packet + 10, base_y + dy1);
    w_u16(packet + 18, base_y + dy2);
    w_u16(packet + 26, base_y - dy2);
    w_u16(packet + 34, base_y - dy1);
    projection = r_u32(0x8009A628);
    xport_gte_write_control(26, projection);
    return projection;
}

static void level_effect_link(uint32 packet, uint32 ordering_table)
{
    uint32 header = r_u32(packet), next = r_u32(ordering_table);
    w_u32(packet, (header & 0xFF000000u) | (next & 0xFFFFFFu));
    w_u32(ordering_table, (r_u32(ordering_table) & 0xFF000000u) | (packet & 0xFFFFFFu));
}

void sub_80060AFC(uint32 object)
{
    static const uint32 timer_addresses[4] = {0x8009A594, 0x8009A590, 0x8009A598, 0x8009A59C};
    static const uint32 packet_addresses[4] = {0x800AD1E8, 0x800AD1C0, 0x800AD1FC, 0x800AD1D4};
    uint32 buffer, ordering_table, packet, threshold, index = 0, red = 0, green = 64;
    uint32 timer, step, value, first, second;
    sint32 health;
    FUNCTION_MARKER(0x80060AFC, "LEVEL.BIN");
    if (r_u32(0x8009A5E0)) return;
    buffer = r_u32(0x8009C83C);
    health = r_s16(object + 0xF6);
    ordering_table = r_u32(0x8009C838);
    packet = 0x800AB970 + buffer * 0xC00;
    threshold = 32 - ((uint32)health >> 2);
    sub_80060924(object, buffer);
    while ((sint32)index < (sint32)threshold)
    {
        w_u8(packet + 4, 1);
        w_u8(packet + 5, 1);
        w_u8(packet + 6, 1);
        if (index < 16) { green++; red += 5; }
        else { green -= 5; red--; }
        if (!(index & 1))
        {
            first = r_u32(packet);
            second = r_u32(ordering_table);
            w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
            first = r_u32(ordering_table);
            w_u32(ordering_table, (first & 0xFF000000) | (packet & 0xFFFFFF));
        }
        index++;
        packet += 24;
    }
    while (index < 32)
    {
        w_u8(packet + 4, red);
        w_u8(packet + 5, green);
        w_u8(packet + 6, 0);
        if (index < 16) { green++; red += 5; }
        else { green -= 5; red--; }
        if (!(index & 1))
        {
            first = r_u32(packet);
            second = r_u32(ordering_table);
            w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
            first = r_u32(ordering_table);
            w_u32(ordering_table, (first & 0xFF000000) | (packet & 0xFFFFFF));
        }
        index++;
        packet += 24;
    }
    for (index = 0; index < 4; index++)
    {
        timer = r_u32(timer_addresses[index]);
        if (!timer) continue;
        step = r_u32(0x8009A5D4);
        timer = timer - 1 - step;
        w_u32(timer_addresses[index], timer);
        if ((sint32)timer < 0) timer = 0;
        packet = packet_addresses[index] + buffer * 80;
        first = r_u32(packet);
        second = r_u32(ordering_table);
        w_u32(timer_addresses[index], timer);
        w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
        first = r_u32(ordering_table);
        w_u32(ordering_table, (first & 0xFF000000) | (packet & 0xFFFFFF));
        value = r_u8(packet + 7);
        if (timer < 25) value |= 2;
        else value &= 0xFD;
        w_u8(packet + 7, value);
    }
    packet = 0x800AD170 + buffer * 40;
    first = r_u32(packet);
    second = r_u32(ordering_table);
    w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
    first = r_u32(ordering_table);
    w_u32(ordering_table, (first & 0xFF000000) | (packet & 0xFFFFFF));
}

void sub_80053C20(uint32 owner, uint32 view)
{
    uint32 index = 0, packet = 0x80098D8C, count, first, second, visible;
    FUNCTION_MARKER(0x80053C20, "LEVEL.BIN");
    sub_80060AFC(r_u32(0x8009D654));
    visible = level_sub_8008CBE4(0x800AA17C);
    w_u32(0x800AA178, visible);
    sub_8008D850(owner);
    count = r_u32(0x80098984);
    if ((sint32)count > 0)
    {
        do
        {
            if (index != r_u32(0x800AA184))
            {
                first = r_u32(view + 0x2218); second = r_u32(view + 0x221C);
                level_sub_8008BF00(packet, first, second, index);
            }
            count = r_u32(0x80098984); ++index; packet += 0xB0;
        } while ((sint32)index < (sint32)count);
    }
    w_u32(0x800AA160, 0);
    level_sub_8008C0C8();
}

void sub_8004F670(uint32 object, uint32 render_context)
{
    uint32 state, packet, tag, header, next;
    FUNCTION_MARKER(0x8004F670, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    if (!(r_u32(state) & 1)) return;
    packet = state + r_u32(render_context + 0x221C) * 40 + 28;
    tag = r_u32(render_context + 0x2218);
    header = r_u32(packet); next = r_u32(tag);
    w_u32(packet, (header & 0xFF000000) | (next & 0xFFFFFF));
    packet = state + r_u32(render_context + 0x221C) * 40 + 28;
    tag = r_u32(render_context + 0x2218);
    w_u32(tag, (r_u32(tag) & 0xFF000000) | (packet & 0xFFFFFF));
}

void sub_8008DA98(void)
{
    FUNCTION_MARKER(0x8008DA98u, "LEVEL.BIN");
}

void sub_80086634(uint32 object)
{
    uint32 previous, frame, render;
    FUNCTION_MARKER(0x80086634, "LEVEL.BIN");
    previous = r_u32(object + 0x3A0);
    frame = r_u32(0x8009A5D8);
    if (previous != frame) {
        render = r_u32(object + 0x100);
        w_u32(object + 0x3A0, frame);
        level_sub_80085648(object, render);
    }
}

void sub_80084718(uint32 model, uint32 format, uint32 source, uint32 output)
{
    MATRIX matrix;
    uint32 vertex_data, x, y, z, count, kind;
    FUNCTION_MARKER(0x80084718, "LEVEL.BIN");
    vertex_data = r_u32(model + 0x80);
    matrix.m[0][0] = 0x1000;
    matrix.m[0][1] = 0;
    matrix.m[0][2] = 0;
    matrix.m[1][0] = 0;
    matrix.m[1][1] = 0x1000;
    matrix.m[1][2] = 0;
    matrix.m[2][0] = 0;
    matrix.m[2][1] = 0;
    matrix.m[2][2] = 0x1000;
    x = (uint32)r_s16(model + 0x98) << 19;
    y = (uint32)r_s16(model + 0x9A) << 19;
    z = (uint32)r_s16(model + 0x9C) << 19;
    kind = r_u8(source + 15);
    w_u32(0x8009EABC, 0x800AB148);
    count = r_u32(vertex_data + 4);
    matrix.t[1] = y;
    w_u32(0x1F8003FC, 0);
    matrix.t[0] = x;
    matrix.t[2] = z;
    w_u32(0x8009EAB4, kind);
    w_u32(0x8009EAB8, count);
    sub_80013AE4(format, &matrix, output, model);
}

void level_sub_80046DD4(uint32 object)
{
    uint32 data, flags, model, material, kind, geometry, descriptor, mesh, count, packet, limit;
    FUNCTION_MARKER(0x80046DD4, "LEVEL.BIN");
    data = r_u32(object + 0x388);
    flags = r_u32(data + 0x9C);
    model = r_u32(object + 0x100);
    if (!(flags & 0x800) || !model) return;
    if (!r_u32(model + 8)) return;
    if (!r_u32(model + 0x74)) sub_8008DA98();
    else sub_80086634(object);
    material = r_u32(model + 0x74);
    kind = r_u32(0x8009C83C);
    geometry = r_u32(model + 0x84);
    descriptor = r_u32(material + 4);
    mesh = r_u32(model + 0x80);
    material = r_u32(descriptor + 4);
    packet = sub_80053BD4(kind, &limit);
    count = r_u32(mesh + 4);
    if (packet + (count << 4) <= limit)
        sub_80084718(model, geometry, material, packet);
}

void level_sub_8006C714(uint32 render_context, uint32 object)
{
    uint32 next, callback, render, flags, trigger;
    FUNCTION_MARKER(0x8006C714u, "LEVEL.BIN");
    while (object) {
        callback = r_u32(object + 0x370u);
        next = r_u32(object + 4u);
        if (callback) level_object_draw_native(callback, object, render_context);
        render = r_u32(object + 0x100u);
        if (render) {
            flags = r_u32(render + 4u);
            if (!(flags & 0x10u)) w_u32(render + 4u, flags & ~0x20u);
        }
        if ((r_u32(object + 12u) & 0x8000u) &&
            (sint32)r_u32(object + 0x290u) <= 0 && r_u32(object + 0x298u)) {
            trigger = r_u32(object + 0x1Cu);
            if (trigger && r_u32(r_u32(trigger + 4u) + 12u))
                level_sub_800664A0(0u, trigger, 2u);
            level_sub_8006B8F0(object);
        }
        object = next;
    }
}

uint32 text_buffer_begin_native(uint32 image, uint32 buffer, uint32 *limit)
{
    if (image == 0) return sub_80053BD4(buffer, limit);
    if (image == 1) return sub_8005365C(buffer, limit);
    draft_fail_fast("Unknown native text packet buffer image", image);
    return 0;
}

sint32 sub_8005F86C(uint32 ordering_table, uint32 buffer, uint32 channel)
{
    uint32 limit, reserved, cursor, clut, page, count = 0, row = 0;
    uint32 record, mask, text, offset, character, value, first, second;
    SPRT *sprite;
    DR_MODE *draw_mode;
    FUNCTION_MARKER(0x8005F86C, "LEVEL.BIN");
    clut = GetClut(0x3F0, 0xFA);
    reserved = text_buffer_begin_native(0, buffer, &limit);
    cursor = reserved + 12;
    first = r_u32(0x80099ED0);
    limit -= 20;
    if ((sint32)first > 0)
    {
        mask = 1u << (channel & 31);
        record = 0x80099F4C;
        do
        {
            value = r_u32(record + 24);
            if (value & mask)
            {
                text = r_u32(record);
                character = r_u8(text);
                offset = 0;
                if (character)
                {
                    do
                    {
                        if (limit < cursor)
                        {
                            sub_80053BF4(limit);
                            return -1;
                        }
                        character = r_u8(text);
                        if (character != 0x20)
                        {
                            sprite = psx_addr(cursor, sizeof(*sprite));
                            SetSprt(sprite);
                            value = r_u8(record + 11);
                            if (value)
                            {
                                value = r_u8(cursor + 7);
                                w_u8(cursor + 7, value + 2);
                            }
                            value = r_u16(record + 4);
                            w_u16(cursor + 8, value + offset);
                            value = r_u16(record + 6);
                            w_u16(cursor + 16, 10);
                            w_u16(cursor + 18, 7);
                            w_u16(cursor + 10, value);
                            character = r_u8(text);
                            value = r_u8(0x80099EB3 + character);
                            w_u8(cursor + 12, value);
                            character = r_u8(text);
                            value = r_u8(0x80099EEF + character);
                            w_u8(cursor + 13, value);
                            value = r_u8(record + 8);
                            w_u8(cursor + 4, value);
                            value = r_u8(record + 9);
                            count++;
                            w_u8(cursor + 5, value);
                            value = r_u8(record + 10);
                            w_u16(cursor + 14, clut);
                            w_u8(cursor + 6, value);
                            first = r_u32(cursor);
                            second = r_u32(ordering_table);
                            w_u32(cursor, (first & 0xFF000000) | (second & 0xFFFFFF));
                            first = r_u32(ordering_table);
                            value = cursor & 0xFFFFFF;
                            cursor += 20;
                            w_u32(ordering_table, (first & 0xFF000000) | value);
                        }
                        text++;
                        character = r_u8(text);
                        offset += 12;
                    } while (character);
                }
            }
            first = r_u32(0x80099ED0);
            row++;
            record += 32;
        } while ((sint32)row < (sint32)first);
    }
    page = GetTPage(0, 1, 0x3F8, 0);
    draw_mode = psx_addr(reserved, sizeof(*draw_mode));
    SetDrawMode(draw_mode, 0, 1, page, 0);
    first = r_u32(ordering_table);
    second = r_u32(reserved);
    w_u32(reserved, (second & 0xFF000000) | (first & 0xFFFFFF));
    first = r_u32(ordering_table);
    w_u32(ordering_table, (first & 0xFF000000) | (reserved & 0xFFFFFF));
    sub_80053BF4(cursor);
    return (sint32)count;
}

void level_sub_80046574(uint32 player)
{
    uint32 state, clut, left, right, upper, lower;
    sint32 kind;
    FUNCTION_MARKER(0x80046574, "LEVEL.BIN");
    state = r_u32(player + 0x388);
    kind = r_s8(state + 0x54);
    if (kind == 1) {
        clut = 0x3DFFu;
        left = 0xA0u;
        right = 0xC0u;
        upper = 0xA0u;
        lower = 0xB4u;
    } else if (kind == 2) {
        clut = 0x3FFFu;
        left = 0xC0u;
        right = 0xE0u;
        upper = 0xA0u;
        lower = 0xB4u;
    } else if (kind == 3) {
        clut = 0x3E7Fu;
        left = 0xA0u;
        right = 0xC0u;
        upper = 0xC0u;
        lower = 0xD4u;
    } else {
        clut = 0x3DFEu;
        left = 0x80u;
        right = 0xA0u;
        upper = 0xA0u;
        lower = 0xB4u;
    }
    w_u16(state + 0xEEu, clut);
    w_u16(state + 0xC6u, clut);
    w_u8(state + 0xC4u, left);
    w_u8(state + 0xC5u, upper);
    w_u8(state + 0xCCu, right);
    w_u8(state + 0xCDu, upper);
    w_u8(state + 0xD4u, left);
    w_u8(state + 0xD5u, lower);
    w_u8(state + 0xDCu, right);
    w_u8(state + 0xDDu, lower);
    w_u8(state + 0xECu, left);
    w_u8(state + 0xEDu, upper);
    w_u8(state + 0xF4u, right);
    w_u8(state + 0xF5u, upper);
    w_u8(state + 0xFCu, left);
    w_u8(state + 0xFDu, lower);
    w_u8(state + 0x104u, right);
    w_u8(state + 0x105u, lower);
    sub_800467EC(player);
}

uint32 level_sub_8007555C(uint32 player)
{
    uint32 record, pointer, state, x, y, z, rx, ry, rz;
    FUNCTION_MARKER(0x8007555Cu, "LEVEL.BIN");
    record = level_sub_800754CC(r_u8(r_u32(player + 0x388u) + 0x152u));
    pointer = r_u32(record + 4u);
    w_u32(player + 0x20Cu, (uint32)(sint16)r_u16(pointer + 0x10u) << 16);
    pointer = r_u32(record + 4u);
    w_u32(player + 0x210u, (uint32)(sint16)r_u16(pointer + 0x12u) << 16);
    pointer = r_u32(record + 4u);
    w_u32(player + 0x214u, (uint32)(sint16)r_u16(pointer + 0x14u) << 16);
    pointer = r_u32(record + 4u);
    state = r_u32(player + 0x388u);
    rx = (uint32)(sint16)r_u16(pointer + 0x18u) << 16;
    y = r_u32(player + 0x210u);
    w_u32(player + 0x228u, rx);
    pointer = r_u32(record + 4u);
    z = r_u32(player + 0x214u);
    ry = (uint32)(sint16)r_u16(pointer + 0x1Au) << 16;
    rx = r_u32(player + 0x228u);
    w_u32(player + 0x22Cu, ry);
    pointer = r_u32(record + 4u);
    x = r_u32(player + 0x20Cu);
    ry = r_u32(player + 0x22Cu);
    rz = (uint32)(sint16)r_u16(pointer + 0x1Cu) << 16;
    w_u32(player + 0x258u, x);
    w_u32(player + 0x25Cu, y);
    w_u32(player + 0x260u, z);
    w_u32(player + 0x264u, rx);
    w_u32(player + 0x268u, ry);
    w_u32(player + 0x230u, rz);
    w_u32(player + 0x26Cu, rz);
    w_u32(state + 0x178u, rx);
    w_u32(state + 0x184u, r_u32(player + 0x22Cu));
    x = r_u32(player + 0x228u);
    y = r_u32(player + 0x234u);
    z = r_u32(state + 0x178u);
    w_u32(state + 0x180u, x + y - z);
    x = r_u32(player + 0x22Cu);
    y = r_u32(player + 0x238u);
    z = r_u32(state + 0x184u);
    w_u32(state + 0x18Cu, x + y - z);
    return 1u;
}

void level_sub_80075D1C(uint32 controller, uint32 slot, uint32 scale, uint32 mode)
{
    uint32 node = 0x800B74B0u + controller * 160u + slot * 40u;
    uint32 low, middle, high, difference, second_difference, quotient;
    FUNCTION_MARKER(0x80075D1Cu, "LEVEL.BIN");
    if (mode == 2u) scale = r_u32(node + 28u);
    else if (mode == 3u) scale *= r_u32(node + 28u);
    else if (mode == 4u) scale = (uint32)((sint32)r_u32(node + 28u) >> (scale & 31u));
    else if (mode == 5u) scale = r_u32(node + 28u) << (scale & 31u);
    low = r_u8(node + 12u);
    high = r_u8(node + 14u);
    difference = (high - low) & 255u;
    if (!difference) difference = 1u;
    /* byte normalization keeps both divisors in 1..255 */
    quotient = 32767u / difference;
    middle = r_u8(node + 13u);
    high = r_u8(node + 14u);
    second_difference = (middle - high) & 255u;
    w_u32(node + 20u, quotient);
    if (!second_difference) second_difference = 1u;
    quotient = 32767u / second_difference;
    w_u32(node + 24u, quotient);
    if (!mode) w_u32(node + 28u, scale);
    w_u32(node + 32u, scale);
}

void level_sub_80075C6C(uint32 controller, uint32 slot, uint32 axis,
    uint32 threshold, uint32 mode, uint32 scale, uint32 invert)
{
    uint32 node = 0x800B74B0u + controller * 160u + slot * 40u;
    uint32 source = 0x800B7470u + controller * 32u + axis * 8u;
    uint8 final_byte;
    FUNCTION_MARKER(0x80075C6Cu, "LEVEL.BIN");
    w_u32(node, axis);
    w_u32(node + 4u, threshold);
    w_u32(node + 8u, mode);
    w_u8(node + 12u, r_u8(source));
    w_u8(node + 13u, r_u8(source + 1u));
    w_u8(node + 14u, r_u8(source + 2u));
    w_u8(node + 15u, r_u8(source + 3u));
    final_byte = r_u8(source + 4u);
    w_u32(node + 36u, invert);
    w_u8(node + 16u, final_byte);
    level_sub_80075D1C(controller, slot, scale, 0u);
}

void level_sub_8007A050(uint32 player, uint32 state, uint32 controller)
{
    uint32 input;
    uint32 mode, configuration, invert, sensitivity, flags, diagnostic;
    FUNCTION_MARKER(0x8007A050, "LEVEL.BIN");
    input = 0x80093B7Cu + controller * 4u;
    if ((r_u32(input) & 0x101Fu) == 0x101Fu)
        w_u32(state, r_u32(state) | 0x10000000u);
    if ((r_u32(input) & 0x404Fu) == 0x404Fu)
        w_u32(state, r_u32(state) | 0x20000000u);
    if (r_u32(state + 0x134u)) {
        w_u32(player + 0x218u, 0u);
        w_u32(player + 0x21Cu, 0u);
        w_u32(player + 0x220u, 0u);
        w_u32(player + 0x200u, 0u);
        w_u32(state + 0x134u, r_u32(state + 0x134u) - 1u);
        return;
    }
    w_u8(state + 0x153u, r_u8(0x80093B78u + controller));
    if (controller) {
        mode = r_u32(0x800386D8u);
        configuration = r_u32(0x800386BCu);
        invert = r_u32(0x800386C8u);
        sensitivity = r_u32(0x800386CCu);
    } else {
        mode = r_u32(0x800386D4u);
        configuration = r_u32(0x800386A8u);
        invert = r_u32(0x800386B4u);
        sensitivity = r_u32(0x800386B8u);
    }
    if (sensitivity) {
        w_u16(state + 0xB4u, 0xD0u);
        w_u16(state + 0xB6u, 0x56u);
        flags = r_u32(state) | 0x400000u;
    } else {
        w_u16(state + 0xB4u, 0x40u);
        flags = r_u32(state);
        w_u16(state + 0xB6u, 0x1Eu);
        flags &= 0xFFBFFFFFu;
    }
    w_u32(state, flags);
    flags = r_u32(state);
    w_u32(state, invert ? flags & 0xFFF7FFFFu : flags | 0x80000u);
    if (mode != 1u && mode != 2u && mode != 3u && mode != 4u) mode = 0u;
    if (!r_u8(state + 0x153u)) {
        level_sub_80076240(controller, 5u, configuration);
        level_sub_80076118(controller);
        diagnostic = 0x8003D004u;
    } else {
        level_sub_80076240(controller, mode, configuration);
        level_sub_80076118(controller);
        diagnostic = 0x8003D020u;
    }
    draft_missing_call(0x80015B28u, diagnostic);
    w_u32(state + 0x134u, 30u);
    w_u32(state, r_u32(state) & 0xFFFFFFEFu);
    flags = r_u32(state);
    level_sub_80079718(player, (sint32)controller);
    if (flags & 2u) level_sub_800798AC(player, controller);
}

void level_sub_800798AC(uint32 object, uint32 controller)
{
    uint32 state, value;
    FUNCTION_MARKER(0x800798ACu, "LEVEL.BIN");
    state = r_u32(object + 0x388u); w_u32(state, (r_u32(state) | 2u) & 0xFFFFFFEFu);
    if (sub_8006D8AC(object + 0x2Cu)) { w_u32(object + 0x2D4u, 0x500000u); w_u16(object + 0x2DAu, 0u); }
    if ((sint32)controller < 0) return;
    level_sub_80075D1C( controller, 0u, 2u, 4u);
    level_sub_80075D1C( controller, 1u, 2u, 4u);
    level_sub_800758B4( controller, 0u, 2u, 4u);
    level_sub_800758B4( controller, 1u, 2u, 4u);
    if (r_u32(state) & 2u) {
        if (r_u32(0x800939F4u) == 5u && r_u32(0x800939F8u) == 4u) { w_u32(state + 0x3Cu, 0xFFFFFF6Au); return; }
        value = r_u32(0x800AA168u);
        w_u32(state + 0x3Cu, 0xFFFFFFB0u);
        if ((sint32)value < 300) w_u32(0x800AA168u, 300u);
        if (r_u32(0x8009E830u)) return;
        if ((sint32)r_u32(0x800AA164u) < 2) w_u32(0x800AA164u, 2u);
        w_u32(0x8009E830u, 1u);
    } else {
        if ((sint32)r_u32(0x800AA168u) >= 251) w_u32(0x800AA168u, 250u);
        if (r_u32(0x8009E830u)) {
            if ((sint32)r_u32(0x800AA164u) >= 2) w_u32(0x800AA164u, 1u);
            w_u32(0x8009E830u, 0u);
        }
        w_u32(state + 0x3Cu, 0xFFFFFF10u);
    }
}

void level_sub_80079718(uint32 player, sint32 mode)
{
    uint32 state, flags, position;
    FUNCTION_MARKER(0x80079718, "LEVEL.BIN");
    state = r_u32(player + 0x388u);
    flags = r_u32(state);
    position = r_u32(state + 0x34u);
    w_u32(state, flags & 0xFFFFFFEDu);
    w_u32(player + 0x2D4u, position);
    w_u16(player + 0x2DAu, 0xFF9Cu);
    if (mode < 0) return;
    level_sub_80075D1C(mode, 0u, 0u, 2u);
    level_sub_80075D1C(mode, 1u, 0u, 2u);
    level_sub_800758B4(mode, 0u, 0u, 2u);
    level_sub_800758B4(mode, 1u, 0u, 2u);
    if (!(r_u32(state) & 2u)) {
        if ((sint32)r_u32(0x800AA168u) >= 251)
            w_u32(0x800AA168u, 250u);
        if (r_u32(0x8009E830u)) {
            if ((sint32)r_u32(0x800AA164u) >= 2)
                w_u32(0x800AA164u, 1u);
            w_u32(0x8009E830u, 0u);
        }
        w_u32(state + 0x3Cu, 0xFFFFFF10u);
        return;
    }
    if (r_u32(0x800939F4u) == 5u && r_u32(0x800939F8u) == 4u) {
        w_u32(state + 0x3Cu, 0xFFFFFF6Au);
        return;
    }
    position = r_u32(0x800AA168u);
    w_u32(state + 0x3Cu, 0xFFFFFFB0u);
    if ((sint32)position < 300) w_u32(0x800AA168u, 300u);
    if (r_u32(0x8009E830u)) return;
    if ((sint32)r_u32(0x800AA164u) < 2) w_u32(0x800AA164u, 2u);
    w_u32(0x8009E830u, 1u);
}

uint32 sub_8006692C(uint32 event, uint32 owner, uint32 instance, uint32 filter, uint32 other_owner, uint32 other_instance, uint32 category, uint32 code, uint32 handler_id)
{
    uint32 data, entry, matches, current_filter, table, next;
    FUNCTION_MARKER(0x8006692C, "LEVEL.BIN");
    data = r_u32(0x8009D5AC);
    if (data ? (sint32)event >= r_s32(data) : (sint32)event >= 0) {
        printf("RegisterMessage: Invalid messageID! (%d)\n", (sint32)event);
        return 0;
    }
    if (!filter) sub_80066C14(event, owner, instance, 0, 0, 0, 0);
    else {
        entry = r_u32(r_u32(0x8009D5B0) + (event << 2));
        while (entry) {
            matches = 0;
            if (owner) matches = level_message_owner_matches(entry, owner);
            if (!matches && instance) matches = instance == r_u32(entry + 4);
            if (matches) {
                current_filter = r_u32(entry + 8);
                if (!current_filter) {
                    w_u32(entry + 8, filter);
                    level_sub_8006D84C(entry + 0xC, other_owner);
                    w_u32(entry + 0x10, other_instance);
                    w_u32(entry + 0x14, category);
                    w_u32(entry + 0x18, code);
                    w_u32(entry + 0x1C, handler_id);
                    return 1;
                }
                if (current_filter == filter) {
                    switch (filter) {
                    case 0: break;
                    case 1:
                    case 2:
                        if (r_u32(entry + 0x14) == category) return 1;
                        break;
                    case 3:
                    case 4:
                        if (other_owner && level_message_owner_matches(entry + 0xC, other_owner)) return 1;
                        if (other_instance && other_instance == r_u32(entry + 0x10)) return 1;
                        break;
                    case 5:
                        if (r_u32(entry + 0x14) != category) break;
                        if (other_owner && level_message_owner_matches(entry + 0xC, other_owner)) return 1;
                        if (other_instance && other_instance == r_u32(entry + 0x10)) return 1;
                        break;
                    default:
                        printf("Fatal Error: Unhandled FilterType(%d) for RegisterMessage.\n", (sint32)filter);
                        return 0;
                    }
                }
            }
            entry = r_u32(entry + 0x20);
        }
    }
    entry = sub_80066894();
    if (!entry) {
        printf("RegisterMessage: AllocateHandlerRegistration failed!\n");
        return 0;
    }
    level_sub_8006D84C(entry, owner);
    w_u32(entry + 4, instance);
    w_u32(entry + 8, filter);
    level_sub_8006D84C(entry + 0xC, other_owner);
    table = r_u32(0x8009D5B0);
    w_u32(entry + 0x10, other_instance);
    w_u32(entry + 0x14, category);
    w_u32(entry + 0x18, code);
    w_u32(entry + 0x1C, handler_id);
    next = r_u32(table + (event << 2));
    w_u32(entry + 0x20, next);
    w_u32(table + (event << 2), entry);
    return 1;
}

void message_send_direct_native(uint32 owner, uint32 instance, uint32 event, uint32 peer_overlay)
{
    uint32 selected, base, table, index = 0, record, record_event, message[8];
    if (!owner && !instance) {
        printf_no_arguments_guest(peer_overlay ? 0x8003C7ACu : 0x8003C94Cu, 60);
        return;
    }
    if (peer_overlay) selected = sub_80061174(owner, instance);
    else selected = sub_8006602C(owner, instance);
    if (selected == 0xFFFFFFFFu) return;
    base = r_u32(peer_overlay ? 0x8009938Cu : 0x8009D5ACu);
    table = base + r_u32(base + selected * 4u + 8u);
    for (;;) {
        if (index >= r_u32(table)) return;
        if (peer_overlay) record = sub_8006460C(index, table);
        else record = sub_800694C8(index, table);
        record_event = r_u16(record);
        ++index;
        if (record_event == event) break;
    }
    /* legacy repair: define the two private tail words before forwarding the packet */
    message[6] = 0; message[7] = 0;
    message[0] = table + r_u16(record + 2u);
    /* actual handle packers copy the object's first word or write zero */
    message[1] = owner ? r_u32(owner) : 0;
    message[4] = instance;
    message[2] = 0;
    message[5] = 0;
    message[3] = 0;
    message_interpret_refs_native(xport_host_ref(message), peer_overlay);
}

void sub_800664A0(uint32 owner, uint32 instance, uint32 event)
{
    FUNCTION_MARKER(0x800664A0u, "LEVEL.BIN");
    message_send_direct_native(owner, instance, event, 0);
}

void level_sub_8003F1F8(uint32 object)
{
    uint32 model, current, frame, animation, table, row, packed, value, scale;
    uint32 matrix_a, matrix_b, matrix_c, position;
    sint16 x, y, z;
    SVECTOR input;
    VECTOR output;
    FUNCTION_MARKER(0x8003F1F8, "LEVEL.BIN");
    model = r_u32(object + 0x100);
    if (!(r_u32(object + 0xC) & 0x1000)) return;
    frame = (uint32)r_s16(model + 0x5E);
    if ((sint32)frame < 0) return;
    if (!r_u32(model + 0x74)) {
        table = r_u32(model + 8);
        animation = (uint32)r_s16(model + 0x5C);
        table = r_u32(table + 0x98);
        row = r_u32(table + (animation << 4) + 8);
        packed = r_u32(row + frame * 24 + 4);
    } else {
        animation = (uint32)r_s16(model + 0x5C);
        table = r_u32(model + 0x78);
        table = r_u32(table + (animation << 2));
        table = r_u32(table + 4);
        row = table + frame * 20;
        value = r_u32(row + 4);
        animation = (uint32)r_s16(model + 0x5C);
        w_u16(model + 0x98, (uint16)((sint32)(value << 22) >> 22));
        current = r_u32(object + 0x100);
        table = r_u32(current + 0x78);
        frame = (uint32)r_s16(model + 0x5E);
        table = r_u32(table + (animation << 2));
        table = r_u32(table + 4);
        value = r_u32(table + frame * 20 + 4);
        w_u16(current + 0x9A, (uint16)((sint32)(value << 11) >> 21));
        animation = (uint32)r_s16(model + 0x5C);
        current = r_u32(object + 0x100);
        frame = (uint32)r_s16(model + 0x5E);
        table = r_u32(current + 0x78);
        table = r_u32(table + (animation << 2));
        table = r_u32(table + 4);
        value = r_u32(table + frame * 20 + 4);
        w_u16(current + 0x9C, (uint16)((sint32)(value << 1) >> 22));
        packed = r_u32(row);
    }
    x = (sint32)(packed << 22) >> 22;
    y = (sint32)(packed << 11) >> 21;
    z = (sint32)(packed << 1) >> 22;
    if (y < 0) level_sub_80075118(object);
    matrix_a = r_u32(object + 0x340); matrix_b = r_u32(object + 0x344);
    xport_gte_write_control(0, matrix_a); xport_gte_write_control(1, matrix_b);
    matrix_a = r_u32(object + 0x348); matrix_b = r_u32(object + 0x34C); matrix_c = r_u32(object + 0x350);
    xport_gte_write_control(2, matrix_a); xport_gte_write_control(3, matrix_b); xport_gte_write_control(4, matrix_c);
    scale = r_u32(object + 0x224);
    if (scale != 0x10000) {
        x = (sint32)((uint32)x * scale) >> 16;
        y = (sint32)((uint32)y * scale) >> 16;
        z = (sint32)((uint32)z * scale) >> 16;
    }
    input.vx = x; w_u16(object + 0x27C, (uint16)x);
    input.vy = y; w_u16(object + 0x27E, (uint16)y);
    input.vz = z; w_u16(object + 0x280, (uint16)z);
    /* padding is ignored by VZ0 and the native rotation API */
    input.pad = 0;
    ApplyRotMatrix(&input, &output);
    value = (uint32)output.vx; position = r_u32(object + 0x1F0);
    w_u32(object + 0x1F0, position + (value << 16));
    value = (uint32)output.vy; position = r_u32(object + 0x1F4);
    w_u32(object + 0x1F4, position + (value << 16));
    value = (uint32)output.vz; position = r_u32(object + 0x1F8);
    w_u32(object + 0x1F8, position + (value << 16));
}

uint32 sub_800589E8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, channel;
    sint32 animation;
    FUNCTION_MARKER(0x800589E8, "LEVEL.BIN");
    value = r_u16(command); value = sub_8005D148(1, flags, value, owner);
    animation = (sint16)value;
    channel = r_u32(0x80099EB8);
    value = level_sub_8003F454(owner, animation, 0, channel);
    if (!value) return command + 4;
    channel = r_u32(0x80099EB8);
    return r_u32(owner + channel * 0x74 + 0x118);
}

uint32 sub_80058C78(uint32 owner, uint32 command)
{
    static const uint32 match_order[8] = {0, 1, 2, 4, 3, 5, 7, 6};
    uint32 arguments[8] = {0}, words = 1, selected = 0xFFFFFFFF, header, count, index, kind, model, data, state, table, entry, row, type;
    uint32 value, field, payload, payload_type, payload_words;
    FUNCTION_MARKER(0x80058C78, "LEVEL.BIN");
    header = r_u32(command); count = r_u32(owner + 0x1EC); kind = header & 255;
    for (index = 0; index < 8; ++index)
        if (header & (1U << index)) { arguments[index] = r_u32(command + words * 4); ++words; }
    model = r_u32(owner + 0x100); data = r_u32(model + 8); value = 0;
    if (data)
    {
        state = r_u32(0x80099EC4); field = (uint32)(sint32)r_s16(state + 0x1A); type = (uint32)(sint32)r_s16(data + 0x94);
        value = field == type;
    }
    if (value) { table = r_u32(data + 0xB4); count = r_u32(data + 0xB0); }
    else if (r_u8(command + 3) == 14) table = r_u32(owner + 0x124);
    else { state = r_u32(0x80099EC4); table = r_u32(state + 0x20); }
    entry = table;
    for (row = 0; row < count; ++row, entry += 60)
    {
        type = r_u32(entry);
        if (!type && selected == 0xFFFFFFFF) { selected = row; continue; }
        if (type != kind) continue;
        for (index = 0; index < 8; ++index)
        {
            field = match_order[index]; value = r_u32(entry + 8 + field * 4);
            if (value != arguments[field]) break;
        }
        if (index == 8) { selected = row; break; }
    }
    payload = command + words * 4; payload_type = r_u8(payload + 3); payload_words = r_u32(0x80090EA0 + payload_type * 4);
    if ((sint32)selected >= 0)
    {
        entry = table + selected * 60; w_u32(entry, payload_type == 15 ? 0 : kind);
        w_u32(entry + 8, arguments[0]); w_u32(entry + 12, arguments[1]); w_u32(entry + 16, arguments[2]); w_u32(entry + 20, arguments[3]);
        w_u32(entry + 28, arguments[5]); w_u32(entry + 36, arguments[7]); w_u32(entry + 24, arguments[4]);
        value = r_u8(command + 1); w_u32(entry + 32, arguments[6]); w_u32(entry + 4, value);
        draft_missing_call(0x800154EC, entry + 40, payload, payload_words << 2);
    }
    return command + ((words + payload_words) << 2);
}

uint32 level_sub_8007BD68(void)
{
    uint32 index, resource_id, object;
    FUNCTION_MARKER(0x8007BD68, "LEVEL.BIN");
    index = r_u8(0x8009E878);
    resource_id = r_u32(0x80093640 + index * 68);
    object = level_sub_8006B5B8(3, 0x310, resource_id, 0x147, 0, 20, 0, 0);
    if (object) {
        w_u32(object + 8, 1);
        w_u32(object + 12, 1);
        w_u32(object + 20, 0x88204650);
        w_u8(object + 0x35, 0);
        w_u32(object + 0x204, 0x240000);
        level_sub_8007BD1C(object);
    }
    return object;
}

void sub_8005C97C(uint32 owner, uint32 field, uint32 value)
{
    uint32 state, source, destination, first, second, third, address, bit, word;
    FUNCTION_MARKER(0x8005C97C, "LEVEL.BIN");
    if (field - 0x60 < 0x20) {
        if (field != 0x6A) return;
        state = r_u32(owner + 0x38C);
        if (!state) return;
        source = value ? state + 0xE0 : owner + 0x20C;
        destination = value ? owner + 0x20C : state + 0xE0;
        first = r_u32(source);
        second = r_u32(source + 4);
        third = r_u32(source + 8);
        w_u32(destination, first);
        w_u32(destination + 4, second);
        w_u32(destination + 8, third);
        return;
    }
    if (!(field & 0x1C0)) {
        w_u32(owner + (field << 2) + 0x4C, value);
        return;
    }
    if (field & 0x100) {
        field &= 0xFFFFFEFF;
        address = owner + ((field >> 5) << 2) + 0xEC;
        bit = 1U << (field & 31);
    } else if (field & 0x40) {
        address = owner + 12;
        bit = 1U << ((field - 0x40) & 31);
    } else if (field & 0x80) {
        address = owner + 16;
        bit = 1U << ((field - 0x80) & 31);
    } else {
        return;
    }
    word = r_u32(address) | bit;
    w_u32(address, word);
    if (!value) word ^= bit;
    w_u32(address, word);
}

void level_sub_8003F8F0(uint32 owner)
{
    uint32 model, stream, state, cursor, frame, value, current_model, done, depth, base, length;
    uint32 random, product, high, asset, choices, entry, index, selected;
    sint32 countdown, threshold, current_frame, hold, percentage;
    sint64 wide;
    sint16 identity;
    FUNCTION_MARKER(0x8003F8F0, "LEVEL.BIN");
    model = r_u32(owner + 0x100);
    for (stream = 0; stream < 2; ++stream)
    {
        state = owner + 0x104 + stream * 0x74;
        if (!r_u32(state + 0x10))
        {
            if (!stream) level_sub_8003F454(owner, 0, 0, 0);
            continue;
        }
        cursor = r_u32(state + 0x14);
        countdown = r_s16(state + 0x1C);
        value = r_u16(state + 0x1C);
        frame = model + 0x5C;
        if (countdown > 0)
        {
            w_u16(state + 0x1C, value - 1);
            continue;
        }
        threshold = r_s16(state + 0x18);
        current_frame = r_s16(frame + 2);
        value = r_u16(frame + 2);
        if (current_frame < threshold)
        {
            w_u16(frame + 2, value + 1);
            current_model = r_u32(owner + 0x100);
            hold = r_s16(current_model + 0x3E);
            value = r_u16(current_model + 0x3E);
            if (hold > 0) w_u16(current_model + 0x3E, value - 1);
            w_u16(state + 0x1C, 0);
            level_sub_8003F1F8(owner);
            continue;
        }
        w_u16(state + 0x18, 0xFFFF);
        done = 0;
        while (!done)
        {
            depth = r_s16(state + 0x1E);
            if (!depth) base = r_u32(r_u32(state + 0x10) + 0xC);
            else base = r_u32(state + ((depth - 1) << 4) + 0x2C);
            depth = r_s16(state + 0x1E);
            if (!depth) length = r_u16(r_u32(state + 0x10) + 0xA);
            else length = r_u16(state + ((depth - 1) << 4) + 0x30);
            if (((sint32)(cursor - base) >> 2) >= (sint32)length)
            {
                w_u32(owner + 0x114 + stream * 0x74, 0);
                w_u16(owner + 0x11E + stream * 0x74, 0xFFFF);
                current_model = r_u32(owner + 0x100);
                w_u16(current_model + 0x5C, 0xFFFF);
                current_model = r_u32(owner + 0x100);
                w_u16(current_model + 0x5E, 0);
                if (stream) break;
                selected = 0;
                random = sub_8001552C();
                product = random * 100;
                wide = (sint64)(sint32)product * -2147418109;
                asset = r_u32(model + 8);
                choices = r_u16(asset + 0xBC);
                high = (uint64)wide >> 32;
                percentage = ((sint32)(high + product) >> 14) - ((sint32)product >> 31);
                if (choices)
                {
                    entry = r_u32(asset + 0xB8);
                    for (index = 0; index < choices; ++index, entry += 16)
                    {
                        if (percentage < r_u16(entry + 4))
                        {
                            level_sub_8003F454(owner, (sint16)index, 0, 0);
                            selected = 1;
                            break;
                        }
                    }
                }
                state = owner + 0x104 + stream * 0x74;
                if (!selected)
                {
                    level_sub_8003F454(owner, 0, 0, 0);
                    state = owner + 0x104 + stream * 0x74;
                }
                cursor = r_u32(state + 0x14);
                frame = model + 0x5C;
            }
            identity = r_u16(owner + 0x11E + stream * 0x74);
            done = level_script_step_native(xport_host_ref(&cursor), owner, state, frame, 0, stream);
            if (r_s16(owner + 0x11E + stream * 0x74) != identity)
            {
                state = owner + 0x104 + stream * 0x74;
                frame = model + 0x5C;
            }
            w_u32(state + 0x14, cursor);
        }
    }
}

void level_sub_8004770C(uint32 camera)
{
    uint32 flags, data, x, y, z, settings, resource, value;
    FUNCTION_MARKER(0x8004770C, "LEVEL.BIN");
    w_u32(camera + 0xC, 0x20002);
    w_u32(camera + 0x36C, 0x800473DC);
    w_u32(camera + 0x384, 0x800475C4);
    flags = r_u32(camera + 0x10);
    data = r_u32(camera + 0x388);
    w_u32(camera + 8, 2);
    w_u32(camera + 0x14, 0);
    w_u32(camera + 0x374, 0); w_u32(camera + 0x378, 0);
    w_u32(camera + 0x37C, 0); w_u32(camera + 0x284, 0);
    w_u32(camera + 0x10, flags | 0x213);
    x = r_u32(camera + 0x20C); y = r_u32(camera + 0x210); z = r_u32(camera + 0x214);
    w_u32(camera + 0x3BC, x); w_u32(camera + 0x3C0, y); w_u32(camera + 0x3C4, z);
    w_u32(data + 0x9C, 0x80); w_u32(data + 0x14, 0);
    w_u16(data + 0xD8, 3); w_u16(data + 0xDA, 3); w_u16(data + 0xE0, 2);
    level_sub_80046C38(camera, 0, 0, 0);
    level_sub_8004760C(data);
    w_u32(data + 0x10, 0);
    level_sub_8006D84C(data + 0xA0, 0);
    settings = r_u32(0x8009CC64);
    w_u16(data + 0xCE, 0);
    value = r_u32(settings + 0x590);
    if ((sint32)value <= 0) value = 0x1194;
    w_u32(data + 0xC4, value);
    w_u32(data + 0x90, 0);
    resource = r_u32(data + 0xC8);
    w_u32(resource + 0x18, 0); w_u32(resource + 0x1C, 0xFFFF0000); w_u32(resource + 0x20, 0);
    resource = r_u32(data + 0xC8);
    w_u32(resource + 0x30, 0x2000000); w_u32(resource + 0x34, 0x1800000); w_u32(resource + 0x38, 0);
    value = r_u32(0x8009A628);
    resource = r_u32(data + 0xC8);
    w_u32(resource + 0x3C, value << 16);
    value = r_u32(data + 0xC4);
    resource = r_u32(data + 0xC8);
    w_u32(resource + 0x40, value << 16);
}

void level_sub_80048DC8(uint32 camera, uint32 player, uint32 position)
{
    uint32 state, handle, previous, present;
    FUNCTION_MARKER(0x80048DC8, "LEVEL.BIN");
    state = r_u32(camera + 0x388);
    handle = r_u32(state + 12u);
    previous = handle ? r_u32(0x8009D678u + (handle & 0xFFFFu) * 4u) : 0u;
    handle = r_u32(state + 12u);
    present = handle ? r_u32(0x8009D678u + (handle & 0xFFFFu) * 4u) : 0u;
    if (present && (r_u32(previous + 12u) & 1u))
        level_sub_8006D84C(r_u32(previous + 0x388u) + 0xA0u, 0u);
    level_sub_8006D84C(state + 12u, player);
    if (position) {
        w_u32(state + 24u, r_u32(position));
        w_u32(state + 28u, r_u32(position + 4u));
        w_u32(state + 32u, r_u32(position + 8u));
    }
    if (r_u32(player + 12u) & 1u)
        level_sub_8006D84C(r_u32(player + 0x388u) + 0xA0u, camera);
}

void level_sub_8007BE04(uint32 player)
{
    uint32 state, kind, material, controller, first, second, value, previous;
    sint32 index;
    FUNCTION_MARKER(0x8007BE04, "LEVEL.BIN");
    state = r_u32(player + 0x388u);
    w_u8(state + 0x152u, 0u);
    w_u32(player + 0xF0u, 0x800000u); w_u32(player + 0xF4u, 0x800000u);
    w_u32(state + 0x118u, 0xFFFFFFFFu);
    level_sub_8007BC0C(player, 0u);
    w_u32(player + 0x2D4u, 0xF00000u); w_u32(state + 0x34u, 0xF00000u);
    material = r_u8(0x80093A00u);
    controller = r_u8(state + 0x152u);
    w_u32(state, 0x400000u);
    w_u16(state + 0xB4u, 0xD0u); w_u8(state + 0x153u, 0xFFu);
    w_u16(state + 0xB6u, 0x56u); w_u32(state + 8u, material);
    level_sub_8007A050(player, state, controller);
    w_u32(state + 0x11Cu, 0u); w_u32(state + 0x124u, 0u); w_u32(state + 0x12Cu, 0u);
    w_u32(state + 0x4Cu, 0u); w_u32(state + 0x50u, 0u); w_u32(state + 0x128u, 0u);
    w_u32(state + 0x134u, 0u); w_u32(state + 0x138u, 0u);
    sub_8005C97C(player, 14u, 0u);
    sub_8005C97C(player, 2u, 0u);
    w_u32(player + 0x240u, 0u); w_u32(player + 0x244u, 0u); w_u32(player + 0x248u, 0u);
    w_u32(player + 0x284u, 1u); w_u16(state + 0x140u, 0u);
    level_sub_800469E0();
    level_sub_8007555C(player);
    if (r_u32(state + 0x1C8u) < 2u) {
        first = r_u32(player + 0x228u); second = r_u32(player + 0x234u);
        value = r_u32(state + 0x17Cu); previous = r_u32(state + 0x178u);
        w_u32(state + 0x180u, first + second - (previous - (value << 2)));
        first = r_u32(player + 0x22Cu); second = r_u32(player + 0x238u);
        value = r_u32(state + 0x188u); previous = r_u32(state + 0x184u);
        w_u32(state + 0x18Cu, first + second - (previous + (value << 3)));
    } else {
        first = r_u32(player + 0x228u); second = r_u32(player + 0x234u); previous = r_u32(state + 0x178u);
        w_u32(state + 0x180u, first + second - previous);
        first = r_u32(player + 0x22Cu); second = r_u32(player + 0x238u); previous = r_u32(state + 0x184u);
        w_u32(state + 0x18Cu, first + second - previous);
    }
    sub_8006A76C(player);
    index = (sint32)level_sub_8006A910(0x3C8662u);
    if (index < 1) w_u32(state + 0x130u, 0u);
    else w_u32(state + 0x130u, level_sub_8006A8FC(index));
    material = r_u32(player + 0x370u);
    w_u32(state + 0xA4u, 400u); w_u32(state + 0xACu, 1u); w_u32(state + 0xB0u, material);
    kind = level_sub_8007BA20(player, state);
    w_u32(state + 0x1C8u, kind);
    w_u16(state + 0x190u, kind == 5u ? 0x10Eu : 0x100u);
    w_u16(state + 0x192u, kind == 5u ? 0x73u : 0x83u);
    w_u16(state + 0x194u, 0u); w_u16(state + 0x196u, 0u);
    w_u32(state + 0x1CCu, kind);
    w_u16(state + 0x1D0u, 0u); w_u16(state + 0x1D2u, 0u);
}

void level_sub_80086F98(uint32 record)
{
    uint32 current = record + 4, next = record + 6, output, index = 0, header, bound;
    FUNCTION_MARKER(0x80086F98, "LEVEL.BIN");
    header = r_u32(record);
    if (header == 0xFFFFFFFF) {
        /* missing printf adapter: TODO */
        printf_no_arguments_guest(0x8003D340, 49);
        w_u32(0x8009EC5C, 0);
        return;
    }
    output = sub_80036BF0((header + 1) * 4);
    w_u32(0x8009EC5C, output);
    if (!output) {
        printf_no_arguments_guest(0x8003D374, 71);
        xport_mips_break(0);
    }
    bound = r_u32(record) + 1;
    if ((sint32)bound <= 0) return;
    output = r_u32(0x8009EC5C);
    do {
        w_u32(output, current);
        output += 4;
        current = next + (255 - r_u8(current)) * 2;
        ++index;
        bound = r_u32(record) + 1;
        next = current + 2;
    } while ((sint32)index < (sint32)bound);
}

uint32 level_sub_8007540C(uint32 data)
{
    uint32 output, current = data + 2u, index = 0u, count, entries, end;
    FUNCTION_MARKER(0x8007540Cu, "LEVEL.BIN");
    count = (uint32)r_s8(data);
    w_u32(0x8009E28Cu, count);
    output = sub_80036BF0(count << 3);
    w_u32(0x8009E290u, output);
    if (!output) {
        w_u32(0x8009E28Cu, 0u);
        return 0xFFFFFFFFu;
    }
    count = r_u32(0x8009E28Cu);
    while ((sint32)index < (sint32)count) {
        entries = (uint32)r_s8(current);
        current += 2u;
        ++index;
        w_u32(output + 4u, current);
        end = current + entries * 20u;
        w_u16(output + 2u, entries);
        current = end + 4u;
        w_u16(output, r_u16(end));
        output += 8u;
    }
    return 0u;
}

uint32 file_list_path_refs_native(XportMemoryRef destination, uint32 capacity, uint32 filename)
{
    return filename_path_refs_native(0, destination, capacity, filename, 0);
}

uint32 level_file_list_path_native(uint32 filename, char *path, uint32 capacity)
{
    return file_list_path_refs_native(xport_host_ref(path), capacity, filename);
}

uint32 level2p_file_list_path_native(uint32 filename, char *path, uint32 capacity)
{
    return file_list_path_refs_native(xport_host_ref(path), capacity, filename);
}

uint32 level_sub_80049444(uint32 destination, uint32 filename)
{
    FUNCTION_MARKER(0x80049444, "LEVEL.BIN");
    file_list_path_refs_native(xport_guest_ref(destination), 0, filename);
    return destination;
}

uint32 level_sub_8006B5B8(uint32 flags, uint32 extra_bytes, uint32 resource_id,
    uint32 resource_arg, uint32 count72, uint32 count120, uint32 count28, uint32 material)
{
    uint32 size, object, cursor, kind, index;
    uint32 found;
    FUNCTION_MARKER(0x8006B5B8, "LEVEL.BIN");
    if (resource_id != 0xFFFFFFFF && material == 0) {
        found = level_sub_8006A910(resource_id);
        if ((sint32)found < 1) return 0;
        material = level_sub_8006A8FC(found);
    }
    size = extra_bytes + ((flags & 5) ? 0x47C : 0x3CC);
    if ((flags & 2) && resource_id != 0xFFFFFFFF) count72 = r_u16(material + 0xBE);
    size += count72 * 72 + count28 * 28 + count120 * 120;
    kind = r_u32(material + 0xFC);
    if (kind == 0x1402 || kind == 0x1405) object = level_sub_8008EEF0();
    else object = sub_80036DA0(size, 1);
    if (!object) return 0;
    level_sub_8006D930(object, object);
    cursor = object + 0x3CC;
    w_u32(object + 0x390, 0xFFFF); w_u32(object + 0x394, 0);
    w_u32(object + 0x398, 0xFFFF); w_u32(object + 0x39C, 0);
    if (extra_bytes) {
        w_u32(object + 0x388, cursor);
        cursor += extra_bytes;
    } else w_u32(object + 0x388, 0);
    if (flags & 5) {
        w_u32(object + 0x100, cursor);
        cursor += 0xB0;
    } else w_u32(object + 0x100, 0);
    if (count72) {
        w_u32(object + 0x304, cursor);
        cursor += count72 * 72;
    } else w_u32(object + 0x304, 0);
    if (count28) {
        w_u32(object + 0x300, cursor);
        cursor += count28 * 28;
        w_u16(object + 0x2EE, count28);
    } else {
        w_u32(object + 0x300, 0); w_u16(object + 0x2EE, 0);
    }
    for (index = 0; index < 2; ++index) {
        if (count120) {
            w_u32(object + 0x124 + index * 0x74, cursor);
            cursor += count120 * 60;
            w_u32(object + 0x1EC, count120);
        } else {
            w_u32(object + 0x124 + index * 0x74, 0);
            w_u32(object + 0x1EC, 0);
        }
    }
    level_sub_8006B350(object);
    if (resource_id == 0xFFFFFFFF || ((flags & 5) &&
        level_sub_8006A96C(r_u32(object + 0x100), material, resource_arg, object))) {
        w_u32(object + 0x38C, 0);
        return object;
    }
    sub_80036E44(object);
    return 0;
}

uint32 file_list_add_path_native(uint32 head, uint32 tail, const char *path, uint32 path_bytes)
{
    const char *basename = NULL;
    uint32 next, node, result, cursor, basename_bytes;
    if (tail) {
        while ((next = r_u32(tail)) != 0) tail = next;
    }
    node = sub_80036BF0(28);
    if (!node) {
        printf_no_arguments_guest(0x80039E18, 25);
        return 0;
    }
    w_u32(node, 0);
    result = native_find_asset_host(node + 4, path, path_bytes);
    if (result + 1 <= 1) {
        sub_80036E44(node);
        return 0;
    }
    if (r_u32(head)) w_u32(tail, node);
    else w_u32(head, node);
    cursor = 0;
    while (path[cursor]) {
        if (path[cursor] == '\\') basename = path + cursor + 1;
        ++cursor;
    }
    basename_bytes = basename ? path_bytes - (uint32)(basename - path) : 0;
    strcpy_guest_from_native(node + 12, 16, basename, basename_bytes);
    return node;
}

uint32 file_name_path_native(char *path, uint32 capacity, const char *filename, uint32 filename_bytes)
{
    uint32 input, output = 0;
    uint8 byte;
    if (!path || capacity < 4 || !filename || !filename_bytes ||
        filename_bytes > capacity || !xport_memory_readable(filename, filename_bytes) ||
        memchr(filename, 0, filename_bytes) != filename + filename_bytes - 1)
        draft_fail_fast("Invalid native file-list name", 0);
    if (filename[0] != '\\') path[output++] = '\\';
    for (input = 0; input + 1 < filename_bytes; ++input) {
        if (output >= capacity - 3)
            draft_fail_fast("Native file-list path exceeds capacity", 0);
        byte = (uint8)filename[input];
        path[output++] = byte < 0x61 ? byte : (uint8)(byte - 0x20);
    }
    if (capacity - output < 3)
        draft_fail_fast("Native file-list path exceeds capacity", 0);
    memcpy(path + output, ";1", 3);
    return output + 3;
}

uint32 file_list_add_name_native(uint32 head, const char *filename, uint32 filename_bytes)
{
    char path[128];
    uint32 tail, path_bytes;
    if (head != 0x80093B10 && head != 0x8008FDF0)
        draft_fail_fast("Invalid native file-list root", head);
    tail = r_u32(head);
    path_bytes = file_name_path_native(path, sizeof(path), filename, filename_bytes);
    return file_list_add_path_native(head, tail, path, path_bytes);
}

uint32 level_sub_80049540(uint32 filename)
{
    char path[128];
    uint32 tail, path_bytes;
    FUNCTION_MARKER(0x80049540, "LEVEL.BIN");
    tail = r_u32(0x80093B10);
    path_bytes = level_file_list_path_native(filename, path, sizeof(path));
    return file_list_add_path_native(0x80093B10, tail, path, path_bytes);
}

uint32 sub_80053E68(void)
{
    char *filename;
    uint32 owner, flags, resource, value, next_id = 1, selected = 0;
    uint32 scanned = 0, found, identifier, count, size, row = 0, destination = 0x8009904C;
    FUNCTION_MARKER(0x80053E68, "LEVEL.BIN");
    w_u32(0x80098960, 0);
    owner = level_sub_8006B5B8(0, 0x1C, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner) return 0;
    w_u32(owner + 8, 3); w_u32(owner + 0x10, 0x203);
    w_u32(owner + 0x36C, 0x80053C00); w_u32(owner + 0x370, 0x80053C20);
    w_u32(owner + 0x384, 0x80053D40);
    w_u32(owner + 0x270, 0x10000); w_u32(owner + 0x274, 0x10000); w_u32(owner + 0x278, 0x10000);
    flags = r_u32(owner + 0xC); resource = r_u32(0x8009CC64);
    w_u32(owner + 0x14, 0); w_u32(owner + 0x374, 0); w_u32(owner + 0x378, 0);
    w_u32(owner + 0x20C, 0); w_u32(owner + 0x210, 0); w_u32(owner + 0x214, 0);
    w_u32(owner + 0x228, 0); w_u32(owner + 0x22C, 0); w_u32(owner + 0x230, 0);
    w_u32(owner + 0x284, 1); w_u32(owner + 0xC, flags | 0x08020000);
    value = r_u32(resource + 0x98); value = sub_80036BF0(value << 1);
    resource = r_u32(0x8009CC64); w_u32(0x80098980, value);
    value = r_u32(resource + 0x80); w_u32(0x8009905C, value);
    value = r_u32(resource + 0x84); w_u32(0x80098984, value);
    while ((sint32)scanned < (sint32)r_u32(0x8009905C))
    {
        do
        {
            identifier = next_id++; resource = r_u32(0x8009CC64);
            filename = tsp_filename_native(resource, (sint32)identifier);
            found = file_list_add_name_native(0x80093B10, filename, (uint32)strlen(filename) + 1);
            free(filename);
        } while (!found);
        resource = r_u32(0x8009CC64); value = r_u32(resource + 0x88);
        if ((sint32)value < (sint32)next_id)
        {
            count = r_u32(resource + 0x84);
            if ((sint32)selected < (sint32)count)
            {
                w_u32(0x80099060 + (selected << 2), next_id - 1); ++selected;
            }
        }
        size = r_u32(found + 8); value = r_u32(0x80098960);
        if (value < size) w_u32(0x80098960, size);
        ++scanned;
    }
    count = r_u32(0x80098984);
    if ((sint32)count > 0)
    {
        do
        {
            value = r_u32(0x80098960); ++row;
            value = sub_80036BF0(value + 0x7FF);
            w_u32(destination, value);
            count = r_u32(0x80098984); destination += 4;
        } while ((sint32)row < (sint32)count);
    }
    return owner;
}

uint32 level_sub_8007529C(uint32 scene)
{
    uint32 state, geometry, count, base, table, record, value, kind, index = 0u;
    FUNCTION_MARKER(0x8007529Cu, "LEVEL.BIN");
    state = r_u32(scene + 0x388u);
    geometry = r_u32(state);
    if (!geometry) return 0xFFFFFFFFu;
    count = r_u32(geometry);
    w_u32(state + 0x14u, geometry + 16u);
    w_u32(state + 0x10u, count);
    base = geometry + count * 8u + 16u;
    count = r_u32(state + 0x10u);
    w_u32(0x80098988u, base);
    table = r_u32(state + 0x14u);
    w_u32(state + 0x18u, base);
    record = table + 4u;
    while ((sint32)index < (sint32)count) {
        base = r_u32(0x80098988u);
        value = r_u32(record);
        geometry = base + value;
        w_u32(record, geometry);
        kind = r_u32(geometry + 12u);
        switch (kind) {
        case 2u:
            geometry = r_u32(record);
            ++index;
            level_sub_80075120(geometry);
            geometry = r_u32(record);
            level_sub_800751B4(geometry);
            break;
        case 3u:
            geometry = r_u32(record);
            ++index;
            level_sub_80075120(geometry);
            geometry = r_u32(record);
            level_sub_800751EC(geometry);
            break;
        case 6u:
            geometry = r_u32(record);
            ++index;
            level_sub_80075120(geometry);
            geometry = r_u32(record);
            level_sub_800751D0(geometry);
            break;
        case 1u: case 4u: case 5u:
            geometry = r_u32(record);
            level_sub_80075120(geometry);
            ++index;
            break;
        default:
            ++index;
            break;
        }
        count = r_u32(state + 0x10u);
        record += 8u;
    }
    return 0u;
}

uint32 level_sub_8004A374(uint32 filename, uint32 count_out)
{
    FUNCTION_MARKER(0x8004A374, "LEVEL.BIN");
    return native_load_bsd_asset(filename, count_out, level_sub_8004A300);
}



static uint32 level_pause_button(uint32 mask)
{
    uint32 controller = r_u32(0x8009A5F0);
    uint32 frame = r_u16(0x8009A5D4);
    return sub_8004D694((frame + 1) & 0xFFFF, controller, mask, 1, 0);
}

static uint32 level_pause_direction(void)
{
    uint32 controller;
    if (level_pause_button(0x8000) || level_pause_button(0x2000))
        return 1;
    controller = r_u32(0x8009A5F0);
    if (r_u8(0x80093B78 + controller)) {
        if (sub_800624CC(controller))
            return 1;
        controller = r_u32(0x8009A5F0);
        if (sub_80062544(controller))
            return 1;
    }
    return 0;
}

static void level_pause_sound(sint32 sound, uint32 volume, uint32 pitch)
{
    uint32 player = r_u32(0x8009D654);
    level_sub_80041CE8(0, sound, player, volume, 0, pitch, 0, 0, 0, 0, 0);
}

static void level_pause_text(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue)
{
    sub_8005F28C(text, x, y, red, green, blue, 0, 0xFFFFFFFF, 1, 1, 0);
}

static void level_pause_clear(void)
{
    uint32 handle = r_u32(0x8009A5C4);
    sub_8004EB98(handle);
    sub_8005F60C(1);
}

static void level_pause_background(void)
{
    uint32 handle = sub_8004E798(0, 0, 512, 240, 1, 109, 119, 82, 2, 0, 1);
    w_u32(0x8009A5C4, handle);
}

static void level_pause_copy_record(uint32 destination, uint32 source)
{
    uint32 a, b, c, d;
    a = r_u32(source); b = r_u32(source + 4u);
    c = r_u32(source + 8u); d = r_u32(source + 12u);
    w_u32(destination, a); w_u32(destination + 4u, b);
    w_u32(destination + 8u, c); w_u32(destination + 12u, d);
    a = r_u32(source + 16u); b = r_u32(source + 20u);
    c = r_u32(source + 24u); d = r_u32(source + 28u);
    w_u32(destination + 16u, a); w_u32(destination + 20u, b);
    w_u32(destination + 24u, c); w_u32(destination + 28u, d);
}

static void level_pause_capture(void)
{
    uint32 slot, count, destination;
    if (!r_u32(0x8009A61C)) {
        destination = 0x8009CD10;
        count = r_u32(0x80099ED0);
        w_u32(0x8009D310, count);
        for (;;) {
            count = r_u32(0x80099ED0);
            if ((sint32)count < 3)
                break;
            slot = count - 1;
            w_u32(0x80099ED0, slot);
            level_pause_copy_record(destination, 0x80099F4C + slot * 32);
            destination += 32;
        }
        w_u32(0x8009A61C, 1);
    }
    if (!r_u32(0x8009CC68)) {
        for (slot = 0; slot < 24; ++slot) {
            /* volume getter SDK binding remains TODO */
            spu_get_voice_volume_guest(slot, 0x8009CC80 + slot * 4, 0x8009CC82 + slot * 4);
            sub_8001D120((sint32)slot, 0x8009CCE0 + slot * 2);
            SpuSetVoiceVolume((sint32)slot, 0, 0);
            SpuSetVoicePitch((sint32)slot, 0);
        }
        w_u32(0x8009CC68, 1);
    }
    if (!r_u32(0x8009CC6C))
        w_u32(0x8009CC6C, 1);
}

static void level_pause_draw_menu(void)
{
    uint32 slot = 0u, y = 88u;
    level_pause_capture();
    level_pause_background();
    level_pause_text(0x8003C524u, 220u, 28u, 128u, 128u, 0u);
    level_pause_text(0x8003C52Cu, 148u, 48u, 128u, 128u, 128u);
    level_pause_text(0x8003C540u, 100u, 68u, 100u, 100u, 100u);
    /* unsigned 32-bit decimal needs at most ten digits and a terminator */
    snprintf((char *)psx_addr(0x8009D314, 11), 11, "%lu", (unsigned long)r_u32(0x80039CB8));
    level_pause_text(0x8009D314u, 416u, 68u, 128u, 96u, 20u);
    level_pause_text(0x8003C560u, 48u, 188u, 94u, 94u, 94u);
    if (r_u32(0x8009A600u) != 0u) {
        level_pause_text(0x8003C584u, 28u, 58u, 100u, 100u, 100u);
        w_u32(0x8009A604u, 1u);
    }
    while ((sint32)slot < (sint32)r_u32(0x80098620u)) {
        if (r_u32(0x800988DCu + slot * 4u) != 0u) {
            level_pause_text(0x8003C5ACu, 48u, y, 128u, 96u, 20u);
            level_pause_text(0x8003C5B0u, 48u, y, 128u, 0u, 0u);
        } else level_pause_text(0x8003C5ACu, 48u, y, 128u, 96u, 20u);
        level_pause_text(r_u32(0x80098904u + slot * 4u), 72u, y, 128u, 96u, 20u);
        ++slot; y += 16u;
    }
    if (r_u32(0x8009A5F4u) == 0u) {
        level_pause_text(0x8003C5B4u, 100u, 208u, 63u, 63u, 63u);
        level_pause_text(0x8003C5C0u, 388u, 208u, 128u, 64u, 64u);
    } else {
        level_pause_text(0x8003C5B4u, 100u, 208u, 128u, 64u, 64u);
        level_pause_text(0x8003C5C0u, 388u, 208u, 63u, 63u, 63u);
    }
}

static void level_pause_draw_confirmation(void)
{
    level_pause_background();
    level_pause_text(0x8003C5C0u, 232u, 68u, 128u, 96u, 20u);
    level_pause_text(0x8003C5C8u, 178u, 102u, 128u, 96u, 20u);
    level_pause_text(0x8003C560u, 48u, 188u, 94u, 94u, 94u);
    if (r_u32(0x8009A5ECu) == 0u) {
        level_pause_text(0x8003C5D8u, 310u, 136u, 128u, 64u, 64u);
        level_pause_text(0x8003C5DCu, 178u, 136u, 63u, 63u, 63u);
    } else {
        level_pause_text(0x8003C5D8u, 310u, 136u, 63u, 63u, 63u);
        level_pause_text(0x8003C5DCu, 178u, 136u, 128u, 64u, 64u);
    }
}

uint32 sub_800625BC(void)
{
    uint32 disconnected, pressed, value, handle, selection, controller;
    uint32 count, saved_count, source, destination, slot, voices;
    uint32 a, b, c, d;
    sint16 left, right;
    uint16 pitch;
    FUNCTION_MARKER(0x800625BC, "LEVEL.BIN");
    if (!sub_8004F700()) {
        if (r_u32(0x8009A5E0))
            goto paused;
        disconnected = r_u32(0x8009A600) != 0;
        if (disconnected)
            w_u32(0x8009A5F0, 0);
        value = r_u16(0x8009A5D4);
        pressed = sub_8004D694((value + 1) & 0xFFFF, 0, 0x800, 1, 0) != 0;
        if (pressed)
            w_u32(0x8009A5F0, 0);
        if (disconnected || pressed) {
            w_u32(0x8009CC78, !pressed);
            w_u32(0x8009CC7C, pressed ? 0 : 10);
            w_u32(0x8009A5E0, 1);
            w_u32(0x8009A5F4, 1);
            w_u32(0x8009A5EC, 1);
            level_pause_draw_menu();
        }
    }
    if (!r_u32(0x8009A5E0))
        return 0;
paused:
    if (!r_u32(0x8009A5E4)) {
        if (level_pause_direction()) {
            level_pause_sound(0x21, 0x10000, 0x10000);
            value = r_u32(0x8009A5F4);
            handle = r_u32(0x8009A5C4);
            w_u32(0x8009A5F4, value ^ 1);
            sub_8004EB98(handle);
            sub_8005F60C(1);
            level_pause_draw_menu();
        } else if (level_pause_button(0x40) || r_u32(0x8009A5E8)) {
            value = r_u32(0x8009A5FC);
            w_u32(0x8009A5E8, 1);
            if (!value) {
                level_pause_sound(0x13, 0x20000, 0x8000);
                w_u32(0x8009A5FC, 1);
            }
            controller = r_u32(0x8009A5F0);
            if (!(r_u32(0x80093B7C + controller * 4) & 0x40)) {
                selection = r_u32(0x8009A5F4);
                w_u32(0x8009A5FC, 0);
                w_u32(0x8009A5E8, 0);
                if (selection)
                    goto resume;
                w_u32(0x8009A5E4, 1);
                w_u32(0x8009A610, 0);
                w_u32(0x8009A614, 0);
            }
        } else if (!r_u32(0x8009CC78)) {
            count = r_u32(0x8009CC7C);
            w_u32(0x8009CC7C, count + 1);
            if ((sint32)count >= 10)
                w_u32(0x8009CC78, 1);
        } else if (level_pause_button(0x800)) {
            goto resume;
        }
        value = r_u32(0x8009A600);
        selection = r_u32(0x8009A604);
        if (value != selection) {
            level_pause_clear();
            level_pause_draw_menu();
        }
        if (r_u32(0x8009A600))
            return 0;
        w_u32(0x8009A604, 0);
        return 0;
    }
    if (!r_u32(0x8009A5F8)) {
        handle = r_u32(0x8009A5C4);
        w_u32(0x8009A5F8, 1);
        sub_8004EB98(handle);
        sub_8005F60C(1);
        level_pause_draw_confirmation();
        return 0;
    }
    if (level_pause_button(0x40) || r_u32(0x8009A5E8)) {
        value = r_u32(0x8009A5FC);
        w_u32(0x8009A5E8, 1);
        if (!value) {
            level_pause_sound(0x13, 0x20000, 0x8000);
            w_u32(0x8009A5FC, 1);
        }
        controller = r_u32(0x8009A5F0);
        if (r_u32(0x80093B7C + controller * 4) & 0x40)
            return 0;
        selection = r_u32(0x8009A5EC);
        w_u32(0x8009A5FC, 0);
        if (!selection) {
            handle = r_u32(0x8009A5C4);
            w_u32(0x8009A5F8, 0);
            sub_8004EB98(handle);
            sub_8005F60C(1);
            sub_8006450C();
            value = r_u32(0x8009C840);
            w_u32(0x8009C840, value | 0x60);
            return 1;
        }
        w_u32(0x8009A5E8, 0);
        goto resume;
    }
    if (level_pause_direction()) {
        level_pause_sound(0x21, 0x10000, 0x10000);
        value = r_u32(0x8009A5EC);
        handle = r_u32(0x8009A5C4);
        w_u32(0x8009A5EC, value ^ 1);
        sub_8004EB98(handle);
        sub_8005F60C(1);
        level_pause_draw_confirmation();
        return 0;
    }
    if (!r_u32(0x8009CC78)) {
        count = r_u32(0x8009CC7C);
        w_u32(0x8009CC7C, count + 1);
        if ((sint32)count >= 10)
            w_u32(0x8009CC78, 1);
        return 0;
    }
    if (!level_pause_button(0x800))
        return 0;
    goto resume;
resume:
    handle = r_u32(0x8009A5C4);
    saved_count = r_u32(0x8009D310);
    w_u32(0x8009A5F8, 0);
    sub_8004EB98(handle);
    sub_8005F60C(1);
    w_u32(0x8009A5E4, 0);
    w_u32(0x8009A5E0, 0);
    w_u32(0x8009A5E8, 0);
    w_u32(0x8009A610, 0);
    voices = r_u32(0x8009CC68);
    w_u32(0x8009A614, 0);
    if (voices) {
        for (slot = 0; slot < 24; ++slot) {
            left = r_s16(0x8009CC80 + slot * 4);
            right = r_s16(0x8009CC82 + slot * 4);
            SpuSetVoiceVolume((sint32)slot, (sint16)((uint16)left & 0x7FFF), (sint16)((uint16)right & 0x7FFF));
            pitch = r_u16(0x8009CCE0 + slot * 2);
            SpuSetVoicePitch((sint32)slot, pitch);
        }
        w_u32(0x8009CC68, 0);
    }
    if (r_u32(0x8009CC6C))
        w_u32(0x8009CC6C, 0);
    w_u32(0x80099ED0, 2);
    source = 0x8009CD10 + (saved_count - 3) * 32;
    for (;;) {
        count = r_u32(0x80099ED0);
        value = r_u32(0x8009D310);
        if ((sint32)count >= (sint32)value)
            break;
        destination = 0x80099F4C + count * 32;
        a = r_u32(source); b = r_u32(source + 4);
        c = r_u32(source + 8); d = r_u32(source + 12);
        w_u32(destination, a); w_u32(destination + 4, b);
        w_u32(destination + 8, c); w_u32(destination + 12, d);
        a = r_u32(source + 16); b = r_u32(source + 20);
        c = r_u32(source + 24); d = r_u32(source + 28);
        count = r_u32(0x80099ED0);
        source -= 32;
        w_u32(destination + 16, a); w_u32(destination + 20, b);
        w_u32(destination + 24, c); w_u32(destination + 28, d);
        w_u32(0x80099ED0, count + 1);
    }
    w_u32(0x8009A61C, 0);
    return 0;
}

void level_sub_80090D38(void)
{
    uint32 count, enabled, swapped, buffer;
    FUNCTION_MARKER(0x80090D38, "LEVEL.BIN");
    count = r_u32(0x8009A5C0);
    w_u32(0x8009A5C0, count + 1);
    enabled = r_u32(0x800AB8E0);
    swapped = r_u32(0x800AB8E4);
    if (!swapped && (enabled & 1)) {
        w_u32(0x800AB8E4, 1);
        w_u32(0x800AB8E0, 0);
        buffer = r_u32(0x8009C824) == 0;
        w_u32(0x8009C824, buffer);
        native_put_disp_env(0x8009A7A0 + buffer * 20);
    }
}

static void level_loading_bar(uint32 width)
{
    uint32 red, green, blue;
    PSX_RECT rectangle;
    red = r_u8(0x80039D27);
    green = r_u8(0x80039D28);
    blue = r_u8(0x80039D29);
    rectangle.x = 142;
    rectangle.y = 207;
    rectangle.w = (sint16)width;
    rectangle.h = 6;
    ClearImage(&rectangle, red, green, blue);
    DrawSync(0);
}

void sub_800640B4(void)
{
    uint32 flags, mode, first, second;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x800640B4, "LEVEL.BIN");
    if (!sub_8008B3D4()) {
        sub_8008B3DC();
        return;
    }
outer:
    flags = r_u32(0x8009C840);
    if (flags & 0xF1)
        goto exit_level;
level_check:
    flags = r_u32(0x8009C840);
    if (flags & 0xF9)
        goto change_level;
    sub_8006240C();
    level_loading_bar(60);
    level_sub_8006B894();
    level_loading_bar(180);
life_check:
    flags = r_u32(0x8009C840);
    if (flags & 0xF5)
        goto level_check;
    if (flags & 2) {
        sub_800624AC();
        first = r_u32(0x8003C5E0);
        second = r_u32(0x8003C5E4);
        rectangle.x = (sint16)first;
        rectangle.y = (sint16)(first >> 16);
        rectangle.w = (sint16)second;
        rectangle.h = (sint16)(second >> 16);
        ClearImage(&rectangle, 0, 0, 0);
        DrawSync(0);
    } else {
        level_sub_80061E14();
        level_loading_bar(241);
    }
    flags = r_u32(0x8009C840);
    if (flags & 0xF7)
        goto life_check;
frame_loop:
    if (!sub_800625BC()) {
        sub_800616D4();
        flags = r_u32(0x8009C840);
        if (flags & 0xF5)
            sub_800663B8();
    } else {
        level_sub_8004137C();
    }
    flags = r_u32(0x8009C840);
    if (!(flags & 0xF7))
        goto frame_loop;
    goto life_check;
change_level:
    flags = r_u32(0x8009C840);
    if (flags & 8)
        mode = 1;
    else if (flags & 4)
        mode = 4;
    else
        goto outer;
    sub_80062298(mode);
    flags = r_u32(0x8009C840);
    w_u32(0x8009C840, flags | 0x20);
    goto outer;
exit_level:
    flags = r_u32(0x8009C840);
    if (flags & 1) {
        sub_8008B3C4();
        mode = 3;
    } else if (flags & 0x10) {
        sub_8008B3CC();
        mode = 4;
    } else {
        if (!(flags & 0xC0))
            return;
        mode = 2;
    }
    sub_80062298(mode);
    flags = r_u32(0x8009C840);
    w_u32(0x8009C840, flags | 0x60);
}

void sub_800502B4(uint32 display, uint32 width, uint32 height, uint32 depth)
{
    uint32 secondary_x = 0, secondary_y = 0, first;
    sint32 geom_x, geom_y;
    FUNCTION_MARKER(0x800502B4, "LEVEL.BIN");
    printf("%s", (const char *)psx_addr(0x8003A390, 22));
    printf("%s", (const char *)psx_addr(0x8003A3A8, 20));
    w_u32(display + 8, depth);
    w_u32(display, width);
    w_u32(display + 4, height);
    sub_800501B8(display);
    printf("%s", (const char *)psx_addr(0x8003A3BC, 11));
    InitGeom();
    geom_x = r_s32(display); geom_y = r_s32(display + 4);
    SetGeomOffset(geom_x / 2, geom_y / 2);
    SetGeomScreen(r_s32(display + 8));
    if (r_u32(display + 4) == 480) {
        first = r_u32(display);
        if ((sint32)first < 321 && !r_u32(0x80097FD4)) secondary_x = first;
    } else {
        secondary_y = 240;
    }
    sub_800501CC(display, secondary_x, secondary_y);
    w_u32(0x8009C83C, 0);
    w_u32(0x8009C824, 0);
    w_u32(0x80097FCC, VSync(-1));
}

void level_sub_8007B780(void)
{
    static const uint32 first_names[5] = {0x8003D0D8u, 0x8003D068u, 0x8003D084u, 0x8003D0A0u, 0x8003D0BCu};
    static const uint32 second_names[5] = {0x8003D188u, 0x8003D118u, 0x8003D134u, 0x8003D150u, 0x8003D16Cu};
    uint32 first, second, name;
    FUNCTION_MARKER(0x8007B780u, "LEVEL.BIN");
    first = r_u32(0x800386D4u); second = r_u32(0x800386D8u);
    name = first_names[first >= 1u && first <= 4u ? first : 0u];
    printf("%s", (const char *)psx_addr(name, 27));
    name = r_u32(0x800386A8u) ? 0x8003D0F4u : 0x8003D108u;
    printf("%s", (const char *)psx_addr(name, name == 0x8003D0F4u ? 18 : 16));
    name = second_names[second >= 1u && second <= 4u ? second : 0u];
    printf("%s", (const char *)psx_addr(name, 27));
    name = r_u32(0x800386BCu) ? 0x8003D0F4u : 0x8003D108u;
    printf("%s", (const char *)psx_addr(name, name == 0x8003D0F4u ? 18 : 16));
}

void level_sub_8008EA70(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x8008EA70, "LEVEL.BIN");
    w_u32(0x800AB8C8, 0);
    w_u32(0x800AB8CC, 0);
    w_u32(0x800AB8D0, 0);
    for (slot = 0; slot < 5; ++slot) {
        level_sub_8008EDDC(slot);
        sub_8008EC14(slot);
    }
}

void sub_80060548(void)
{
    uint32 first = 0x800AD1C0, second = 0x800AD210, value;
    sint32 angle, cosine_a, sine_a, cosine_b, sine_b, x, y;
    FUNCTION_MARKER(0x80060548, "LEVEL.BIN");
    for (angle = 0; angle < 4096; angle += 1024)
    {
        cosine_a = rcos(angle + 512);
        sine_a = rsin(angle + 512);
        cosine_b = rcos(angle + 1536);
        sine_b = rsin(angle + 1536);
        w_u8(first + 3, 4);
        w_u8(first + 7, 0x20);
        w_u8(second + 3, 4);
        w_u8(second + 7, 0x20);
        w_u8(first + 4, 64);
        w_u8(first + 5, 0);
        w_u8(first + 6, 0);
        w_u8(second + 4, 64);
        w_u8(second + 5, 0);
        w_u8(second + 6, 0);
        value = r_u8(first + 7);
        w_u8(first + 7, value | 2);
        value = r_u8(second + 7);
        w_u16(second + 8, 60);
        w_u8(second + 7, value | 2);
        w_u16(first + 8, 60);
        w_u16(second + 10, 44);
        w_u16(first + 10, 44);
        x = ((sine_a * 20) >> 12) * 2 + 60;
        w_u16(second + 12, x);
        w_u16(first + 12, x);
        y = 44 - ((cosine_a * 20) >> 12);
        w_u16(second + 14, y);
        w_u16(first + 14, y);
        x = ((sine_b * 20) >> 12) * 2 + 60;
        y = 44 - ((cosine_b * 20) >> 12);
        w_u16(second + 16, x);
        w_u16(first + 16, x);
        w_u16(second + 18, y);
        w_u16(first + 18, y);
        first += 20;
        second += 20;
    }
}
