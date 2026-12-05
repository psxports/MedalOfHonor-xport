#include <stdlib.h>
#include <string.h>
#include "game_draft_signatures.h"
#include "game_level_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include "batch.h"
static uint32 model_owner(uint32 render);

static uint32 model_control_word(const PsxGteSnapshot *snapshot, uint32 index)
{
    uint32 element = index * 2u;
    if (index < 4u) return (uint32)(uint16)snapshot->rotation.m[element / 3u][element % 3u]
        | ((uint32)(uint16)snapshot->rotation.m[(element + 1u) / 3u][(element + 1u) % 3u] << 16u);
    if (index == 4u) return (uint32)(sint32)snapshot->rotation.m[2][2];
    return (uint32)snapshot->translation[index - 5u];
}

uint32 sub_80080480(uint32 render, sint32 *depth_out, uint32 direct)
{
    uint32 handle, owner, parent, data, rotated = 0, stack, address, index;
    uint32 first, second, depth;
    uint16 size_x, size_y, size_z, selected;
    sint32 bound_y, bound_z, level;
    FUNCTION_MARKER(0x80080480, "LEVEL.BIN");
    if (direct) {
        *depth_out = 0;
        return 0;
    }
    handle = r_u32(render + 0x54);
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    if (owner) {
        parent = r_u32(render + 0x58);
        if (!parent) {
            handle = r_u32(render + 0x54);
            owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
            parent = r_u32(owner + 0x100);
        }
        if (r_u32(parent + 0x74)) {
            data = r_u32(render + 8);
            w_u32(0x8009E8E0, parent);
        } else {
            data = r_u32(parent + 8);
            rotated = 1;
        }
    } else data = r_u32(render + 8);
    bound_y = r_s16(data + 0x3E);
    bound_z = r_s16(data + 0x40);
    size_z = r_u16(data + 0x40);
    size_x = r_u16(data + 0x3C);
    size_y = r_u16(data + 0x3E);
    selected = bound_y < bound_z ? size_z : size_y;
    if ((sint16)size_x >= (sint16)selected) selected = size_x;
    level = (sint16)selected - 2;
    if (level < 0) level = 0;
    if (rotated) {
        stack = r_u32(0x8009D320);
        address = 0x8009D324 + stack;
        for (index = 0; index < 8; index += 2) {
            first = xport_gte_read_control(index);
            second = xport_gte_read_control(index + 1);
            w_u32(address + index * 4, first);
            w_u32(address + (index + 1) * 4, second);
        }
        handle = r_u32(render + 0x54);
        w_u32(0x8009D320, stack + 32);
        owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
        sub_8008D850(owner);
    }
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    depth = xport_gte_read_data(19);
    if (rotated) {
        stack = r_u32(0x8009D320) - 32;
        address = 0x8009D324 + stack;
        second = r_u32(address + 4);
        w_u32(0x8009D320, stack);
        first = r_u32(address);
        xport_gte_write_control(0, first);
        xport_gte_write_control(1, second);
        for (index = 2; index < 8; index += 2) {
            second = r_u32(address + (index + 1) * 4);
            first = r_u32(address + index * 4);
            xport_gte_write_control(index, first);
            xport_gte_write_control(index + 1, second);
        }
    }
    depth -= 1u << (((uint32)level + 9) & 31);
    *depth_out = (sint32)depth;
    if ((sint32)depth < 0) *depth_out = 0;
    return (uint32)level;
}

static void model_project(uint32 point)
{
    xport_gte_write_data(0u, r_u32(point)); xport_gte_write_data(1u, r_u32(point + 4u));
    xport_gte_execute(0x180001u);
}

static void model_store_projection(uint32 point)
{
    uint32 flags;
    flags = xport_gte_read_flag();
    if ((flags & 0x80020000u) == 0x80000000u) w_u16(point + 4u, 0xFFFFu);
    else {
        w_u32(point, xport_gte_read_data(14u)); w_u32(point + 4u, xport_gte_read_data(19u));
    }
}

static void model_depth_bounds(uint32 point, uint32 *minimum, uint32 *maximum)
{
    sint32 depth = (sint16)r_u16(point + 4u);
    uint32 bits = r_u16(point + 4u);
    if (depth != -1) {
        if (depth < (sint16)*minimum) *minimum = bits;
        if ((sint16)*maximum < depth) *maximum = bits;
    }
}

uint32 sub_80080DD4(uint32 model, uint32 ordering, uint32 index, uint32 temporary)
{
    uint32 format, polygons, source, vertex_data, limit, packet, table, count, code, kind;
    uint32 stack, saved, control, even, odd, group, first_base, second_base, third_base, offset1, offset2, offset3, value, scene;
    uint32 previous, vertex, iteration, minimum = 32767, maximum = 0xFFFF8000, shift, bucket_min = 1;
    uint32 handle, related, records, first, second, third, bucket, color1, color2, color3, emitted = 0, tag;
    sint32 depth;
    FUNCTION_MARKER(0x80080DD4, "LEVEL.BIN");
    if (!r_u32(model + 0x88)) return 0;
    kind = r_u32(0x8009C83C);
    source = r_u32(model + 0x74);
    format = r_u32(model + 0x84);
    polygons = r_u32(model + 0x7C);
    source = r_u32(source + 4);
    source = r_u32(source + 4);
    vertex_data = r_u32(model + 0x80);
    packet = sub_80053BD4(kind, &limit);
    count = r_u32(polygons + 4);
    limit -= 40;
    table = packet + count * 40;
    if (table > limit) return 0;
    code = r_u32(model + 0x68) ? 0x36 : 0x34;
    if (table + r_u32(vertex_data + 4) * 16 > limit) return 0;
    stack = r_u32(0x8009D320);
    saved = 0x8009D324 + stack;
    for (control = 0; control < 8; control += 2) {
        even = xport_gte_read_control(control);
        odd = xport_gte_read_control(control + 1);
        w_u32(saved + control * 4, even);
        w_u32(saved + (control + 1) * 4, odd);
    }
    w_u32(0x8009D320, stack + 32);
    sub_80084718(model, format, source, table);
    stack = r_u32(0x8009D320) - 32;
    saved = 0x8009D324 + stack;
    odd = r_u32(saved + 4);
    w_u32(0x8009D320, stack);
    even = r_u32(saved);
    xport_gte_write_control(0, even);
    xport_gte_write_control(1, odd);
    for (control = 2; control < 8; control += 2) {
        odd = r_u32(saved + (control + 1) * 4);
        even = r_u32(saved + control * 4);
        xport_gte_write_control(control, even);
        xport_gte_write_control(control + 1, odd);
    }
    previous = r_u32(table);
    xport_gte_write_data(0, r_u32(previous));
    xport_gte_write_data(1, r_u32(previous + 4));
    xport_gte_execute(0x180001);
    model_store_projection(previous);
    vertex = previous + 8;
    xport_gte_write_data(0, r_u32(vertex));
    xport_gte_write_data(1, r_u32(vertex + 4));
    xport_gte_execute(0x180001);
    iteration = 1;
    while ((sint32)iteration < (sint32)(r_u32(0x1F8003FC) - 1))
    {
        model_depth_bounds(previous, &minimum, &maximum);
        model_store_projection(vertex);
        previous = vertex;
        vertex += 8;
        xport_gte_write_data(0, r_u32(vertex));
        xport_gte_write_data(1, r_u32(vertex + 4));
        xport_gte_execute(0x180001);
        iteration++;
    }
    model_depth_bounds(previous, &minimum, &maximum);
    model_store_projection(vertex);
    model_depth_bounds(vertex, &minimum, &maximum);
    shift = 4;
    if (!temporary)
    {
        bucket_min = 2;
        shift = (uint32)(((sint32)(sint16)maximum - (sint32)(sint16)minimum) >> 9);
    }
    handle = r_u32(model + 0x54);
    records = r_u32(polygons);
    related = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    for (iteration = 0; (sint32)iteration < (sint32)count; iteration++, records += 28)
    {
        group = r_u8(records + 23);
        offset1 = r_u8(records + 22);
        first_base = r_u32(table + group * 4);
        group = r_u8(records + 25);
        first = first_base + offset1 * 8;
        offset2 = r_u8(records + 24);
        second_base = r_u32(table + group * 4);
        group = r_u8(records + 27);
        second = second_base + offset2 * 8;
        offset3 = r_u8(records + 26);
        third_base = r_u32(table + group * 4);
        third = third_base + offset3 * 8;
        if (r_s16(first + 4) < 0 || r_s16(second + 4) < 0 || r_s16(third + 4) < 0) continue;
        first_base = r_u32(first);
        second_base = r_u32(second);
        third_base = r_u32(third);
        xport_gte_write_data(12, first_base);
        xport_gte_write_data(14, third_base);
        xport_gte_write_data(13, second_base);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) <= 0) continue;
        first_base = r_u16(first + 4);
        second_base = r_u16(second + 4);
        third_base = r_u16(third + 4);
        xport_gte_write_data(17, first_base);
        xport_gte_write_data(18, second_base);
        xport_gte_write_data(19, third_base);
        xport_gte_execute(0x158002D);
        depth = (sint32)(xport_gte_read_data(7) << 2);
        if (!temporary)
        {
            if (depth < (sint16)minimum) depth = (sint16)minimum;
            depth = (sint32)((uint32)depth - (uint32)(sint32)(sint16)minimum);
        }
        bucket = (uint32)(depth >> (shift & 31));
        color1 = r_u32(records);
        color2 = r_u32(records + 4);
        color3 = r_u32(records + 8);
        scene = r_u32(0x8009CC64);
        value = r_u32(first);
        depth = r_s16(scene + 0xCC);
        w_u32(packet + 8, value);
        w_u32(packet + 20, r_u32(second));
        w_u32(packet + 32, r_u32(third));
        if (!depth)
        {
            w_u32(packet + 4, r_u32(records));
            w_u32(packet + 16, r_u32(records + 4));
            w_u32(packet + 28, r_u32(records + 8));
        }
        else
        {
            xport_gte_write_data(20, color1);
            xport_gte_write_data(21, color2);
            xport_gte_write_data(22, color3);
            xport_gte_write_data(6, color3);
            xport_gte_execute(0xF8002A);
            w_u32(packet + 4, xport_gte_read_data(20));
            w_u32(packet + 16, xport_gte_read_data(21));
            w_u32(packet + 28, xport_gte_read_data(22));
        }
        w_u8(packet + 3, 9);
        w_u8(packet + 7, (uint8)code);
        w_u32(packet + 12, r_u32(records + 12));
        w_u32(packet + 24, r_u32(records + 16));
        w_u16(packet + 36, r_u16(records + 20));
        if (related) bucket -= 15;
        if ((sint32)bucket < (sint32)bucket_min) bucket = bucket_min;
        if ((sint32)bucket >= 512) bucket = 511;
        emitted++;
        tag = ordering + bucket * 4;
        first_base = r_u32(packet);
        second_base = r_u32(tag);
        w_u32(packet, (first_base & 0xFF000000) | (second_base & 0xFFFFFF));
        value = packet & 0xFFFFFF;
        second_base = r_u32(tag);
        packet += 40;
        w_u32(tag, (second_base & 0xFF000000) | value);
    }
    tag = r_u16(model + 0xAA);
    w_u32(0x1F8003FC, minimum | (maximum << 16));
    w_u16(model + 0xA8, (uint16)minimum);
    w_u32(model + 0xAC, shift);
    w_u16(model + 0xAA, (uint16)((tag & 0x8000) | maximum));
    sub_80053BF4(packet);
    return (sint32)emitted > 0;
}

uint32 sub_800814C4(uint32 model, uint32 ordering, uint32 index, uint32 temporary)
{
    uint32 format, polygons, source, vertex_data, limit, packet, table, count, code, kind;
    uint32 stack, saved, control, even, odd, group, first_base, second_base, third_base, offset1, offset2, offset3, value, scene;
    uint32 previous, vertex, iteration, minimum = 32767, maximum = 0xFFFF8000, shift, bucket_min = 1;
    uint32 handle, related, records, first, second, third, bucket, color1, color2, color3, emitted = 0, tag;
    uint32 factor, products[9];
    sint32 depth;
    FUNCTION_MARKER(0x800814C4, "LEVEL.BIN");
    if (!r_u32(model + 0x88)) return 0;
    kind = r_u32(0x8009C83C);
    source = r_u32(model + 0x74);
    format = r_u32(model + 0x84);
    polygons = r_u32(model + 0x7C);
    source = r_u32(source + 4);
    vertex_data = r_u32(model + 0x80);
    source = r_u32(source + 4);
    packet = sub_80053BD4(kind, &limit);
    count = r_u32(polygons + 4);
    limit -= 40;
    table = packet + count * 40;
    if (table > limit) return 0;
    code = r_u32(model + 0x68) ? 0x36 : 0x34;
    if (table + r_u32(vertex_data + 4) * 16 > limit) return 0;
    stack = r_u32(0x8009D320);
    saved = 0x8009D324 + stack;
    for (control = 0; control < 6; control += 2) {
        even = xport_gte_read_control(control);
        odd = xport_gte_read_control(control + 1);
        w_u32(saved + control * 4, even);
        w_u32(saved + (control + 1) * 4, odd);
    }
    even = xport_gte_read_control(6);
    odd = xport_gte_read_control(7);
    w_u32(saved + 28, odd);
    w_u32(0x8009D320, stack + 32);
    w_u32(saved + 24, even);
    sub_80084718(model, format, source, table);
    stack = r_u32(0x8009D320) - 32;
    saved = 0x8009D324 + stack;
    odd = r_u32(saved + 4);
    w_u32(0x8009D320, stack);
    even = r_u32(saved);
    xport_gte_write_control(0, even);
    xport_gte_write_control(1, odd);
    for (control = 2; control < 8; control += 2) {
        odd = r_u32(saved + (control + 1) * 4);
        even = r_u32(saved + control * 4);
        xport_gte_write_control(control, even);
        xport_gte_write_control(control + 1, odd);
    }
    previous = r_u32(table);
    xport_gte_write_data(0, r_u32(previous));
    xport_gte_write_data(1, r_u32(previous + 4));
    xport_gte_execute(0x180001);
    model_store_projection(previous);
    vertex = previous + 8;
    xport_gte_write_data(0, r_u32(vertex));
    xport_gte_write_data(1, r_u32(vertex + 4));
    xport_gte_execute(0x180001);
    iteration = 1;
    while ((sint32)iteration < (sint32)(r_u32(0x1F8003FC) - 1))
    {
        model_depth_bounds(previous, &minimum, &maximum);
        model_store_projection(vertex);
        previous = vertex;
        vertex += 8;
        xport_gte_write_data(0, r_u32(vertex));
        xport_gte_write_data(1, r_u32(vertex + 4));
        xport_gte_execute(0x180001);
        iteration++;
    }
    model_depth_bounds(previous, &minimum, &maximum);
    model_store_projection(vertex);
    model_depth_bounds(vertex, &minimum, &maximum);
    shift = 4;
    if (!temporary)
    {
        bucket_min = 2;
        shift = (uint32)(((sint32)(sint16)maximum - (sint32)(sint16)minimum) >> 9);
    }
    handle = r_u32(model + 0x54);
    records = r_u32(polygons);
    related = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    for (iteration = 0; (sint32)iteration < (sint32)count; iteration++, records += 28)
    {
        group = r_u8(records + 23);
        offset1 = r_u8(records + 22);
        first_base = r_u32(table + group * 4);
        group = r_u8(records + 25);
        first = first_base + offset1 * 8;
        offset2 = r_u8(records + 24);
        second_base = r_u32(table + group * 4);
        group = r_u8(records + 27);
        second = second_base + offset2 * 8;
        offset3 = r_u8(records + 26);
        third_base = r_u32(table + group * 4);
        third = third_base + offset3 * 8;
        if (r_s16(first + 4) < 0 || r_s16(second + 4) < 0 || r_s16(third + 4) < 0) continue;
        first_base = r_u32(first);
        second_base = r_u32(second);
        third_base = r_u32(third);
        xport_gte_write_data(12, first_base);
        xport_gte_write_data(14, third_base);
        xport_gte_write_data(13, second_base);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) <= 0) continue;
        first_base = r_u16(first + 4);
        second_base = r_u16(second + 4);
        third_base = r_u16(third + 4);
        xport_gte_write_data(17, first_base);
        xport_gte_write_data(18, second_base);
        xport_gte_write_data(19, third_base);
        xport_gte_execute(0x158002D);
        depth = (sint32)(xport_gte_read_data(7) << 2);
        if (!temporary)
        {
            if (depth < (sint16)minimum) depth = (sint16)minimum;
            depth = (sint32)((uint32)depth - (uint32)(sint32)(sint16)minimum);
        }
        bucket = (uint32)(depth >> (shift & 31));
        color1 = r_u32(records);
        color2 = r_u32(records + 4);
        color3 = r_u32(records + 8);
        scene = r_u32(0x8009CC64);
        value = r_u32(first);
        factor = r_u32(model + 0x6C);
        depth = r_s16(scene + 0xCC);
        w_u32(packet + 8, value);
        w_u32(packet + 20, r_u32(second));
        w_u32(packet + 32, r_u32(third));
        if (!depth)
        {
            w_u32(packet + 4, r_u32(records));
            w_u32(packet + 16, r_u32(records + 4));
            w_u32(packet + 28, r_u32(records + 8));
        }
        else
        {
            xport_gte_write_data(20, color1);
            xport_gte_write_data(21, color2);
            xport_gte_write_data(22, color3);
            xport_gte_write_data(6, color3);
            xport_gte_execute(0xF8002A);
            w_u32(packet + 4, xport_gte_read_data(20));
            w_u32(packet + 16, xport_gte_read_data(21));
            w_u32(packet + 28, xport_gte_read_data(22));
        }
        w_u8(packet + 3, 9);
        w_u8(packet + 7, (uint8)code);
        w_u32(packet + 12, r_u32(records + 12));
        w_u32(packet + 24, r_u32(records + 16));
        w_u16(packet + 36, r_u16(records + 20));
        if (factor != 128)
        {
            products[0] = r_u8(packet + 4) * factor;
            products[1] = r_u8(packet + 5) * factor;
            products[2] = r_u8(packet + 6) * factor;
            products[3] = r_u8(packet + 16) * factor;
            products[4] = r_u8(packet + 17) * factor;
            products[5] = r_u8(packet + 18) * factor;
            products[6] = r_u8(packet + 28) * factor;
            products[7] = r_u8(packet + 29) * factor;
            w_u8(packet + 4, (uint8)(products[0] >> 7));
            w_u8(packet + 5, (uint8)(products[1] >> 7));
            products[8] = r_u8(packet + 30) * factor;
            w_u8(packet + 16, (uint8)(products[3] >> 7));
            w_u8(packet + 6, (uint8)(products[2] >> 7));
            w_u8(packet + 17, (uint8)(products[4] >> 7));
            w_u8(packet + 18, (uint8)(products[5] >> 7));
            w_u8(packet + 28, (uint8)(products[6] >> 7));
            w_u8(packet + 29, (uint8)(products[7] >> 7));
            w_u8(packet + 30, (uint8)(products[8] >> 7));
        }
        if (related) bucket -= 15;
        if ((sint32)bucket < (sint32)bucket_min) bucket = bucket_min;
        if ((sint32)bucket >= 512) bucket = 511;
        emitted++;
        tag = ordering + bucket * 4;
        first_base = r_u32(packet);
        second_base = r_u32(tag);
        w_u32(packet, (first_base & 0xFF000000) | (second_base & 0xFFFFFF));
        value = packet & 0xFFFFFF;
        second_base = r_u32(tag);
        packet += 40;
        w_u32(tag, (second_base & 0xFF000000) | value);
    }
    tag = r_u16(model + 0xAA);
    w_u32(0x1F8003FC, minimum | (maximum << 16));
    w_u16(model + 0xA8, (uint16)minimum);
    w_u32(model + 0xAC, shift);
    w_u16(model + 0xAA, (uint16)((tag & 0x8000) | maximum));
    sub_80053BF4(packet);
    return (sint32)emitted > 0;
}

static sint32 model_divide(uint32 numerator, sint32 denominator)
{
    if (!denominator) xport_mips_break(7);
    if (denominator == -1 && numerator == 0x80000000) xport_mips_break(6);
    return (sint32)numerator / denominator;
}

uint32 sub_8001BC68(uint32 input)
{
    FUNCTION_MARKER(0x8001BC68u, "SLUS_009.74");
    return SquareRoot12PSX(input, 0x8003440Cu);
}

static void model_blend(uint32 previous, uint32 current, uint32 output, uint32 count, uint32 mode, uint32 transition_blend)
{
    uint32 index, axis, sum, word, negative, angle, portion, weight_previous, weight_current;
    sint32 a[4], b[4], dot, tolerance, root, value;
    for (index = 0; index < count; ++index, previous += 8, current += 8, output += 8) {
        a[0] = r_s16(previous); b[0] = r_s16(current);
        if (mode == 1) {
            if (transition_blend) {
                b[1] = r_s16(current + 2); a[1] = r_s16(previous + 2);
            } else {
                a[1] = r_s16(previous + 2); b[1] = r_s16(current + 2);
            }
            a[2] = r_s16(previous + 4); b[2] = r_s16(current + 4);
            b[3] = r_s16(current + 6); a[3] = r_s16(previous + 6);
        } else {
            for (axis = 1; axis < 4; ++axis) {
                a[axis] = r_s16(previous + axis * 2);
                b[axis] = r_s16(current + axis * 2);
            }
        }
        sum = 0x800;
        for (axis = 0; axis < 4; ++axis) sum += (uint32)a[axis] * (uint32)b[axis];
        dot = (sint32)sum >> 12; negative = (uint32)dot >> 31;
        tolerance = r_s32(0x8009EAB0);
        if (dot >= (sint32)(0x1000 - (uint32)tolerance) && dot <= (sint32)(0x1000 + (uint32)tolerance)) {
            for (axis = 0; axis < 4; ++axis)
                w_u16(output + axis * 2, (uint16)(mode == 1 ? a[axis] : b[axis]));
            continue;
        }
        if (negative) dot = 0 - (uint32)dot;
        if ((sint32)(0x1000 - (uint32)dot) < r_s32(0x8009EAAC)) {
            for (axis = 0; axis < 4; ++axis) {
                if (mode == 1) {
                    word = negative ? 0 - (uint32)a[axis] - (uint32)b[axis] : (uint32)b[axis] - (uint32)a[axis];
                    value = (uint32)a[axis] + (uint32)((sint32)(word + 2) >> 2);
                } else if (mode == 2) {
                    word = negative ? (uint32)a[axis] - (uint32)b[axis] : (uint32)a[axis] + (uint32)b[axis];
                    value = (sint32)(word + 1) >> 1;
                } else if (negative) value = ((sint32)((uint32)a[axis] + (uint32)b[axis] + 2) >> 2) - b[axis];
                else value = b[axis] + ((a[axis] - b[axis] + 2) >> 2);
                w_u16(output + axis * 2, (uint16)value);
            }
            continue;
        }
        word = 0x1000800 - (uint32)dot * (uint32)dot;
        root = SquareRoot12PSX((sint32)word >> 12, 0x8003440C);
        angle = ratan2(root, dot);
        portion = (sint32)(angle + (mode == 2 ? 1 : 2)) >> (mode == 2 ? 1 : 2);
        word = rsin((sint32)(angle - portion));
        weight_previous = model_divide(word << 17, root);
        word = rsin((sint32)portion);
        weight_current = model_divide(word << 17, root);
        if (negative) weight_current = 0 - weight_current;
        for (axis = 0; axis < 4; ++axis) {
            word = mode == 3 ? weight_current * (uint32)a[axis] + weight_previous * (uint32)b[axis]
                : weight_previous * (uint32)a[axis] + weight_current * (uint32)b[axis];
            w_u16(output + axis * 2, (uint16)((sint32)(word + 0x10000) >> 17));
        }
    }
}

void level_sub_80085648(uint32 object, uint32 render)
{
    sint32 frame, animation, prior_frame, transition, override_frame, elapsed, position[3], old;
    uint32 count, current, previous, output, table, packed, axis, old_bits;
    FUNCTION_MARKER(0x80085648, "LEVEL.BIN");

    frame = r_s16(render + 0x5E); animation = r_s16(render + 0x5C);
    prior_frame = r_s16(render + 0x60); transition = r_s16(render + 0x3E);
    if (animation < 0) { w_u16(render + 0x62, 0xFFFF); w_u16(render + 0x64, 0xFFFF); return; }
    if (!transition && animation == r_s16(render + 0x62) && frame == r_s16(render + 0x64)) return;
    if (transition > 0 && r_s16(render + 0x62) != -1) {
        table = r_u32(r_u32(r_u32(render + 0x78) + (uint32)animation * 4) + 4);
        current = r_u32(render + 0x88); count = r_u8(table + (uint32)frame * 20 + 15);
        if (!current) {
            current = level_sub_8008492C(render, animation, frame, r_u32(render + 0x90));
            w_u32(render + 0x88, current); return;
        }
        override_frame = r_s16(render + 0x40); frame = override_frame >= 0 ? override_frame : prior_frame;
        w_u32(render + 0x34, animation); w_u32(render + 0x38, frame);
        current = level_sub_8008492C(render, animation, frame, 0x8009EAC0);
        for (axis = 0; axis < 3; ++axis) {
            table = r_u32(r_u32(r_u32(render + 0x78) + (uint32)animation * 4) + 4);
            packed = r_u32(table + (uint32)frame * 20 + 4);
            position[axis] = axis == 0 ? (sint32)(packed << 22) >> 22
                : axis == 1 ? (sint32)(packed << 11) >> 21 : (sint32)(packed << 1) >> 22;
        }
        elapsed = 4 - transition;
        if (!elapsed) {
            previous = r_u32(render + 0x8C);
            old_bits = r_u16(render + 0xA0);
            w_u32(render + 0x88, previous);
            w_u16(render + 0x98, old_bits);
            for (axis = 1; axis < 3; ++axis) w_u16(render + 0x98 + axis * 2, r_u16(render + 0xA0 + axis * 2));
        } else if (elapsed >= 1 && elapsed <= 3) {
            previous = r_u32(render + 0x8C); output = r_u32(render + 0x90);
            model_blend(previous, current, output, count, elapsed, 1);
            w_u32(render + 0x88, r_u32(render + 0x90));
            for (axis = 0; axis < 3; ++axis) {
                old = r_s16(render + 0xA0 + axis * 2);
                if (elapsed == 3) {
                    w_u16(render + 0x98 + axis * 2, (uint16)(position[axis] - ((position[axis] - old) >> 2)));
                } else {
                    old_bits = r_u16(render + 0xA0 + axis * 2);
                    w_u16(render + 0x98 + axis * 2, (uint16)(old_bits + (uint32)((position[axis] - old) >> (elapsed == 2 ? 1 : 2))));
                }
            }
        }
    } else {
        if (transition > 0) w_u16(render + 0x3E, 0);
        current = level_sub_8008492C(render, animation, frame, r_u32(render + 0x90));
        w_u32(render + 0x88, current);
    }
    w_u16(render + 0x62, (uint16)animation); w_u16(render + 0x64, (uint16)frame);
}

uint32 level_sub_8008492C(uint32 render, uint32 animation, uint32 frame, uint32 output)
{
    uint32 model, record, count, offsets, first, last, mode, payload, table, current, second;
    sint32 difference;
    FUNCTION_MARKER(0x8008492C, "LEVEL.BIN");
    model = r_u32(r_u32(render + 0x78) + animation * 4);
    record = r_u32(model + 4) + frame * 20;
    offsets = r_u8(record + 14); count = r_u8(record + 15);
    first = frame - (offsets & 15); last = frame + (offsets >> 4);
    payload = r_u32(record + 16);
    difference = (sint32)(last - first);
    if (payload) mode = 0;
    else if (difference == 2 || difference == -2) mode = 2;
    else {
        mode = frame - first;
        if ((sint32)mode < 0) mode = 0 - mode;
    }
    if (!mode) level_sub_800847CC(r_u32(record + 16), output, count);
    else {
        table = r_u32(model + 4); second = table + last * 20;
        current = level_sub_800847CC(r_u32(table + first * 20 + 16), 0x1F800000, count);
        level_sub_800847CC(r_u32(second + 16), current, count);
        if (mode >= 1 && mode <= 3) model_blend(0x1F800000, current, output, count, mode, 0);
    }
    return output;
}

static void model_unpack_first(uint32 a, uint32 b, uint32 output)
{
    uint32 combined = (uint32)((sint32)((uint32)((sint32)b >> 12) << 28u) >> 20)
        | ((a >> 12u) & 0xF0u) | (a & 15u);
    w_u16(output + 6u, (uint16)((uint32)((sint32)a >> 20) << 1u));
    w_u16(output, (uint16)((uint32)((sint32)(a << 16u) >> 20) << 1u));
    w_u16(output + 2u, (uint16)((sint32)(b << 20u) >> 19));
    w_u16(output + 4u, (uint16)(combined << 1u));
}

uint32 level_sub_800847CC(uint32 input, uint32 output, uint32 count)
{
    sint32 pairs;
    uint32 a, b, c, combined;
    FUNCTION_MARKER(0x800847CCu, "LEVEL.BIN");
    pairs = (sint32)count >> 1;
    while (pairs > 0) {
        count -= 2u; b = r_u32(input + 4u); c = r_u32(input + 8u); a = r_u32(input);
        input += 12u; --pairs;
        model_unpack_first(a, b, output);
        combined = ((uint32)((sint32)c >> 28) << 8u) | ((c & 15u) << 4u) | ((b >> 16u) & 15u);
        w_u16(output + 14u, (uint16)((uint32)((sint32)(c << 16u) >> 20) << 1u));
        w_u16(output + 8u, (uint16)((uint32)((sint32)b >> 20) << 1u));
        w_u16(output + 10u, (uint16)((uint32)((sint32)(c << 4u) >> 20) << 1u));
        w_u16(output + 12u, (uint16)(combined << 1u));
        output += 16u;
    }
    if (count & 1u) {
        a = r_u32(input); b = r_u32(input + 4u);
        model_unpack_first(a, b, output); output += 8u;
    }
    return output;
}

static uint32 effect_actor(uint32 effect)
{
    uint32 handle = r_u32(effect + 0x18u);
    return handle ? r_u32(0x8009D678u + (handle & 0xFFFFu) * 4u) : 0u;
}

static uint32 model_owner(uint32 render)
{
    uint32 handle = r_u32(render + 0x54u);
    return handle ? r_u32(0x8009D678u + (handle & 0xFFFFu) * 4u) : 0u;
}

uint32 sub_80082948(uint32 model, uint32 draw, uint32 index, uint32 mode)
{
    uint32 handle, owner, linked, ordering, flags, temporary = 0, result;
    uint32 maximum_bits, minimum_bits, special, offset, bucket, previous, next, last;
    sint32 minimum, range, step, base;
    FUNCTION_MARKER(0x80082948, "LEVEL.BIN");
    handle = r_u32(model + 0x54);
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    if (owner) {
        linked = r_u32(model + 0x58);
        if (!linked) {
            handle = r_u32(model + 0x54);
            owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
            linked = r_u32(owner + 0x100);
        }
        flags = r_u32(linked + 4);
        ordering = r_u32(linked + index * 4 + 0x4C);
        if (!(flags & 0x20)) {
            ClearOTagR((uint32 *)psx_addr(ordering, 2048), 512);
            flags = r_u32(linked + 4);
            w_u32(linked + 4, flags | 0x20);
        }
    } else {
        ordering = r_u32(model + index * 4 + 0x4C);
        if (!ordering) {
            temporary = 1;
            ordering = draw;
        } else {
            flags = r_u32(model + 4);
            if (!(flags & 0x20)) {
                ClearOTagR((uint32 *)psx_addr(ordering, 2048), 512);
                flags = r_u32(model + 4);
                w_u32(model + 4, flags | 0x20);
            }
        }
    }
    if (r_u32(model + 0x6C) == 128)
        result = sub_80080DD4(model, ordering, index, temporary) != 0;
    else
        result = sub_800814C4(model, ordering, index, temporary) != 0;
    if (temporary || !result) return result;
    handle = r_u32(model + 0x54);
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    if (owner) return result;
    maximum_bits = r_u16(0x1F8003FE);
    minimum = r_s16(0x1F8003FC);
    minimum_bits = r_u16(0x1F8003FC);
    range = ((sint16)maximum_bits - minimum) >> 4;
    step = range < 2 ? 511 : 511 / range;
    special = r_u32(0x8009D654);
    special = r_u32(special + 0x100);
    base = (sint16)minimum_bits >> 4;
    if (model == special) {
        sub_80013F98(draw + 4, ordering + 0x7FC, ordering);
        return result;
    }
    if (base < 2) base = 2;
    step = (sint16)step;
    offset = 0;
    while ((sint32)offset < 512) {
        bucket = base < 511 ? base : 511;
        previous = offset ? offset - 1 : 0;
        next = offset + (uint32)step;
        if ((sint32)(next - 1) < 511)
            last = ordering + next * 4 - 4;
        else
            last = ordering + 0x7FC;
        sub_80013F98(draw + bucket * 4, last, ordering + previous * 4);
        base = bucket + 1;
        offset += (uint32)step;
    }
    return result;
}

uint32 sub_800824D0(uint32 render, uint32 ordering_table, uint32 buffer_index, uint32 shade)
{
    uint32 actor, owner, alternate = 0u, direct = 0u, table, visible = 0u, result, model, scale, index, step, target, first;
    sint32 depth = 0xFFFF, candidate, near_depth, maximum, bound_y, bound_z, pass_depth;
    uint32 flags;
    uint16 word_x, word_y, word_z, selected_size;
    FUNCTION_MARKER(0x800824D0u, "LEVEL.BIN");
    if (r_u32(render + 0x74u)) {
        if (r_u32(render + 4u) & 0x80u)
            return sub_80082CA8(render, ordering_table, buffer_index);
        return sub_80082948(render, ordering_table, buffer_index, shade);
    }
    actor = model_owner(render);
    if (actor) {
        owner = r_u32(render + 0x58u);
        if (!owner) owner = r_u32(model_owner(render) + 0x100u);
        alternate = r_u32(owner + 0x74u) != 0u;
        flags = r_u32(owner + 4u);
        table = r_u32(owner + 0x4Cu + buffer_index * 4u);
        if (!(flags & 0x20u)) {
            ClearOTagR((uint32 *)psx_addr(table, 0x800), 512);
            w_u32(owner + 4u, r_u32(owner + 4u) | 0x20u);
        }
    } else {
        table = r_u32(render + 0x4Cu + buffer_index * 4u);
        if (!table) { direct = 1u; table = ordering_table; }
        else if (!(r_u32(render + 4u) & 0x20u)) {
            ClearOTagR((uint32 *)psx_addr(table, 0x800), 512);
            w_u32(render + 4u, r_u32(render + 4u) | 0x20u);
        }
    }
    if (r_u32(render + 0x28u)) {
        result = alternate ? sub_80081CDC(render, table, buffer_index, 1, &pass_depth)
            : sub_8008080C(render, table, buffer_index, 1, &pass_depth, direct);
        visible = result != 0u; candidate = pass_depth;
        if (candidate < depth) depth = candidate;
    }
    if (r_u32(render + 0x20u)) {
        result = alternate ? sub_80081CDC(render, table, buffer_index, 0, &pass_depth)
            : sub_8008080C(render, table, buffer_index, 0, &pass_depth, direct);
        visible = result != 0u || visible; candidate = pass_depth;
        if (candidate < depth) depth = candidate;
    }
    if (!direct && visible && !model_owner(render)) {
        near_depth = (sint32)((uint32)depth - shade) >> 4;
        if (near_depth < 0) near_depth = 0; else if (near_depth >= 512) near_depth = 511;
        model = r_u32(render + 8u);
        bound_y = r_s16(model + 0x3E);
        bound_z = r_s16(model + 0x40);
        word_z = r_u16(model + 0x40);
        word_x = r_u16(model + 0x3C);
        word_y = r_u16(model + 0x3E);
        selected_size = bound_y < bound_z ? word_z : word_y;
        if ((sint16)word_x >= (sint16)selected_size) selected_size = word_x;
        maximum = (sint16)selected_size;
        scale = maximum < 4 ? 0u : (uint32)(maximum - 4);
        step = (uint32)((sint32)8 >> (scale & 31u));
        /* the original repeats the loop when metadata yields a zero stride */
        index = 0u;
        while ((sint32)index < 512) {
            if (render == r_u32(r_u32(0x8009D654u) + 0x100u)) target = 1u;
            else {
                candidate = (sint32)((uint32)near_depth + (uint32)((sint32)index >> ((3u - scale) & 31u)));
                target = candidate < 511 ? (uint32)candidate : 511u;
            }
            first = index ? index - 1u : 0u; index += step;
            sub_80013F98(ordering_table + target * 4u,
                table + index * 4u - 4u, table + first * 4u);
        }
    }
    return visible;
}

void sub_8006D2E4(uint32 object, uint32 render_context, uint32 shade)
{
    uint32 model, ordering_table, buffer_index, visible, flags, count;
    FUNCTION_MARKER(0x8006D2E4, "LEVEL.BIN");
    if (r_u32(object + 8) == 1) level_sub_8008D660(object);
    else sub_8008D850(object);
    model = r_u32(object + 0x100);
    ordering_table = r_u32(render_context + 0x2218);
    buffer_index = r_u32(render_context + 0x221C);
    visible = sub_800824D0(model, ordering_table, buffer_index, shade);
    flags = r_u32(object + 0xC);
    w_u32(object + 0x29C, visible);
    if (flags & 0x8000) {
        if (visible) {
            count = r_u32(object + 0x294);
            w_u32(object + 0x298, 1);
            w_u32(object + 0x290, count);
        } else if (r_u32(object + 0x298)) sub_8006A570(object);
    }
}

void sub_8008D660(uint32 object)
{
    MATRIX first = {0}, scene;
    uint32 state, prepared, axis, value, rotation[3], scene_words[8], matrix_words[8];
    uint32 x, y, z;
    FUNCTION_MARKER(0x8008D660, "LEVEL.BIN");
    state = r_u32(r_u32(0x8009D638) + 0x388);
    prepared = !(r_u32(state + 0x9C) & 0x1800);
    if (prepared) {
        for (axis = 0; axis < 3; ++axis) {
            value = r_u32(object + 0x228 + axis * 4);
            value += r_u32(object + 0x240 + axis * 4);
            rotation[axis] = value & 0xFFFFFFF;
        }
        level_scaled_matrix_inputs_native(object + 0x20C, rotation, object + 0x270, &first);
    }
    for (axis = 0; axis < 8; ++axis)
        scene_words[axis] = r_u32(0x8009C804 + axis * 4);
    memcpy(&scene, scene_words, sizeof(scene_words));
    for (axis = 0; axis < 6; ++axis)
        scene.m[axis / 3][axis % 3] = (sint16)((sint32)scene.m[axis / 3][axis % 3] * 3);
    /* legacy repair: take alternate translation from the published scene camera */
    for (axis = 5; axis < 8; ++axis)
        scene_words[axis] *= 3;
    memcpy(scene.t, scene_words + 5, sizeof(scene.t));
    if (r_u32(state + 0x9C) & 0x1800) {
        memcpy(matrix_words, &scene, sizeof(matrix_words));
    } else {
        if (!prepared) {
            /* legacy repair: build a missing first matrix when the fresh flag selects it */
            for (axis = 0; axis < 3; ++axis) {
                value = r_u32(object + 0x228 + axis * 4);
                value += r_u32(object + 0x240 + axis * 4);
                rotation[axis] = value & 0xFFFFFFF;
            }
            level_scaled_matrix_inputs_native(object + 0x20C, rotation, object + 0x270, &first);
        }
        first.t[1] = 0; first.t[2] = 0; first.t[0] = 0;
        MulMatrix2(&scene, &first);
        memcpy(matrix_words, &first, sizeof(matrix_words));
    }
    x = matrix_words[0]; y = matrix_words[1];
    xport_gte_write_control(0, x); xport_gte_write_control(1, y);
    x = matrix_words[2]; y = matrix_words[3]; z = matrix_words[4];
    xport_gte_write_control(2, x); xport_gte_write_control(3, y); xport_gte_write_control(4, z);
    x = matrix_words[5]; y = matrix_words[6];
    xport_gte_write_control(5, x); z = matrix_words[7];
    xport_gte_write_control(6, y); xport_gte_write_control(7, z);
}

void sub_8006A5B4(uint32 object, uint32 render_context)
{
    uint32 transform = 1, draw = 1, flags, model, handle, actor = 0, owner, state;
    FUNCTION_MARKER(0x8006A5B4, "LEVEL.BIN");
    if ((r_u32(object + 0xC) & 0x3000000) && !level_sub_8008E9DC(object)) {
        flags = r_u32(object + 0xC);
        if (flags & 0x2000000) transform = r_u32(object + 0x298) == 0;
        if (flags & 0x1000000) draw = 0;
    }
    if (transform) {
        model = r_u32(object + 0x100);
        if (!r_u32(model + 0x74)) sub_8008DA98();
        else sub_80086634(object);
    } else sub_8004D43C(object);
    if (!draw) {
        sub_8006A570(object);
        return;
    }
    owner = r_u32(0x8009D638);
    state = r_u32(owner + 0x388);
    handle = r_u32(state + 0xA0);
    if (handle) actor = r_u32(0x8009D678 + ((handle & 0xFFFF) << 2));
    if (actor == object) return;
    if (r_u32(object + 0xC) & 1) {
        SetGeomScreen(0x85);
        sub_8006D2E4(object, render_context, 0xC0);
        SetGeomScreen((sint32)r_u32(0x8009A628));
    } else {
        flags = r_u32(object + 0x10);
        sub_8006D2E4(object, render_context, (flags & 0x80) ? 0xFFFFFFC0 : 0x80);
    }
}

void level_sub_8006DD54(uint32 effect, uint32 scene)
{
    uint8 color[3];
    SVECTOR point;
    MATRIX matrix;
    uint32 position[3], origin[3];
    uint32 value, angle, model, owner, primary, state, height, rotation, scale, bone, packet;
    sint32 life;
    XportMemoryRef matrix_ref = xport_guest_ref(0);
    FUNCTION_MARKER(0x8006DD54, "LEVEL.BIN");
    life = r_s16(effect + 2);
    if (life <= 0)
    {
        w_u16(effect + 2, 0);
        return;
    }
    value = r_u8(effect + 2); color[0] = 0xFFFFFF80 - (value << 5);
    value = r_u8(effect + 2); color[1] = 0xFFFFFF80 - (value << 5);
    value = r_u8(effect + 2); color[2] = 0xFFFFFF80 - (value << 5);
    value = r_u32(0x8009D61C);
    model = r_u32(effect + 0x1C);
    angle = ((value & 7) << 9) + (life << 7);
    if (model)
    {
        bone = r_u16(effect);
        level_model_point_native(model, bone, xport_host_ref(&point));
    }
    else
    {
        owner = effect_actor(effect);
        value = r_u32(owner + 12);
        if (value & 1)
        {
            primary = r_u32(0x8009D638);
            origin[0] = r_u32(primary + 0x20C);
            state = r_u32(primary + 0x388);
            height = r_u32(state + 0x94);
            value = r_u32(primary + 0x210);
            origin[1] = value - (height << 16);
            origin[2] = r_u32(primary + 0x214);
            owner = effect_actor(effect); rotation = owner + 0x228;
            owner = effect_actor(effect); scale = owner + 0x270;
            memset(&matrix, 0, sizeof(matrix));
            level_matrix_native(xport_host_ref(origin), rotation, scale, xport_host_ref(&matrix));
            matrix_ref = xport_host_ref(&matrix);
        }
        owner = effect_actor(effect);
        bone = r_u16(effect);
        model = r_u32(owner + 0x100);
        level_attachment_point_native(owner, model, bone, xport_host_ref(&point),
            xport_guest_ref(effect + 4), matrix_ref);
        /* TODO establish the gameplay invariant that guarantees a produced point */
        if (!model) draft_fail_fast("Effect owner has no point-producing model", 0x8006DD54);
    }
    position[0] = (uint32)point.vx << 16;
    position[2] = (uint32)point.vz << 16;
    position[1] = (uint32)point.vy << 16;
    value = r_u32(scene + 0x221C);
    packet = effect + 0x20 + value * 40;
    level_effect_quad_native(xport_host_ref(position), 0x800, angle, xport_host_ref(color), effect + 0x70,
        scene, packet, 0, 0, 0, 1);
    value = r_u16(effect + 2);
    w_u16(effect + 2, value - 1);
}

void level_sub_8007B8F4(uint32 object, uint32 render_context)
{
    uint32 state, render, value, offset, flags, first, second;
    FUNCTION_MARKER(0x8007B8F4u, "LEVEL.BIN");
    state = r_u32(object + 0x388u);
    if (r_u32(state + 0xA4u) == 400u && !(r_u32(state) & 0xC000u)) {
        flags = r_u32(object + 16u); render = r_u32(object + 0x100u);
        value = r_u32(render + 0x6Cu);
        if (flags & 0x400u) {
            if (value >= 65u) w_u32(render + 0x6Cu, value - 2u);
        } else w_u32(render + 0x6Cu, value < 128u ? value + 2u : 128u);
        level_sub_8006DD54(state + 0x1D4u, render_context);
        sub_8006A5B4(object, render_context);
    }
    if (r_u32(state) & 0x100u) level_sub_8007B534(object);
    else {
        offset = r_u8(state + 0x55u) * 68u;
        first = r_s16(0x8009364Cu + offset); second = r_s16(0x8009364Eu + offset);
        level_sub_8007CAF8(object, first, second);
    }
}

void level_sub_8008BFFC(uint32 packet, uint32 u, uint32 v, uint32 width, uint32 height, uint32 clut_x, uint32 clut_y)
{
    uint32 left, right;
    uint16 page, clut;
    FUNCTION_MARKER(0x8008BFFC, "LEVEL.BIN");
    height &= 0xFFFF; clut_x &= 0xFFFF; clut_y &= 0xFFFF;
    w_u8(packet + 3, 9); w_u8(packet + 7, 0x2C);
    w_u8(packet + 4, 0x50); w_u8(packet + 5, 0x50); w_u8(packet + 6, 0x50);
    left = (u & 0x3F) << 2;
    right = ((u + width) & 0x3F) << 2;
    w_u8(packet + 12, left); w_u8(packet + 28, left);
    w_u8(packet + 13, v); w_u8(packet + 20, right);
    w_u8(packet + 21, v); w_u8(packet + 36, right);
    w_u8(packet + 29, v + height); w_u8(packet + 37, v + height);
    page = GetTPage(0, 0, u & 0xFFC0, v & 0xFF00);
    w_u16(packet + 22, page);
    clut = GetClut(clut_x, clut_y);
    w_u16(packet + 14, clut);
}

void level_sub_8008C0C8(void)
{
    uint32 buffer, index, record, packet, flags, update, axis, depth[3], high, low, average, clips[3];
    uint32 tag, header, next, u, v, texture_width, texture_height, clut_x, clut_y, sxy0, sxy1, sxy2;
    sint32 width, height, x[3], y[3];
    FUNCTION_MARKER(0x8008C0C8, "LEVEL.BIN");
    buffer = r_u32(0x8009C83C);
    tag = r_u32(0x8009C838);
    width = r_s32(0x8009C828);
    height = r_s32(0x8009C82C);
    w_u32(0x1F8003CC, 0x7FF98000);
    w_u32(0x1F8003BC, tag);
    w_u32(0x1F800398, width);
    w_u32(0x1F80039C, height);
    for (index = 0; index < 100; ++index) {
        record = 0x80093C5C + index * 128;
        flags = r_u32(record);
        if (!(flags & 1)) continue;
        for (axis = 0; axis < 6; ++axis)
            xport_gte_write_data(axis, r_u32(record + 4 + axis * 4));
        xport_gte_execute(0x280030);
        packet = record + buffer * 40 + 48;
        update = buffer ? 4 : 2;
        if (flags & update) {
            texture_height = r_u16(record + 42);
            u = r_u16(record + 36);
            v = r_u16(record + 38);
            texture_width = r_u16(record + 40);
            clut_x = r_u16(record + 44);
            clut_y = r_u16(record + 46);
            level_sub_8008BFFC(packet, u, v, texture_width, texture_height, clut_x, clut_y);
            w_u32(record, r_u32(record) & ~update);
        }
        flags = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        if ((sint32)flags < 0 && (flags & r_u32(0x1F8003CC))) continue;
        if ((sint32)xport_gte_read_data(24) <= 0) continue;
        w_u32(0x1F8003A0, xport_gte_read_data(12));
        w_u32(0x1F8003A4, xport_gte_read_data(13));
        w_u32(0x1F8003A8, xport_gte_read_data(14));
        depth[0] = xport_gte_read_data(17);
        depth[1] = xport_gte_read_data(18);
        depth[2] = xport_gte_read_data(19);
        high = depth[0] > depth[1] ? depth[0] : depth[1];
        low = depth[0] < depth[1] ? depth[0] : depth[1];
        if (depth[2] > high) high = depth[2];
        if (depth[2] < low) low = depth[2];
        average = (high * 3 + low) >> 4;
        if (average < 16) {
            depth[0] = xport_gte_read_data(17);
            depth[1] = xport_gte_read_data(18);
            depth[2] = xport_gte_read_data(19);
            high = depth[0] > depth[1] ? depth[0] : depth[1];
            if (depth[2] > high) high = depth[2];
            if (high < 10) continue;
        }
        if ((average >> 2) >= 512) continue;
        x[0] = r_s16(0x1F8003A0); y[0] = r_s16(0x1F8003A2);
        x[1] = r_s16(0x1F8003A4); y[1] = r_s16(0x1F8003A6);
        x[2] = r_s16(0x1F8003A8); y[2] = r_s16(0x1F8003AA);
        width = r_s32(0x1F800398);
        height = r_s32(0x1F80039C);
        w_u32(0x1F80037C, average);
        for (axis = 0; axis < 3; ++axis)
            clips[axis] = (x[axis] < 0 ? 1 : x[axis] >= width ? 2 : 0) |
                         (y[axis] < 0 ? 4 : y[axis] >= height ? 8 : 0);
        if (clips[0] & clips[1] & clips[2]) continue;
        xport_gte_write_data(0, r_u32(record + 28));
        xport_gte_write_data(1, r_u32(record + 32));
        xport_gte_execute(0x180001);
        sxy0 = r_u32(0x1F8003A0);
        sxy1 = r_u32(0x1F8003A4);
        sxy2 = r_u32(0x1F8003A8);
        w_u32(packet + 8, sxy0);
        w_u32(packet + 16, sxy1);
        w_u32(packet + 24, sxy2);
        average = r_u32(0x1F80037C) - 35;
        w_u32(0x1F80037C, average);
        if ((sint32)average < 0) w_u32(0x1F80037C, 35);
        w_u32(packet + 32, xport_gte_read_data(14));
        average = r_u32(0x1F80037C);
        tag = r_u32(0x1F8003BC);
        tag += ((uint32)((sint32)average >> 2)) << 2;
        header = r_u32(packet);
        next = r_u32(tag);
        w_u32(packet, (header & 0xFF000000) | (next & 0xFFFFFF));
        average = r_u32(0x1F80037C);
        tag = r_u32(0x1F8003BC);
        tag += ((uint32)((sint32)average >> 2)) << 2;
        next = r_u32(tag);
        w_u32(tag, (next & 0xFF000000) | (packet & 0xFFFFFF));
    }
}

static uint32 subdivision_average(uint32 first, uint32 second, uint32 channels)
{
    uint32 index, result = 0;
    for (index = 0; index < channels; ++index)
        result |= ((((first >> (index * 8)) & 255) + ((second >> (index * 8)) & 255)) >> 1) << (index * 8);
    return result;
}

uint32 sub_80010A7C(uint32 triangle, uint32 packet, uint32 first_depth, uint32 second_depth, uint32 third_depth, uint32 state)
{
    uint32 high, low, average, screen[3], uv0, uv1, uv2, colors[3], index;
    uint32 ordering, count, tag, header;
    FUNCTION_MARKER(0x80010A7C, "SLUS_009.74");
    high = first_depth > second_depth ? first_depth : second_depth;
    low = first_depth > second_depth ? second_depth : first_depth;
    if (third_depth > high) high = third_depth;
    if (third_depth < low) low = third_depth;
    average = (sint32)(high * 3 + low) >> 4;
    if ((sint32)average <= 0) return packet;
    screen[0] = r_u32(triangle + 24);
    screen[1] = r_u32(triangle + 28);
    screen[2] = r_u32(triangle + 32);
    uv0 = r_u32(triangle + 36);
    uv1 = r_u32(triangle + 40);
    uv2 = r_u16(triangle + 44);
    colors[0] = r_u32(triangle + 48);
    colors[1] = r_u32(triangle + 52);
    colors[2] = r_u32(triangle + 56);
    for (index = 0; index < 3; ++index)
        w_u32(packet + 8 + index * 12, screen[index]);
    w_u32(packet + 12, uv0);
    w_u32(packet + 24, uv1);
    w_u32(packet + 36, uv2);
    for (index = 0; index < 3; ++index)
        w_u32(packet + 4 + index * 12, colors[index]);
    ordering = r_u32(state + 4);
    count = r_u32(state + 12);
    average = (average >> 2) << 2;
    w_u32(state + 12, count + 1);
    tag = ordering + average;
    header = r_u32(tag);
    w_u32(packet, header | 0x09000000);
    w_u32(tag, packet & 0xFFFFFF);
    return packet + 40;
}

uint32 sub_80010000(uint32 triangle, uint32 packet, uint32 mask, uint32 depth)
{
    sint32 vertices[3][4], ab[3], ac[3], bc[3];
    uint32 target, permutation, count, near, records, point, index, axis;
    uint32 ab_flags, ac_flags, bc_flags, ab_screen, ac_screen, bc_screen;
    uint32 ab_depth, ac_depth, bc_depth, uv[3], color[3], screen[3];
    uint32 clut, page, code, value, generated, child_mask, child, first, second, third;
    uint32 recurse, next_depth = depth - 1;
    FUNCTION_MARKER(0x80010000, "SLUS_009.74");
    target = r_u32(0x80011B28 + (mask & 7) * 4);
    near = r_u32(0x1F800010);
    records = r_u32(0x1F800000);
    near <<= 2;
    switch (target) {
    case 0x80010060: permutation = 0x24; count = 3; break;
    case 0x80010068: permutation = 0x09; count = 3; break;
    case 0x80010070: permutation = 0x12; count = 3; break;
    case 0x800104D0: permutation = 0x12; count = 4; break;
    case 0x800104D8: permutation = 0x09; count = 4; break;
    case 0x800104E0: permutation = 0x24; count = 4; break;
    case 0x800104E8: permutation = 0x64; count = 4; break;
    default:
        /* TODO missing adapter for a subdivision jump outside its recovered targets */
        draft_fail_fast("Unknown subdivision target", target);
        return packet;
    }
    for (index = 0; index < 3; ++index) {
        point = triangle + ((permutation >> (index * 2)) & 3) * 8;
        for (axis = 0; axis < 4; ++axis)
            vertices[index][axis] = r_s16(point + axis * 2);
    }
    w_u32(0x1F800000, records + count * 60);
    w_u16(records, vertices[0][0]);
    w_u16(records + 2, vertices[0][1]);
    w_u16(records + 4, vertices[0][2]);
    if (count == 3) {
        w_u16(records + 0x80, vertices[2][0]);
        w_u16(records + 0x82, vertices[2][1]);
        w_u16(records + 0x84, vertices[2][2]);
        for (axis = 0; axis < 3; ++axis) {
            ab[axis] = (vertices[0][axis] + vertices[1][axis]) >> 1;
            ac[axis] = (vertices[2][axis] + vertices[0][axis]) >> 1;
        }
        xport_gte_write_data(0, ((uint32)ab[1] << 16) | (ab[0] & 0xFFFF));
        xport_gte_write_data(1, ab[2]);
        w_u16(records + 8, ab[0]); w_u16(records + 0xA, ab[1]); w_u16(records + 0xC, ab[2]);
        xport_gte_execute(0x180001);
        w_u16(records + 0x3C, ab[0]); w_u16(records + 0x3E, ab[1]); w_u16(records + 0x40, ab[2]);
        w_u16(records + 0x44, vertices[1][0]); w_u16(records + 0x46, vertices[1][1]); w_u16(records + 0x48, vertices[1][2]);
        w_u16(records + 0x78, vertices[1][0]); w_u16(records + 0x7A, vertices[1][1]); w_u16(records + 0x7C, vertices[1][2]);
        w_u16(records + 0x10, ac[0]); w_u16(records + 0x12, ac[1]); w_u16(records + 0x14, ac[2]);
        w_u16(records + 0x4C, ac[0]); w_u16(records + 0x4E, ac[1]); w_u16(records + 0x50, ac[2]);
        ab_flags = xport_gte_read_control(31);
        ab_screen = xport_gte_read_data(14);
        ab_depth = xport_gte_read_data(19);
        xport_gte_write_data(0, ((uint32)ac[1] << 16) | (ac[0] & 0xFFFF));
        xport_gte_write_data(1, ac[2]);
        w_u16(records + 0x88, ac[0]); w_u16(records + 0x8A, ac[1]); w_u16(records + 0x8C, ac[2]);
        xport_gte_execute(0x180001);
        w_u16(records + 0xE, ab_depth); w_u16(records + 0x42, ab_depth);
        w_u32(records + 0x1C, ab_screen); w_u32(records + 0x54, ab_screen);
        point = triangle + (permutation & 3) * 4;
        uv[0] = r_u16(point + 0x24); screen[0] = r_u32(point + 0x18); color[0] = r_u32(point + 0x30);
        point = triangle + (permutation & 0xC);
        uv[1] = r_u16(point + 0x24); screen[1] = r_u32(point + 0x18); color[1] = r_u32(point + 0x30);
        point = triangle + ((permutation & 0x30) >> 2);
        uv[2] = r_u16(point + 0x24); color[2] = r_u32(point + 0x30); screen[2] = r_u32(point + 0x18);
        w_u32(records + 0x18, screen[0]); w_u32(records + 0x58, screen[1]);
        w_u32(records + 0x90, screen[1]); w_u32(records + 0x94, screen[2]);
        w_u16(records + 6, vertices[0][3]);
        ac_flags = xport_gte_read_control(31);
        ac_screen = xport_gte_read_data(14);
        ac_depth = xport_gte_read_data(19);
        w_u16(records + 0x4A, vertices[1][3]); w_u16(records + 0x7E, vertices[1][3]); w_u16(records + 0x86, vertices[2][3]);
        w_u16(records + 0x16, ac_depth); w_u16(records + 0x52, ac_depth); w_u16(records + 0x8E, ac_depth);
        w_u32(records + 0x20, ac_screen); w_u32(records + 0x5C, ac_screen); w_u32(records + 0x98, ac_screen);
        clut = r_u16(triangle + 0x26); page = r_u16(triangle + 0x2A);
        w_u16(records + 0x24, uv[0]); w_u16(records + 0x9C, uv[1]);
        w_u16(records + 0x26, clut); w_u16(records + 0x62, clut); w_u16(records + 0x9E, clut);
        w_u16(records + 0x64, uv[1]); w_u16(records + 0xA0, uv[2]);
        w_u16(records + 0x2A, page); w_u16(records + 0x66, page); w_u16(records + 0xA2, page);
        value = subdivision_average(uv[0], uv[1], 2);
        w_u16(records + 0x28, value); w_u16(records + 0x60, value);
        code = r_u8(triangle + 0x33);
        value = subdivision_average(uv[0], uv[2], 2);
        w_u16(records + 0x2C, value); w_u16(records + 0xA4, value); w_u16(records + 0x68, value);
        w_u32(records + 0x30, color[0]); w_u32(records + 0x70, color[1]); w_u32(records + 0xA8, color[1]);
        value = subdivision_average(color[0], color[1], 3);
        w_u32(records + 0x34, value); w_u32(records + 0x6C, value);
        w_u32(records + 0xAC, color[2]);
        value = subdivision_average(color[0], color[2], 3);
        w_u32(records + 0x38, value); w_u32(records + 0xB0, value); w_u32(records + 0x74, value);
        w_u8(records + 0x33, code); w_u8(records + 0xAB, code); w_u8(records + 0x6F, code);
        generated = ((sint32)ab_flags < 0 ? 16 : 0) | (ab_depth < near ? 2 : 0) |
            ((sint32)ac_flags < 0 ? 32 : 0) | (ac_depth < near ? 4 : 0);
        child_mask = generated | (mask & 9);
        if ((child_mask & 6) && depth)
            packet = sub_80010000(records, packet, child_mask, next_depth);
        else {
            third = r_u16(records + 0x16);
            packet = sub_80010A7C(records, packet, ab_depth, ac_depth, third, 0x1F800000);
        }
        child = records + 60;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = ((generated & 0x12) >> 1) | (generated & 0x24);
        if ((child_mask & 5) && depth)
            packet = sub_80010000(child, packet, child_mask, next_depth);
        else {
            third = r_u16(child + 0x16);
            packet = sub_80010A7C(child, packet, first, second, third, 0x1F800000);
        }
        child += 60;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = generated & 0x24;
        if ((child_mask & 4) && depth)
            packet = sub_80010000(child, packet, child_mask, next_depth);
        else {
            third = r_u16(child + 0x16);
            packet = sub_80010A7C(child, packet, first, second, third, 0x1F800000);
        }
    } else {
        for (axis = 0; axis < 3; ++axis) ac[axis] = (vertices[0][axis] + vertices[2][axis]) >> 1;
        w_u16(records + 0x88, vertices[2][0]); w_u16(records + 0x8A, vertices[2][1]); w_u16(records + 0x8C, vertices[2][2]);
        for (axis = 0; axis < 3; ++axis) bc[axis] = (vertices[1][axis] + vertices[2][axis]) >> 1;
        xport_gte_write_data(0, ((uint32)ac[1] << 16) | (ac[0] & 0xFFFF));
        xport_gte_write_data(1, ac[2]);
        w_u16(records + 0x78, ac[0]); w_u16(records + 0x7A, ac[1]); w_u16(records + 0x7C, ac[2]);
        xport_gte_execute(0x180001);
        w_u16(records + 0x10, ac[0]); w_u16(records + 0x12, ac[1]); w_u16(records + 0x14, ac[2]);
        w_u16(records + 0xB4, ac[0]); w_u16(records + 0xB6, ac[1]); w_u16(records + 0xB8, ac[2]);
        for (axis = 0; axis < 3; ++axis) ab[axis] = (vertices[0][axis] + vertices[1][axis]) >> 1;
        w_u16(records + 0x44, vertices[1][0]); w_u16(records + 0x46, vertices[1][1]); w_u16(records + 0x48, vertices[1][2]);
        ac_flags = xport_gte_read_control(31);
        ac_screen = xport_gte_read_data(14);
        ac_depth = xport_gte_read_data(19);
        w_u16(records + 0x4C, bc[0]); w_u16(records + 0x4E, bc[1]); w_u16(records + 0x50, bc[2]);
        xport_gte_write_data(0, ((uint32)bc[1] << 16) | (bc[0] & 0xFFFF));
        xport_gte_write_data(1, bc[2]);
        w_u16(records + 0x80, bc[0]); w_u16(records + 0x82, bc[1]); w_u16(records + 0x84, bc[2]);
        xport_gte_execute(0x180001);
        w_u16(records + 0x3C, ab[0]); w_u16(records + 0x3E, ab[1]); w_u16(records + 0x40, ab[2]);
        w_u16(records + 8, ab[0]); w_u16(records + 0xA, ab[1]); w_u16(records + 0xC, ab[2]);
        w_u16(records + 0xBC, ab[0]); w_u16(records + 0xBE, ab[1]); w_u16(records + 0xC0, ab[2]);
        w_u16(records + 0xC4, bc[0]); w_u16(records + 0xC6, bc[1]); w_u16(records + 0xC8, bc[2]);
        w_u16(records + 6, vertices[0][3]); w_u16(records + 0x4A, vertices[1][3]); w_u16(records + 0x8E, vertices[2][3]);
        bc_flags = xport_gte_read_control(31);
        bc_screen = xport_gte_read_data(14);
        bc_depth = xport_gte_read_data(19);
        xport_gte_write_data(0, ((uint32)ab[1] << 16) | (ab[0] & 0xFFFF));
        xport_gte_write_data(1, ab[2]);
        w_u16(records + 0x16, ac_depth); w_u16(records + 0x7E, ac_depth); w_u16(records + 0xBA, ac_depth);
        xport_gte_execute(0x180001);
        w_u32(records + 0x20, ac_screen); w_u32(records + 0x90, ac_screen); w_u32(records + 0xCC, ac_screen);
        point = triangle + (permutation & 3) * 4;
        uv[0] = r_u16(point + 0x24); color[0] = r_u32(point + 0x30); screen[0] = r_u32(point + 0x18);
        point = triangle + (permutation & 0xC);
        uv[1] = r_u16(point + 0x24); color[1] = r_u32(point + 0x30); screen[1] = r_u32(point + 0x18);
        point = triangle + ((permutation & 0x30) >> 2);
        uv[2] = r_u16(point + 0x24); color[2] = r_u32(point + 0x30); screen[2] = r_u32(point + 0x18);
        w_u32(records + 0x18, screen[0]); w_u32(records + 0x58, screen[1]); w_u32(records + 0x98, screen[2]);
        ab_flags = xport_gte_read_control(31);
        ab_screen = xport_gte_read_data(14);
        ab_depth = xport_gte_read_data(19);
        w_u16(records + 0x52, bc_depth); w_u16(records + 0x86, bc_depth); w_u16(records + 0xCA, bc_depth);
        w_u32(records + 0x5C, bc_screen); w_u32(records + 0x94, bc_screen); w_u32(records + 0xD4, bc_screen);
        w_u16(records + 0xE, ab_depth); w_u16(records + 0x42, ab_depth); w_u16(records + 0xC2, ab_depth);
        w_u32(records + 0x1C, ab_screen); w_u32(records + 0x54, ab_screen); w_u32(records + 0xD0, ab_screen);
        clut = r_u16(triangle + 0x26); page = r_u16(triangle + 0x2A);
        w_u16(records + 0x26, clut); w_u16(records + 0x62, clut); w_u16(records + 0x9E, clut); w_u16(records + 0xDA, clut);
        w_u16(records + 0x2A, page); w_u16(records + 0x66, page); w_u16(records + 0xA2, page); w_u16(records + 0xDE, page);
        w_u16(records + 0x24, uv[0]); w_u16(records + 0x64, uv[1]); w_u16(records + 0xA4, uv[2]);
        value = subdivision_average(uv[0], uv[2], 2);
        w_u16(records + 0x9C, value); w_u16(records + 0xD8, value); w_u16(records + 0x2C, value);
        value = subdivision_average(uv[1], uv[2], 2);
        w_u16(records + 0x68, value); w_u16(records + 0xA0, value); w_u16(records + 0xE0, value);
        code = r_u8(triangle + 0x33);
        value = subdivision_average(uv[0], uv[1], 2);
        w_u16(records + 0x28, value); w_u16(records + 0xDC, value); w_u16(records + 0x60, value);
        w_u32(records + 0x30, color[0]); w_u32(records + 0x70, color[1]); w_u32(records + 0xB0, color[2]);
        value = subdivision_average(color[0], color[2], 3);
        w_u32(records + 0x38, value); w_u32(records + 0xA8, value); w_u32(records + 0xE4, value);
        value = subdivision_average(color[1], color[2], 3);
        w_u32(records + 0x74, value); w_u32(records + 0xAC, value); w_u32(records + 0xEC, value);
        value = subdivision_average(color[0], color[1], 3);
        w_u32(records + 0x34, value); w_u32(records + 0xE8, value); w_u32(records + 0x6C, value);
        w_u8(records + 0x33, code); w_u8(records + 0x6F, code); w_u8(records + 0xAB, code); w_u8(records + 0xE7, code);
        generated = ((sint32)ab_flags < 0 ? 16 : 0) | (ab_depth < near ? 2 : 0) |
            ((sint32)ac_flags < 0 ? 8 : 0) | (ac_depth < near ? 1 : 0) |
            ((sint32)bc_flags < 0 ? 32 : 0) | (bc_depth < near ? 4 : 0);
        if ((generated & 7) && (sint32)next_depth >= 0)
            packet = sub_80010000(records + 180, packet, generated, next_depth);
        else
            packet = sub_80010A7C(records + 180, packet, ac_depth, bc_depth, ab_depth, 0x1F800000);
        child = records;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = (generated & 0x12) | ((generated & 9) << 2);
        if ((child_mask & 6) && depth) {
            child_mask |= mask & (9 << (permutation & 3));
            packet = sub_80010000(child, packet, child_mask, next_depth);
        } else {
            third = r_u16(child + 0x16);
            packet = sub_80010A7C(child, packet, first, second, third, 0x1F800000);
        }
        child += 60;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = ((generated & 0x12) >> 1) | (generated & 0x24) | (mask & (9 << ((permutation & 0xC) >> 2)));
        recurse = (child_mask & 5) && (sint32)next_depth >= 0;
        if (recurse) packet = sub_80010000(child, packet, child_mask, next_depth);
        third = r_u16(child + 0x16);
        if (!recurse) packet = sub_80010A7C(child, packet, first, second, third, 0x1F800000);
        child += 60;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = (generated & 9) | ((generated & 0x24) >> 1) | (mask & (9 << ((permutation & 0x30) >> 4)));
        recurse = (child_mask & 3) && (sint32)next_depth >= 0;
        if (recurse) packet = sub_80010000(child, packet, child_mask, next_depth);
        third = r_u16(child + 0x16);
        if (!recurse) packet = sub_80010A7C(child, packet, first, second, third, 0x1F800000);
    }
    w_u32(0x1F800000, r_u32(0x1F800000) - count * 60);
    return packet;
}



uint32 sub_80010B60(uint32 packet, uint32 end, uint32 region, uint32 ordering_table)
{
    uint32 count, radius, light, vertices, position[3], index, leaf, triangle, remaining, packed;
    uint32 ids[3], point[3], xy[3], z[3], colors[3], screens[3], depths[3];
    uint32 parameters, next_triangle, classification, table, counter, uv, fog_depth, fog;
    uint32 factor, texture, command, tag, header, recursion_depth, near;
    FUNCTION_MARKER(0x80010B60, "SLUS_009.74");
    count = r_u32(0x800AA19C);
    radius = r_u16(0x800AA18C);
    light = r_u32(0x8009D650);
    w_u16(0x1F8003B8, 0); w_u16(0x1F8003BA, 0);
    vertices = r_u32(region + 0x2C);
    if (light) {
        for (index = 0; index < 3; ++index) position[index] = (sint32)r_u32(light + 0x20C + index * 4) >> 16;
        for (index = 0; index < 3; ++index) w_u16(0x1F800390 + index * 2, position[index]);
        for (index = 0; index < 3; ++index) w_u16(0x1F800396 + index * 2, position[index] - radius);
        for (index = 0; index < 3; ++index) w_u16(0x1F80039C + index * 2, position[index] + radius);
    }
    near = r_u32(0x800AA168);
    w_u32(0x1F8003A4, near);
    xy[0] = r_u32(0x8009C828); xy[1] = r_u32(0x8009C82C);
    w_u32(0x1F800000, 0x1F800050);
    w_u16(0x1F8003CC, xy[0]); w_u16(0x1F8003CE, xy[1]);
    parameters = r_u32(0x8009CC64);
    for (;;) {
        --count;
        if ((sint32)count < 0 || packet + 640 >= end) return packet;
        leaf = r_u32(0x800AA1A0 + count * 4);
        if (light) w_u32(0x80011B24, sub_80011AB0(leaf));
        triangle = r_u32(leaf + 0x18);
        remaining = r_u32(leaf + 0xC);
        if (!remaining) continue;
        packed = r_u32(triangle);
        counter = r_u16(0x1F8003BA) + remaining;
        ids[0] = packed & 0xFFFF; ids[1] = packed >> 16;
        ids[2] = r_u16(triangle + 4);
        for (index = 0; index < 3; ++index) point[index] = vertices + ids[index] * 8;
        z[0] = r_u32(point[0] + 4); xy[0] = r_u32(point[0]);
        xport_gte_write_data(1, z[0]);
        z[1] = r_u32(point[1] + 4);
        xport_gte_write_data(0, xy[0]);
        xy[1] = r_u32(point[1]);
        xport_gte_write_data(3, z[1]);
        z[2] = r_u32(point[2] + 4);
        xport_gte_write_data(2, xy[1]);
        xy[2] = r_u32(point[2]);
        xport_gte_write_data(5, z[2]); xport_gte_write_data(4, xy[2]);
        w_u16(0x1F8003BA, counter);
        xport_gte_execute(0x280030);
        while (remaining) {
            --remaining;
            if (packet + 640 >= end) return packet;
            next_triangle = remaining ? triangle + 16 : triangle;
            classification = sub_80011214(next_triangle, vertices);
            if (!classification) {
                for (index = 0; index < 3; ++index) ids[index] = r_u16(0x1F8003C0 + index * 2);
                xport_gte_execute(0x280030);
                triangle = next_triangle;
                continue;
            }
            table = r_u32(region + 8);
            w_u16(0x1F8003C6, ids[0]);
            table = r_u32(table + 0x18);
            w_u16(0x1F8003C8, ids[1]); w_u16(0x1F8003CA, ids[2]);
            colors[0] = r_u32(table + ids[0] * 4);
            counter = r_u16(0x1F8003B8) + 1;
            colors[1] = r_u32(table + ids[1] * 4);
            w_u16(0x1F8003B8, counter);
            colors[2] = r_u32(table + ids[2] * 4);
            if (r_u32(parameters + 0xD8)) {
                for (index = 0; index < 3; ++index) if ((colors[index] & 0xFF00FF) < 40)
                    colors[index] = (colors[index] & 0xFF000000) |
                        (r_u32(parameters + 0xE8 + (colors[index] & 255) * 20) & 0xFFFFFF);
            }
            if (light && (sint32)(r_u32(0x80011B24) - 1) >= 0)
                sub_800114B0(region, vertices, 0x1F800000, colors);
            for (index = 0; index < 3; ++index) screens[index] = r_u32(0x1F80002C + index * 4);
            fog_depth = r_u16(parameters + 0xCC);
            for (index = 0; index < 3; ++index) w_u32(packet + 8 + index * 12, screens[index]);
            uv = r_u32(triangle + 8);
            fog = classification < 2 && fog_depth < (r_u32(0x1F8003A8) << 2);
            if (fog) {
                for (index = 0; index < 3; ++index) depths[index] = r_u16(0x1F80001A + index * 8);
                xport_gte_write_data(6, colors[0]);
                factor = (depths[0] - fog_depth) * 2;
                if ((sint32)factor < 0) factor = 0; else if (factor >= 4096) factor = 4096;
                xport_gte_write_data(8, factor); xport_gte_execute(0x780010);
                factor = (depths[1] - fog_depth) * 2;
                if ((sint32)factor < 0) factor = 0; else if (factor >= 4096) factor = 4096;
                colors[0] = xport_gte_read_data(22);
                xport_gte_write_data(6, colors[1]); xport_gte_write_data(8, factor); xport_gte_execute(0x780010);
                factor = (depths[2] - fog_depth) * 2;
                if ((sint32)factor < 0) factor = 0; else if (factor >= 4096) factor = 4096;
                colors[1] = xport_gte_read_data(22);
                xport_gte_write_data(6, colors[2]); xport_gte_write_data(8, factor); xport_gte_execute(0x780010);
            }
            w_u32(packet + 4, colors[0]); w_u32(packet + 0x10, colors[1]); w_u16(packet + 0xE, uv);
            w_u32(0x1F800044, colors[0]);
            if (fog) colors[2] = xport_gte_read_data(22);
            w_u32(packet + 0x1C, colors[2]);
            w_u32(0x1F800048, colors[1]);
            if (classification < 2) {
                xport_gte_execute(0x280030);
                tag = ordering_table + ((r_u32(0x1F8003A8) >> 2) << 2);
                header = r_u32(tag);
                w_u32(packet, header | 0x09000000); w_u32(tag, packet & 0xFFFFFF);
                w_u16(packet + 0x18, uv >> 16);
                texture = r_u32(triangle + 0xC);
                for (index = 0; index < 3; ++index) ids[index] = r_u16(0x1F8003C0 + index * 2);
                packed = r_u16(triangle + 6);
                w_u16(packet + 0x1A, texture & 0xFFF); w_u16(packet + 0x24, texture >> 16);
                w_u16(packet + 0xC, packed); w_u8(packet + 7, texture & 0x4000 ? 0x36 : 0x34);
                packet += 40;
            } else {
                recursion_depth = r_u32(0x800AA164);
                w_u32(0x1F80004C, colors[2]); w_u16(0x1F80003A, uv);
                w_u32(0x1F8003AC, end); w_u32(0x1F8003B0, region); w_u32(0x1F8003B4, ordering_table);
                ids[0] = r_u16(0x1F8003C6); ids[1] = r_u16(0x1F8003C8); ids[2] = r_u16(0x1F8003CA);
                near = r_u32(0x1F8003A4);
                for (index = 0; index < 3; ++index) point[index] = vertices + ids[index] * 8;
                xy[0] = r_u32(point[0]); w_u32(0x1F800014, xy[0]);
                z[0] = r_u16(point[0] + 4);
                texture = r_u32(triangle + 0xC);
                w_u16(0x1F800018, z[0]);
                xy[1] = r_u32(point[1]);
                w_u16(0x1F80003E, texture & 0xFFF); w_u32(0x1F80001C, xy[1]); w_u16(0x1F800040, texture >> 16);
                z[1] = r_u16(point[1] + 4);
                w_u16(0x1F80003C, uv >> 16); w_u16(0x1F800020, z[1]);
                xy[2] = r_u32(point[2]);
                command = texture & 0x4000 ? 0x36 : 0x34;
                w_u32(0x1F800024, xy[2]);
                z[2] = r_u16(point[2] + 4);
                w_u32(0x1F800004, ordering_table); w_u32(0x1F80000C, 0); w_u8(0x1F800047, command);
                w_u16(0x1F800028, z[2]);
                packed = r_u16(triangle + 6);
                w_u32(0x1F800010, near); w_u16(0x1F800038, packed);
                packet = sub_80010000(0x1F800014, packet, classification >> 1, recursion_depth - 1);
                end = r_u32(0x1F8003AC);
                for (index = 0; index < 3; ++index) ids[index] = r_u16(0x1F8003C0 + index * 2);
                for (index = 0; index < 3; ++index) {
                    point[index] = vertices + ids[index] * 8;
                    xy[index] = r_u32(point[index]); z[index] = r_u16(point[index] + 4);
                }
                for (index = 0; index < 3; ++index) {
                    xport_gte_write_data(index * 2, xy[index]); xport_gte_write_data(index * 2 + 1, z[index]);
                }
                region = r_u32(0x1F8003B0);
                xport_gte_execute(0x280030);
                ordering_table = r_u32(0x1F8003B4);
            }
            triangle = next_triangle;
        }
    }
}

uint32 sub_80011AB0(uint32 node)
{
    sint32 minimum_x, minimum_y, minimum_z, node_maximum_x, node_maximum_y, node_maximum_z;
    sint32 maximum_x, maximum_y, maximum_z, node_minimum_x, node_minimum_y, node_minimum_z;
    FUNCTION_MARKER(0x80011AB0, "SLUS_009.74");
    minimum_x = r_s16(0x1F800396);
    minimum_y = r_s16(0x1F800398);
    minimum_z = r_s16(0x1F80039A);
    node_maximum_x = r_s16(node + 6);
    node_maximum_y = r_s16(node + 8);
    node_maximum_z = r_s16(node + 10);
    if (minimum_x >= node_maximum_x) return 0;
    if (minimum_y >= node_maximum_y) return 0;
    maximum_x = r_s16(0x1F80039C);
    if (minimum_z >= node_maximum_z) return 0;
    maximum_y = r_s16(0x1F80039E);
    maximum_z = r_s16(0x1F8003A0);
    node_minimum_x = r_s16(node);
    node_minimum_y = r_s16(node + 2);
    node_minimum_z = r_s16(node + 4);
    if (node_minimum_x >= maximum_x) return 0;
    if (node_minimum_y >= maximum_y) return 0;
    return node_minimum_z < maximum_z;
}

static uint32 triangle_clip(uint32 screen, uint32 width, uint32 height)
{
    sint32 x = (sint16)screen, y = (sint16)(screen >> 16u);
    return (x < 0 ? 1u : (uint32)x >= width ? 2u : 0u) |
        (y < 0 ? 4u : (uint32)y >= height ? 8u : 0u);
}

uint32 sub_80011214(uint32 next_triangle, uint32 vertices)
{
    uint32 packed, first, second, third, first_z, second_z, third_z, first_xy, second_xy, third_xy;
    uint32 first_depth, second_depth, third_depth, first_screen, second_screen, third_screen, flags;
    uint32 high, low, average, split = 0, near, width, height, first_clip, second_clip, third_clip;
    sint32 area;
    FUNCTION_MARKER(0x80011214, "SLUS_009.74");
    packed = r_u32(next_triangle);
    w_u16(0x1F8003C0, (uint16)packed);
    first = vertices + (packed & 0xFFFF) * 8;
    w_u16(0x1F8003C2, (uint16)(packed >> 16));
    third = r_u16(next_triangle + 4);
    second = vertices + (packed >> 16) * 8;
    /* the original uses MFC2 data register31, not the FLAG control register */
    flags = xport_gte_read_data(31);
    w_u16(0x1F8003C4, (uint16)third);
    third = vertices + third * 8;
    xport_gte_execute(0x1400006);
    first_z = r_u32(first + 4);
    first_xy = r_u32(first);
    area = (sint32)xport_gte_read_data(24);
    xport_gte_write_data(0, first_xy);
    xport_gte_write_data(1, first_z);
    second_z = r_u32(second + 4);
    first_depth = xport_gte_read_data(17);
    first_screen = xport_gte_read_data(12);
    w_u16(0x1F80001A, (uint16)first_depth);
    w_u32(0x1F80002C, first_screen);
    second_xy = r_u32(second);
    third_z = r_u32(third + 4);
    xport_gte_write_data(2, second_xy);
    xport_gte_write_data(3, second_z);
    second_depth = xport_gte_read_data(18);
    second_screen = xport_gte_read_data(13);
    third_xy = r_u32(third);
    w_u16(0x1F800022, (uint16)second_depth);
    w_u32(0x1F800030, second_screen);
    xport_gte_write_data(4, third_xy);
    xport_gte_write_data(5, third_z);
    if ((flags & 0x80000000) && (flags & 0x7FF98000)) return 0;
    third_depth = xport_gte_read_data(19);
    if (area <= 0) return 0;
    third_screen = xport_gte_read_data(14);
    low = first_depth < second_depth ? first_depth : second_depth;
    high = first_depth < second_depth ? second_depth : first_depth;
    if (third_depth <= low) low = third_depth;
    if (high < third_depth) high = third_depth;
    near = r_u32(0x1F8003A4);
    average = (high * 3 + low) >> 4;
    w_u16(0x1F80002A, (uint16)third_depth);
    w_u32(0x1F800034, third_screen);
    w_u32(0x1F8003A8, average);
    if (near) {
        w_u16(0x1F800042, (uint16)average);
        near <<= 2;
        if (first_depth < near) split |= 1;
        if (second_depth < near) split |= 2;
        if (third_depth < near) split |= 4;
    }
    if (high < 10 && average < 16) return 0;
    width = r_u16(0x1F8003CC);
    if ((average >> 2) >= 512) return 0;
    height = r_u16(0x1F8003CE);
    first_clip = triangle_clip(first_screen, width, height);
    second_clip = triangle_clip(second_screen, width, height);
    third_clip = triangle_clip(third_screen, width, height);
    if (first_clip & second_clip & third_clip) return 0;
    return split ? split << 1 : 1;
}

static sint32 light_quotient(uint32 distance, uint32 divisor)
{
    sint32 numerator = (sint32)(distance << 8), denominator = (sint32)divisor;
    /* retain the defined MIPS quotient for zero and overflow */
    if (!denominator) return numerator < 0 ? 1 : -1;
    if (numerator == (sint32)0x80000000 && denominator == -1) return numerator;
    return numerator / denominator;
}

void sub_800114B0(uint32 region, uint32 vertices, uint32 state, uint32 colors[3])
{
    uint32 first, second, third, xy0, xy1, xy2, distances[3], enabled;
    uint32 mac1, mac2, mac3, table, ids[3], radius, divisor, index, axis;
    uint32 color, channel, factor, output, addition;
    sint32 z0, z1, z2, center_x, center_y, center_z, scale, value;
    FUNCTION_MARKER(0x800114B0, "SLUS_009.74");
    first = r_u16(state + 0x3C6);
    second = r_u16(state + 0x3C8);
    first = vertices + first * 8;
    xy0 = r_u32(first);
    second = vertices + second * 8;
    z0 = r_s16(first + 4);
    center_y = r_s16(state + 0x392);
    center_x = r_s16(state + 0x390);
    center_z = r_s16(state + 0x394);
    xport_gte_write_data(9, (sint16)xy0 - center_x);
    xport_gte_write_data(10, ((sint32)xy0 >> 16) - center_y);
    xport_gte_write_data(11, z0 - center_z);
    xy1 = r_u32(second);
    third = r_u16(state + 0x3CA);
    xport_gte_execute(0xA00428);
    third = vertices + third * 8;
    z1 = r_s16(second + 4);
    mac1 = xport_gte_read_data(25); mac2 = xport_gte_read_data(26); mac3 = xport_gte_read_data(27);
    xport_gte_write_data(9, (sint16)xy1 - center_x);
    xy2 = r_u32(third);
    xport_gte_write_data(10, ((sint32)xy1 >> 16) - center_y);
    xport_gte_write_data(11, z1 - center_z);
    distances[0] = mac1 + mac2 + mac3;
    z2 = r_s16(third + 4);
    xport_gte_execute(0xA00428);
    mac1 = xport_gte_read_data(25); mac2 = xport_gte_read_data(26); mac3 = xport_gte_read_data(27);
    xport_gte_write_data(9, (sint16)xy2 - center_x);
    xport_gte_write_data(10, ((sint32)xy2 >> 16) - center_y);
    xport_gte_write_data(11, z2 - center_z);
    distances[1] = mac1 + mac2 + mac3;
    xport_gte_execute(0xA00428);
    enabled = r_u32(0x800AA160);
    mac1 = xport_gte_read_data(25); mac2 = xport_gte_read_data(26); mac3 = xport_gte_read_data(27);
    distances[2] = mac1 + mac2 + mac3;
    if (enabled) {
        table = r_u32(region + 8);
        ids[0] = r_u16(state + 0x3C6);
        ids[1] = r_u16(state + 0x3C8);
        ids[2] = r_u16(state + 0x3CA);
        table = r_u32(table + 0x18);
        radius = r_u32(0x800AA190);
        for (index = 0; index < 3; ++index) if (distances[index] <= radius) {
            color = r_u32(table + ids[index] * 4);
            divisor = index == 0 ? (sint32)radius >> 8 : radius >> 8;
            scale = (sint32)(0x10000 - (uint32)light_quotient(distances[index], divisor)) >> 3;
            for (axis = 0; axis < 3; ++axis) {
                channel = (color >> (axis * 8)) & 255;
                value = channel - ((sint32)(channel * scale) >> 16);
                if (value < 1) value = 1;
                w_u8(table + ids[index] * 4 + axis, value);
            }
            distances[index] = (distances[index] << 8) >> 8;
        }
    }
    radius = r_u32(0x800AA190);
    for (index = 0; index < 3; ++index) if (distances[index] <= radius) {
        factor = 0x10000 - (uint32)light_quotient(distances[index], radius >> 8);
        color = colors[index];
        output = 0;
        for (axis = 0; axis < 3; ++axis) {
            addition = r_u8(0x800AA188 + axis);
            channel = ((color >> (axis * 8)) & 255) + ((factor * addition) >> 16);
            if (channel >= 256) channel = 255;
            output |= channel << (axis * 8);
        }
        colors[index] = output;
    }
}

void sub_80061598(void)
{
    FUNCTION_MARKER(0x80061598, "LEVEL.BIN");
    sub_8008A554();
    level_sub_8008EA70();
    sub_8004DDAC();
    sub_80061590();
    sub_80061568();
    level_sub_80049410();
    level_sub_80041260();
    sub_8005F260();
    sub_800606E0(0);
    level_sub_8007B780();
}

uint32 level_sub_8004943C(void)
{
    FUNCTION_MARKER(0x8004943Cu, "LEVEL.BIN");
    return 0u;
}

void sub_800606E0(uint32 color)
{
    uint32 first = 0x800AB970, second = 0x800AC570, alternate = 0, buffer;
    sint32 angle, cosine_a, sine_a, cosine_b, sine_b, coordinate;
    FUNCTION_MARKER(0x800606E0, "LEVEL.BIN");

    for (angle = 0; angle < 4096; angle += 128)
    {
        cosine_a = rcos(angle);
        sine_a = rsin(angle);
        cosine_b = rcos(angle + 128);
        sine_b = rsin(angle + 128);
        if (!alternate)
        {
            w_u8(first + 3, 11);
            w_u8(second + 3, 11);
        }
        else
        {
            w_u32(first, 0);
            w_u32(second, 0);
        }
        alternate ^= 1;
        w_u8(first + 7, 0x28);
        w_u8(second + 7, 0x28);
        coordinate = ((sine_a * 20 + 2048) >> 12) * 2 + 60;
        w_u16(second + 8, coordinate);
        w_u16(first + 8, coordinate);
        coordinate = 44 - ((cosine_a * 20 + 2048) >> 12);
        w_u16(second + 10, coordinate);
        w_u16(first + 10, coordinate);
        coordinate = ((sine_a * 14 + 2048) >> 12) * 2 + 60;
        w_u16(second + 12, coordinate);
        w_u16(first + 12, coordinate);
        coordinate = 44 - ((cosine_a * 14 + 2048) >> 12);
        w_u16(second + 14, coordinate);
        w_u16(first + 14, coordinate);
        coordinate = ((sine_b * 20 + 2048) >> 12) * 2 + 60;
        w_u16(second + 16, coordinate);
        w_u16(first + 16, coordinate);
        coordinate = 44 - ((cosine_b * 20 + 2048) >> 12);
        w_u16(second + 18, coordinate);
        w_u16(first + 18, coordinate);
        coordinate = ((sine_b * 14 + 2048) >> 12) * 2 + 60;
        w_u16(second + 20, coordinate);
        w_u16(first + 20, coordinate);
        coordinate = 44 - ((cosine_b * 14 + 2048) >> 12);
        w_u16(second + 22, coordinate);
        w_u16(first + 22, coordinate);
        first += 24;
        second += 24;
    }
    sub_80060548();
    for (buffer = 0; buffer < 2; buffer++) sub_800604D0(buffer);
}

void sub_80015B68(uint32 left, uint32 right)
{
    SpuCommonAttr attribute = {0};
    FUNCTION_MARKER(0x80015B68, "SLUS_009.74");
    attribute.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR;
    attribute.mvol.left = (sint16)(left & 0x7FFFu);
    attribute.mvol.right = (sint16)(right & 0x7FFFu);
    SpuSetCommonAttr(&attribute);
}

void sub_8001586C(uint32 enabled)
{
    SpuCommonAttr attribute = {0};
    FUNCTION_MARKER(0x8001586C, "SLUS_009.74");
    attribute.mask = SPU_COMMON_CDMIX;
    attribute.cd.mix = enabled != 0u;
    SpuSetCommonAttr(&attribute);
}

void sub_80015BE8(uint32 left, uint32 right)
{
    SpuCommonAttr attribute = {0};
    FUNCTION_MARKER(0x80015BE8, "SLUS_009.74");
    attribute.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR;
    attribute.cd.volume.left = (sint16)left;
    attribute.cd.volume.right = (sint16)right;
    SpuSetCommonAttr(&attribute);
}

void sub_800604D0(uint32 buffer)
{
    uint32 packet = 0x800AD170u + buffer * 40u;
    FUNCTION_MARKER(0x800604D0u, "LEVEL.BIN");
    w_u8(packet + 3u, 9u);
    w_u8(packet + 7u, 0x2Eu);
    w_u16(packet + 22u, 0xFu);
    w_u16(packet + 14u, 0x3E3Eu);
    w_u8(packet + 13u, 0x60u);
    w_u8(packet + 21u, 0x60u);
    w_u8(packet + 12u, 0x80u);
    w_u8(packet + 20u, 0xBFu);
    w_u8(packet + 28u, 0x80u);
    w_u8(packet + 29u, 0x9Fu);
    w_u8(packet + 36u, 0xBFu);
    w_u8(packet + 37u, 0x9Fu);
    w_u8(packet + 4u, 0x80u);
    w_u8(packet + 5u, 0x80u);
    w_u8(packet + 6u, 0x80u);
}

void sub_800616D4(void)
{
    uint32 frame, bypass, active, length, source, count, head, accumulator;
    FUNCTION_MARKER(0x800616D4, "LEVEL.BIN");
    frame = r_u32(0x8009A5D8);
    bypass = r_u32(0x8009CC6C);
    w_u32(0x8009A5D8, frame + 1);
    if (!bypass)
    {
        if (!r_s8(0x80093B30))
        {
            active = r_u32(0x800AA184);
            if (active != 0xFFFFFFFF) level_sub_8008C798(active);
        }
        if (r_u32(0x800A0128))
        {
            if (!r_u8(0x800A0150))
            {
                length = r_u32(0x800A012C);
                source = r_u32(0x800A0148);
                if ((sint32)length < 0x5000) w_u8(source + length - 15, 3);
                else w_u8(source + 0x4FF1, 3);
            }
            source = r_u32(0x800A0148);
            sub_8001575C(source, 0x5000);
            w_u32(0x800A0128, 0);
        }
    }
    level_sub_8008A580();
    level_sub_8008EAC8();
    level_sub_8004DE3C();
    if (r_u32(0x8009A5E0))
    {
        count = r_u32(0x8009A5D0);
        w_u32(0x8009A5C0, 0);
        if ((sint32)count > 3) count = 3;
        w_u32(0x8009A5D0, count);
        w_u32(0x8009A5D4, count);
        do
        {
            if ((sint32)count > 0) level_sub_8004DE3C();
            count--;
        } while ((sint32)count >= 0);
    }
    else
    {
        count = r_u32(0x8009A5D0);
        if ((sint32)count > 3) count = 3;
        w_u32(0x8009A5D0, count);
        w_u32(0x8009A5D4, count);
        do
        {
            frame = r_u32(0x8009A5DC);
            head = r_u32(0x8009D64C);
            w_u32(0x8009A5DC, frame + 1);
            level_sub_8006BA20(head);
            head = r_u32(0x8009D64C);
            level_sub_8006C08C(head);
            sub_8005F69C();
            count = r_u32(0x8009A5D0);
            if ((sint32)count > 0) level_sub_8004DE3C();
            accumulator = r_u32(0x8009A5C0);
            if ((sint32)accumulator >= 10)
            {
                w_u32(0x8009A5C0, accumulator - 20);
                sub_800662CC(0x59, 0, 0, 0);
            }
            count = r_u32(0x8009A5D0) - 1;
            w_u32(0x8009A5D0, count);
        } while ((sint32)count >= 0);
        w_u32(0x8009A5D0, 0);
    }
    sub_800503D4();
    level_sub_8004137C();
    level_sub_8006B894();
}

void tim_upload_payload_native(const uint8 *resource, uint32 readable_bytes, PSX_RECT *rectangle, const uint8 *pixels)
{
    size_t offset = pixels - resource;
    uint32 count, bytes;
    if (rectangle->w < 0 || rectangle->h < 0)
        abort();
    count = (uint32)rectangle->w * rectangle->h;
    bytes = ((count + 1) / 2) * 4;
    if (offset > readable_bytes || bytes > readable_bytes - offset)
        abort();
    /* the SDK borrows the source without modifying it */
    LoadImagePSX(rectangle, (uint32 *)pixels);
}

uint32 level_sub_800869E0(uint32 data)
{
    uint32 readable_bytes = tim_resource_extent_native(data);
    const uint8 *resource;
    uint32 cursor = data, available = readable_bytes;
    uint32 mode, block_bytes;
    GpuTimImage image;
    FUNCTION_MARKER(0x800869E0, "LEVEL.BIN");
    if ((data & 3) || readable_bytes < 4 || readable_bytes > 0xFFFFFFFF - data)
        abort();
    resource = psx_addr(data, readable_bytes);
    if (!resource)
        abort();
    for (;;)
    {
        if (!available)
            break;
        if ((cursor & 3) || available < 4)
            abort();
        if (r_u32(cursor) != 0x10)
            break;
        if (available < 8 || !gpu_read_tim_body(resource + (cursor - data) + 4, available - 4, &image))
            abort();
        tim_upload_payload_native(resource, readable_bytes, &image.pixels, image.pixel_data);
        cursor += 8;
        available -= 8;
        mode = image.mode;
        if (mode & 8)
        {
            tim_upload_payload_native(resource, readable_bytes, &image.clut, image.clut_data);
            block_bytes = r_u32(cursor);
            if (block_bytes > available)
                abort();
            cursor += block_bytes;
            available -= block_bytes;
        }
        if ((cursor & 3) || available < 4)
            abort();
        block_bytes = r_u32(cursor);
        if (block_bytes > available)
            abort();
        cursor += block_bytes;
        available -= block_bytes;
    }
    DrawSync(0);
    return cursor;
}

void level_sub_80086A94(uint32 table, uint32 first_index)
{
    uint32 count = r_u32(table), index;
    FUNCTION_MARKER(0x80086A94, "LEVEL.BIN");
    for (index = 0; index < count; ++index) {
        uint32 offset = r_u32(table + 4 + index * 4);
        sint32 bank = (sint16)(index + first_index);
        level_sub_800418E4(table + offset, bank);
    }
}

void level_sub_80087294(void)
{
    uint32 node, previous, resource, player;
    FUNCTION_MARKER(0x80087294, "LEVEL.BIN");
    node = level_sub_8004787C();
    previous = r_u32(0x8009D64C);
    w_u32(0x8009D638, node);
    w_u32(0x8009D64C, node);
    w_u32(node + 4, previous);
    resource = level_sub_800754CC(0);
    player = level_sub_80074BB8(1, resource);
    w_u32(0x8009D654, player);
    level_sub_8007BE04(player);
    node = r_u32(0x8009D638);
    player = r_u32(0x8009D654);
    level_sub_80048DC8(node, player, 0);
}

void level_sub_8006B834(uint32 scene)
{
    uint32 node, next;
    FUNCTION_MARKER(0x8006B834, "LEVEL.BIN");
    node = r_u32(0x8009D638);
    next = r_u32(node + 4);
    w_u32(scene + 4, next);
    w_u32(node + 4, scene);
}

void sub_80061130(void)
{
    FUNCTION_MARKER(0x80061130u, "LEVEL.BIN");
    level_sub_80046874(r_u32(0x8009D654u));
}

void level_sub_800412E0(void)
{
    uint32 channel;
    FUNCTION_MARKER(0x800412E0u, "LEVEL.BIN");
    for (channel = 1u; channel < 24u; ++channel)
        level_sub_800425C4(channel);
    w_u32(0x80090FC8u, 0u);
}

uint32 level_sub_8004270C(uint32 sample, uint32 program_count, uint32 bank_header)
{
    uint32 index = 0u, entry = bank_header + 0x824u;
    uint32 limit = program_count << 4u, identifier, value, high, low;
    FUNCTION_MARKER(0x8004270Cu, "LEVEL.BIN");
    while ((sint32)index < (sint32)limit)
    {
        high = r_u8(entry + 19u);
        low = r_u8(entry + 18u);
        identifier = (high << 8) | low;
        if (sample == identifier - 1u)
        {
            value = r_u16(0x80090FD0u + (r_u8(entry) + 4u) * 2u);
            return value < 0x1000u ? value : 0x1000u;
        }
        entry += 32u;
        ++index;
    }
    return 0x800u;
}

uint32 level_sub_8006A8FC(uint32 index)
{
    FUNCTION_MARKER(0x8006A8FC, "LEVEL.BIN");
    return r_u32(0x8009EC58) + (index << 8);
}

void level_sub_8006D8A4(uint32 handle_out)
{
    FUNCTION_MARKER(0x8006D8A4u, "LEVEL.BIN");
    w_u32(handle_out, 0u);
}

uint32 level_sub_8006D84C(uint32 handle_out, uint32 object)
{
    FUNCTION_MARKER(0x8006D84Cu, "LEVEL.BIN");
    if (object) w_u32(handle_out, r_u32(object));
    else level_sub_8006D8A4(handle_out);
    return object;
}

void sub_8005D104(uint32 owner)
{
    uint32 remaining, cursor;
    FUNCTION_MARKER(0x8005D104, "LEVEL.BIN");
    cursor = owner + 0xE8;
    for (remaining = 40; remaining; --remaining) {
        w_u32(cursor, 0);
        cursor -= 4;
    }
    w_u32(owner + 0xEC, 0);
}

void level_sub_8006B350(uint32 object)
{
    static const uint32 zero_words[19] = {
        0xF8, 0x298, 0x36C, 0x370, 0x374, 0x378, 0x37C, 0x380,
        0x384, 0x20C, 0x210, 0x214, 0x228, 0x22C, 0x230,
        0x218, 0x21C, 0x220, 0x200
    };
    static const uint32 zero_halves_before[6] = {0x2DC, 0x2DA, 0x2D8, 0x2E4, 0x2E2, 0x2E0};
    static const uint32 zero_halves_after[12] = {
        0x2B4, 0x2B6, 0x2B8, 0x2BC, 0x2BE, 0x2C0,
        0x2C4, 0x2C6, 0x2C8, 0x2CC, 0x2CE, 0x2D0
    };
    uint32 index, nested, section;
    FUNCTION_MARKER(0x8006B350, "LEVEL.BIN");
    w_u32(object + 8, 0); w_u32(object + 12, 0);
    w_u32(object + 16, 0); w_u32(object + 24, 0); w_u32(object + 40, 0);
    level_sub_8006D84C(object + 44, 0);
    level_sub_8006D84C(object + 48, 0);
    nested = r_u32(object + 0x100);
    w_u32(object + 0xF4, 0x640000);
    w_u32(object + 0x294, 1); w_u32(object + 0x290, 1);
    for (index = 0; index < 15; ++index) w_u32(object + zero_words[index], 0);
    w_u32(object + 0x270, 0x10000); w_u32(object + 0x274, 0x10000);
    w_u32(object + 0x278, 0x10000);
    for (index = 15; index < 19; ++index) w_u32(object + zero_words[index], 0);
    w_u32(object + 0x204, 0); w_u32(object + 0x1FC, 0);
    if (nested)
    {
        w_u16(r_u32(object + 0x100) + 0x5C, 0xFFFF);
        w_u16(r_u32(object + 0x100) + 0x5E, 0);
        w_u16(r_u32(object + 0x100) + 0x62, 0xFFFF);
        w_u16(r_u32(object + 0x100) + 0x64, 0);
        w_u16(r_u32(object + 0x100) + 0x3E, 0);
        w_u32(r_u32(object + 0x100) + 8, 0);
    }
    for (index = 0; index < 2; ++index)
    {
        section = object + index * 0x74;
        w_u32(section + 0x114, 0); w_u16(section + 0x11E, 0xFFFF);
        w_u32(section + 0x104, 0); w_u32(section + 0x108, 0);
        w_u32(section + 0x10C, 0); w_u32(section + 0x110, 0);
        w_u16(section + 0x122, 0); w_u32(section + 0x114, 0);
        w_u16(section + 0x120, 0); w_u16(section + 0x11C, 0xFFFF);
    }
    w_u32(object + 0x288, 1); w_u32(object + 0x28C, 1); w_u32(object + 0x284, 1);
    w_u32(object + 0x24C, 0); w_u32(object + 0x250, 0); w_u32(object + 0x254, 0);
    w_u32(object + 0x1F4, 0); w_u16(object + 0x36, 0);
    for (index = 0; index < 6; ++index) w_u16(object + zero_halves_before[index], 0);
    w_u16(object + 0x2E8, 100); w_u16(object + 0x2EC, 0); w_u32(object + 0x2D4, 0);
    sub_8005D104(object);
    w_u8(object + 0x2A0, 0x40); w_u8(object + 0x2A1, 0x40); w_u8(object + 0x2A2, 0x40);
    w_u16(object + 0x2A4, 0x80); w_u16(object + 0x2A6, 0x80); w_u16(object + 0x2A8, 0x80);
    w_u16(object + 0x2AC, 0x1000); w_u16(object + 0x2AE, 0x1000); w_u16(object + 0x2B0, 0x1000);
    w_u32(object + 0x224, 0x10000);
    for (index = 0; index < 12; ++index) w_u16(object + zero_halves_after[index], 0);
    w_u32(object + 0x44, 0); w_u32(object + 0x48, 0);
    w_u32(object + 0x3C, 0); w_u32(object + 0x40, 0);
    w_u32(object + 0x38, 0); w_u32(object + 0x3A0, 0);
    w_u16(object + 0x2EA, 0xFFFF); w_u16(object + 0x3C8, 100);
    w_u16(object + 0x3CA, 0xFFFF);
}

void sub_8006A76C(uint32 object)
{
    SVECTOR rotation = {0};
    VECTOR translation = {0}, scale;
    MATRIX *matrix;
    PsxGteContext context;
    FUNCTION_MARKER(0x8006A76C, "LEVEL.BIN");
    scale.vx = r_s32(0x8003CEE8);
    scale.vy = r_s32(0x8003CEE8 + 4);
    scale.vz = r_s32(0x8003CEE8 + 8);
    scale.pad = r_s32(0x8003CEE8 + 12);
    rotation.vx = r_s16(object + 0x22A);
    rotation.vy = r_s16(object + 0x22E);
    rotation.vz = r_s16(object + 0x232);
    matrix = (MATRIX *)psx_addr(object + 0x340, sizeof(MATRIX));
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&rotation, matrix);
    psx_gte_restore_context(&context);
    translation.vx = r_s16(object + 0x20E);
    translation.vy = r_s16(object + 0x212);
    translation.vz = r_s16(object + 0x216);
    TransMatrix(matrix, &translation);
    scale.vx = r_s32(object + 0x270) >> 4;
    scale.vy = r_s32(object + 0x274) >> 4;
    scale.vz = r_s32(object + 0x278) >> 4;
    /* TODO: bind packed column scaling through the existing SDK */
    attachment_scale_native(matrix, &scale);
}

void level_sub_800467EC(uint32 player)
{
    uint32 state, weapon;
    sint32 index, first, second;
    FUNCTION_MARKER(0x800467ECu, "LEVEL.BIN");
    state = r_u32(player + 0x388u);
    index = (sint8)r_u8(state + 0x54u);
    weapon = state + (uint32)index * 2u;
    first = (sint16)r_u16(weapon + 0x66u);
    second = (sint16)r_u16(weapon + 0x56u);
    if ((sint8)r_u8(0x8009E878u + (uint32)index) == 7)
    {
        w_u32(state + 0x108u, 0u);
        w_u32(state + 0x10Cu, 0u);
    }
    else
    {
        draft_missing_call(0x80046700u, state + 0x108u, (uint32)first, 0u, 2u);
        draft_missing_call(0x80046700u, state + 0x10Cu, (uint32)second, 0u, 3u);
    }
}

sint32 sub_8005F28C(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 kind, uint32 duration, uint32 identifier, uint32 mask, uint32 output)
{
    uint32 slot, record, scan, generated, current, count;
    FUNCTION_MARKER(0x8005F28C, "LEVEL.BIN");
    slot = r_u32(0x80099ED0);
    if ((sint32)slot >= 50) return -1;
    record = 0x80099F4C + (slot << 5);
    w_u32(record, text);
    w_u16(record + 4, x);
    w_u16(record + 6, y);
    w_u8(record + 8, red);
    w_u8(record + 9, green);
    w_u8(record + 10, blue);
    w_u8(record + 11, kind);
    w_u32(record + 12, duration);
    if ((identifier & 255) == 0xFE)
    {
        scan = 0;
        generated = (sub_8001552C() & 0x7F) + 120;
        if (r_s32(0x80099ED0) > 0)
        {
            do
            {
                current = r_u8(0x80099F4C + (scan << 5) + 31);
                scan++;
                if (current == (generated & 255))
                {
                    scan = 0;
                    generated = (sub_8001552C() & 0x7F) + 120;
                }
            } while ((sint32)scan < r_s32(0x80099ED0));
        }
        w_u8(output, generated);
        /* original uses the final scan index for this store */
        w_u8(0x80099F4C + (scan << 5) + 31, generated);
    }
    else w_u8(record + 31, identifier);
    count = r_u32(0x80099ED0);
    w_u32(record + 16, 0xFFFFFFFE);
    w_u32(record + 24, mask);
    w_u32(0x80099ED0, count + 1);
    return (sint32)slot;
}

void level_sub_800469E0(void)
{
    static const uint32 sources[13] = {
        0x8009E834u, 0x8009E838u, 0x8009E83Cu, 0x8009E840u,
        0x8009E844u, 0x8009E848u, 0x8009E84Cu, 0x8009E870u,
        0x8009E850u, 0x8009E854u, 0x8009E858u, 0x8009E85Cu, 0x8009E860u
    };
    uint32 values[13], index;
    FUNCTION_MARKER(0x800469E0u, "LEVEL.BIN");
    for (index = 0u; index < 13u; ++index) values[index] = r_u32(sources[index]);
    for (index = 0u; index < 13u; ++index) w_u32(0x8009367Cu + index * 0x44u, values[index]);
}

void level_sub_800758B4(uint32 controller, uint32 slot, uint32 scale, uint32 mode)
{
    uint32 record;
    FUNCTION_MARKER(0x800758B4u, "LEVEL.BIN");
    record = 0x800B75F0u + controller * 0xD0u + slot * 0x34u;
    if (mode == 2u) scale = r_u32(record + 0x18u);
    else if (mode == 3u) scale *= r_u32(record + 0x18u);
    else if (mode == 4u) scale = (uint32)((sint32)r_u32(record + 0x18u) >> (scale & 31u));
    else if (mode == 5u) scale = r_u32(record + 0x18u) << (scale & 31u);
    if (r_u32(record + 0x20u))
    {
        w_u32(record + 0x10u, scale);
        w_u32(record + 0x14u, 0u - scale);
    }
    else
    {
        w_u32(record + 0x10u, 0u - scale);
        w_u32(record + 0x14u, scale);
    }
    if (!mode) w_u32(record + 0x18u, scale);
    w_u32(record + 0x1Cu, scale);
}

void level_sub_80075810(uint32 controller, uint32 slot, uint32 negative_button,
    uint32 positive_button, uint32 modifier, uint32 mode, uint32 scale,
    uint32 invert, uint32 enabled)
{
    uint32 record;
    FUNCTION_MARKER(0x80075810u, "LEVEL.BIN");
    record = 0x800B75F0u + controller * 0xD0u + slot * 0x34u;
    w_u32(record + 4u, positive_button);
    w_u32(record, negative_button);
    w_u32(record + 8u, modifier);
    w_u32(record + 12u, mode);
    w_u32(record + 32u, invert);
    level_sub_800758B4(controller, slot, scale, 0u);
    if (enabled)
    {
        w_u32(record + 0x28u, 0x200000u);
        w_u32(record + 0x2Cu, 0u);
        w_u32(record + 0x30u, 2u);
    }
}

uint32 sub_80066894(void)
{
    uint32 node;
    FUNCTION_MARKER(0x80066894u, "LEVEL.BIN");
    node = r_u32(0x8009D5B4u);
    if (!node)
    {
        printf("AllocateHandlerRegistration: The g_pHandlerRegFreeList is empty\n");
        return 0u;
    }
    w_u32(0x8009D5B4u, r_u32(node + 32u));
    level_sub_8006D84C(node, 0u);
    w_u32(node + 4u, 0u);
    w_u32(node + 8u, 0u);
    level_sub_8006D84C(node + 12u, 0u);
    w_u32(node + 0x10u, 0u);
    w_u32(node + 0x14u, 0xFFFFFFFFu);
    w_u32(node + 0x18u, 0u);
    w_u32(node + 0x1Cu, 0xFFFFFFFFu);
    w_u32(node + 0x20u, 0u);
    return node;
}

void message_callback_80069514_refs_native(XportMemoryRef packet_view, uint32 script, uint32 selected)
{
    uint32 top, stack, filter, record_id, first = 0, second = 0;
    uint32 category = 0xFFFFFFFF, record, owner, handle, event, instance, callback_offset;
    top = r_u32(0x8009D5A8);
    stack = top - 2;
    w_u32(0x8009D5A8, top - 1);
    w_u32(0x8009D5A8, stack);
    filter = r_u32(0x800AD264 + ((top - 1) << 3));
    record_id = r_u32(0x800AD264 + (top << 3));
    switch (filter) {
    case 0: break;
    case 1:
    case 2:
        stack = r_u32(0x8009D5A8);
        category = r_u32(0x800AD264 + (stack << 3));
        w_u32(0x8009D5A8, stack - 1);
        break;
    case 3:
    case 4:
        stack = r_u32(0x8009D5A8);
        second = r_u32(0x800AD264 + (stack << 3));
        first = r_u32(0x800AD264 + ((stack - 1) << 3));
        w_u32(0x8009D5A8, stack - 1);
        w_u32(0x8009D5A8, stack - 2);
        break;
    case 5:
        stack = r_u32(0x8009D5A8);
        second = r_u32(0x800AD264 + (stack << 3));
        first = r_u32(0x800AD264 + ((stack - 1) << 3));
        category = r_u32(0x800AD264 + ((stack - 2) << 3));
        w_u32(0x8009D5A8, stack - 1);
        w_u32(0x8009D5A8, stack - 2);
        w_u32(0x8009D5A8, stack - 3);
        break;
    default:
        printf("Fatal Error: Unhandled FilterType(%d) for Func_RegisterMsg.\n", (sint32)filter);
        return;
    }
    record = sub_800694C8(record_id, script);
    if (!record) return;
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet_view.guest_address);
    else memcpy(&handle, packet_view.host_pointer, sizeof(handle));
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    event = r_u16(record);
    callback_offset = r_u16(record + 2);
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) instance = r_u32(packet_view.guest_address + 0xC);
    else memcpy(&instance, (const uint8 *)packet_view.host_pointer + 0xC, sizeof(instance));
    sub_8006692C(event, owner, instance, filter, first, second, category,
        script + callback_offset, selected);
}

void sub_80069514(uint32 packet_view, uint32 script, uint32 selected)
{
    FUNCTION_MARKER(0x80069514, "LEVEL.BIN");
    message_callback_80069514_refs_native(xport_guest_ref(packet_view), script, selected);
}

uint32 sub_80066000(uint32 object, uint32 trigger, uint32 offset)
{
    uint32 base;
    FUNCTION_MARKER(0x80066000u, "LEVEL.BIN");
    if (trigger) base = r_u32(trigger + 4u) + 32u;
    else
    {
        if (!object) return 0u;
        base = object + 32u;
    }
    return base + offset;
}

uint32 sub_800694C8(uint32 index, uint32 table)
{
    FUNCTION_MARKER(0x800694C8u, "LEVEL.BIN");
    if (index < r_u32(table)) return table + 4u + index * 4u;
    printf("GetHandlerRec: Can't find record for localMessageIndex! (%d)\n", (sint32)index);
    return 0u;
}

uint32 sub_8006602C(uint32 object, uint32 trigger)
{
    uint32 data;
    sint32 type;
    FUNCTION_MARKER(0x8006602Cu, "LEVEL.BIN");
    if (trigger) return r_u32(r_u32(trigger + 4u) + 0x54u);
    if (!object) return 0xFFFFFFFFu;
    if (sub_8006D8AC(object)) return 0xFFFFFFFFu;
    data = r_u32(r_u32(object + 0x1Cu) + 4u);
    type = (sint32)r_u32(data + 12u);
    if (type == 3) return r_u32(data + 0x78u);
    if (type < 4)
    {
        if (type != 2) return 0xFFFFFFFFu;
    }
    else if (type != 4 && type != 6) return 0xFFFFFFFFu;
    return r_u32(data + 0x64u);
}

void sub_8008DAA8(uint32 instance, uint32 value)
{
    FUNCTION_MARKER(0x8008DAA8u, "LEVEL.BIN");
    if (instance) w_u32(instance + 0x68u, value);
}

uint32 sub_80061168(uint32 type, uint32 resource)
{
    uint32 data = 0;
    FUNCTION_MARKER(0x80061168, "LEVEL.BIN");
    if (resource) data = r_u32(resource + 4);
    if (type == 1) return level_sub_8007BD68();
    if (type == 0x4C) return sub_80061244(resource, data);
    return 0;
}

uint32 sub_80059C88(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, first, second, mode, state, yes, no, base, pointer, selected;
    sint32 depth;
    FUNCTION_MARKER(0x80059C88, "LEVEL.BIN");
    operand = r_u32(command + 4);
    first = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    mode = r_u16(command);
    second = sub_8005D148(3, flags, operand, owner);
    state = r_u32(0x80099EC4);
    yes = r_u16(command + 12);
    depth = r_s16(state + 0x1E);
    no = r_u16(command + 14);
    if (depth) base = r_u32(state + (((uint32)depth - 1) << 4) + 0x2C);
    else
    {
        pointer = r_u32(state + 0x10);
        base = r_u32(pointer + 12);
    }
    switch ((sint16)mode)
    {
    case 1: selected = first == second ? yes : no; break;
    case 2: selected = (sint32)second < (sint32)first ? yes : no; break;
    case 3: selected = (sint32)first < (sint32)second ? yes : no; break;
    case 4: selected = first != second ? yes : no; break;
    default: return command;
    }
    return base + ((uint32)(sint32)(sint16)selected << 2);
}

uint32 sub_8005D148(uint32 position, uint32 flags, uint32 value, uint32 owner)
{
    FUNCTION_MARKER(0x8005D148, "LEVEL.BIN");
    if (flags & (1U << ((position - 1) & 31))) return level_sub_8005CBA8(value, owner);
    return value;
}

uint32 level_script_step_native(XportMemoryRef cursor, uint32 owner, uint32 state, uint32 frame, uint32 mode, uint32 layer)
{
    uint32 descriptor, instruction, word, handler, next;
    w_u32(0x80099EB4, frame);
    w_u32(0x80099EC4, state);
    w_u32(0x80099EC0, 0);
    w_u32(0x80099EB0, mode);
    descriptor = r_u32(state + 0x10);
    w_u32(0x80099EB8, layer);
    w_u32(0x80099EBC, descriptor);
    if (cursor.kind == XPORT_MEMORY_REF_GUEST) instruction = r_u32(cursor.guest_address);
    else memcpy(&instruction, cursor.host_pointer, sizeof(instruction));
    word = r_u32(instruction);
    handler = r_u32(0x80099B38 + (word >> 24) * 12);
    next = script_command_dispatch_native(handler, owner, instruction, (word >> 16) & 0xFF, 0);
    if (cursor.kind == XPORT_MEMORY_REF_GUEST) w_u32(cursor.guest_address, next);
    else memcpy(cursor.host_pointer, &next, sizeof(next));
    return r_u32(0x80099EC0);
}

uint32 sub_8005D18C(uint32 cursor, uint32 owner, uint32 state, uint32 frame, uint32 mode, uint32 layer)
{
    FUNCTION_MARKER(0x8005D18C, "LEVEL.BIN");
    return level_script_step_native(xport_guest_ref(cursor), owner, state, frame, mode, layer);
}

uint32 level_sub_8008CDF4(uint32 state)
{
    FUNCTION_MARKER(0x8008CDF4u, "LEVEL.BIN");
    w_u32(state + 0x18u, 0u);
    return state;
}

uint32 level_sub_8008CFE8(uint32 state)
{
    uint32 index;
    FUNCTION_MARKER(0x8008CFE8u, "LEVEL.BIN");
    w_u32(state + 0x3Cu, 0u);
    w_u32(state + 0x40u, 0u);
    for (index = 0u; index < 6u; ++index)
        level_sub_8008CDF4(state + 0x44u + index * 0x1Cu);
    w_u32(state + 0xECu, 0u);
    return state;
}

uint32 level_sub_8006A910(uint32 identity)
{
    uint32 count, index, record;
    FUNCTION_MARKER(0x8006A910, "LEVEL.BIN");
    if (identity == 0xFFFFFFFF) return 0xFFFFFFFF;
    count = r_u32(0x8009EC54);
    if (!count) return 0xFFFFFFFF;
    record = r_u32(0x8009EC58);
    for (index = 0; index < count; ++index, record += 0x100)
        if (r_u32(record) == identity) return index;
    return 0xFFFFFFFF;
}

uint32 level_sub_80074BB8(uint32 type, uint32 resource)
{
    uint32 scene;
    FUNCTION_MARKER(0x80074BB8u, "LEVEL.BIN");
    if (r_u32(resource) & 1u) return 0u;
    scene = level_sub_8006D574(type, resource);
    if (!scene) return 0u;
    level_sub_8006B834(scene);
    w_u32(resource, r_u32(resource) | 1u);
    w_u32(scene + 0x1Cu, resource);
    if (r_u32(r_u32(resource + 4u) + 12u))
        sub_800665BC(scene, 0u);
    level_sub_80074AD8(scene, resource);
    return scene;
}

void level_sub_800425C4(uint32 voice)
{
    uint32 record;
    FUNCTION_MARKER(0x800425C4u, "LEVEL.BIN");
    if ((sint32)voice <= 0) return;
    SpuSetVoiceVolume((sint32)voice, 0, 0);
    SpuSetVoicePitch((sint32)voice, 0);
    SpuSetKey(0, 1u << (voice & 31u));
    record = 0x8009115Cu + voice * 52u;
    w_u8(0x800910D0u + voice, 0u);
    w_u8(record + 0x12u, 0u);
    w_u8(record + 0x0Eu, 0u);
    level_sub_8006D84C(record + 4u, 0u);
    w_u16(record + 0x28u, 0u);
}

void level_sub_80087080(uint32 material, uint32 bsd, uint32 base)
{
    static const uint32 material_fields[3] = {0x38, 0x84, 0x9C};
    static const uint32 bsd_fields[3] = {0x564, 0x574, 0x55C};
    static const uint32 leading_fields[4] = {0xB4, 0x88, 0x90, 0xC4};
    static const uint32 trailing_fields[5] = {0x24, 0x2C, 0x30, 0x34, 0xC0};
    uint32 value, list, index, slot, field;
    FUNCTION_MARKER(0x80087080, "LEVEL.BIN");
    value = r_u32(material + 8);
    if (value == 0xFFFFFFFF) w_u32(material + 8, 0);
    else
    {
        list = base + value;
        w_u32(material + 8, list);
        index = 0;
        while (index < r_u16(list))
        {
            slot = list + 4 + index * 4;
            value = r_u32(slot);
            w_u32(slot, value == 0xFFFFFFFF ? 0 : value + r_u32(bsd + 0x544));
            index = (index + 1) & 0xFFFF;
        }
    }
    for (index = 0; index < 3; ++index)
    {
        value = r_u32(material + material_fields[index]);
        w_u32(material + material_fields[index],
            value == 0xFFFFFFFF ? 0 : value + r_u32(bsd + bsd_fields[index]));
    }
    for (index = 0; index < 4; ++index)
    {
        field = material + leading_fields[index];
        value = r_u32(field);
        if (value) w_u32(field, base + value);
    }
    value = r_u32(material + 4);
    if (value)
    {
        w_u32(material + 4, base + value);
        level_sub_80086798(material);
    }
    value = r_u32(material + 12);
    if (value)
    {
        w_u32(material + 12, base + value);
        level_sub_8003F788(material);
    }
    for (index = 0; index < 5; ++index)
    {
        field = material + trailing_fields[index];
        value = r_u32(field);
        if (value) w_u32(field, base + value);
    }
}
