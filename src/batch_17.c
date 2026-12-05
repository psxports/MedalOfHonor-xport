#include "batch.h"
#include "psx.h"

void sub_8004701C(uint32 owner)
{
    uint32 data, flags, model, material, kind, geometry, descriptor, mesh, count, packet, limit;
    FUNCTION_MARKER(0x8004701C, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    flags = r_u32(data + 0x9C);
    model = r_u32(owner + 0x100);
    if (!(flags & 0x800) || !model) return;
    if (!r_u32(model + 8)) return;
    if (!r_u32(model + 0x74)) sub_8008BCCC();
    else sub_8008561C(owner);
    material = r_u32(model + 0x74);
    kind = r_u32(0x80098B88);
    geometry = r_u32(model + 0x84);
    descriptor = r_u32(material + 4);
    mesh = r_u32(model + 0x80);
    material = r_u32(descriptor + 4);
    packet = sub_8005365C(kind, &limit);
    count = r_u32(mesh + 4);
    if (packet + (count << 4) <= limit)
        sub_800836C0(model, geometry, material, packet);
}

void sub_80046EB4(uint32 owner)
{
    uint32 model, index, pointer, output, position[2], table, quaternion[2];
    uint32 a, b, c, d, doubled_a, doubled_b, doubled_d, square_c, square_d;
    uint32 high_word, low_word, alignment;
    uint32 first[3], second[3], third[2], matrix[8], transformed[3], component, vector_xy, vector_z;
    FUNCTION_MARKER(0x80046EB4, "LEVEL.BIN");
    model = r_u32(owner + 0x100);
    index = (uint32)(sint32)r_s16(r_u32(model + 8) + 0xD4) << 3;
    pointer = r_u32(model + 0x94);
    output = r_u32(owner + 0x388);
    pointer += index;
    alignment = pointer & 3;
    high_word = r_u32((pointer + 3) & ~3u);
    low_word = r_u32(pointer & ~3u);
    position[0] = alignment ? (low_word >> (alignment * 8)) | (high_word << ((4 - alignment) * 8)) : low_word;
    high_word = r_u32((pointer + 7) & ~3u);
    low_word = r_u32((pointer + 4) & ~3u);
    position[1] = alignment ? (low_word >> (alignment * 8)) | (high_word << ((4 - alignment) * 8)) : low_word;
    w_u32(output + 0x54, position[0] << 16);
    w_u32(output + 0x58, position[0] & 0xFFFF0000);
    w_u32(output + 0x5C, position[1] << 16);
    table = r_u32(model + 0x88);
    if (!table)
    {
        table = r_u32(model + 0x8C);
        if (!table) table = r_u32(model + 0x90);
    }
    quaternion[0] = r_u32(table + index); quaternion[1] = r_u32(table + index + 4);
    a = (uint32)(sint32)(sint16)quaternion[0];
    b = (uint32)((sint32)quaternion[0] >> 16);
    c = (uint32)(sint32)(sint16)quaternion[1];
    d = (uint32)((sint32)quaternion[1] >> 16);
    xport_gte_write_control(0, (d << 16) | (a & 0xFFFF));
    component = (b << 16) | (c & 0xFFFF);
    xport_gte_write_control(1, component);
    xport_gte_write_control(3, component);
    xport_gte_write_control(2, ((0 - c) & 0xFFFF) | (d << 16));
    xport_gte_write_control(4, 0 - a);
    doubled_a = a << 1; doubled_b = b << 1; doubled_d = d << 1;
    xport_gte_write_data(0, (d << 17) | (doubled_a & 0xFFFF));
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x486012);
    square_d = d * d;
    first[0] = xport_gte_read_data(25);
    first[1] = xport_gte_read_data(26);
    first[2] = xport_gte_read_data(27);
    xport_gte_write_data(0, doubled_b & 0xFFFF);
    xport_gte_write_data(1, doubled_d);
    first[0] -= 0x1000;
    xport_gte_execute(0x486012);
    second[0] = xport_gte_read_data(25);
    second[1] = xport_gte_read_data(26);
    second[2] = xport_gte_read_data(27);
    square_c = c * c;
    xport_gte_write_data(0, (0 - doubled_b) << 16);
    xport_gte_write_data(1, doubled_a);
    second[1] -= 0x1000;
    square_d = (uint32)((sint32)square_d >> 12);
    xport_gte_execute(0x486012);
    square_c = (uint32)((sint32)square_c >> 12);
    third[0] = xport_gte_read_data(25);
    third[1] = xport_gte_read_data(26);
    matrix[0] = (first[0] & 0xFFFF) | (second[0] << 16);
    matrix[1] = (third[0] & 0xFFFF) | (first[1] << 16);
    matrix[2] = (second[1] & 0xFFFF) | (third[1] << 16);
    matrix[3] = (first[2] & 0xFFFF) | (second[2] << 16);
    /* rt33 discards the original unspecified upper half */
    matrix[4] = (uint32)(sint32)(sint16)(((square_c + square_d) << 1) - 0x1000);
    matrix[5] = (uint32)(sint32)(sint16)position[0];
    matrix[6] = (uint32)((sint32)position[0] >> 16);
    matrix[7] = (uint32)(sint32)(sint16)position[1];
    for (component = 0; component < 8; ++component) xport_gte_write_control(component, matrix[component]);
    pointer = r_u32(model + 8) + 0xD8;
    vector_xy = r_u32(pointer); xport_gte_write_data(0, vector_xy);
    vector_z = r_u32(pointer + 4); xport_gte_write_data(1, vector_z);
    xport_gte_execute(0x480012);
    transformed[0] = xport_gte_read_data(25);
    transformed[1] = xport_gte_read_data(26);
    transformed[2] = xport_gte_read_data(27);
    w_u32(output + 0x24, transformed[0] << 16);
    w_u32(output + 0x28, transformed[1] << 16);
    w_u32(output + 0x2C, transformed[2] << 16);
    pointer = r_u32(model + 8) + 0xE0;
    vector_xy = r_u32(pointer); xport_gte_write_data(0, vector_xy);
    vector_z = r_u32(pointer + 4); xport_gte_write_data(1, vector_z);
    xport_gte_execute(0x480012);
    transformed[0] = xport_gte_read_data(25);
    transformed[1] = xport_gte_read_data(26);
    transformed[2] = xport_gte_read_data(27);
    w_u32(output + 0x84, transformed[0] << 16);
    w_u32(output + 0x88, transformed[1] << 16);
    w_u32(output + 0x8C, transformed[2] << 16);
}
