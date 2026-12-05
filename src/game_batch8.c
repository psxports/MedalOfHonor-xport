#include <stdlib.h>
#include <string.h>
#include "game_level2p_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include "batch.h"

void bone_rotation(uint32 first, uint32 second, uint32 matrix[5])
{
    uint32 a = (sint16)first, b = (sint32)first >> 16;
    uint32 c = (sint16)second, d = (sint32)second >> 16;
    uint32 packed, axis, pass1[3], pass2[3], pass3[2], diagonal;
    xport_gte_write_control(0, (d << 16) | (a & 0xFFFF));
    packed = (b << 16) | (c & 0xFFFF);
    xport_gte_write_control(1, packed);
    xport_gte_write_control(3, packed);
    xport_gte_write_control(2, ((0 - c) & 0xFFFF) | (d << 16));
    xport_gte_write_control(4, 0 - a);
    xport_gte_write_data(0, (d << 17) | ((a << 1) & 0xFFFF));
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x486012);
    for (axis = 0; axis < 3; axis++) pass1[axis] = xport_gte_read_data(25 + axis);
    xport_gte_write_data(0, (b << 1) & 0xFFFF);
    xport_gte_write_data(1, d << 1);
    xport_gte_execute(0x486012);
    for (axis = 0; axis < 3; axis++) pass2[axis] = xport_gte_read_data(25 + axis);
    xport_gte_write_data(0, (0 - (b << 1)) << 16);
    xport_gte_write_data(1, a << 1);
    xport_gte_execute(0x486012);
    pass3[0] = xport_gte_read_data(25);
    pass3[1] = xport_gte_read_data(26);
    diagonal = (((c * c) >> 12) + ((d * d) >> 12)) * 2 - 4096;
    matrix[0] = ((pass2[0] & 0xFFFF) << 16) | ((pass1[0] - 4096) & 0xFFFF);
    matrix[1] = ((pass1[1] & 0xFFFF) << 16) | (pass3[0] & 0xFFFF);
    matrix[2] = ((pass3[1] & 0xFFFF) << 16) | ((pass2[1] - 4096) & 0xFFFF);
    matrix[3] = ((pass2[2] & 0xFFFF) << 16) | (pass1[2] & 0xFFFF);
    matrix[4] = (sint16)diagonal;
}

void level2p_attachment_point_native(uint32 owner, uint32 model, uint32 bone,
    XportMemoryRef output, XportMemoryRef offset, XportMemoryRef matrix)
{
    uint32 axis, base, bone_offset, animated, stack, first, second, third, value;
    uint32 related, data, rotation[5], translation[3];
    uint32 handle;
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
            handle = r_u32(r_u32(owner + 0x388) + 0xA0);
            related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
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
    stack = r_u32(0x80099100);
    for (axis = 0; axis < 8; axis += 2)
    {
        first = xport_gte_read_control(axis);
        second = xport_gte_read_control(axis + 1);
        w_u32(0x80099104 + stack + axis * 4, first);
        w_u32(0x80099104 + stack + (axis + 1) * 4, second);
    }
    w_u32(0x80099100, stack + 32);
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
            handle = r_u32(r_u32(owner + 0x388) + 0xA0);
            related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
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
    stack = r_u32(0x80099100) - 32;
    second = r_u32(0x80099104 + stack + 4);
    w_u32(0x80099100, stack);
    first = r_u32(0x80099104 + stack);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    for (axis = 2; axis < 8; axis += 2)
    {
        second = r_u32(0x80099104 + stack + (axis + 1) * 4);
        first = r_u32(0x80099104 + stack + axis * 4);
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

uint32 level2p_sub_8008BCF0(uint32 owner, uint32 model, uint32 bone, uint32 output, uint32 offset, uint32 matrix)
{
    FUNCTION_MARKER(0x8008BCF0, "LEVEL2P.BIN");
    level2p_attachment_point_native(owner, model, bone, xport_guest_ref(output), xport_guest_ref(offset), xport_guest_ref(matrix));
    return output;
}



sint32 level2p_sub_8005BBFC(uint32 position, uint32 surface_out, uint32 data_out)
{
    FUNCTION_MARKER(0x8005BBFC, "LEVEL2P.BIN");
    return ground_query_refs_native(1, xport_guest_ref(position), position, surface_out, xport_guest_ref(data_out));
}


void sub_8005B490(void)
{
    uint32 index, active, count, entry = 0x8008D0B8;
    sint32 groups;
    FUNCTION_MARKER(0x8005B490, "LEVEL2P.BIN");
    groups = r_s32(0x80094C64);
    w_u32(0x800AADC8, 0);
    if (groups <= 0) return;
    active = r_u32(0x800A94C8);
    for (index = 0; (sint32)index < groups; index++, entry += 40)
    {
        if (index != active)
        {
            count = r_u32(0x800AADC8);
            w_u32(0x800AADD8 + (count << 2), entry);
            w_u32(0x800AADC8, count + 1);
        }
    }
}

uint32 sub_8005B504(uint32 x, uint32 z, uint32 group)
{
    uint32 entry;
    sint32 minimum, maximum;
    FUNCTION_MARKER(0x8005B504, "LEVEL2P.BIN");
    entry = r_u32(0x800AADD8 + (group << 2));
    minimum = r_s16(entry);
    maximum = r_s16(entry + 4);
    if ((sint32)x < minimum || maximum < (sint32)x) return 0;
    minimum = r_s16(entry + 2);
    maximum = r_s16(entry + 6);
    if ((sint32)z < minimum || maximum < (sint32)z) return 0;
    return entry;
}

uint32 sub_8005BAA8(uint32 position, uint32 leaf_out, uint32 normal_out)
{
    FUNCTION_MARKER(0x8005BAA8, "LEVEL2P.BIN");
    return (uint32)ground_candidate_refs_native(1, xport_guest_ref(position), position, xport_guest_ref(leaf_out), xport_guest_ref(normal_out));
}


uint32 sub_8005B9A4(uint32 point, uint32 leaf_out, uint32 face_out)
{
    FUNCTION_MARKER(0x8005B9A4, "LEVEL2P.BIN");
    return (uint32)ground_tree_refs_native(1, xport_guest_ref(point), xport_guest_ref(leaf_out), face_out);
}

uint32 sub_8005B810(uint32 position, uint32 faces, uint32 indices, uint32 count, uint32 index_out)
{
    FUNCTION_MARKER(0x8005B810, "LEVEL2P.BIN");
    return (uint32)ground_faces_native(1, xport_guest_ref(position), faces, indices, (sint32)count, index_out);
}


uint32 sub_8005B570(uint32 point, uint32 polygon)
{
    uint32 group, vertices, first, second, third, normal;
    uint32 point_xy, first_xy, second_xy, third_xy, x_bits, z_bits;
    sint32 index0, index1, index2, normal_index, normal_y;
    sint32 x, z, first_x, second_x, third_x, maximum_x;
    sint32 first_z, second_z, third_z, minimum_z, maximum_z;
    FUNCTION_MARKER(0x8005B570, "LEVEL2P.BIN");
    index0 = r_s16(polygon);
    group = r_u32(0x800AADE8);
    index1 = r_s16(polygon + 2);
    x = r_s16(point);
    vertices = r_u32(group + 0x1C);
    first = vertices + ((uint32)index0 << 3);
    index2 = r_s16(polygon + 4);
    second = vertices + ((uint32)index1 << 3);
    third = vertices + ((uint32)index2 << 3);
    normal_index = r_s16(polygon + 6);
    normal = r_u32(group + 0x20) + ((uint32)normal_index << 3);
    normal_y = r_s16(normal + 2);
    z = r_s16(point + 4);
    if (normal_y > 0) return 0;
    first_x = r_s16(first);
    if (x < first_x) return 0;
    third_x = r_s16(third);
    second_x = r_s16(second);
    maximum_x = second_x < third_x ? third_x : second_x;
    if (maximum_x < x) return 0;
    second_z = r_s16(second + 4);
    first_z = r_s16(first + 4);
    third_z = r_s16(third + 4);
    minimum_z = first_z < second_z ? first_z : second_z;
    if (third_z < minimum_z) minimum_z = third_z;
    if (z < minimum_z) return 0;
    maximum_z = first_z < second_z ? second_z : first_z;
    if (maximum_z < third_z) maximum_z = third_z;
    if (maximum_z < z) return 0;
    point_xy = (uint16)x | ((uint32)(uint16)z << 16);
    x_bits = r_u16(first);
    z_bits = r_u16(first + 4);
    first_xy = x_bits | (z_bits << 16);
    x_bits = r_u16(second);
    z_bits = r_u16(second + 4);
    second_xy = x_bits | (z_bits << 16);
    xport_gte_write_data(12, first_xy);
    xport_gte_write_data(13, second_xy);
    xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    x_bits = r_u16(third);
    z_bits = r_u16(third + 4);
    third_xy = x_bits | (z_bits << 16);
    if ((sint32)xport_gte_read_data(24) > 0) return 0;
    xport_gte_write_data(12, second_xy);
    xport_gte_write_data(13, third_xy);
    xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0) return 0;
    xport_gte_write_data(12, third_xy);
    xport_gte_write_data(13, first_xy);
    xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    return (sint32)xport_gte_read_data(24) <= 0;
}

sint32 sub_8005B73C(uint32 face, uint32 position)
{
    uint32 group, normal, vertex, normal_base, vertex_base, sum;
    sint32 vertex_index, normal_index, divisor, magnitude, nx, px, nz, pz, distance, numerator;
    FUNCTION_MARKER(0x8005B73C, "LEVEL2P.BIN");
    vertex_index = r_s16(face);
    group = r_u32(0x800AADE8);
    normal_index = r_s16(face + 6);
    normal_base = r_u32(group + 0x20); vertex_base = r_u32(group + 0x1C);
    normal = normal_base + (uint32)normal_index * 8;
    vertex = vertex_base + (uint32)vertex_index * 8;
    divisor = r_s16(normal + 2); magnitude = divisor < 0 ? -divisor : divisor;
    if (magnitude <= 256) return r_s16(vertex + 2);
    nx = r_s16(normal); px = r_s16(position);
    nz = r_s16(normal + 4); pz = r_s16(position + 4);
    distance = r_s16(face + 8);
    sum = (uint32)nx * (uint32)px + (uint32)nz * (uint32)pz + ((uint32)distance << 15);
    numerator = (sint32)(0u - sum);
    /* magnitude admission excludes both original division traps */
    return (sint16)(numerator / divisor);
}

uint32 level2p_sub_8006654C(uint32 destination, uint32 id, uint32 kind, uint32 mode)
{
    uint32 index, data;
    FUNCTION_MARKER(0x8006654C, "LEVEL2P.BIN");
    index = level2p_sub_80065BF8(id);
    if ((sint32)index < 0)
    {
        w_u32(destination, 0);
        return 0;
    }
    data = level2p_sub_80065BB8(index);
    return level2p_sub_80065C9C(destination, data, kind, mode);
}






void level2p_sub_800855FC(uint32 owner, uint32 model)
{
    FUNCTION_MARKER(0x800855FC, "LEVEL2P.BIN");
    level2p_sub_80084610(owner, model);
}

void sub_8008561C(uint32 owner)
{
    uint32 previous, current, model;
    FUNCTION_MARKER(0x8008561C, "LEVEL2P.BIN");
    previous = r_u32(owner + 0x3A0);
    current = r_u32(0x800968E0);
    if (previous != current)
    {
        model = r_u32(owner + 0x100);
        w_u32(owner + 0x3A0, current);
        level2p_sub_80084610(owner, model);
    }
}

void level2p_sub_800807DC(uint32 owner, uint32 data)
{
    FUNCTION_MARKER(0x800807DC, "LEVEL2P.BIN");
    if (r_u32(data + 0x14) == 0xFFFFFFFF) level2p_sub_80066C64(owner);
    else
    {
        w_u32(owner + 0x36C, 0x800805C4);
        w_u32(owner + 0x370, 0);
        w_u32(data + 0xC, r_u32(data + 0x14));
        w_u32(owner + 0x14, 0);
    }
}

void level2p_sub_800804C8(uint32 owner)
{
    uint32 data, count;
    FUNCTION_MARKER(0x800804C8, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    count = r_u32(data + 0xC);
    if (count != 0xFFFFFFFF)
    {
        count--;
        w_u32(data + 0xC, count);
        if (!count) level2p_sub_800807DC(owner, data);
    }
}

void level2p_sub_80080508(uint32 owner)
{
    uint32 value;
    FUNCTION_MARKER(0x80080508, "LEVEL2P.BIN");
    if (!(r_u32(0x800968E4) & 31))
    {
        value = level2p_sub_8003F140(owner + 0x20C, 0, 1, 0, 0, 1);
        if ((sint16)value == -32767) value = level2p_sub_8005BDE4(owner, 0);
        if ((sint16)value != -32767)
        {
            w_u32(owner + 0x210, (value << 16) - 0x60000);
            w_u32(owner + 0x36C, 0x800804C8);
            sub_8006591C(owner);
            level2p_sub_8004DFBC(owner);
        }
    }
    level2p_sub_800804C8(owner);
}

void sub_80065698(uint32 owner, uint32 draw)
{
    uint32 animate = 1, visible = 1, data, model, handle, related, mode;
    FUNCTION_MARKER(0x80065698, "LEVEL2P.BIN");
    if (owner != r_u32(0x8009942C) && (r_u32(owner + 0xC) & 1)) visible = level2p_sub_8008CC6C(owner);
    else if ((r_u32(owner + 0xC) & 0x3000000) && !level2p_sub_8008CC6C(owner))
    {
        if ((r_u32(owner + 0xC) & 0x2000000) && r_u32(owner + 0x298)) animate = 0;
        if (r_u32(owner + 0xC) & 0x1000000) visible = 0;
    }
    if (animate)
    {
        model = r_u32(owner + 0x100);
        if (!r_u32(model + 0x74)) sub_8008BCCC();
        else sub_8008561C(owner);
        if (owner != r_u32(0x8009942C) && (r_u32(owner + 0xC) & 1))
        {
            data = r_u32(owner + 0x388);
            if (!r_u32(data + 0x118)) sub_8008BCC4();
            else
            {
                model = data + 0xA4;
                level2p_sub_800855FC(owner, model);
                level2p_sub_8007CED8(owner, model);
            }
        }
    }
    else level2p_sub_8004DFBC(owner);
    if (!visible)
    {
        sub_80065630(owner);
        return;
    }
    data = r_u32(r_u32(0x80099428) + 0x388);
    handle = r_u32(data + 0xA0);
    related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
    if (related == owner) return;
    if (!(r_u32(owner + 0xC) & 1))
    {
        mode = (r_u32(owner + 0x10) & 0x80) ? 0xFFFFFFC0 : 128;
        level2p_sub_800684E4(owner, draw, mode);
    }
    else if (owner == r_u32(0x8009942C))
    {
        SetGeomScreen(0x85);
        level2p_sub_800684E4(owner, draw, 192);
        SetGeomScreen((sint32)r_u32(0x80096974));
    }
    else level2p_sub_800684E4(owner, draw, 192);
}


void sub_80065630(uint32 owner)
{
    uint32 count;
    FUNCTION_MARKER(0x80065630, "LEVEL2P.BIN");
    if (!level2p_sub_8006547C(owner, r_u32(0x80099418)))
    {
        if (!level2p_sub_8006547C(owner, r_u32(0x8009941C)))
        {
            count = r_u32(owner + 0x290);
            w_u32(owner + 0x29C, 0);
            w_u32(owner + 0x290, count - 1);
        }
    }
}

uint32 level2p_sub_8008CC6C(uint32 owner)
{
    uint16 minimum[3], maximum[3];
    uint32 coordinate, radius;
    FUNCTION_MARKER(0x8008CC6C, "LEVEL2P.BIN");
    coordinate = r_u16(owner + 0x2E0);
    radius = r_u16(owner + 0x2E8);
    minimum[0] = (uint16)(coordinate - radius);
    coordinate = r_u16(owner + 0x2E2);
    radius = r_u16(owner + 0x2E8);
    minimum[1] = (uint16)(coordinate - radius);
    coordinate = r_u16(owner + 0x2E4);
    radius = r_u16(owner + 0x2E8);
    minimum[2] = (uint16)(coordinate - radius);
    coordinate = r_u16(owner + 0x2E0);
    radius = r_u16(owner + 0x2E8);
    maximum[0] = (uint16)(coordinate + radius);
    coordinate = r_u16(owner + 0x2E2);
    radius = r_u16(owner + 0x2E8);
    maximum[1] = (uint16)(coordinate + radius);
    coordinate = r_u16(owner + 0x2E4);
    radius = r_u16(owner + 0x2E8);
    maximum[2] = (uint16)(coordinate + radius);
    return model_visibility_bounds_native(1, minimum, maximum) != 0;
}

static void screen_corner(uint32 minimum, uint32 maximum, uint32 plane, uint32 *xy, uint32 *z, uint32 first_plane)
{
    uint32 x_sign, y_sign, z_sign, x, y;
    if (first_plane) {
        y_sign = r_u32(plane + 4); x_sign = r_u32(plane);
    } else {
        x_sign = r_u32(plane); y_sign = r_u32(plane + 4);
    }
    z_sign = r_u32(plane + 8);
    x = r_u16((sint32)x_sign < 0 ? minimum : maximum);
    y = r_u16(((sint32)y_sign < 0 ? minimum : maximum) + 2);
    *xy = x | (y << 16);
    *z = r_u16(((sint32)z_sign < 0 ? minimum : maximum) + 4);
}

uint32 level2p_sub_8008C840(uint32 minimum, uint32 maximum)
{
    uint32 view, xy, z, projected;
    FUNCTION_MARKER(0x8008C840, "LEVEL2P.BIN");
    view = r_u32(r_u32(r_u32(0x80099428) + 0x388) + 0xC8);
    bone_install_controls(0x80098B50);
    screen_corner(minimum, maximum, view + 0x50, &xy, &z, 1);
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    screen_corner(minimum, maximum, view + 0x6C, &xy, &z, 0);
    if (xport_gte_read_flag() & 0x40000) return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    screen_corner(minimum, maximum, view + 0x88, &xy, &z, 0);
    if ((sint16)xport_gte_read_data(14) < 0) return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    screen_corner(minimum, maximum, view + 0xA4, &xy, &z, 0);
    projected = xport_gte_read_data(14);
    if ((sint16)projected > r_s32(0x80098B74)) return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    screen_corner(minimum, maximum, view + 0xC0, &xy, &z, 0);
    if ((sint16)(xport_gte_read_data(14) >> 16) < 0) return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    screen_corner(minimum, maximum, view + 0xDC, &xy, &z, 0);
    projected = xport_gte_read_data(14);
    if ((sint16)(projected >> 16) > r_s32(0x80098B78)) return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    z = xport_gte_read_data(19);
    return (sint32)(z << 16) <= r_s32(view + 0x40);
}

void level2p_sub_8007CED8(uint32 owner, uint32 model)
{
    uint32 data, output, current, frames, scaled, pose, extra, state, saved_frame;
    sint32 frame, first_frame, last_frame;
    FUNCTION_MARKER(0x8007CED8, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    if (r_u32(data) & 0x1000) return;
    current = r_u32(model + 0x88);
    output = data + 0x348;
    if (current != output) w_u32(data + 0x340, current);
    frames = r_u32(model + 0x78);
    scaled = r_u32(owner + 0x228);
    frames = r_u8(r_u32(frames + 0x60));
    scaled = (uint32)((sint32)(scaled + 0x2000000) >> 8);
    frame = ((sint32)(frames * scaled) >> 18) + 1;
    if (frame < 0) frame = 0;
    if (frame >= (sint32)frames) frame = (sint32)frames - 1;
    pose = level2p_sub_800838F4(model, 0x18, (uint32)frame, output);
    memcpy_guest(output, r_u32(data + 0x340), 0x48);
    state = r_u8(data + 0x55);
    if (state == 3 || state == 10)
    {
        first_frame = r_s16(data + 0x664);
        last_frame = r_s16(data + 0x666);
        saved_frame = r_u16(data + 0x664);
        if (first_frame < last_frame) w_u16(data + 0x664, saved_frame + 2);
        extra = level2p_sub_800838F4(model, 0x17, (uint32)(sint32)r_s16(data + 0x664), data + 0x3F8);
        level2p_sub_80083774(r_u32(data + 0x340) + 0x48, pose + 0x48, data + 0x390, 5);
        memcpy_guest(data + 0x3B8, extra + 0x70, 0x40);
    }
    else level2p_sub_80083774(r_u32(data + 0x340) + 0x48, pose + 0x48, data + 0x390, 5);
    w_u32(model + 0x88, data + 0x348);
}

void level2p_sub_80083774(uint32 first, uint32 second, uint32 output, uint32 count)
{
    FUNCTION_MARKER(0x80083774, "LEVEL2P.BIN");
    level2p_sub_80085658(first, second, output, count & 0xFF);
}


static uint32 quaternion_divide(uint32 numerator, uint32 divisor)
{
    if (!divisor) draft_fail_fast("Original quaternion division BREAK 0x1C00", 0x80085658);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        draft_fail_fast("Original quaternion division BREAK 0x1800", 0x80085658);
    return (uint32)((sint32)numerator / (sint32)divisor);
}

void level2p_sub_80085658(uint32 first, uint32 second, uint32 output, uint32 count)
{
    uint32 end, index, dot, negative, magnitude, divisor, angle, quarter, first_weight, second_weight, value, threshold;
    sint32 left[4], right[4], cosine;
    FUNCTION_MARKER(0x80085658, "LEVEL2P.BIN");
    end = output + ((count & 0xFF) << 3);
    while (output != end)
    {
        dot = 0;
        for (index = 0; index < 4; index++)
        {
            left[index] = r_s16(first + index * 2);
            right[index] = r_s16(second + index * 2);
            dot += (uint32)left[index] * (uint32)right[index];
        }
        cosine = (sint32)(dot + 0x800) >> 12;
        negative = (uint32)cosine >> 31;
        threshold = r_u32(0x8009B4F0);
        if (cosine >= (sint32)(0x1000 - threshold)
            && cosine <= (sint32)(threshold + 0x1000))
        {
            for (index = 0; index < 4; index++) w_u16(output + index * 2, right[index]);
        }
        else
        {
            magnitude = negative ? 0 - (uint32)cosine : (uint32)cosine;
            if ((sint32)(0x1000 - magnitude) < r_s32(0x8009B4EC))
            {
                for (index = 0; index < 4; index++)
                {
                    if (negative)
                        value = (uint32)(((left[index] + right[index] + 2) >> 2) - right[index]);
                    else value = (uint32)(right[index] + ((left[index] - right[index] + 2) >> 2));
                    w_u16(output + index * 2, value);
                }
            }
            else
            {
                value = (uint32)((sint32)(0x1000800 - magnitude * magnitude) >> 12);
                divisor = SquareRoot12PSX(value, 0x8003440C);
                angle = ratan2((sint32)divisor, (sint32)magnitude);
                quarter = (uint32)((sint32)(angle + 2) >> 2);
                value = (uint32)rsin((sint32)(angle - quarter)) << 17;
                second_weight = quaternion_divide(value, divisor);
                value = (uint32)rsin((sint32)quarter) << 17;
                first_weight = quaternion_divide(value, divisor);
                if (negative) first_weight = 0 - first_weight;
                for (index = 0; index < 4; index++)
                {
                    value = first_weight * (uint32)left[index] + second_weight * (uint32)right[index] + 0x10000;
                    w_u16(output + index * 2, (sint32)value >> 17);
                }
            }
        }
        first += 8;
        second += 8;
        output += 8;
    }
}


uint32 level2p_sub_80083794(uint32 source, uint32 output, uint32 count)
{
    sint32 pairs;
    uint32 first, second, third, packed;
    FUNCTION_MARKER(0x80083794, "LEVEL2P.BIN");
    pairs = (sint32)count >> 1;
    while (pairs > 0)
    {
        count -= 2;
        second = r_u32(source + 4);
        third = r_u32(source + 8);
        first = r_u32(source);
        source += 12;
        pairs--;
        w_u16(output + 6, (uint16)((uint32)((sint32)first >> 20) << 1));
        w_u16(output, (uint16)((uint32)((sint32)(first << 16) >> 20) << 1));
        w_u16(output + 2, (uint16)((sint32)(second << 20) >> 19));
        packed = (uint32)((sint32)((uint32)((sint32)second >> 12) << 28) >> 20)
            | ((first >> 12) & 0xF0) | (first & 15);
        w_u16(output + 4, (uint16)(packed << 1));
        w_u16(output + 14, (uint16)((uint32)((sint32)(third << 16) >> 20) << 1));
        w_u16(output + 8, (uint16)((uint32)((sint32)second >> 20) << 1));
        w_u16(output + 10, (uint16)((uint32)((sint32)(third << 4) >> 20) << 1));
        packed = ((uint32)((sint32)third >> 28) << 8) | ((third & 15) << 4) | ((second >> 16) & 15);
        w_u16(output + 12, (uint16)(packed << 1));
        output += 16;
    }
    if (count & 1)
    {
        first = r_u32(source);
        second = r_u32(source + 4);
        w_u16(output + 6, (uint16)((uint32)((sint32)first >> 20) << 1));
        w_u16(output, (uint16)((uint32)((sint32)(first << 16) >> 20) << 1));
        w_u16(output + 2, (uint16)((sint32)(second << 20) >> 19));
        packed = (uint32)((sint32)((uint32)((sint32)second >> 12) << 28) >> 20)
            | ((first >> 12) & 0xF0) | (first & 15);
        w_u16(output + 4, (uint16)(packed << 1));
        output += 8;
    }
    return output;
}

static uint32 frame_divide(uint32 numerator, uint32 divisor, uint32 origin)
{
    if (!divisor) draft_fail_fast("Original frame division BREAK 0x1C00", origin);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        draft_fail_fast("Original frame division BREAK 0x1800", origin);
    return (uint32)((sint32)numerator / (sint32)divisor);
}

static void frame_blend(uint32 first, uint32 second, uint32 output, uint32 count, uint32 mode, uint32 origin, uint32 transition_blend)
{
    uint32 end = output + count * 8, index, dot, negative, magnitude, width;
    uint32 angle, fraction, divisor, first_weight, second_weight, value;
    sint32 left[4], right[4], cosine;
    while (output != end)
    {
        dot = 0;
        left[0] = r_s16(first); right[0] = r_s16(second);
        if (mode == 1) {
            if (transition_blend) {
                right[1] = r_s16(second + 2); left[1] = r_s16(first + 2);
            } else {
                left[1] = r_s16(first + 2); right[1] = r_s16(second + 2);
            }
            left[2] = r_s16(first + 4); right[2] = r_s16(second + 4);
            right[3] = r_s16(second + 6); left[3] = r_s16(first + 6);
        } else {
            for (index = 1; index < 4; index++) {
                left[index] = r_s16(first + index * 2);
                right[index] = r_s16(second + index * 2);
            }
        }
        for (index = 0; index < 4; index++) dot += (uint32)left[index] * (uint32)right[index];
        cosine = (sint32)(dot + 0x800) >> 12;
        negative = (uint32)cosine >> 31;
        width = r_u32(0x8009B4F0);
        if (cosine >= (sint32)(0x1000 - width) && cosine <= (sint32)(width + 0x1000))
        {
            for (index = 0; index < 4; index++)
                w_u16(output + index * 2, mode == 1 ? left[index] : right[index]);
        }
        else
        {
            magnitude = negative ? 0 - (uint32)cosine : (uint32)cosine;
            if ((sint32)(0x1000 - magnitude) < r_s32(0x8009B4EC))
            {
                for (index = 0; index < 4; index++)
                {
                    if (mode == 1)
                        value = (uint32)(left[index] + (((negative ? -left[index] - right[index] : right[index] - left[index]) + 2) >> 2));
                    else if (mode == 2)
                        value = (uint32)((left[index] + (negative ? -right[index] : right[index]) + 1) >> 1);
                    else if (negative)
                        value = (uint32)(((left[index] + right[index] + 2) >> 2) - right[index]);
                    else value = (uint32)(right[index] + ((left[index] - right[index] + 2) >> 2));
                    w_u16(output + index * 2, value);
                }
            }
            else
            {
                value = (uint32)((sint32)(0x1000800 - magnitude * magnitude) >> 12);
                divisor = SquareRoot12PSX(value, 0x8003440C);
                angle = ratan2((sint32)divisor, (sint32)magnitude);
                fraction = mode == 2 ? (uint32)((sint32)(angle + 1) >> 1) : (uint32)((sint32)(angle + 2) >> 2);
                value = (uint32)rsin((sint32)(angle - fraction)) << 17;
                first_weight = frame_divide(value, divisor, origin);
                value = (uint32)rsin((sint32)fraction) << 17;
                second_weight = frame_divide(value, divisor, origin);
                if (negative) second_weight = 0 - second_weight;
                if (mode == 3)
                {
                    value = first_weight;
                    first_weight = second_weight;
                    second_weight = value;
                }
                for (index = 0; index < 4; index++)
                {
                    value = first_weight * (uint32)left[index] + second_weight * (uint32)right[index] + 0x10000;
                    w_u16(output + index * 2, (sint32)value >> 17);
                }
            }
        }
        first += 8;
        second += 8;
        output += 8;
    }
}

uint32 level2p_sub_800838F4(uint32 model, uint32 animation, uint32 frame, uint32 output)
{
    uint32 data, record, packed, count, first, last, distance, mode, frames, second, last_record;
    FUNCTION_MARKER(0x800838F4, "LEVEL2P.BIN");
    data = r_u32(r_u32(model + 0x78) + animation * 4);
    record = r_u32(data + 4) + frame * 20;
    packed = r_u8(record + 14);
    count = r_u8(record + 15);
    last = frame + (packed >> 4);
    first = frame - (packed & 15);
    if (r_u32(record + 16)) mode = 0;
    else
    {
        distance = last - first;
        if ((sint32)distance < 0 ? last == first - 2 : distance == 2) mode = 2;
        else
        {
            mode = frame - first;
            if ((sint32)mode < 0) mode = first - frame;
        }
    }
    if (!mode) level2p_sub_80083794(r_u32(record + 16), output, count);
    else
    {
        frames = r_u32(data + 4);
        last_record = frames + last * 20;
        second = level2p_sub_80083794(r_u32(frames + first * 20 + 16), 0x1F800000, count);
        level2p_sub_80083794(r_u32(last_record + 16), second, count);
        if (mode == 1 || mode == 2 || mode == 3) frame_blend(0x1F800000, second, output, count, mode, 0x800838F4, 0);
    }
    return output;
}

void level2p_sub_800684E4(uint32 owner, uint32 draw, uint32 mode)
{
    uint32 model, ordering_table, buffer_index, result, flags, count;
    FUNCTION_MARKER(0x800684E4, "LEVEL2P.BIN");
    if (owner == r_u32(0x8009942C)) level2p_sub_8008B860(owner);
    else sub_8008BA7C(owner);
    if (owner == r_u32(0x8009942C)) model = r_u32(owner + 0x100);
    else if (r_u32(owner + 0xC) & 1) model = r_u32(owner + 0x388) + 0xA4;
    else model = r_u32(owner + 0x100);
    ordering_table = r_u32(draw + 0x2218);
    buffer_index = r_u32(draw + 0x221C);
    result = sub_8007FB10(model, ordering_table, buffer_index, mode);
    flags = r_u32(owner + 0xC);
    w_u32(owner + 0x29C, result);
    if (flags & 0x8000) {
        if (result) {
            count = r_u32(owner + 0x294);
            w_u32(owner + 0x298, 1);
            w_u32(owner + 0x290, count);
        } else if (r_u32(owner + 0x298)) sub_80065630(owner);
    }
}

sint32 level2p_sub_8003F140(uint32 position, uint32 surface_output, uint32 mode, uint32 normal_output, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003F140, "LEVEL2P.BIN");
    return surface_floor_image_refs_native(1, xport_guest_ref(position), xport_guest_ref(surface_output), mode, xport_guest_ref(normal_output), flag1, flag2);
}

void sub_8008BA7C(uint32 owner)
{
    MATRIX matrix, *scene;
    VECTOR input, translated;
    uint32 ty, tz;
    FUNCTION_MARKER(0x8008BA7C, "LEVEL2P.BIN");
    memcpy(&matrix, psx_addr(owner + 0x340, sizeof(matrix)), sizeof(matrix));
    scene = (MATRIX *)psx_addr(0x80098B50, sizeof(MATRIX));
    input.vx = matrix.t[0];
    input.vy = matrix.t[1];
    input.vz = matrix.t[2];
    input.pad = 0;
    ApplyMatrixLV(scene, &input, &translated);
    MulMatrix2(scene, &matrix);
    matrix.t[0] = (sint32)((uint32)translated.vx + r_u32(0x80098B50 + 0x14));
    ty = r_u32(0x80098B50 + 0x18);
    tz = r_u32(0x80098B50 + 0x1C);
    matrix.t[1] = (sint32)((uint32)translated.vy + ty);
    matrix.t[2] = (sint32)((uint32)translated.vz + tz);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
}


void level2p_sub_80084610(uint32 owner, uint32 model)
{
    sint32 frame, animation, previous_frame, transition, override_frame, mode, base;
    sint16 target[3];
    uint32 count, pose, record, packed, first, output, index, value, current;
    FUNCTION_MARKER(0x80084610, "LEVEL2P.BIN");

    frame = r_s16(model + 0x5E);
    animation = r_s16(model + 0x5C);
    previous_frame = r_s16(model + 0x60);
    transition = r_s16(model + 0x3E);
    if (animation < 0)
    {
        w_u16(model + 0x62, 0xFFFF);
        w_u16(model + 0x64, 0xFFFF);
        return;
    }
    if (!transition && animation == r_s16(model + 0x62) && frame == r_s16(model + 0x64)) return;
    if (transition > 0)
    {
        if (r_s16(model + 0x62) != -1)
        {
            record = r_u32(r_u32(r_u32(model + 0x78) + (uint32)animation * 4) + 4) + (uint32)frame * 20;
            current = r_u32(model + 0x88);
            count = r_u8(record + 15);
            if (!current)
            {
                pose = level2p_sub_800838F4(model, animation, frame, r_u32(model + 0x90));
                w_u32(model + 0x88, pose);
                return;
            }
            frame = previous_frame;
            override_frame = r_s16(model + 0x40);
            if (override_frame >= 0) frame = override_frame;
            w_u32(model + 0x34, animation);
            w_u32(model + 0x38, frame);
            pose = level2p_sub_800838F4(model, animation, frame, 0x8009B500);
            record = r_u32(r_u32(r_u32(model + 0x78) + (uint32)animation * 4) + 4) + (uint32)frame * 20;
            packed = r_u32(record + 4);
            target[0] = (sint16)((sint32)(packed << 22) >> 22);
            record = r_u32(r_u32(r_u32(model + 0x78) + (uint32)animation * 4) + 4) + (uint32)frame * 20;
            packed = r_u32(record + 4);
            target[1] = (sint16)((sint32)(packed << 11) >> 21);
            record = r_u32(r_u32(r_u32(model + 0x78) + (uint32)animation * 4) + 4) + (uint32)frame * 20;
            packed = r_u32(record + 4);
            target[2] = (sint16)((sint32)(packed << 1) >> 22);
            mode = 4 - transition;
            if (mode == 1 || mode == 2 || mode == 3)
            {
                first = r_u32(model + 0x8C);
                output = r_u32(model + 0x90);
                frame_blend(first, pose, output, count, mode, 0x80084610, 1);
                w_u32(model + 0x88, r_u32(model + 0x90));
                for (index = 0; index < 3; index++)
                {
                    base = r_s16(model + 0xA0 + index * 2);
                    if (mode == 3) value = (uint32)(target[index] - ((target[index] - base) >> 2));
                    else
                    {
                        value = r_u16(model + 0xA0 + index * 2);
                        value += (uint32)((target[index] - base) >> (mode == 2 ? 1 : 2));
                    }
                    w_u16(model + 0x98 + index * 2, value);
                }
            }
            else if (!mode)
            {
                pose = r_u32(model + 0x8C);
                value = r_u16(model + 0xA0);
                w_u32(model + 0x88, pose);
                w_u16(model + 0x98, value);
                w_u16(model + 0x9A, r_u16(model + 0xA2));
                w_u16(model + 0x9C, r_u16(model + 0xA4));
            }
            goto save_frame;
        }
        w_u16(model + 0x3E, 0);
    }
    pose = level2p_sub_800838F4(model, animation, frame, r_u32(model + 0x90));
    w_u32(model + 0x88, pose);
save_frame:
    w_u16(model + 0x62, animation);
    w_u16(model + 0x64, frame);
}


void level2p_sub_8003EF14(void)
{
    sint32 count;
    uint32 index = 0, active, destination;
    FUNCTION_MARKER(0x8003EF14, "LEVEL2P.BIN");
    count = r_s32(0x80094C64);
    w_u32(0x800AAC3C, 0);
    if (count <= 0) return;
    active = r_u32(0x800A94C8);
    while ((sint32)index < count)
    {
        if (index != active)
        {
            destination = r_u32(0x800AAC3C);
            w_u32(0x800AAC48 + destination * 4, 0x8008D0B8 + index * 40);
            w_u32(0x800AAC3C, destination + 1);
        }
        index++;
    }
}

uint32 level2p_sub_8003EF88(sint32 x, sint32 z, uint32 index)
{
    uint32 bounds;
    sint32 minimum, maximum;
    FUNCTION_MARKER(0x8003EF88, "LEVEL2P.BIN");
    bounds = r_u32(0x800AAC48 + index * 4);
    minimum = r_s16(bounds); maximum = r_s16(bounds + 4);
    if (x < minimum || maximum < x) return 0;
    minimum = r_s16(bounds + 2); maximum = r_s16(bounds + 6);
    if (z < minimum || maximum < z) return 0;
    return bounds;
}

sint32 level2p_sub_8003EC18(uint32 position, uint32 surface, uint32 mode, uint32 info, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003EC18, "LEVEL2P.BIN");
    return surface_normal_native(1, xport_guest_ref(position), xport_guest_ref(surface), mode, xport_guest_ref(info), flag1, flag2);
}


sint32 level2p_sub_8003DEE0(uint32 position, uint32 surface, uint32 index_output, uint32 flags)
{
    FUNCTION_MARKER(0x8003DEE0, "LEVEL2P.BIN");
    return surface_height_copy_native(position, xport_guest_ref(surface), index_output, flags, 0x800AAC38);
}

sint32 level2p_sub_8003DDCC(uint32 position, uint32 surface, uint32 index_output, uint32 flags)
{
    FUNCTION_MARKER(0x8003DDCC, "LEVEL2P.BIN");
    return surface_tree_height_group_native(xport_guest_ref(position), xport_guest_ref(surface), index_output, flags, 0x800AAC38);
}


sint32 level2p_sub_8003DC48(uint32 position, uint32 faces, uint32 indices, sint16 count, uint32 index_output, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003DC48, "LEVEL2P.BIN");
    return surface_faces_height_group_native(xport_guest_ref(position), faces, indices, count, index_output, flag1, flag2, 0x800AAC38);
}

uint32 level2p_sub_8003D9A8(uint32 position, uint32 face)
{
    FUNCTION_MARKER(0x8003D9A8, "LEVEL2P.BIN");
    return face_contains_group_native(xport_guest_ref(position), face, 0x800AAC38);
}

sint32 level2p_sub_8003DB74(uint32 face, uint32 position)
{
    FUNCTION_MARKER(0x8003DB74, "LEVEL2P.BIN");
    return face_height_group_native(face, xport_guest_ref(position), 0x800AAC38);
}

uint32 sub_8007FB10(uint32 model, uint32 draw1, uint32 draw2, uint32 mode)
{
    uint32 handle, related, linked, compressed = 0, temporary = 0, ordering, result = 0;
    uint32 submitted, data, level, offset, step, shift, bucket, previous;
    sint32 nearest = 65535, base, maximum, value, bound_y, bound_z, pass_depth;
    uint32 flags;
    uint16 word_x, word_y, word_z, selected_size;
    FUNCTION_MARKER(0x8007FB10, "LEVEL2P.BIN");
    if (r_u32(model + 0x74))
    {
        if (r_u32(model + 4) & 0x80) return sub_800802E8(model, draw1, draw2);
        return sub_8007FF88(model, draw1, draw2, mode);
    }
    handle = r_u32(model + 0x54);
    related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
    if (related)
    {
        linked = r_u32(model + 0x58);
        if (!linked)
        {
            handle = r_u32(model + 0x54);
            related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
            linked = r_u32(related + 0x100);
        }
        compressed = r_u32(linked + 0x74) != 0;
        flags = r_u32(linked + 4);
        ordering = r_u32(linked + draw2 * 4 + 0x4C);
        if (!(flags & 0x20))
        {
            ClearOTagR((uint32 *)psx_addr(ordering, 0x800), 512);
            w_u32(linked + 4, r_u32(linked + 4) | 0x20);
        }
    }
    else
    {
        ordering = r_u32(model + draw2 * 4 + 0x4C);
        if (!ordering)
        {
            temporary = 1;
            ordering = draw1;
        }
        else if (!(r_u32(model + 4) & 0x20))
        {
            ClearOTagR((uint32 *)psx_addr(ordering, 0x800), 512);
            w_u32(model + 4, r_u32(model + 4) | 0x20);
        }
    }
    if (r_u32(model + 0x28))
    {
        submitted = compressed ? sub_8007F31C(model, ordering, draw2, 1, &pass_depth)
            : sub_8007DE4C(model, ordering, draw2, 1, &pass_depth, temporary);
        result = submitted != 0;
        if (pass_depth < nearest) nearest = pass_depth;
    }
    if (r_u32(model + 0x20))
    {
        submitted = compressed ? sub_8007F31C(model, ordering, draw2, 0, &pass_depth)
            : sub_8007DE4C(model, ordering, draw2, 0, &pass_depth, temporary);
        result = submitted != 0 || result != 0;
        if (pass_depth < nearest) nearest = pass_depth;
    }
    if (temporary || !result) return result;
    handle = r_u32(model + 0x54);
    related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
    if (related) return result;
    base = (sint32)((uint32)nearest - mode) >> 4;
    if (base < 0) base = 0;
    else if (base > 511) base = 511;
    data = r_u32(model + 8);
    bound_y = r_s16(data + 0x3E);
    bound_z = r_s16(data + 0x40);
    word_z = r_u16(data + 0x40);
    word_x = r_u16(data + 0x3C);
    word_y = r_u16(data + 0x3E);
    selected_size = bound_y < bound_z ? word_z : word_y;
    if ((sint16)word_x >= (sint16)selected_size) selected_size = word_x;
    maximum = (sint16)selected_size;
    value = maximum - 4;
    if (value < 0) value = 0;
    level = (uint32)value;
    shift = (3 - level) & 31;
    step = (uint32)(8 >> (level & 31));
    offset = 0;
    /* the original repeats the loop when metadata yields a zero stride */
    while ((sint32)offset < 512)
    {
        if (model == r_u32(r_u32(0x8009943C) + 0x100)) bucket = 1;
        else
        {
            value = (sint32)((uint32)base + (uint32)((sint32)offset >> shift));
            bucket = value < 511 ? (uint32)value : 511;
        }
        previous = offset ? offset - 1 : 0;
        offset += step;
        sub_800145DC(draw1 + bucket * 4, ordering + offset * 4 - 4, ordering + previous * 4);
    }
    return result;
}


static void model_merge_buckets(uint32 draw, uint32 ordering, sint32 base, sint32 step)
{
    uint32 offset = 0, previous, next, last, bucket;
    if (base < 2) base = 2;
    /* TODO: Original depth range can produce zero step; no invented clamp */
    while ((sint32)offset < 512)
    {
        bucket = base < 511 ? (uint32)base : 511;
        previous = offset ? offset - 1 : 0;
        next = offset + (uint32)step;
        last = (sint32)(next - 1) < 511 ? ordering + next * 4 - 4 : ordering + 0x7FC;
        sub_800145DC(draw + bucket * 4, last, ordering + previous * 4);
        base = (sint32)(bucket + 1);
        offset = next;
    }
}

uint32 sub_800802E8(uint32 model, uint32 draw, uint32 index)
{
    uint32 ordering, flags, word, result, minimum_bits, offset, bucket, previous, next, last;
    sint32 refresh_flags, maximum, minimum, range, step, base;
    FUNCTION_MARKER(0x800802E8, "LEVEL2P.BIN");
    refresh_flags = r_s16(model + 0xAA);
    ordering = r_u32(model + index * 4 + 0x4C);
    if (refresh_flags & 0x8000) {
        flags = r_u32(model + 4);
        if (!(flags & 0x20)) {
            ClearOTagR((uint32 *)psx_addr(ordering, 2048), 512);
            flags = r_u32(model + 4);
            w_u32(model + 4, flags | 0x20);
        }
        word = r_u16(model + 0xAA);
        w_u16(model + 0xAA, word & 0x7FFF);
        result = sub_8007E414(model, ordering, index, 0) != 0;
        word = r_u32(0x1F8003FC);
        w_u32(0x8009ABF4, word);
        return result;
    }
    maximum = r_s16(0x8009ABF4 + 2);
    minimum = r_s16(0x8009ABF4);
    minimum_bits = r_u16(0x8009ABF4);
    range = (maximum - minimum) >> 4;
    step = range < 2 ? 511 : 511 / range;
    base = (sint16)minimum_bits >> 4;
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
        sub_800145DC(draw + bucket * 4, last, ordering + previous * 4);
        base = bucket + 1;
        offset += (uint32)step;
    }
    return 0;
}

uint32 sub_8007FF88(uint32 model, uint32 draw, uint32 index, uint32 mode)
{
    uint32 handle, owner, linked, ordering, flags, temporary = 0, result;
    uint32 maximum_bits, minimum_bits, special, offset, bucket, previous, next, last;
    sint32 minimum, range, step, base;
    FUNCTION_MARKER(0x8007FF88, "LEVEL2P.BIN");
    handle = r_u32(model + 0x54);
    owner = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
    if (owner) {
        linked = r_u32(model + 0x58);
        if (!linked) {
            handle = r_u32(model + 0x54);
            owner = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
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
        result = sub_8007E414(model, ordering, index, temporary) != 0;
    else
        result = sub_8007EB04(model, ordering, index, temporary) != 0;
    if (temporary || !result) return result;
    handle = r_u32(model + 0x54);
    owner = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
    if (owner) return result;
    maximum_bits = r_u16(0x1F8003FE);
    minimum = r_s16(0x1F8003FC);
    minimum_bits = r_u16(0x1F8003FC);
    range = ((sint16)maximum_bits - minimum) >> 4;
    step = range < 2 ? 511 : 511 / range;
    special = r_u32(0x8009942C);
    special = r_u32(special + 0x100);
    base = (sint16)minimum_bits >> 4;
    if (model == special) {
        sub_800145DC(draw + 4, ordering + 0x7FC, ordering);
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
        sub_800145DC(draw + bucket * 4, last, ordering + previous * 4);
        base = bucket + 1;
        offset += (uint32)step;
    }
    return result;
}


uint32 sub_8005365C(uint32 kind, uint32 *limit_output)
{
    FUNCTION_MARKER(0x8005365C, "LEVEL2P.BIN");
    *limit_output = r_u32(0x80094C3C);
    return r_u32(0x80094C38);
}

void sub_8005367C(uint32 cursor)
{
    FUNCTION_MARKER(0x8005367C, "LEVEL2P.BIN");
    w_u32(0x80094C38, cursor);
}

static void model_project_store(uint32 vertex)
{
    if ((xport_gte_read_flag() & 0x80020000) == 0x80000000) w_u16(vertex + 4, 0xFFFF);
    else
    {
        w_u32(vertex, xport_gte_read_data(14));
        w_u32(vertex + 4, xport_gte_read_data(19));
    }
}

static void model_depth_extrema(uint32 vertex, uint32 *minimum, uint32 *maximum)
{
    sint32 value = r_s16(vertex + 4);
    uint32 raw = r_u16(vertex + 4);
    if (value != -1)
    {
        if (value < (sint16)*minimum) *minimum = raw;
        if ((sint16)*maximum < value) *maximum = raw;
    }
}

uint32 sub_8007E414(uint32 model, uint32 ordering, uint32 index, uint32 temporary)
{
    uint32 format, polygons, source, vertex_data, limit, packet, table, count, code, kind;
    uint32 stack, saved, control, even, odd, group, first_base, second_base, third_base, offset1, offset2, offset3, value, scene;
    uint32 previous, vertex, iteration, minimum = 32767, maximum = 0xFFFF8000, shift, bucket_min = 1;
    uint32 handle, related, records, first, second, third, bucket, color1, color2, color3, emitted = 0, tag;
    sint32 depth;
    FUNCTION_MARKER(0x8007E414, "LEVEL2P.BIN");
    if (!r_u32(model + 0x88)) return 0;
    kind = r_u32(0x80098B88);
    source = r_u32(model + 0x74);
    format = r_u32(model + 0x84);
    polygons = r_u32(model + 0x7C);
    source = r_u32(source + 4);
    source = r_u32(source + 4);
    vertex_data = r_u32(model + 0x80);
    packet = sub_8005365C(kind, &limit);
    count = r_u32(polygons + 4);
    limit -= 40;
    table = packet + count * 40;
    if (table > limit) return 0;
    code = r_u32(model + 0x68) ? 0x36 : 0x34;
    if (table + r_u32(vertex_data + 4) * 16 > limit) return 0;
    stack = r_u32(0x80099100);
    saved = 0x80099104 + stack;
    for (control = 0; control < 8; control += 2) {
        even = xport_gte_read_control(control);
        odd = xport_gte_read_control(control + 1);
        w_u32(saved + control * 4, even);
        w_u32(saved + (control + 1) * 4, odd);
    }
    w_u32(0x80099100, stack + 32);
    sub_800836C0(model, format, source, table);
    stack = r_u32(0x80099100) - 32;
    saved = 0x80099104 + stack;
    odd = r_u32(saved + 4);
    w_u32(0x80099100, stack);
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
    model_project_store(previous);
    vertex = previous + 8;
    xport_gte_write_data(0, r_u32(vertex));
    xport_gte_write_data(1, r_u32(vertex + 4));
    xport_gte_execute(0x180001);
    iteration = 1;
    while ((sint32)iteration < (sint32)(r_u32(0x1F8003FC) - 1))
    {
        model_depth_extrema(previous, &minimum, &maximum);
        model_project_store(vertex);
        previous = vertex;
        vertex += 8;
        xport_gte_write_data(0, r_u32(vertex));
        xport_gte_write_data(1, r_u32(vertex + 4));
        xport_gte_execute(0x180001);
        iteration++;
    }
    model_depth_extrema(previous, &minimum, &maximum);
    model_project_store(vertex);
    model_depth_extrema(vertex, &minimum, &maximum);
    shift = 4;
    if (!temporary)
    {
        bucket_min = 2;
        shift = (uint32)(((sint32)(sint16)maximum - (sint32)(sint16)minimum) >> 9);
    }
    handle = r_u32(model + 0x54);
    records = r_u32(polygons);
    related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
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
        scene = r_u32(0x80098FB0);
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
    sub_8005367C(packet);
    return (sint32)emitted > 0;
}


void sub_800836C0(uint32 model, uint32 format, uint32 source, uint32 output)
{
    MATRIX matrix;
    uint32 vertex_data, x, y, z, count, kind;
    FUNCTION_MARKER(0x800836C0, "LEVEL2P.BIN");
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
    w_u32(0x8009B4FC, 0x800AA490);
    count = r_u32(vertex_data + 4);
    matrix.t[1] = y;
    w_u32(0x1F8003FC, 0);
    matrix.t[0] = x;
    matrix.t[2] = z;
    w_u32(0x8009B4F4, kind);
    w_u32(0x8009B4F8, count);
    sub_80014128(format, &matrix, output, model);
}


uint32 sub_8007EB04(uint32 model, uint32 ordering, uint32 index, uint32 temporary)
{
    uint32 format, polygons, source, vertex_data, limit, packet, table, count, code, kind;
    uint32 stack, saved, control, even, odd, group, first_base, second_base, third_base, offset1, offset2, offset3, value, scene;
    uint32 previous, vertex, iteration, minimum = 32767, maximum = 0xFFFF8000, shift, bucket_min = 1;
    uint32 handle, related, records, first, second, third, bucket, color1, color2, color3, emitted = 0, tag;
    uint32 factor, products[9];
    sint32 depth;
    FUNCTION_MARKER(0x8007EB04, "LEVEL2P.BIN");
    if (!r_u32(model + 0x88)) return 0;
    kind = r_u32(0x80098B88);
    source = r_u32(model + 0x74);
    format = r_u32(model + 0x84);
    polygons = r_u32(model + 0x7C);
    source = r_u32(source + 4);
    vertex_data = r_u32(model + 0x80);
    source = r_u32(source + 4);
    packet = sub_8005365C(kind, &limit);
    count = r_u32(polygons + 4);
    limit -= 40;
    table = packet + count * 40;
    if (table > limit) return 0;
    code = r_u32(model + 0x68) ? 0x36 : 0x34;
    if (table + r_u32(vertex_data + 4) * 16 > limit) return 0;
    stack = r_u32(0x80099100);
    saved = 0x80099104 + stack;
    for (control = 0; control < 6; control += 2) {
        even = xport_gte_read_control(control);
        odd = xport_gte_read_control(control + 1);
        w_u32(saved + control * 4, even);
        w_u32(saved + (control + 1) * 4, odd);
    }
    even = xport_gte_read_control(6);
    odd = xport_gte_read_control(7);
    w_u32(saved + 28, odd);
    w_u32(0x80099100, stack + 32);
    w_u32(saved + 24, even);
    sub_800836C0(model, format, source, table);
    stack = r_u32(0x80099100) - 32;
    saved = 0x80099104 + stack;
    odd = r_u32(saved + 4);
    w_u32(0x80099100, stack);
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
    model_project_store(previous);
    vertex = previous + 8;
    xport_gte_write_data(0, r_u32(vertex));
    xport_gte_write_data(1, r_u32(vertex + 4));
    xport_gte_execute(0x180001);
    iteration = 1;
    while ((sint32)iteration < (sint32)(r_u32(0x1F8003FC) - 1))
    {
        model_depth_extrema(previous, &minimum, &maximum);
        model_project_store(vertex);
        previous = vertex;
        vertex += 8;
        xport_gte_write_data(0, r_u32(vertex));
        xport_gte_write_data(1, r_u32(vertex + 4));
        xport_gte_execute(0x180001);
        iteration++;
    }
    model_depth_extrema(previous, &minimum, &maximum);
    model_project_store(vertex);
    model_depth_extrema(vertex, &minimum, &maximum);
    shift = 4;
    if (!temporary)
    {
        bucket_min = 2;
        shift = (uint32)(((sint32)(sint16)maximum - (sint32)(sint16)minimum) >> 9);
    }
    handle = r_u32(model + 0x54);
    records = r_u32(polygons);
    related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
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
        scene = r_u32(0x80098FB0);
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
    sub_8005367C(packet);
    return (sint32)emitted > 0;
}
