#include "game_draft_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include <string.h>

uint32 level_sub_8008E354(uint32 owner, uint32 bone, uint32 output, uint32 offset, uint32 matrix)
{
    uint32 model;
    FUNCTION_MARKER(0x8008E354, "LEVEL.BIN");
    model = r_u32(owner + 0x100);
    return level_sub_8008DABC(owner, model, bone, output, offset, matrix);
}

void level_attachment_point_native(uint32 owner, uint32 model, uint32 bone,
    XportMemoryRef output, XportMemoryRef offset, XportMemoryRef matrix)
{
    uint32 axis, base, bone_offset, animated, stack, first, second, third, value;
    uint32 related, data, rotation[5], translation[3];
    uint16 component;
    VECTOR transformed;
    sint32 flags;
    MATRIX *native_matrix;
    SVECTOR *native_point;
    if (!model) return;
    animated = r_u32(model + 0x84);
    bone_offset = bone << 3;
    if (!animated)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            base = r_u32(model + 0x2C);
            component = r_u16(base + bone_offset + axis * 2);
            if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address + axis * 2, component);
            else memcpy((uint8 *)output.host_pointer + axis * 2, &component, sizeof(component));
        }
        if (r_u32(owner + 8) == 1)
        {
            related = r_u32(0x8009D638);
            data = r_u32(related + 0x388);
            if (output.kind == XPORT_MEMORY_REF_GUEST) component = r_u16(output.guest_address + 2);
            else memcpy(&component, (uint8 *)output.host_pointer + 2, sizeof(component));
            value = component + r_u16(data + 0x94);
            if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address + 2, value);
            else
            {
                component = value;
                memcpy((uint8 *)output.host_pointer + 2, &component, sizeof(component));
            }
        }
    }
    stack = r_u32(0x8009D320);
    for (axis = 0; axis < 8; axis += 2)
    {
        first = xport_gte_read_control(axis);
        second = xport_gte_read_control(axis + 1);
        w_u32(0x8009D324 + stack + axis * 4, first);
        w_u32(0x8009D324 + stack + (axis + 1) * 4, second);
    }
    w_u32(0x8009D320, stack + 32);
    if (animated)
    {
        if ((offset.kind == XPORT_MEMORY_REF_GUEST && offset.guest_address)
            || (offset.kind == XPORT_MEMORY_REF_HOST && offset.host_pointer))
        {
            base = r_u32(model + 0x88);
            if (!base)
            {
                base = r_u32(model + 0x8C);
                if (!base) base = r_u32(model + 0x90);
            }
            first = r_u32(base + bone_offset);
            second = r_u32(base + bone_offset + 4);
            bone_rotation(first, second, rotation);
            for (axis = 0; axis < 3; ++axis)
            {
                base = r_u32(model + 0x94);
                translation[axis] = r_s16(base + bone_offset + axis * 2);
            }
            for (axis = 0; axis < 5; ++axis) xport_gte_write_control(axis, rotation[axis]);
            for (axis = 0; axis < 3; ++axis) xport_gte_write_control(5 + axis, translation[axis]);
            if (offset.kind == XPORT_MEMORY_REF_GUEST)
            {
                xport_gte_write_data(0, r_u32(offset.guest_address));
                xport_gte_write_data(1, r_u32(offset.guest_address + 4));
            }
            else
            {
                memcpy(&first, offset.host_pointer, sizeof(first));
                xport_gte_write_data(0, first);
                memcpy(&component, (uint8 *)offset.host_pointer + 4, sizeof(component));
                xport_gte_write_data(1, component);
            }
            xport_gte_execute(0x480012);
            first = xport_gte_read_data(25);
            second = xport_gte_read_data(26);
            third = xport_gte_read_data(27);
            if (output.kind == XPORT_MEMORY_REF_GUEST)
            {
                w_u16(output.guest_address, first);
                w_u16(output.guest_address + 2, second);
                w_u16(output.guest_address + 4, third);
            }
            else
            {
                component = first;
                memcpy(output.host_pointer, &component, sizeof(component));
                component = second;
                memcpy((uint8 *)output.host_pointer + 2, &component, sizeof(component));
                component = third;
                memcpy((uint8 *)output.host_pointer + 4, &component, sizeof(component));
            }
        }
        else
        {
            for (axis = 0; axis < 3; ++axis)
            {
                base = r_u32(model + 0x94);
                component = r_u16(base + bone_offset + axis * 2);
                if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address + axis * 2, component);
                else memcpy((uint8 *)output.host_pointer + axis * 2, &component, sizeof(component));
            }
        }
    }
    if (matrix.kind == XPORT_MEMORY_REF_GUEST)
        bone_install_controls(matrix.guest_address ? matrix.guest_address : owner + 0x340);
    else if (matrix.host_pointer)
    {
        native_matrix = (MATRIX *)matrix.host_pointer;
        SetRotMatrix(native_matrix);
        SetTransMatrix(native_matrix);
    }
    else bone_install_controls(owner + 0x340);
    if (animated)
    {
        if (output.kind == XPORT_MEMORY_REF_GUEST)
        {
            xport_gte_write_data(0, r_u32(output.guest_address));
            xport_gte_write_data(1, r_u32(output.guest_address + 4));
        }
        else
        {
            memcpy(&first, output.host_pointer, sizeof(first));
            xport_gte_write_data(0, first);
            memcpy(&component, (uint8 *)output.host_pointer + 4, sizeof(component));
            xport_gte_write_data(1, component);
        }
        xport_gte_execute(0x480012);
        first = xport_gte_read_data(25);
        second = xport_gte_read_data(26);
        third = xport_gte_read_data(27);
        if (output.kind == XPORT_MEMORY_REF_GUEST)
        {
            w_u16(output.guest_address, first);
            w_u16(output.guest_address + 2, second);
            w_u16(output.guest_address + 4, third);
        }
        else
        {
            component = first;
            memcpy(output.host_pointer, &component, sizeof(component));
            component = second;
            memcpy((uint8 *)output.host_pointer + 2, &component, sizeof(component));
            component = third;
            memcpy((uint8 *)output.host_pointer + 4, &component, sizeof(component));
        }
        if (r_u32(owner + 8) == 1)
        {
            related = r_u32(0x8009D638);
            data = r_u32(related + 0x388);
            if (output.kind == XPORT_MEMORY_REF_GUEST) component = r_u16(output.guest_address + 2);
            else memcpy(&component, (uint8 *)output.host_pointer + 2, sizeof(component));
            value = component + r_u16(data + 0x94);
            if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address + 2, value);
            else
            {
                component = value;
                memcpy((uint8 *)output.host_pointer + 2, &component, sizeof(component));
            }
        }
    }
    else
    {
        native_point = output.kind == XPORT_MEMORY_REF_GUEST
            ? (SVECTOR *)psx_addr(output.guest_address, sizeof(SVECTOR)) : (SVECTOR *)output.host_pointer;
        RotTrans(native_point, &transformed, &flags);
    }
    stack = r_u32(0x8009D320) - 32;
    second = r_u32(0x8009D324 + stack + 4);
    w_u32(0x8009D320, stack);
    first = r_u32(0x8009D324 + stack);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    for (axis = 2; axis < 8; axis += 2)
    {
        second = r_u32(0x8009D324 + stack + (axis + 1) * 4);
        first = r_u32(0x8009D324 + stack + axis * 4);
        xport_gte_write_control(axis, first);
        xport_gte_write_control(axis + 1, second);
    }
    if (!animated)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            if (axis == 0) component = transformed.vx;
            else if (axis == 1) component = transformed.vy;
            else component = transformed.vz;
            if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address + axis * 2, component);
            else memcpy((uint8 *)output.host_pointer + axis * 2, &component, sizeof(component));
        }
    }
}

uint32 level_sub_8008DABC(uint32 owner, uint32 model, uint32 bone, uint32 output, uint32 offset, uint32 matrix)
{
    FUNCTION_MARKER(0x8008DABC, "LEVEL.BIN");
    level_attachment_point_native(owner, model, bone, xport_guest_ref(output), xport_guest_ref(offset), xport_guest_ref(matrix));
    return output;
}

void level_sub_80044E0C(uint32 object, uint32 anchor, uint32 first_bone, uint32 second_bone,
    uint32 model, uint32 first_offset, uint32 second_offset, uint32 first_out, uint32 second_out)
{
    FUNCTION_MARKER(0x80044E0Cu, "LEVEL.BIN");
    attachment_anchor_refs_native(object, xport_guest_ref(anchor), first_bone, second_bone, model,
        xport_guest_ref(first_offset), xport_guest_ref(second_offset), xport_guest_ref(first_out), xport_guest_ref(second_out));
}

void attachment_anchor_refs_native(uint32 object, XportMemoryRef anchor, uint32 first_bone, uint32 second_bone,
    uint32 model, XportMemoryRef first_offset, XportMemoryRef second_offset, XportMemoryRef first_out, XportMemoryRef second_out)
{
    uint32 first_model = model, second_model = model, axis, encoded;
    sint16 component;
    if (model) {
        level_model_point_native(model, second_bone, second_out);
        level_model_point_native(model, first_bone, first_out);
    } else {
        second_model = r_u32(object + 0x100);
        level_attachment_point_native(object, second_model, second_bone, second_out, second_offset, xport_guest_ref(0));
        first_model = r_u32(object + 0x100);
        level_attachment_point_native(object, first_model, first_bone, first_out, first_offset, xport_guest_ref(0));
    }
    if ((first_out.kind == XPORT_MEMORY_REF_HOST && !first_model) ||
        (second_out.kind == XPORT_MEMORY_REF_HOST && !second_model))
        draft_fail_fast("Model did not produce native attachment points", object);
    for (axis = 0; axis < 3; ++axis) {
        if (second_out.kind == XPORT_MEMORY_REF_GUEST) component = r_s16(second_out.guest_address + axis * 2);
        else memcpy(&component, (const uint8 *)second_out.host_pointer + axis * 2, sizeof(component));
        encoded = (uint32)(sint32)component << 16;
        if (anchor.kind == XPORT_MEMORY_REF_GUEST) w_u32(anchor.guest_address + axis * 4, encoded);
        else memcpy((uint8 *)anchor.host_pointer + axis * 4, &encoded, sizeof(encoded));
    }
}

static void ray_copy_pair(uint32 destination, uint32 source)
{
    uint32 words[2], word, address, shift, upper, lower;
    for (word = 0; word < 2; ++word) {
        address = source + word * 4;
        upper = r_u32((address + 3) & 0xFFFFFFFC);
        lower = r_u32(address & 0xFFFFFFFC);
        shift = (address & 3) * 8;
        words[word] = shift ? (upper << (32 - shift)) | (lower >> shift) : lower;
    }
    for (word = 0; word < 2; ++word) {
        address = destination + word * 4 + 3;
        shift = (3 - (address & 3)) * 8;
        address &= 0xFFFFFFFC;
        if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF << (32 - shift))) | (words[word] >> shift));
        else w_u32(address, words[word]);
        address = destination + word * 4;
        shift = (address & 3) * 8;
        address &= 0xFFFFFFFC;
        if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF >> (32 - shift))) | (words[word] << shift));
        else w_u32(address, words[word]);
    }
}

static sint32 ray_triangle_edge(uint32 context, uint32 vertex_offset, uint32 next_offset)
{
    uint32 vertex, next, point[3], origin[3], endpoint[3], cross[3], axis, normal;
    uint32 first, second;
    vertex = r_u32(context + vertex_offset);
    if (vertex_offset == 100) {
        origin[0] = r_u16(vertex);
        point[0] = r_u16(context + 16);
        point[1] = r_u16(context + 18);
    } else {
        point[0] = r_u16(context + 16);
        point[1] = r_u16(context + 18);
        origin[0] = r_u16(vertex);
    }
    point[2] = r_u16(context + 20);
    origin[1] = r_u16(vertex + 2);
    origin[2] = r_u16(vertex + 4);
    w_u16(context + 32, (uint16)(point[0] - origin[0]));
    w_u16(context + 36, (uint16)(point[2] - origin[2]));
    w_u16(context + 34, (uint16)(point[1] - origin[1]));
    vertex = r_u32(context + vertex_offset);
    next = r_u32(context + next_offset);
    origin[0] = r_u16(vertex);
    endpoint[0] = r_u16(next);
    endpoint[1] = r_u16(next + 2);
    endpoint[2] = r_u16(next + 4);
    origin[1] = r_u16(vertex + 2);
    origin[2] = r_u16(vertex + 4);
    w_u16(context + 40, (uint16)(endpoint[0] - origin[0]));
    w_u16(context + 44, (uint16)(endpoint[2] - origin[2]));
    w_u16(context + 42, (uint16)(endpoint[1] - origin[1]));
    first = (uint32)r_s16(context + 32);
    second = (uint32)r_s16(context + 34);
    xport_gte_write_control(0, first);
    first = (uint32)r_s16(context + 36);
    xport_gte_write_control(2, second);
    xport_gte_write_control(4, first);
    for (axis = 0; axis < 3; ++axis) endpoint[axis] = (uint32)r_s16(context + 40 + axis * 2);
    for (axis = 0; axis < 3; ++axis) xport_gte_write_data(9 + axis, endpoint[axis]);
    xport_gte_execute(0x178000C);
    for (axis = 0; axis < 3; ++axis) cross[axis] = xport_gte_read_data(9 + axis);
    for (axis = 0; axis < 3; ++axis) w_u16(context + 48 + axis * 2, (uint16)cross[axis]);
    normal = r_u32(context + 96);
    first = r_u32(normal); second = r_u32(normal + 4);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    for (axis = 0; axis < 3; ++axis) cross[axis] = r_u16(context + 48 + axis * 2);
    for (axis = 0; axis < 3; ++axis) xport_gte_write_data(9 + axis, cross[axis]);
    xport_gte_execute(0x41E012);
    return (sint32)xport_gte_read_data(25);
}

typedef struct RAY_RESULT
{
    uint32 normal[2], point[2], material[10], fraction;
} RAY_RESULT;

static void level_ray_capture_pair(uint32 words[2], uint32 source)
{
    uint32 word, address, shift, upper, lower;
    for (word = 0; word < 2; ++word) {
        address = source + word * 4;
        upper = r_u32((address + 3) & 0xFFFFFFFC);
        lower = r_u32(address & 0xFFFFFFFC);
        shift = (address & 3) * 8;
        words[word] = shift ? (upper << (32 - shift)) | (lower >> shift) : lower;
    }
}

static uint32 level_ray_leaf_native(uint32 context, RAY_RESULT *private_result)
{
    uint32 index = 0u, triangle, bounds, vertex, normal, axis, first, second, fraction, denominator, numerator;
    uint32 hit, material, list, output, values[3], vertex_index;
    sint32 start_y, end_y, minimum, maximum, value, plane_start, plane_end;
    start_y = (sint16)r_u16(context + 2u); end_y = (sint16)r_u16(context + 10u);
    if (start_y < end_y) { w_u32(context + 88u, (uint32)start_y); maximum = end_y; }
    else { maximum = (sint16)r_u16(context + 2u); w_u32(context + 88u, (uint32)end_y); }
    w_u32(context + 92u, (uint32)maximum);
    first = r_u16(context); second = r_u16(context + 8u);
    values[1] = r_u16(context + 10u); values[2] = r_u16(context + 12u);
    w_u16(context + 24u, (uint16)(second - first));
    first = r_u16(context + 4u); second = r_u16(context + 2u);
    w_u16(context + 28u, (uint16)(values[2] - first)); w_u16(context + 26u, (uint16)(values[1] - second));
    first = r_u32(context + 76u); w_u32(context + 84u, 0xFFFFFFFFu); w_u32(context + 80u, first);
    while ((sint32)index < (sint32)r_u32(context + 64u)) {
        list = r_u32(context + 60u);
        first = (uint32)r_s16(list + index * 2u);
        triangle = r_u32(context + 56u) + first * 10u;
        bounds = r_u32(0x800AB8F8u);
        first = (uint32)r_s16(triangle + 6u);
        normal = r_u32(bounds + 32u) + first * 8u;
        w_u32(context + 96u, normal);
        vertex_index = (uint32)r_s16(triangle);
        vertex = r_u32(bounds + 28u) + vertex_index * 8u;
        w_u32(context + 100u, vertex);
        vertex_index = (uint32)r_s16(triangle + 2u);
        vertex = r_u32(bounds + 28u) + vertex_index * 8u;
        w_u32(context + 104u, vertex);
        vertex_index = (uint32)r_s16(triangle + 4u);
        vertex = r_u32(bounds + 28u) + vertex_index * 8u;
        first = r_u32(context + 100u);
        w_u32(context + 108u, vertex);
        second = r_u32(context + 104u);
        minimum = r_s16(first + 2u); maximum = r_s16(second + 2u);
        if (minimum > maximum) { value = minimum; minimum = maximum; maximum = value; }
        value = r_s16(vertex + 2u);
        if (value < minimum) minimum = value; else if (maximum < value) maximum = value;
        if (maximum < (sint32)r_u32(context + 88u) || (sint32)r_u32(context + 92u) < minimum) { ++index; continue; }
        normal = r_u32(context + 96u);
        first = r_u32(context); second = r_u32(context + 4u);
        xport_gte_write_control(0u, first); xport_gte_write_control(1u, second);
        first = r_u32(context + 8u); second = r_u32(context + 12u);
        xport_gte_write_control(3u, first); xport_gte_write_control(4u, second);
        for (axis = 0u; axis < 3u; ++axis) values[axis] = r_u16(normal + axis * 2u);
        for (axis = 0u; axis < 3u; ++axis) xport_gte_write_data(9u + axis, values[axis]);
        xport_gte_execute(0x41E012u);
        first = xport_gte_read_data(25u); second = xport_gte_read_data(27u);
        value = r_s16(triangle + 8u);
        plane_start = (sint32)((uint32)((sint32)first >> 15) + (uint32)value);
        value = r_s16(triangle + 8u);
        plane_end = (sint32)((uint32)((sint32)second >> 15) + (uint32)value);
        if (plane_start < 0 || (sint32)((uint32)plane_start ^ (uint32)plane_end) >= 0) { ++index; continue; }
        first = (uint32)plane_start; second = plane_end < 0 ? 0u - (uint32)plane_end : (uint32)plane_end;
        denominator = first + second; numerator = first << 12u;
        if (!denominator || (denominator == 0xFFFFFFFFu && numerator == 0x80000000u))
            draft_fail_fast("Ray triangle division trap", 0x8003DC10u);
        fraction = (uint32)((sint32)numerator / (sint32)denominator);
        if ((sint32)fraction >= (sint32)r_u32(context + 80u)) { ++index; continue; }
        xport_gte_write_data(8u, fraction);
        for (axis = 0u; axis < 3u; ++axis) values[axis] = r_u16(context + 24u + axis * 2u);
        for (axis = 0u; axis < 3u; ++axis) xport_gte_write_data(9u + axis, values[axis]);
        xport_gte_execute(0x198003D);
        for (axis = 0u; axis < 3u; ++axis) values[axis] = xport_gte_read_data(9u + axis);
        for (axis = 0u; axis < 3u; ++axis) w_u16(context + 16u + axis * 2u, (uint16)values[axis]);
        first = r_u16(context + 16u); second = r_u16(context);
        values[1] = r_u16(context + 18u); values[2] = r_u16(context + 2u);
        w_u16(context + 16u, (uint16)(first + second));
        first = r_u16(context + 20u);
        w_u16(context + 18u, (uint16)(values[1] + values[2]));
        second = r_u16(context + 4u);
        w_u16(context + 20u, (uint16)(first + second));
        if (ray_triangle_edge(context, 100u, 104u) < 0 || ray_triangle_edge(context, 104u, 108u) < 0 ||
            ray_triangle_edge(context, 108u, 100u) < 0) { ++index; continue; }
        if (private_result) {
            list = r_u32(context + 60);
            w_u32(context + 80, fraction);
            w_u32(context + 76, fraction);
            first = (uint32)r_s16(list + index * 2);
            w_u32(context + 84, first);
            level_ray_capture_pair(private_result->point, context + 16);
            private_result->material[0] = private_result->point[0];
            private_result->material[1] = private_result->point[1];
            normal = r_u32(context + 96);
            level_ray_capture_pair(private_result->normal, normal);
            private_result->material[2] = private_result->normal[0];
            private_result->material[3] = private_result->normal[1];
            first = r_u16(triangle + 8);
            private_result->normal[1] = (private_result->normal[1] & 0xFFFF) | (first << 16);
            for (axis = 0; axis < 3; ++axis) {
                vertex = r_u32(context + 100 + axis * 4);
                level_ray_capture_pair(private_result->material + 4 + axis * 2, vertex);
            }
        } else {
            list = r_u32(context + 60u); material = r_u32(context + 112u);
            w_u32(context + 80u, fraction); w_u32(context + 76u, fraction);
            first = (uint32)r_s16(list + index * 2u); hit = r_u32(context + 72u); w_u32(context + 84u, first);
            ray_copy_pair(hit, context + 16u); ray_copy_pair(material, hit);
            output = r_u32(context + 68u); normal = r_u32(context + 96u); material = r_u32(context + 112u);
            ray_copy_pair(output, normal); ray_copy_pair(material + 8u, output);
            output = r_u32(context + 68u); w_u16(output + 6u, r_u16(triangle + 8u));
            for (axis = 0u; axis < 3u; ++axis) {
                material = r_u32(context + 112u); vertex = r_u32(context + 100u + axis * 4u);
                ray_copy_pair(material + 16u + axis * 8u, vertex);
            }
        }
        ++index;
    }
    return r_u32(context + 84u);
}

uint32 level_sub_8003DC10(uint32 context)
{
    FUNCTION_MARKER(0x8003DC10, "LEVEL.BIN");
    return level_ray_leaf_native(context, NULL);
}

typedef struct MohRayBranch {
    sint16 node, minimum_x, maximum_x, minimum_z, maximum_z;
    uint32 start_x, end_x, start_z, end_z;
} MohRayBranch;

static uint32 ray_split_fraction(uint32 split, uint32 start, uint32 end)
{
    uint32 denominator = end - start, numerator = (split - start) << 16u;
    if (!denominator) return 0u;
    if (denominator == 0xFFFFFFFFu && numerator == 0x80000000u)
        draft_fail_fast("Ray split division overflow", 0x8003E3F0u);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static uint32 level_ray_segment_core(XportMemoryRef start, XportMemoryRef end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags, RAY_RESULT *private_result)
{
    MohRayBranch branches[8], *branch;
    uint32 depth = 0u, bounds, root, node, first, second, sx, ex, sz, ez, split, fraction, interpolated;
    uint32 minimum_x, maximum_x, minimum_z, maximum_z, result, counter, child;
    uint32 vector, word, address, shift, upper, lower, vector_words[2];
    sint32 leaf;
    XportMemoryRef endpoint;
    for (vector = 0; vector < 2; ++vector) {
        endpoint = vector ? end : start;
        for (word = 0; word < 2; ++word) {
            if (endpoint.kind == XPORT_MEMORY_REF_GUEST) {
                address = endpoint.guest_address + word * 4;
                upper = r_u32((address + 3) & 0xFFFFFFFC);
                lower = r_u32(address & 0xFFFFFFFC);
                shift = (address & 3) * 8;
                vector_words[word] = shift ? (upper << (32 - shift)) | (lower >> shift) : lower;
            } else {
                memcpy(&vector_words[word], (uint8 *)endpoint.host_pointer + word * 4, sizeof(vector_words[word]));
            }
        }
        /* aligned SWL/SWR pairs each write the same word twice */
        address = 0x1F800000 + vector * 8;
        w_u32(address, vector_words[0]);
        w_u32(address, vector_words[0]);
        w_u32(address + 4, vector_words[1]);
        w_u32(address + 4, vector_words[1]);
    }
    ex = (uint32)r_s16(0x1F800008u);
    sx = (uint32)r_s16(0x1F800000u);
    sz = (uint32)r_s16(0x1F800004u);
    ez = (uint32)r_s16(0x1F80000Cu);
    bounds = r_u32(0x800AB8F8u); first = r_u32(bounds + 0x24u);
    /* private native result addresses stay in the C ABI, never in guest scratchpad */
    if (!private_result) {
        w_u32(0x1F800044, normal_out); w_u32(0x1F800048, hit_out);
        w_u32(0x1F800070, material_out);
    }
    w_u32(0x1F800074, flags); w_u32(0x1F800038, first);
    minimum_x = (uint32)r_s16(bounds);
    maximum_x = (uint32)r_s16(bounds + 4u);
    minimum_z = (uint32)r_s16(bounds + 2u);
    maximum_z = (uint32)r_s16(bounds + 6u);
    root = r_u32(bounds + 0x14u); node = root; w_u32(0x1F80004Cu, 0x7FFFu);
    for (;;) {
        leaf = r_s16(node);
        if (leaf < 0) {
            child = (uint32)r_s16(node + 2u);
            bounds = r_u32(0x800AB8F8u); counter = r_u32(0x80090E88u);
            first = r_u32(bounds + 0x18u) + child * 2u;
            w_u32(0x1F80003Cu, first);
            second = (uint32)r_s16(node);
            w_u32(0x80090E88u, counter - 1u - (uint32)leaf); w_u32(0x1F800040u, ~second);
            /* native C ABI omits the original temporary CPU stack switch */
            result = level_ray_leaf_native(0x1F800000u, private_result);
            if ((sint32)result >= 0 || !depth) {
                first = r_u32(0x1F80004C);
                if (private_result) private_result->fraction = first;
                else w_u32(distance_out, first);
                return (sint32)result >= 0 ? result : 0xFFFFFFFFu;
            }
            branch = &branches[--depth]; minimum_x = (uint32)branch->minimum_x;
            maximum_x = (uint32)branch->maximum_x; minimum_z = (uint32)branch->minimum_z;
            maximum_z = (uint32)branch->maximum_z;
            sx = branch->start_x; ex = branch->end_x; sz = branch->start_z; ez = branch->end_z;
            node = root + (uint32)branch->node * 8u; continue;
        }
        if ((sint16)r_u16(node + 2u) >= 0) {
            split = minimum_x + r_u16(node + 4u);
            if ((sint32)sx < (sint32)split) {
                if ((sint32)split < (sint32)ex && depth < 8u) {
                    fraction = ray_split_fraction(split, sx, ex);
                    interpolated = sz + (uint32)((sint32)((ez - sz) * fraction) >> 16);
                    branch = &branches[depth++]; branch->minimum_x = (sint16)split;
                    branch->maximum_x = (sint16)maximum_x; branch->minimum_z = (sint16)minimum_z;
                    branch->maximum_z = (sint16)maximum_z; branch->node = (sint16)r_u16(node + 2u);
                    branch->start_x = split; branch->end_x = ex; branch->start_z = interpolated; branch->end_z = ez;
                    ex = split; ez = interpolated;
                }
                maximum_x = split - 1u; child = (uint32)r_s16(node);
            } else {
                if ((sint32)ex < (sint32)split && depth < 8u) {
                    fraction = ray_split_fraction(split, sx, ex);
                    interpolated = sz + (uint32)((sint32)((ez - sz) * fraction) >> 16);
                    branch = &branches[depth++]; branch->minimum_x = (sint16)minimum_x;
                    branch->maximum_x = (sint16)(split - 1u); branch->minimum_z = (sint16)minimum_z;
                    branch->maximum_z = (sint16)maximum_z; branch->node = (sint16)r_u16(node);
                    branch->start_x = split; branch->end_x = ex; branch->start_z = interpolated; branch->end_z = ez;
                    ex = split; ez = interpolated;
                }
                minimum_x = split; child = (uint32)r_s16(node + 2u);
            }
        } else {
            split = minimum_z + r_u16(node + 4u);
            if ((sint32)sz < (sint32)split) {
                if ((sint32)split < (sint32)ez && depth < 8u) {
                    fraction = ray_split_fraction(split, sz, ez);
                    interpolated = sx + (uint32)((sint32)((ex - sx) * fraction) >> 16);
                    branch = &branches[depth++]; branch->minimum_x = (sint16)minimum_x;
                    branch->maximum_x = (sint16)maximum_x; branch->minimum_z = (sint16)split;
                    branch->maximum_z = (sint16)maximum_z; branch->node = (sint16)~r_u16(node + 2u);
                    branch->start_x = interpolated; branch->end_x = ex; branch->start_z = split; branch->end_z = ez;
                    ex = interpolated; ez = split;
                }
                maximum_z = split - 1u; child = (uint32)r_s16(node);
            } else {
                if ((sint32)ez < (sint32)split && depth < 8u) {
                    fraction = ray_split_fraction(split, sz, ez);
                    interpolated = sx + (uint32)((sint32)((ex - sx) * fraction) >> 16);
                    branch = &branches[depth++]; branch->minimum_x = (sint16)minimum_x;
                    branch->maximum_x = (sint16)maximum_x; branch->minimum_z = (sint16)minimum_z;
                    branch->maximum_z = (sint16)(split - 1u); branch->node = (sint16)r_u16(node);
                    branch->start_x = interpolated; branch->end_x = ex; branch->start_z = split; branch->end_z = ez;
                    ex = interpolated; ez = split;
                }
                minimum_z = split; child = ~(uint32)r_s16(node + 2u);
            }
        }
        node = root + child * 8u;
    }
}

uint32 level_segment_native(XportMemoryRef start, XportMemoryRef end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags)
{
    return level_ray_segment_core(start, end, normal_out, hit_out, distance_out, material_out, flags, NULL);
}

uint32 level_sub_8003E3F0(uint32 start, uint32 end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags)
{
    FUNCTION_MARKER(0x8003E3F0, "LEVEL.BIN");
    return level_segment_native(xport_guest_ref(start), xport_guest_ref(end), normal_out, hit_out, distance_out, material_out, flags);
}

void level_sub_8003EC04(void)
{
    uint32 count, excluded, index, slot;
    FUNCTION_MARKER(0x8003EC04u, "LEVEL.BIN");
    count = r_u32(0x80098984u); w_u32(0x800AB8FCu, 0u);
    if ((sint32)count <= 0) return;
    excluded = r_u32(0x800AA184u);
    for (index = 0u; (sint32)index < (sint32)count; ++index) {
        if (index == excluded) continue;
        slot = r_u32(0x800AB8FCu);
        w_u32(0x800AB908u + slot * 4u, 0x80090DE8u + index * 40u);
        w_u32(0x800AB8FCu, slot + 1u);
    }
}

uint32 level_sub_8003EC78(sint32 x, sint32 z, uint32 index)
{
    uint32 bounds;
    sint32 minimum, maximum;
    FUNCTION_MARKER(0x8003EC78, "LEVEL.BIN");
    bounds = r_u32(0x800AB908 + index * 4);
    minimum = r_s16(bounds); maximum = r_s16(bounds + 4);
    if (x < minimum || maximum < x) return 0;
    minimum = r_s16(bounds + 2); maximum = r_s16(bounds + 6);
    if (z < minimum || maximum < z) return 0;
    return bounds;
}

static uint32 level_ray_bounds_native(XportMemoryRef first_point, XportMemoryRef second_point, uint32 index)
{
    uint32 bounds, dx, dz, right_product, top_right, bottom_right, top_left, bottom_left;
    sint32 x1, x2, z1, z2, right, left, top, bottom;
    sint16 component;
    bounds = r_u32(0x800AB908 + index * 4);
    if (first_point.kind == XPORT_MEMORY_REF_GUEST) x1 = r_s16(first_point.guest_address + 2);
    else { memcpy(&component, (const uint8 *)first_point.host_pointer + 2, sizeof(component)); x1 = component; }
    if (second_point.kind == XPORT_MEMORY_REF_GUEST) x2 = r_s16(second_point.guest_address + 2);
    else { memcpy(&component, (const uint8 *)second_point.host_pointer + 2, sizeof(component)); x2 = component; }
    if (first_point.kind == XPORT_MEMORY_REF_GUEST) z1 = r_s16(first_point.guest_address + 10);
    else { memcpy(&component, (const uint8 *)first_point.host_pointer + 10, sizeof(component)); z1 = component; }
    top = r_s16(bounds + 6);
    dx = (uint32)(x2 - x1);
    top_right = (uint32)(top - z1) * dx;
    if (second_point.kind == XPORT_MEMORY_REF_GUEST) z2 = r_s16(second_point.guest_address + 10);
    else { memcpy(&component, (const uint8 *)second_point.host_pointer + 10, sizeof(component)); z2 = component; }
    right = r_s16(bounds + 4);
    dz = (uint32)(z2 - z1); right_product = (uint32)(right - x1) * dz;
    bottom = r_s16(bounds + 2);
    top_right -= right_product; bottom_right = (uint32)(bottom - z1) * dx - right_product;
    if ((sint32)(top_right ^ bottom_right) <= 0 && right < x1 && x2 < right) return bounds;
    top = r_s16(bounds + 6); left = r_s16(bounds);
    top_left = (uint32)(top - z1) * dx - (uint32)(left - x1) * dz;
    if ((sint32)(top_right ^ top_left) <= 0 && top < z1 && z2 < top) return bounds;
    bottom = r_s16(bounds + 2); left = r_s16(bounds);
    bottom_left = (uint32)(bottom - z1) * dx - (uint32)(left - x1) * dz;
    if ((sint32)(bottom_left ^ top_left) <= 0 && left < x1 && x2 < left) return bounds;
    if ((sint32)(bottom_left ^ bottom_right) <= 0 && bottom < z1 && z2 < bottom) return bounds;
    return 0;
}

uint32 level_sub_8003ECE4(uint32 end, uint32 start, uint32 index)
{
    FUNCTION_MARKER(0x8003ECE4, "LEVEL.BIN");
    return level_ray_bounds_native(xport_guest_ref(end), xport_guest_ref(start), index);
}

uint32 sub_8003EACC(uint32 end, uint32 start, uint32 normal_out, uint32 point_out,
    uint32 distance_out, uint32 material_out, uint32 flags)
{
    sint16 packed_start[4], packed_end[4];
    FUNCTION_MARKER(0x8003EACC, "LEVEL.BIN");
    packed_start[0] = r_s16(start + 2);
    packed_start[1] = r_s16(start + 6);
    packed_start[2] = r_s16(start + 10);
    packed_end[0] = r_s16(end + 2);
    packed_end[1] = r_s16(end + 6);
    packed_end[2] = r_s16(end + 10);
    /* legacy repair: zero only the unproduced private endpoint halves, not shared hit padding */
    packed_start[3] = 0;
    packed_end[3] = 0;
    return level_segment_native(xport_host_ref(packed_start), xport_host_ref(packed_end), normal_out, point_out,
        distance_out, material_out, flags);
}

uint32 level_ray_query_native(XportMemoryRef end, XportMemoryRef start,
    XportMemoryRef normal_out, XportMemoryRef point_out, XportMemoryRef distance_out,
    XportMemoryRef material_out, uint32 flags)
{
    RAY_RESULT hit;
    uint32 end_words[3], index = 0, selected = 0xFFFFFFFF, count, bounds, candidate, axis;
    uint32 field, length, offset, group, word, words[4], address, shift, value;
    const uint32 *source;
    XportMemoryRef output;
    sint16 packed_start[4], packed_end[4], component;
    sint32 nearest = 32767, x, z;
    level_sub_8003EC04();
    count = r_u32(0x800AB8FC);
    for (word = 0; word < 3; ++word) {
        if (end.kind == XPORT_MEMORY_REF_GUEST) end_words[word] = r_u32(end.guest_address + word * 4);
        else memcpy(&end_words[word], (const uint8 *)end.host_pointer + word * 4, sizeof(end_words[word]));
    }
    while ((sint32)index < (sint32)count) {
        bounds = level_sub_8003EC78((sint32)end_words[0] >> 16, (sint32)end_words[2] >> 16, index);
        w_u32(0x800AB8F8, bounds);
        if (!bounds) {
            if (start.kind == XPORT_MEMORY_REF_GUEST) x = r_s16(start.guest_address + 2);
            else { memcpy(&component, (const uint8 *)start.host_pointer + 2, sizeof(component)); x = component; }
            if (start.kind == XPORT_MEMORY_REF_GUEST) z = r_s16(start.guest_address + 10);
            else { memcpy(&component, (const uint8 *)start.host_pointer + 10, sizeof(component)); z = component; }
            bounds = level_sub_8003EC78(x, z, index);
            w_u32(0x800AB8F8, bounds);
        }
        if (!bounds) {
            bounds = level_ray_bounds_native(xport_host_ref(end_words), start, index);
            w_u32(0x800AB8F8, bounds);
        }
        if (bounds) {
            for (axis = 0; axis < 3; ++axis) {
                if (start.kind == XPORT_MEMORY_REF_GUEST) packed_start[axis] = r_s16(start.guest_address + 2 + axis * 4);
                else memcpy(&packed_start[axis], (const uint8 *)start.host_pointer + 2 + axis * 4, sizeof(packed_start[axis]));
            }
            for (axis = 0; axis < 3; ++axis) packed_end[axis] = (sint16)(end_words[axis] >> 16);
            /* approved private endpoint padding repair; shared point padding remains RAM */
            packed_start[3] = 0; packed_end[3] = 0;
            candidate = level_ray_segment_core(xport_host_ref(packed_start), xport_host_ref(packed_end),
                0, 0, 0, 0, flags, &hit);
            if ((sint32)hit.fraction < nearest) {
                nearest = (sint32)hit.fraction;
                /* publish normal, point, fraction, then two four-word and one two-word material groups */
                for (field = 0; field < 4; ++field) {
                    if (field == 0) { source = hit.normal; output = normal_out; length = 2; }
                    else if (field == 1) { source = hit.point; output = point_out; length = 2; }
                    else if (field == 2) {
                        if (distance_out.kind == XPORT_MEMORY_REF_GUEST) w_u32(distance_out.guest_address, hit.fraction);
                        else memcpy(distance_out.host_pointer, &hit.fraction, sizeof(hit.fraction));
                        continue;
                    } else { source = hit.material; output = material_out; length = 10; }
                    for (offset = 0; offset < length; offset += group) {
                        group = field == 3 && offset < 8 ? 4 : 2;
                        for (word = 0; word < group; ++word) words[word] = source[offset + word];
                        for (word = 0; word < group; ++word) {
                            value = words[word];
                            if (output.kind == XPORT_MEMORY_REF_HOST) {
                                memcpy((uint8 *)output.host_pointer + (offset + word) * 4, &value, sizeof(value));
                            } else if (field == 3 && offset < 8 && !(output.guest_address & 3)) {
                                w_u32(output.guest_address + (offset + word) * 4, value);
                            } else {
                                address = output.guest_address + (offset + word) * 4 + 3;
                                shift = (3 - (address & 3)) * 8;
                                address &= 0xFFFFFFFC;
                                if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF << (32 - shift))) | (value >> shift));
                                else w_u32(address, value);
                                address = output.guest_address + (offset + word) * 4;
                                shift = (address & 3) * 8;
                                address &= 0xFFFFFFFC;
                                if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF >> (32 - shift))) | (value << shift));
                                else w_u32(address, value);
                            }
                        }
                    }
                }
                selected = candidate;
            }
        }
        ++index;
        count = r_u32(0x800AB8FC);
    }
    return selected;
}

uint32 sub_8003EF5C(uint32 end, uint32 start, uint32 normal_out, uint32 point_out,
    uint32 distance_out, uint32 material_out, uint32 flags)
{
    FUNCTION_MARKER(0x8003EF5C, "LEVEL.BIN");
    return level_ray_query_native(xport_guest_ref(end), xport_guest_ref(start), xport_guest_ref(normal_out),
        xport_guest_ref(point_out), xport_guest_ref(distance_out), xport_guest_ref(material_out), flags);
}

uint32 level_ray_native_start(uint32 end, const uint32 *start, uint32 normal_output, uint32 point_output, uint32 fraction_output, uint32 hit_output, uint32 flags)
{
    return level_ray_query_native(xport_guest_ref(end), xport_host_ref((void *)start), xport_guest_ref(normal_output),
        xport_guest_ref(point_output), xport_guest_ref(fraction_output), xport_guest_ref(hit_output), flags);
}

uint32 sub_80016A10(uint32 input, uint32 output)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x80016A10u, "SLUS_009.74");
    x = r_u32(input); y = r_u32(input + 4u); z = r_u32(input + 8u);
    return sub_80016A70(x, y, z, output);
}

uint32 sub_80016578(uint32 left, uint32 right, uint32 output)
{
    MATRIX saved;
    uint32 controls[3], axis;
    FUNCTION_MARKER(0x80016578u, "SLUS_009.74");
    ReadRotMatrix(&saved);
    controls[0] = (uint16)saved.m[0][0] | ((uint32)(uint16)saved.m[0][1] << 16);
    controls[1] = (uint16)saved.m[1][1] | ((uint32)(uint16)saved.m[1][2] << 16);
    controls[2] = (uint32)(sint32)saved.m[2][2];
    for (axis = 0u; axis < 3u; ++axis) xport_gte_write_control(axis * 2u, r_u32(left + axis * 4u));
    xport_gte_write_data(11u, r_u32(right + 8u)); xport_gte_write_data(9u, r_u32(right)); xport_gte_write_data(10u, r_u32(right + 4u));
    xport_gte_execute(0x178000Cu);
    for (axis = 0u; axis < 3u; ++axis) w_u32(output + axis * 4u, xport_gte_read_data(25u + axis));
    for (axis = 0u; axis < 3u; ++axis) xport_gte_write_control(axis * 2u, controls[axis]);
    /* TODO Original V0 is not a defined return value */
    return 0u;
}

uint32 sub_800163E8(uint32 matrix, uint32 input, uint32 output)
{
    uint32 vector[3], high[3], low[3], axis, magnitude;
    FUNCTION_MARKER(0x800163E8u, "SLUS_009.74");
    for (axis = 0u; axis < 5u; ++axis) xport_gte_write_control(axis, r_u32(matrix + axis * 4u));
    for (axis = 0u; axis < 3u; ++axis) vector[axis] = r_u32(input + axis * 4u);
    for (axis = 0u; axis < 3u; ++axis) {
        if ((sint32)vector[axis] < 0) {
            magnitude = 0u - vector[axis]; high[axis] = 0u - (uint32)((sint32)magnitude >> 15); low[axis] = 0u - (magnitude & 0x7FFFu);
        } else { high[axis] = (uint32)((sint32)vector[axis] >> 15); low[axis] = vector[axis] & 0x7FFFu; }
        xport_gte_write_data(9u + axis, high[axis]);
    }
    xport_gte_execute(0x41E012u);
    for (axis = 0u; axis < 3u; ++axis) high[axis] = xport_gte_read_data(25u + axis);
    for (axis = 0u; axis < 3u; ++axis) xport_gte_write_data(9u + axis, low[axis]);
    xport_gte_execute(0x49E012u);
    for (axis = 0u; axis < 3u; ++axis) vector[axis] = xport_gte_read_data(25u + axis) + (high[axis] << 3);
    for (axis = 0u; axis < 3u; ++axis) w_u32(output + axis * 4u, vector[axis]);
    return output;
}

uint32 sub_80016248(sint32 angle, uint32 matrix)
{
    uint32 absolute = angle < 0 ? 0u - (uint32)angle : (uint32)angle;
    uint32 packed = r_u32(0x8003040Cu + (absolute & 0xFFFu) * 4u), index;
    sint32 sine = (sint16)packed, cosine = (sint16)(packed >> 16);
    sint32 first[3], last[3];
    FUNCTION_MARKER(0x80016248u, "SLUS_009.74");
    if (angle >= 0) sine = -sine;
    for (index = 0u; index < 3u; ++index) {
        first[index] = (sint16)r_u16(matrix + index * 2u);
        last[index] = (sint16)r_u16(matrix + 12u + index * 2u);
    }
    for (index = 0u; index < 3u; ++index)
        w_u16(matrix + index * 2u, (uint16)((sint32)((uint32)cosine * (uint32)first[index] - (uint32)sine * (uint32)last[index]) >> 12));
    for (index = 0u; index < 3u; ++index)
        w_u16(matrix + 12u + index * 2u, (uint16)((sint32)((uint32)sine * (uint32)first[index] + (uint32)cosine * (uint32)last[index]) >> 12));
    return matrix;
}

uint32 sub_80016218(uint32 matrix, uint32 translation)
{
    VECTOR vector;
    MATRIX *destination;
    FUNCTION_MARKER(0x80016218, "SLUS_009.74");
    vector.vx = r_s32(translation);
    vector.vy = r_s32(translation + 4);
    vector.vz = r_s32(translation + 8);
    vector.pad = 0;
    destination = psx_addr(matrix, sizeof(MATRIX));
    if (!destination || (matrix & 3))
        draft_fail_fast("Invalid translation matrix", matrix);
    TransMatrix(destination, &vector);
    return matrix;
}

uint32 sub_80016B30(uint32 input, uint32 output, uint32 flags_out)
{
    uint32 x, y;
    PsxGteSnapshot snapshot;
    FUNCTION_MARKER(0x80016B30u, "SLUS_009.74");
    xport_gte_write_data(0u, r_u32(input)); xport_gte_write_data(1u, r_u32(input + 4u));
    xport_gte_execute(0x480012u);
    x = xport_gte_read_data(9u); y = xport_gte_read_data(10u);
    w_u32(output + 4u, xport_gte_read_data(11u)); w_u16(output, (uint16)x); w_u16(output + 2u, (uint16)y);
    psx_gte_snapshot(&snapshot); w_u32(flags_out, (uint32)snapshot.flag);
    return (uint32)snapshot.flag;
}

static uint32 camera_resolve_handle(uint32 handle)
{
    return handle ? r_u32(0x8009D678u + (handle & 0xFFFFu) * 4u) : 0u;
}

static void camera_cross8(uint32 left, uint32 right, uint32 output)
{
    uint32 axis, first[3], second[3], result[3];
    for (axis = 0u; axis < 3u; ++axis) {
        first[axis] = (uint32)((sint32)r_u32(left + axis * 4u) >> 8);
        second[axis] = (uint32)((sint32)r_u32(right + axis * 4u) >> 8);
    }
    for (axis = 0u; axis < 3u; ++axis) result[axis] = first[(axis + 1u) % 3u] * second[(axis + 2u) % 3u] - first[(axis + 2u) % 3u] * second[(axis + 1u) % 3u];
    for (axis = 0u; axis < 3u; ++axis) w_u32(output + axis * 4u, result[axis]);
}

void level_sub_8008CCC8(uint32 input, uint32 output)
{
    uint32 first, value, mask = 0x40000000;
    sint32 bit = 30, shift;
    VECTOR scaled, normalized;
    FUNCTION_MARKER(0x8008CCC8, "LEVEL.BIN");
    first = r_u32(input);
    if ((sint32)first < 0) first = 0 - first;
    for (;;) {
        if (first & mask) break;
        value = r_u32(input + 4);
        if ((sint32)value < 0) value = 0 - value;
        if (value & mask) break;
        value = r_u32(input + 8);
        if ((sint32)value < 0) value = 0 - value;
        if (value & mask) break;
        --bit;
        mask >>= 1;
        if (bit < 14) break;
    }
    shift = bit - 13;
    scaled.vx = r_s32(input);
    if (shift > 0) scaled.vx >>= shift;
    scaled.vy = r_s32(input + 4);
    if (shift > 0) scaled.vy >>= shift;
    scaled.vz = r_s32(input + 8);
    if (shift > 0) scaled.vz >>= shift;
    xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
    VectorNormal(&scaled, &normalized);
    w_u32(output, (uint32)normalized.vx << 4);
    w_u32(output + 4, (uint32)normalized.vy << 4);
    w_u32(output + 8, (uint32)normalized.vz << 4);
}

void camera_normalize_native(const uint32 *input, uint32 *output)
{
    uint32 first, value, mask = 0x40000000;
    sint32 bit = 30, shift;
    VECTOR scaled, normalized;
    first = input[0];
    if ((sint32)first < 0) first = 0 - first;
    for (;;) {
        if (first & mask) break;
        value = input[1];
        if ((sint32)value < 0) value = 0 - value;
        if (value & mask) break;
        value = input[2];
        if ((sint32)value < 0) value = 0 - value;
        if (value & mask) break;
        --bit;
        mask >>= 1;
        if (bit < 14) break;
    }
    shift = bit - 13;
    scaled.vx = (sint32)input[0];
    if (shift > 0) scaled.vx >>= shift;
    scaled.vy = (sint32)input[1];
    if (shift > 0) scaled.vy >>= shift;
    scaled.vz = (sint32)input[2];
    if (shift > 0) scaled.vz >>= shift;
    xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
    VectorNormal(&scaled, &normalized);
    output[0] = (uint32)normalized.vx << 4;
    output[1] = (uint32)normalized.vy << 4;
    output[2] = (uint32)normalized.vz << 4;
}

void level_sub_8008D604(uint32 plane)
{
    uint32 axis, normal, point, sum = 0;
    FUNCTION_MARKER(0x8008D604, "LEVEL.BIN");
    for (axis = 0; axis < 3; ++axis) {
        normal = r_u32(plane + 12 + axis * 4);
        point = r_u32(plane + axis * 4);
        sum += (uint32)((sint32)normal >> 8) * (uint32)((sint32)point >> 8);
    }
    w_u32(plane + 24, 0 - sum);
}

void level_sub_8008CE28(uint32 plane, uint32 first, uint32 origin, uint32 second)
{
    uint32 axis, left, right, position[3], delta[3], first_normal[3], second_normal[3];
    uint32 ax, ay, az, bx, by, bz, sum = 0;
    FUNCTION_MARKER(0x8008CE28, "LEVEL.BIN");
    for (axis = 0; axis < 3; ++axis) position[axis] = r_u32(origin + axis * 4);
    for (axis = 0; axis < 3; ++axis) w_u32(plane + axis * 4, position[axis]);
    for (axis = 0; axis < 3; ++axis) {
        left = r_u32(origin + axis * 4);
        right = r_u32(first + axis * 4);
        delta[axis] = left - right;
    }
    camera_normalize_native(delta, first_normal);
    for (axis = 0; axis < 3; ++axis) {
        left = r_u32(second + axis * 4);
        right = r_u32(origin + axis * 4);
        delta[axis] = left - right;
    }
    camera_normalize_native(delta, second_normal);
    ax = (uint32)((sint32)first_normal[0] >> 8);
    ay = (uint32)((sint32)first_normal[1] >> 8);
    az = (uint32)((sint32)first_normal[2] >> 8);
    bx = (uint32)((sint32)second_normal[0] >> 8);
    by = (uint32)((sint32)second_normal[1] >> 8);
    bz = (uint32)((sint32)second_normal[2] >> 8);
    delta[0] = ay * bz - az * by;
    delta[1] = az * bx - ax * bz;
    delta[2] = ax * by - ay * bx;
    camera_normalize_native(delta, first_normal);
    for (axis = 0; axis < 3; ++axis) w_u32(plane + 12 + axis * 4, first_normal[axis]);
    for (axis = 0; axis < 3; ++axis) {
        left = r_u32(plane + 12 + axis * 4);
        right = r_u32(plane + axis * 4);
        sum += (uint32)((sint32)left >> 8) * (uint32)((sint32)right >> 8);
    }
    w_u32(plane + 24, 0 - sum);
}

void camera_plane_corners_native(uint32 plane, const uint32 *first, uint32 origin, const uint32 *second)
{
    uint32 axis, next, last, position[3], delta[3], first_normal[3], second_normal[3], normal[3];
    uint32 left, right, sum = 0;
    for (axis = 0; axis < 3; ++axis) position[axis] = r_u32(origin + axis * 4);
    for (axis = 0; axis < 3; ++axis) w_u32(plane + axis * 4, position[axis]);
    for (axis = 0; axis < 3; ++axis) {
        left = r_u32(origin + axis * 4);
        right = first[axis];
        delta[axis] = left - right;
    }
    camera_normalize_native(delta, first_normal);
    for (axis = 0; axis < 3; ++axis) {
        left = second[axis];
        right = r_u32(origin + axis * 4);
        delta[axis] = left - right;
    }
    camera_normalize_native(delta, second_normal);
    for (axis = 0; axis < 3; ++axis) {
        next = (axis + 1) % 3;
        last = (axis + 2) % 3;
        delta[axis] = (uint32)((sint32)first_normal[next] >> 8) * (uint32)((sint32)second_normal[last] >> 8)
                   - (uint32)((sint32)first_normal[last] >> 8) * (uint32)((sint32)second_normal[next] >> 8);
    }
    camera_normalize_native(delta, normal);
    for (axis = 0; axis < 3; ++axis) w_u32(plane + 12 + axis * 4, normal[axis]);
    for (axis = 0; axis < 3; ++axis) {
        left = r_u32(plane + 12 + axis * 4);
        right = r_u32(plane + axis * 4);
        sum += (uint32)((sint32)left >> 8) * (uint32)((sint32)right >> 8);
    }
    w_u32(plane + 24, 0 - sum);
}

void level_sub_8008D0CC(uint32 view)
{
    uint32 delta[3], direction[3], side[3], up[3], center[3], corner[4][3];
    uint32 axis, next, last, left, right, scale, count;
    sint32 far;
    FUNCTION_MARKER(0x8008D0CC, "LEVEL.BIN");
    for (axis = 0; axis < 3; ++axis) {
        left = r_u32(view + 12 + axis * 4);
        right = r_u32(view + axis * 4);
        delta[axis] = left - right;
    }
    camera_normalize_native(delta, direction);
    for (axis = 0; axis < 3; ++axis) {
        left = r_u32(view + 36 + axis * 4);
        right = r_u32(view + axis * 4);
        delta[axis] = left - right;
    }
    camera_normalize_native(delta, side);
    for (axis = 0; axis < 3; ++axis) {
        next = (axis + 1) % 3;
        last = (axis + 2) % 3;
        delta[axis] = (uint32)((sint32)direction[next] >> 8) * (uint32)((sint32)side[last] >> 8)
                   - (uint32)((sint32)direction[last] >> 8) * (uint32)((sint32)side[next] >> 8);
    }
    camera_normalize_native(delta, up);
    for (axis = 0; axis < 3; ++axis) {
        next = (axis + 1) % 3;
        last = (axis + 2) % 3;
        delta[axis] = (uint32)((sint32)up[next] >> 8) * (uint32)((sint32)direction[last] >> 8)
                   - (uint32)((sint32)up[last] >> 8) * (uint32)((sint32)direction[next] >> 8);
    }
    camera_normalize_native(delta, side);
    for (axis = 0; axis < 3; ++axis) up[axis] = 0 - up[axis];
    scale = (uint32)(r_s32(view + 48) >> 9);
    for (axis = 0; axis < 3; ++axis) side[axis] = (uint32)((sint32)side[axis] >> 8) * scale;
    scale = (uint32)(r_s32(view + 52) >> 9);
    for (axis = 0; axis < 3; ++axis) up[axis] = (uint32)((sint32)up[axis] >> 8) * scale;
    for (axis = 0; axis < 3; ++axis) {
        scale = (uint32)(r_s32(view + 60) >> 8);
        right = r_u32(view + axis * 4);
        center[axis] = right + scale * (uint32)((sint32)direction[axis] >> 8);
    }
    for (axis = 0; axis < 3; ++axis) {
        corner[0][axis] = center[axis] + up[axis] - side[axis];
        corner[1][axis] = center[axis] + up[axis] + side[axis];
        corner[2][axis] = center[axis] - up[axis] - side[axis];
        corner[3][axis] = center[axis] - up[axis] + side[axis];
    }
    camera_plane_corners_native(view + 0x60, corner[0], view, corner[2]);
    camera_plane_corners_native(view + 0x7C, corner[3], view, corner[1]);
    camera_plane_corners_native(view + 0x98, corner[1], view, corner[0]);
    camera_plane_corners_native(view + 0xB4, corner[2], view, corner[3]);
    for (axis = 0; axis < 3; ++axis) center[axis] = r_u32(view + axis * 4);
    for (axis = 0; axis < 3; ++axis) w_u32(view + 0x44 + axis * 4, center[axis]);
    for (axis = 0; axis < 3; ++axis) w_u32(view + 0x50 + axis * 4, direction[axis]);
    level_sub_8008D604(view + 0x44);
    far = r_s32(view + 0x40);
    if (far > 0) {
        for (axis = 0; axis < 3; ++axis) {
            if (axis) far = r_s32(view + 0x40);
            scale = (uint32)(far >> 8);
            right = r_u32(view + axis * 4);
            center[axis] = right + scale * (uint32)((sint32)direction[axis] >> 8);
        }
        for (axis = 0; axis < 3; ++axis) delta[axis] = 0 - direction[axis];
        for (axis = 0; axis < 3; ++axis) w_u32(view + 0xD0 + axis * 4, center[axis]);
        for (axis = 0; axis < 3; ++axis) w_u32(view + 0xDC + axis * 4, delta[axis]);
        level_sub_8008D604(view + 0xD0);
        count = 6;
    } else count = 5;
    w_u32(view + 0xEC, count);
}

void level_sub_80048EEC(uint32 view, uint32 object)
{
    VECTOR difference = {0}, normalized = {0}, right = {0}, up = {0};
    VECTOR relative = {0}, reference = {0}, negative = {0}, translated = {0};
    uint32 state, first, second, components[3], axis, product;
    FUNCTION_MARKER(0x80048EECu, "LEVEL.BIN");
    state = r_u32(object + 0x388u);
    up.vx = (sint32)r_u32(0x80039DC0u);
    up.vy = (sint32)r_u32(0x80039DC4u);
    up.vz = (sint32)r_u32(0x80039DC8u);
    up.pad = (sint32)r_u32(0x80039DCCu);
    first = r_u32(view);
    second = r_u32(view + 0x0Cu);
    difference.vx = (sint32)(first - second);
    first = r_u32(view + 0x04u);
    second = r_u32(view + 0x10u);
    difference.vy = (sint32)(first - second);
    first = r_u32(view + 0x08u);
    second = r_u32(view + 0x14u);
    difference.vz = (sint32)(first - second);
    first = (uint32)r_s16(state + 0x6Eu);
    second = r_u32(view + 0x0Cu);
    relative.vx = (sint32)(first - second);
    first = (uint32)r_s16(state + 0x72u);
    second = r_u32(view + 0x10u);
    relative.vy = (sint32)(first - second);
    first = (uint32)r_s16(state + 0x76u);
    second = r_u32(view + 0x14u);
    relative.vz = (sint32)(first - second);
    xport_gte_bind_normalization_profile(psx_addr(0x8002DCBCu, 512u), -64, 256u, 0u);
    VectorNormal(&relative, &reference);
    VectorNormal(&difference, &normalized);
    OuterProduct12(&normalized, &reference, &up);
    OuterProduct12(&up, &normalized, &right);
    w_u16(view + 0x1Cu, (uint32)right.vx << 1);
    w_u16(view + 0x1Eu, (uint32)right.vy << 1);
    w_u16(view + 0x20u, (uint32)right.vz << 1);
    components[0] = (uint32)up.vx;
    components[1] = (uint32)up.vy;
    components[2] = (uint32)up.vz;
    for (axis = 0u; axis < 3u; ++axis) {
        product = components[axis] * 5u;
        if ((sint32)product < 0)
            product += 7u;
        product = (uint32)((sint32)product >> 3) << 1;
        w_u16(view + 0x22u + axis * 2u, product);
    }
    w_u16(view + 0x28u, (uint32)normalized.vx << 1);
    w_u16(view + 0x2Au, (uint32)normalized.vy << 1);
    w_u32(view + 0x30u, 0u);
    w_u32(view + 0x34u, 0u);
    w_u32(view + 0x38u, 0u);
    w_u16(view + 0x2Cu, (uint32)normalized.vz << 1);
    negative.vx = (sint32)(0u - r_u32(view + 0x0Cu));
    negative.vy = (sint32)(0u - r_u32(view + 0x10u));
    negative.vz = (sint32)(0u - r_u32(view + 0x14u));
    ApplyMatrixLV(psx_addr(view + 0x1Cu, sizeof(MATRIX)), &negative, &translated);
    w_u32(view + 0x30u, translated.vx);
    w_u32(view + 0x34u, translated.vy);
    w_u32(view + 0x38u, translated.vz);
}

void level_sub_8004913C(uint32 object)
{
    uint32 state, view, source, output, value, handle, target, index;
    uint32 position[3], focus[3], ahead[3];
    FUNCTION_MARKER(0x8004913C, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    source = (r_u32(state + 0x9C) & 0x1800) ? state + 0x3E : object + 0x20E;
    view = state + 0xE4;
    for (index = 0; index < 3; ++index)
    {
        value = (uint32)(sint32)r_s16(source + index * 4);
        w_u32(view + 12 + index * 4, value);
    }
    for (index = 0; index < 3; ++index)
    {
        value = (uint32)(sint32)r_s16(state + 2 + index * 4);
        w_u32(view + index * 4, value);
    }
    value = (uint32)(sint32)r_s16(state + 0x92);
    w_u32(view + 24, value);
    level_sub_80048EEC(view, object);
    source = (r_u32(state + 0x9C) & 0x1800) ? state + 0x3C : object + 0x20C;
    position[0] = r_u32(source); position[1] = r_u32(source + 4); position[2] = r_u32(source + 8);
    focus[0] = r_u32(state); focus[1] = r_u32(state + 4); focus[2] = r_u32(state + 8);
    ahead[0] = r_u32(state + 0x6C); ahead[1] = r_u32(state + 0x70); ahead[2] = r_u32(state + 0x74);
    output = r_u32(state + 0xC8);
    w_u32(output + 12, focus[0]); w_u32(output + 16, focus[1]); w_u32(output + 20, focus[2]);
    output = r_u32(state + 0xC8);
    w_u32(output, position[0]); w_u32(output + 4, position[1]); w_u32(output + 8, position[2]);
    output = r_u32(state + 0xC8);
    w_u32(output + 0x24, ahead[0]); w_u32(output + 0x28, ahead[1]); w_u32(output + 0x2C, ahead[2]);
    value = r_u32(state + 0xC4); output = r_u32(state + 0xC8);
    w_u32(output + 0x40, value << 16);
    handle = r_u32(state + 0xC);
    target = handle ? r_u32(0x8009D678u + (handle & 0xFFFF) * 4) : 0;
    /* retain the original unconditional attachment reads */
    target = r_u32(target + 0x388);
    value = r_u32(target + 0xA4);
    output = r_u32(state + 0xC8);
    w_u32(output + 0x3C, value << 16);
    output = r_u32(state + 0xC8);
    level_sub_8008D0CC(output);
}

static void camera_matrix_push(uint32 matrix)
{
    uint32 offset = r_u32(0x8009D320u), index;
    MATRIX saved;
    ReadRotMatrix(&saved);
    for (index = 0u; index < 4u; ++index) {
        uint32 first = index * 2u, second = first + 1u;
        w_u32(0x8009D324u + offset + index * 4u, (uint16)saved.m[first / 3u][first % 3u] | ((uint32)(uint16)saved.m[second / 3u][second % 3u] << 16));
    }
    w_u32(0x8009D334u + offset, (uint32)(sint32)saved.m[2][2]);
    for (index = 0u; index < 3u; ++index) w_u32(0x8009D338u + offset + index * 4u, (uint32)saved.t[index]);
    w_u32(0x8009D320u, offset + 32u);
    for (index = 0u; index < 8u; ++index) xport_gte_write_control(index, r_u32(matrix + index * 4u));
}

static void camera_matrix_pop(void)
{
    uint32 offset = r_u32(0x8009D320u) - 32u, index;
    w_u32(0x8009D320u, offset);
    for (index = 0u; index < 8u; ++index) xport_gte_write_control(index, r_u32(0x8009D324u + offset + index * 4u));
}

static void camera_turn_towards_target(uint32 state, uint32 target)
{
    uint32 direction = r_u32(target + 0x288u), angle = r_u32(state + 176u);
    sint32 difference;
    if (r_u32(state + 156u) & 0x200u) {
        uint32 x = r_u32(state + 96u) * direction, y = r_u32(state + 100u), z = r_u32(state + 104u);
        w_u32(state + 88u, y); w_u32(state + 92u, z); w_u32(state + 84u, x);
        direction = r_u32(target + 0x288u);
    }
    difference = (sint32)(r_u32(target + 0x22Cu) - (angle + (direction == 1u ? 0u : 0x08000000u)));
    while (difference > 0x08000000) difference = (sint32)((uint32)difference - 0x10000000u);
    while (difference < -0x08000000) difference = (sint32)((uint32)difference + 0x10000000u);
    w_u32(state + 176u, r_u32(state + 176u) + (uint32)(difference >> (r_u32(state + 20u) & 31u)));
}

static void camera_make_y_matrix(uint32 matrix, uint32 translation, uint32 state)
{
    uint32 index;
    for (index = 0u; index < 9u; ++index) w_u16(matrix + index * 2u, index % 4u ? 0u : 0x1000u);
    sub_80016248((sint16)r_u16(state + 178u), matrix); sub_80016218(matrix, translation);
}

void level_sub_800482A4(uint32 object, uint32 target)
{
    uint32 state, flags, first, second, third, x, y, z, desired, current, shift;
    uint32 index, direction, angle, delta, depth, saved, adjusted;
    sint32 distance, vertical = 0, coordinate, floor_y, owner_y, target_y, sdk_flags;
    uint16 short_value;
    SVECTOR input = { 0 }, cross = { 0 };
    VECTOR zero = { 0 }, transformed, transformed_cross, point = { 0 };
    MATRIX rotation;
    sint32 cross_mode;
    FUNCTION_MARKER(0x800482A4, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    flags = r_u32(state + 0x9C);
    if (flags & 0x800)
    {
        input.vx = r_s16(state + 0x4A);
        input.vy = r_s16(state + 0x4E);
        input.vz = r_s16(state + 0x52);
        w_u32(state + 0x94, (uint32)(sint32)input.vy);
        first = r_u32(object + 0x340); second = r_u32(object + 0x344);
        xport_gte_write_control(0, first); xport_gte_write_control(1, second);
        first = r_u32(object + 0x348); second = r_u32(object + 0x34C); third = r_u32(object + 0x350);
        xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
        first = r_u32(object + 0x354); second = r_u32(object + 0x358);
        xport_gte_write_control(5, first);
        third = r_u32(object + 0x35C);
        xport_gte_write_control(6, second); xport_gte_write_control(7, third);
        xport_gte_write_data(0, (uint16)input.vx | ((uint32)(uint16)input.vy << 16));
        xport_gte_write_data(1, (uint32)(sint32)input.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        w_u32(state + 0x3C, x << 16);
        w_u32(state + 0x44, z << 16);
        current = r_u32(object + 0x208);
        coordinate = (sint16)y;
        delta = (uint32)((sint32)current >> 16) - (uint32)coordinate;
        w_u32(state + 0x40, (sint32)delta < 85 ? current - 0x550000u : y << 16);
        return;
    }
    if (flags & 0x80)
    {
        first = r_u32(target + 0x20C); w_u32(object + 0x20C, first);
        first = r_u32(state + 0x94); second = r_u32(target + 0x210);
        w_u32(object + 0x210, second + (first << 16));
        first = r_u32(target + 0x214); w_u32(object + 0x214, first);
        return;
    }
    if (flags & 3)
    {
        for (index = 0; index < 3; ++index)
        {
            if (flags & 2)
            {
                first = r_u32(target + 0x20C + index * 4);
                second = r_u32(state + 0x48 + index * 4);
                desired = first + second;
            }
            else desired = r_u32(state + 0x54 + index * 4);
            current = r_u32(object + 0x20C + index * 4);
            shift = (uint32)r_s16(state + 0xD8) & 31;
            w_u32(object + 0x1F0 + index * 4, (uint32)((sint32)(desired - current) >> shift));
        }
        return;
    }
    cross_mode = (flags & 0x204) != 0;
    if (cross_mode)
    {
        coordinate = r_s16(state + 0x1A); floor_y = r_s16(state + 0x4A);
        input.vx = (sint16)(coordinate - floor_y);
        coordinate = r_s16(state + 0x1E); floor_y = r_s16(state + 0x4E);
        input.vy = (sint16)(coordinate - floor_y);
        coordinate = r_s16(state + 0x22); floor_y = r_s16(state + 0x52);
        input.vz = (sint16)(coordinate - floor_y);
        xport_gte_write_control(0, 0); xport_gte_write_control(2, 0x1000); xport_gte_write_control(4, 0);
        xport_gte_write_data(9, (uint32)(sint32)input.vx);
        xport_gte_write_data(10, (uint32)(sint32)input.vy);
        xport_gte_write_data(11, (uint32)(sint32)input.vz);
        xport_gte_execute(0x178000C);
        x = xport_gte_read_data(9); y = xport_gte_read_data(10); z = xport_gte_read_data(11);
        cross.vx = (sint16)x; cross.vy = (sint16)y; cross.vz = (sint16)z;
        cross.vy = r_s16(state + 0x4E);
        input.vx = r_s16(state + 0x4A); input.vy = r_s16(state + 0x4E); input.vz = r_s16(state + 0x52);
    }
    else
    {
        if (!(flags & 0x40)) return;
        first = r_u32(target + 0x20C); second = r_u32(target + 0x258); third = r_u32(target + 0x260);
        distance = (sint32)(first - second) >> 16;
        first = r_u32(target + 0x214);
        if (distance < 0) distance = -distance;
        coordinate = (sint32)(first - third) >> 16;
        if (coordinate < 0) coordinate = -coordinate;
        if (distance + coordinate > 20)
        {
            first = r_u32(state + 0x54); second = r_u32(state + 0x60);
            if (first != second) w_u32(state + 0x54, second);
            first = r_u32(state + 0x5C); second = r_u32(state + 0x68);
            if (first != second) w_u32(state + 0x5C, second);
            first = r_u32(state + 0x58); second = r_u32(state + 0x64);
            if (first != second) w_u32(state + 0x58, second);
        }
        first = r_u32(target + 0x25C);
        coordinate = r_s16(state + 0x4A); short_value = r_u16(state + 0xD0);
        second = r_u32(target + 0x210);
        input.vx = (sint16)(coordinate + short_value);
        coordinate = r_s16(state + 0x4E); short_value = r_u16(state + 0xD2);
        input.vy = (sint16)(coordinate + short_value);
        coordinate = r_s16(state + 0x52); short_value = r_u16(state + 0xD4);
        input.vz = (sint16)(coordinate + short_value);
        vertical = (sint32)(first - second) >> 16;
        if (vertical < 0) vertical = -vertical;
    }
    if (r_u32(state + 0x9C) & 0x200)
    {
        first = r_u32(state + 0x60); direction = r_u32(target + 0x288);
        desired = first * direction;
        angle = r_u32(state + 0xB0);
        first = r_u32(state + 0x64); second = r_u32(state + 0x68);
        w_u32(state + 0x58, first); w_u32(state + 0x5C, second); w_u32(state + 0x54, desired);
        direction = r_u32(target + 0x288);
    }
    else
    {
        direction = r_u32(target + 0x288); angle = r_u32(state + 0xB0);
    }
    first = r_u32(target + 0x22C);
    delta = first - (angle + (direction == 1 ? 0u : 0x08000000u));
    while ((sint32)delta > 0x08000000) delta -= 0x10000000u;
    while ((sint32)delta < -0x08000000) delta += 0x10000000u;
    shift = r_u32(state + 0x14) & 31;
    angle = r_u32(state + 0xB0);
    w_u32(state + 0xB0, angle + (uint32)((sint32)delta >> shift));
    memset(&rotation, 0, sizeof(rotation));
    rotation.m[0][0] = rotation.m[1][1] = rotation.m[2][2] = 0x1000;
    RotMatrixY(r_s16(state + 0xB2), &rotation);
    TransMatrix(&rotation, &zero);
    depth = r_u32(0x8009D320);
    saved = 0x8009D324u + depth;
    first = xport_gte_read_control(0); second = xport_gte_read_control(1);
    w_u32(saved, first); w_u32(saved + 4, second);
    first = xport_gte_read_control(2); second = xport_gte_read_control(3);
    w_u32(saved + 8, first); w_u32(saved + 12, second);
    first = xport_gte_read_control(4); second = xport_gte_read_control(5);
    w_u32(saved + 16, first); w_u32(saved + 20, second);
    first = xport_gte_read_control(6); second = xport_gte_read_control(7);
    w_u32(saved + 24, first); w_u32(saved + 28, second);
    w_u32(0x8009D320, depth + 32);
    SetRotMatrix(&rotation); SetTransMatrix(&rotation);
    RotTrans(&input, &transformed, &sdk_flags);
    if (cross_mode) RotTrans(&cross, &transformed_cross, &sdk_flags);
    depth = r_u32(0x8009D320) - 32;
    saved = 0x8009D324u + depth;
    second = r_u32(saved + 4);
    w_u32(0x8009D320, depth);
    first = r_u32(saved);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    second = r_u32(saved + 12); first = r_u32(saved + 8);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second);
    second = r_u32(saved + 20); first = r_u32(saved + 16);
    xport_gte_write_control(4, first); xport_gte_write_control(5, second);
    second = r_u32(saved + 28); first = r_u32(saved + 24);
    xport_gte_write_control(6, first); xport_gte_write_control(7, second);
    if (cross_mode)
    {
        first = r_u32(target + 0x20C); second = r_u32(target + 0x210); third = r_u32(state + 0x4C);
        x = first + ((uint32)transformed.vx << 16); y = second + third;
        first = r_u32(target + 0x214); z = first + ((uint32)transformed.vz << 16);
        sub_8006D2D4(object, x, y, z);
        first = r_u32(target + 0x20C); w_u32(state + 0x6C, first + ((uint32)transformed_cross.vx << 16));
        first = r_u32(object + 0x210); w_u32(state + 0x70, first);
        first = r_u32(target + 0x214); w_u32(state + 0x74, first + ((uint32)transformed_cross.vz << 16));
        return;
    }
    first = r_u32(target + 0x20C); point.vx = (sint32)(first + ((uint32)transformed.vx << 16));
    first = r_u32(target + 0x210); second = r_u32(state + 0x58); point.vy = (sint32)(first + second);
    first = r_u32(target + 0x214); point.vz = (sint32)(first + ((uint32)transformed.vz << 16));
    adjusted = (uint32)surface_floor_point_refs_native(xport_host_ref(&point), xport_guest_ref(0),
        1, xport_guest_ref(0), 0, 0) - 0x100u;
    w_u16(state + 0xDC, adjusted);
    owner_y = r_s16(object + 0x212);
    if ((sint32)(adjusted << 16) < (sint32)(((uint32)owner_y - 0x100u) << 16))
    {
        short_value = r_u16(state + 0xDE); w_u16(state + 0xDC, short_value);
    }
    owner_y = r_s16(object + 0x212); floor_y = r_s16(state + 0xDC);
    short_value = r_u16(state + 0xDC);
    if (owner_y - floor_y < 0x40) w_u16(state + 0xDC, short_value - 0x40u);
    target_y = r_s16(target + 0x212); floor_y = r_s16(state + 0xDC);
    if ((sint16)(target_y + 0x200) < floor_y) w_u16(state + 0xDC, (uint16)target_y);
    short_value = r_u16(state + 0xDC); w_u16(state + 0xDE, short_value);
    flags = r_u32(object + 0x38);
    if (flags & 0x10000)
    {
        first = r_u32(target + 0x20C); shift = (uint32)r_s16(state + 0xD8) & 31; current = r_u32(object + 0x20C);
        w_u32(object + 0x1F4, 0);
        desired = first + ((uint32)transformed.vx << 16);
        w_u32(object + 0x1F0, (uint32)((sint32)(desired - current) >> shift));
        first = r_u32(target + 0x214); current = r_u32(object + 0x214); shift = (uint32)r_s16(state + 0xD8) & 31;
        desired = first + ((uint32)transformed.vz << 16);
        w_u32(object + 0x1F8, (uint32)((sint32)(desired - current) >> shift));
        shift = (uint32)r_s16(state + 0xE0) & 31;
        first = r_u32(object + 0x1F0); current = r_u32(object + 0x20C);
        desired = current + (uint32)((sint32)first >> shift);
        flags = r_u32(object + 0x38);
        w_u32(object + 0x20C, desired);
        shift = (uint32)r_s16(state + 0xE0) & 31;
        w_u32(object + 0x38, flags & 0xFFFEFFFFu);
        first = r_u32(object + 0x1F8); current = r_u32(object + 0x214);
        w_u32(object + 0x214, current + (uint32)((sint32)first >> shift));
        return;
    }
    first = r_u32(target + 0x20C); current = r_u32(object + 0x20C); shift = (uint32)r_s16(state + 0xD8) & 31;
    desired = first + ((uint32)transformed.vx << 16);
    w_u32(object + 0x1F0, (uint32)((sint32)(desired - current) >> shift));
    floor_y = r_s16(state + 0xDC); first = r_u32(state + 0x58); current = r_u32(object + 0x210);
    desired = (((uint32)floor_y + (uint32)transformed.vy) << 16) - current + first;
    shift = (uint32)r_s16(state + 0xD8) & 31; coordinate = r_s16(state + 0xD2);
    desired = (uint32)((sint32)desired >> shift) + ((uint32)coordinate << 16) - ((uint32)vertical << 16);
    w_u32(object + 0x1F4, desired);
    first = r_u32(target + 0x214); current = r_u32(object + 0x214); shift = (uint32)r_s16(state + 0xD8) & 31;
    desired = first + ((uint32)transformed.vz << 16);
    w_u32(object + 0x1F8, (uint32)((sint32)(desired - current) >> shift));
}

void level_sub_800479D8(uint32 object, uint32 target)
{
    uint32 state, flags, first, second, third, depth, saved, shift, current, desired;
    uint32 index, angle, direction, delta;
    SVECTOR vector0 = {0}, vector1 = {0};
    VECTOR zero = {0}, scale, transformed;
    MATRIX rotation;
    sint32 sdk_flags;
    FUNCTION_MARKER(0x800479D8, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    flags = r_u32(state + 0x9C);
    if (flags & 0x800)
    {
        first = r_u32(object + 0x340); second = r_u32(object + 0x344);
        xport_gte_write_control(0, first); xport_gte_write_control(1, second);
        first = r_u32(object + 0x348); second = r_u32(object + 0x34C); third = r_u32(object + 0x350);
        xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
        first = r_u32(object + 0x354); second = r_u32(object + 0x358);
        xport_gte_write_control(5, first);
        third = r_u32(object + 0x35C);
        xport_gte_write_control(6, second); xport_gte_write_control(7, third);
        vector0.vx = r_s16(state + 0x1A); vector0.vy = r_s16(state + 0x1E); vector0.vz = r_s16(state + 0x22);
        xport_gte_write_data(0, (uint16)vector0.vx | ((uint32)(uint16)vector0.vy << 16));
        xport_gte_write_data(1, (uint32)(sint32)vector0.vz);
        xport_gte_execute(0x480012);
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        w_u32(state, first << 16);
        w_u32(state + 4, second << 16);
        vector0.vx = r_s16(state + 0x7A);
        w_u32(state + 8, third << 16);
        w_u32(state + 0x98, (uint32)(sint32)(sint16)second);
        vector0.vy = r_s16(state + 0x7E); vector0.vz = r_s16(state + 0x82);
        xport_gte_write_data(0, (uint16)vector0.vx | ((uint32)(uint16)vector0.vy << 16));
        xport_gte_write_data(1, (uint32)(sint32)vector0.vz);
        xport_gte_execute(0x480012);
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        w_u32(state + 0x6C, first << 16); w_u32(state + 0x70, second << 16); w_u32(state + 0x74, third << 16);
        return;
    }
    if (flags & 0x480)
    {
        vector0.vx = r_s16(state + 0x1A); vector0.vy = 0; vector0.vz = r_s16(state + 0x22);
        vector1.vx = r_s16(state + 0x7A); vector1.vy = 0; vector1.vz = r_s16(state + 0x82);
        first = r_u32(target + 0x388); first = r_u32(first + 0x184);
        w_u32(state + 0xBC, first);
        /* initialize native padding that is ignored by rt33 */
        memset(&rotation, 0, sizeof(rotation));
        rotation.m[0][0] = rotation.m[1][1] = rotation.m[2][2] = 0x1000;
        RotMatrixY(r_s16(state + 0xBE), &rotation);
        TransMatrix(&rotation, &zero);
        depth = r_u32(0x8009D320);
        saved = 0x8009D324u + depth;
        first = xport_gte_read_control(0); second = xport_gte_read_control(1);
        w_u32(saved, first); w_u32(saved + 4, second);
        first = xport_gte_read_control(2); second = xport_gte_read_control(3);
        w_u32(saved + 8, first); w_u32(saved + 12, second);
        first = xport_gte_read_control(4); second = xport_gte_read_control(5);
        w_u32(saved + 16, first); w_u32(saved + 20, second);
        first = xport_gte_read_control(6); second = xport_gte_read_control(7);
        w_u32(saved + 24, first); w_u32(saved + 28, second);
        w_u32(0x8009D320, depth + 32);
        SetRotMatrix(&rotation);
        SetTransMatrix(&rotation);
        RotTransSV(&vector0, &vector0, &sdk_flags);
        RotTransSV(&vector1, &vector1, &sdk_flags);
        depth = r_u32(0x8009D320) - 32;
        saved = 0x8009D324u + depth;
        second = r_u32(saved + 4);
        w_u32(0x8009D320, depth);
        first = r_u32(saved);
        xport_gte_write_control(0, first); xport_gte_write_control(1, second);
        second = r_u32(saved + 12); first = r_u32(saved + 8);
        xport_gte_write_control(2, first); xport_gte_write_control(3, second);
        second = r_u32(saved + 20); first = r_u32(saved + 16);
        xport_gte_write_control(4, first); xport_gte_write_control(5, second);
        second = r_u32(saved + 28); first = r_u32(saved + 24);
        xport_gte_write_control(6, first); xport_gte_write_control(7, second);
        first = r_u32(target + 0x20C);
        w_u32(state, first + ((uint32)(sint32)vector0.vx << 16));
        first = r_u32(target + 0x214);
        w_u32(state + 8, first + ((uint32)(sint32)vector0.vz << 16));
        first = r_u32(target + 0x210); second = r_u32(state + 0x1C);
        w_u32(state + 4, first + second);
        first = r_u32(target + 0x20C);
        w_u32(state + 0x6C, first + ((uint32)(sint32)vector1.vx << 16));
        first = r_u32(target + 0x214);
        desired = first + ((uint32)(sint32)vector1.vz << 16);
        second = r_u32(state + 0x94);
        w_u32(state + 0x74, desired);
        first = r_u32(target + 0x210);
        w_u32(state + 0x70, first + (second << 16));
        return;
    }
    if (flags & 0x10)
    {
        for (index = 0; index < 3; ++index)
        {
            first = r_u32(target + 0x20C + index * 4);
            second = r_u32(state + 0x18 + index * 4);
            desired = first + second;
            current = r_u32(state + index * 4);
            if (!index) shift = (uint32)r_s16(state + 0xDA) & 31;
            w_u32(state + index * 4, current + (uint32)((sint32)(desired - current) >> shift));
        }
        for (index = 0; index < 3; ++index)
        {
            first = r_u32(target + 0x20C + index * 4);
            second = r_u32(state + 0x78 + index * 4);
            third = r_u32(state + index * 4);
            desired = first + second - third;
            shift = (uint32)r_s16(state + 0xDA) & 31;
            current = r_u32(state + 0x6C + index * 4);
            w_u32(state + 0x6C + index * 4, current + (uint32)((sint32)desired >> shift));
        }
        return;
    }
    if (flags & 8)
    {
        uint32 step_x, step_y, step_z, step_x2, step_y2, step_z2;
        uint32 out_x, out_y, out_z, out_x2, out_y2, out_z2;
        uint32 source_x2, source_y, source_z2;
        step_x = r_u32(state + 0x24); first = r_u32(state + 0x18);
        shift = (uint32)r_s16(state + 0xDA) & 31;
        source_y = r_u32(state + 0x1C);
        step_x = (uint32)((sint32)(step_x - first) >> shift);
        out_x = r_u32(state);
        step_y = r_u32(state + 0x28);
        out_x += step_x;
        shift = (uint32)r_s16(state + 0xDA) & 31;
        step_y -= source_y;
        w_u32(state, out_x);
        out_y = r_u32(state + 4);
        source_x2 = r_u32(state + 0x18);
        step_y = (uint32)((sint32)step_y >> shift);
        step_z = r_u32(state + 0x2C);
        out_y += step_y;
        w_u32(state + 4, out_y);
        first = r_u32(state + 0x20);
        shift = (uint32)r_s16(state + 0xDA) & 31;
        step_z = (uint32)((sint32)(step_z - first) >> shift);
        out_z = r_u32(state + 8);
        step_x2 = r_u32(state + 0x84);
        out_z += step_z;
        shift = (uint32)r_s16(state + 0xDA) & 31;
        step_x2 -= source_x2;
        w_u32(state + 8, out_z);
        out_x2 = r_u32(state + 0x6C);
        source_z2 = r_u32(state + 0x20);
        step_x2 = (uint32)((sint32)step_x2 >> shift);
        step_y2 = r_u32(state + 0x88);
        out_x2 += step_x2;
        w_u32(state + 0x6C, out_x2);
        first = r_u32(state + 0x1C);
        shift = (uint32)r_s16(state + 0xDA) & 31;
        step_y2 = (uint32)((sint32)(step_y2 - first) >> shift);
        out_y2 = r_u32(state + 0x70);
        step_z2 = r_u32(state + 0x8C);
        out_y2 += step_y2;
        shift = (uint32)r_s16(state + 0xDA) & 31;
        step_z2 -= source_z2;
        w_u32(state + 0x70, out_y2);
        out_z2 = r_u32(state + 0x74);
        step_z2 = (uint32)((sint32)step_z2 >> shift);
        w_u32(state + 0x74, out_z2 + step_z2);
        return;
    }
    if (!(flags & 0x120)) return;
    scale.vx = r_s32(0x80039DB0); scale.vy = r_s32(0x80039DB4); scale.vz = r_s32(0x80039DB8);
    scale.pad = r_s32(0x80039DBC);
    vector1.vx = r_s16(state + 0x1A); vector1.vy = r_s16(state + 0x1E); vector1.vz = r_s16(state + 0x22);
    if (r_u32(state + 0x9C) & 0x100)
    {
        first = r_u32(state + 0x30);
        direction = r_u32(target + 0x288);
        desired = first * direction;
        angle = r_u32(state + 0xBC);
        first = r_u32(state + 0x34); second = r_u32(state + 0x38);
        w_u32(state + 0x28, first); w_u32(state + 0x2C, second); w_u32(state + 0x24, desired);
        direction = r_u32(target + 0x288);
    }
    else
    {
        direction = r_u32(target + 0x288);
        angle = r_u32(state + 0xBC);
    }
    first = r_u32(target + 0x22C);
    delta = first - (angle + (direction == 1 ? 0u : 0x08000000u));
    while ((sint32)delta > 0x08000000) delta -= 0x10000000u;
    while ((sint32)delta < -0x08000000) delta += 0x10000000u;
    shift = r_u32(state + 0x14) & 31;
    angle = r_u32(state + 0xBC);
    w_u32(state + 0xBC, angle + (uint32)((sint32)delta >> shift));
    vector0.vx = 0; vector0.vy = r_s16(state + 0xBE); vector0.vz = 0;
    memset(&rotation, 0, sizeof(rotation));
    RotMatrix(&vector0, &rotation);
    TransMatrix(&rotation, &zero);
    ScaleMatrix(&rotation, &scale);
    depth = r_u32(0x8009D320);
    saved = 0x8009D324u + depth;
    first = xport_gte_read_control(0); second = xport_gte_read_control(1);
    w_u32(saved, first); w_u32(saved + 4, second);
    first = xport_gte_read_control(2); second = xport_gte_read_control(3);
    w_u32(saved + 8, first); w_u32(saved + 12, second);
    first = xport_gte_read_control(4); second = xport_gte_read_control(5);
    w_u32(saved + 16, first); w_u32(saved + 20, second);
    first = xport_gte_read_control(6); second = xport_gte_read_control(7);
    w_u32(saved + 24, first); w_u32(saved + 28, second);
    w_u32(0x8009D320, depth + 32);
    SetRotMatrix(&rotation);
    SetTransMatrix(&rotation);
    RotTrans(&vector1, &transformed, &sdk_flags);
    depth = r_u32(0x8009D320) - 32;
    saved = 0x8009D324u + depth;
    second = r_u32(saved + 4);
    w_u32(0x8009D320, depth);
    first = r_u32(saved);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    second = r_u32(saved + 12); first = r_u32(saved + 8);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second);
    second = r_u32(saved + 20); first = r_u32(saved + 16);
    xport_gte_write_control(4, first); xport_gte_write_control(5, second);
    second = r_u32(saved + 28); first = r_u32(saved + 24);
    xport_gte_write_control(6, first); xport_gte_write_control(7, second);
    first = r_u32(target + 0x20C);
    desired = first + ((uint32)transformed.vx << 16);
    current = r_u32(state);
    shift = (uint32)r_s16(state + 0xDA) & 31;
    w_u32(state, current + (uint32)((sint32)(desired - current) >> shift));
    first = r_u32(target + 0x214);
    desired = first + ((uint32)transformed.vz << 16);
    current = r_u32(state + 8);
    w_u32(state + 8, current + (uint32)((sint32)(desired - current) >> shift));
    first = r_u32(target + 0x210);
    current = r_u32(state + 4);
    desired = first + ((uint32)transformed.vy << 16);
    w_u32(state + 4, current + (uint32)((sint32)(desired - current) >> 1));
}

void level_sub_80046C64(uint32 state)
{
    static const uint32 offsets[9] = { 0x48, 0x4C, 0x50, 0x18, 0x1C, 0x20, 0x78, 0x7C, 0x80 };
    uint32 index, address, current, target, difference, shift;
    FUNCTION_MARKER(0x80046C64, "LEVEL.BIN");
    for (index = 0; index < 9; ++index)
    {
        address = state + offsets[index];
        current = r_u32(address);
        target = r_u32(address + 12);
        difference = target - current;
        if (current == target) continue;
        shift = r_u32(state + 0x10) & 31;
        w_u32(address, current + (uint32)((sint32)difference >> shift));
    }
}

void level_sub_800473DC(uint32 object)
{
    uint32 state, handle, related, model, flags, first, second, delta, ticks;
    uint16 damping;
    sint32 displacement, other_displacement;
    FUNCTION_MARKER(0x800473DC, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    handle = r_u32(state + 0xC);
    related = handle ? r_u32(0x8009D678u + (handle & 0xFFFF) * 4) : 0;
    if (related)
    {
        if (r_u32(state + 0x9C) & 0x800)
        {
            model = r_u32(object + 0x100);
            if (!model || !r_u32(model + 8))
            {
                flags = r_u32(state + 0x9C);
                w_u32(state + 0x9C, (flags & 0xFFFFF7FFu) | 0x80);
            }
            else
            {
                if (!r_u32(0x8009A5E0))
                {
                    level_sub_8003FBFC(object);
                    level_sub_8003F8F0(object);
                }
                handle = r_u32(state + 0xC);
                related = handle ? r_u32(0x8009D678u + (handle & 0xFFFF) * 4) : 0;
                (void)related;
                sub_80046EB4(object);
            }
        }
        level_sub_80046C64(state);
        handle = r_u32(state + 0xC);
        related = handle ? r_u32(0x8009D678u + (handle & 0xFFFF) * 4) : 0;
        level_sub_800479D8(object, related);
        handle = r_u32(state + 0xC);
        related = handle ? r_u32(0x8009D678u + (handle & 0xFFFF) * 4) : 0;
        level_sub_800482A4(object, related);
    }
    if (r_s16(state + 0xCE) > 0)
    {
        displacement = r_s16(state + 0xCC);
        first = r_u32(object + 0x210);
        w_u32(object + 0x210, first + ((uint32)displacement << 16));
        displacement = r_s16(state + 0xCC);
        first = r_u32(state + 4);
        other_displacement = r_s16(state + 0xCC);
        first += (uint32)displacement << 16;
        second = r_u32(state + 0x70);
        delta = (uint32)other_displacement << 16;
        w_u32(state + 4, first);
        damping = r_u16(state + 0xCC);
        second += delta;
        displacement = (sint16)damping >> 1;
        w_u32(state + 0x70, second);
        ticks = r_u16(state + 0xCE);
        w_u16(state + 0xCC, 0u - (uint32)displacement);
        w_u16(state + 0xCE, ticks - 1);
    }
}
