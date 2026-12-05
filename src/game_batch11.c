#include <stdlib.h>
#include "game_level2p_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include <string.h>

void level2p_sub_800470FC(uint32 destination, uint32 owner)
{
    uint32 data, output, index, table, pointer, position[2], input[4], quaternion[2];
    uint32 a, b, c, d, doubled_a, doubled_b, doubled_d, square_c, square_d;
    uint32 address, alignment, high_word, low_word, word;
    uint32 first[3], second[3], third[2], matrix[8], transformed[6], component;
    FUNCTION_MARKER(0x800470FC, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    output = r_u32(destination + 0x388);
    index = r_u32(data + 0x634) << 3;
    pointer = r_u32(data + 0x138) + index;
    for (word = 0; word < 2; ++word)
    {
        address = pointer + word * 4;
        alignment = address & 3;
        high_word = r_u32((address + 3) & ~3u);
        low_word = r_u32(address & ~3u);
        position[word] = alignment ? (low_word >> (alignment * 8)) | (high_word << ((4 - alignment) * 8)) : low_word;
    }
    for (word = 0; word < 4; ++word)
    {
        address = data + 0x638 + word * 4;
        alignment = address & 3;
        high_word = r_u32((address + 3) & ~3u);
        low_word = r_u32(address & ~3u);
        input[word] = alignment ? (low_word >> (alignment * 8)) | (high_word << ((4 - alignment) * 8)) : low_word;
    }
    w_u32(output + 0x54, position[0] << 16);
    w_u32(output + 0x58, position[0] & 0xFFFF0000);
    w_u32(output + 0x5C, position[1] << 16);
    table = r_u32(data + 0x12C);
    if (!table)
    {
        table = r_u32(data + 0x130);
        if (!table) table = r_u32(data + 0x134);
    }
    quaternion[0] = r_u32(table + index);
    quaternion[1] = r_u32(table + index + 4);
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
    matrix[5] = (uint32)(sint32)r_s16(r_u32(data + 0x138) + index);
    matrix[6] = (uint32)(sint32)r_s16(r_u32(data + 0x138) + index + 2);
    matrix[7] = (uint32)(sint32)r_s16(r_u32(data + 0x138) + index + 4);
    for (component = 0; component < 8; ++component) xport_gte_write_control(component, matrix[component]);
    xport_gte_write_data(0, input[0]); xport_gte_write_data(1, input[1]);
    xport_gte_execute(0x480012);
    transformed[0] = xport_gte_read_data(25);
    transformed[1] = xport_gte_read_data(26);
    transformed[2] = xport_gte_read_data(27);
    xport_gte_write_data(0, input[2]); xport_gte_write_data(1, input[3]);
    xport_gte_execute(0x480012);
    transformed[3] = xport_gte_read_data(25);
    transformed[4] = xport_gte_read_data(26);
    transformed[5] = xport_gte_read_data(27);
    w_u32(output + 0x24, transformed[0] << 16);
    w_u32(output + 0x28, transformed[1] << 16);
    w_u32(output + 0x2C, transformed[2] << 16);
    w_u32(output + 0x84, transformed[3] << 16);
    w_u32(output + 0x88, transformed[4] << 16);
    w_u32(output + 0x8C, transformed[5] << 16);
}


void level2p_sub_80047678(uint32 owner)
{
    uint32 model, index, pointer, output, position[2], table, quaternion[2];
    uint32 a, b, c, d, doubled_a, doubled_b, doubled_d, square_c, square_d;
    uint32 high_word, low_word, alignment;
    uint32 first[3], second[3], third[2], matrix[8], transformed[3], component, vector_xy, vector_z;
    FUNCTION_MARKER(0x80047678, "LEVEL2P.BIN");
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

void level2p_sub_8008B000(uint32 allocation, uint32 mode)
{
    FUNCTION_MARKER(0x8008B000, "LEVEL2P.BIN");
    if (mode & 1) sub_8001DFB0(allocation);
}

void level2p_sub_8008B250(uint32 allocation, uint32 mode)
{
    uint32 begin, cursor;
    FUNCTION_MARKER(0x8008B250, "LEVEL2P.BIN");
    begin = allocation + 0x44;
    cursor = allocation + 0xEC;
    if (begin && begin != cursor)
    {
        cursor -= 0x1C;
        do
        {
            level2p_sub_8008B000(cursor, 2);
            if (cursor == begin) break;
            cursor -= 0x1C;
        } while (1);
    }
    if (mode & 1) sub_8001DFB0(allocation);
}

void level2p_sub_80047DC8(uint32 owner)
{
    uint32 resource;
    FUNCTION_MARKER(0x80047DC8, "LEVEL2P.BIN");
    resource = r_u32(r_u32(owner + 0x388) + 0xC8);
    if (resource) level2p_sub_8008B250(resource, 3);
    sub_8006543C(owner);
}

void level2p_sub_80047E10(uint32 state)
{
    uint32 first, second;
    FUNCTION_MARKER(0x80047E10, "LEVEL2P.BIN");
    w_u32(state + 0x94, 0xFFFFFF10);
    w_u32(state + 0x98, 0xFFFFFF12);
    w_u32(state + 0x20, 0xC80000); w_u32(state + 0x2C, 0xC80000);
    w_u32(state + 0x38, 0xC80000); w_u32(state + 0x78, 0xC80000);
    w_u32(state + 0x84, 0xC80000);
    first = r_u32(state + 0x98);
    w_u32(state + 0x18, 0); w_u32(state + 0x24, 0);
    w_u32(state + 0x30, 0); w_u32(state + 0x48, 0);
    w_u32(state + 0x50, 0); w_u32(state + 0x54, 0);
    w_u32(state + 0x5C, 0); w_u32(state + 0x60, 0);
    w_u32(state + 0x68, 0); w_u32(state + 0x80, 0);
    w_u32(state + 0x1C, first << 16);
    second = r_u32(state + 0x98);
    w_u32(state + 0x28, first << 16);
    first = r_u32(state + 0x94);
    w_u32(state + 0x34, second << 16);
    second = r_u32(state + 0x94);
    w_u32(state + 0x4C, first << 16);
    w_u32(state + 0x58, second << 16);
    first = r_u32(state + 0x94);
    w_u32(state + 0x64, second << 16);
    w_u32(state + 0x7C, first << 16);
    w_u32(state + 0x88, first << 16);
    w_u32(state + 0x8C, 0);
}


uint32 level2p_sub_8008B1E8(uint32 allocation)
{
    uint32 element, count;
    FUNCTION_MARKER(0x8008B1E8, "LEVEL2P.BIN");
    element = allocation + 0x44;
    w_u32(allocation + 0x3C, 0);
    w_u32(allocation + 0x40, 0);
    for (count = 0; count < 6; ++count)
    {
        level2p_sub_8008AFF4(element);
        element += 0x1C;
    }
    w_u32(allocation + 0xEC, 0);
    return allocation;
}

void level2p_sub_80047EC8(uint32 owner)
{
    uint32 flags, data, x, y, z, settings, resource, value;
    FUNCTION_MARKER(0x80047EC8, "LEVEL2P.BIN");
    w_u32(owner + 0xC, 0x20002);
    w_u32(owner + 0x36C, 0x80047BA0);
    w_u32(owner + 0x384, 0x80047DC8);
    flags = r_u32(owner + 0x10);
    data = r_u32(owner + 0x388);
    w_u32(owner + 8, 2);
    w_u32(owner + 0x14, 0);
    w_u32(owner + 0x374, 0); w_u32(owner + 0x378, 0);
    w_u32(owner + 0x37C, 0); w_u32(owner + 0x284, 0);
    w_u32(owner + 0x10, flags | 0x213);
    x = r_u32(owner + 0x20C); y = r_u32(owner + 0x210); z = r_u32(owner + 0x214);
    w_u32(owner + 0x3C0, x); w_u32(owner + 0x3C4, y); w_u32(owner + 0x3C8, z);
    w_u32(data + 0x9C, 0x400); w_u32(data + 0x14, 0);
    w_u16(data + 0xD8, 3); w_u16(data + 0xDA, 3); w_u16(data + 0xE0, 2);
    level2p_sub_80046E80(owner, 0, 0, 0);
    level2p_sub_80047E10(data);
    w_u32(data + 0x10, 0);
    level2p_sub_80068A04(data + 0xA0, 0);
    settings = r_u32(0x80098FB0);
    w_u16(data + 0xCE, 0);
    value = r_u32(settings + 0x590);
    if ((sint32)value <= 0) value = 0x1194;
    w_u32(data + 0xC4, value);
    w_u32(data + 0x90, 0);
    resource = r_u32(data + 0xC8);
    w_u32(resource + 0x18, 0); w_u32(resource + 0x1C, 0xFFFF0000); w_u32(resource + 0x20, 0);
    resource = r_u32(data + 0xC8);
    w_u32(resource + 0x30, 0x2000000); w_u32(resource + 0x34, 0xC00000); w_u32(resource + 0x38, 0);
    value = r_u32(0x80096974);
    resource = r_u32(data + 0xC8);
    w_u32(resource + 0x3C, value << 16);
    value = r_u32(data + 0xC4);
    resource = r_u32(data + 0xC8);
    w_u32(resource + 0x40, value << 16);
}

uint32 level2p_sub_80048038(void)
{
    uint32 index, descriptor, owner, flags, model, data, allocation;
    sint32 animation;
    FUNCTION_MARKER(0x80048038, "LEVEL2P.BIN");
    index = level2p_sub_80065BF8(0xCBE42983);
    if ((sint32)index > 0)
    {
        descriptor = level2p_sub_80065BB8(index);
        owner = level2p_sub_80066934(1, 0x120, 0xCBE42983, 0x157, 0, 5, 0, descriptor);
        if (!owner) return 0;
        flags = r_u32(owner + 0x10);
        model = r_u32(owner + 0x100);
        w_u32(owner + 0x10, flags | 0x200);
        if (!model || !r_u32(model + 8)) w_u32(owner + 0x370, 0);
        else
        {
            sub_8006591C(owner);
            animation = r_s16(r_u32(r_u32(owner + 0x100) + 8) + 0x94);
            if (animation >= 0)
            {
                level2p_sub_8003F764(owner, animation, 1, 0);
                level2p_sub_8003FC00(owner);
            }
            w_u32(owner + 0x370, 0x8004701C);
        }
    }
    else
    {
        owner = level2p_sub_80066934(0, 0x120, 0xFFFFFFFF, 0, 0, 0, 0, 0);
        if (!owner) return 0;
        flags = r_u32(owner + 0x10);
        w_u32(owner + 0x370, 0);
        w_u32(owner + 0x10, flags | 0x200);
    }
    data = r_u32(owner + 0x388);
    allocation = sub_80016718(0xF0);
    allocation = level2p_sub_8008B1E8(allocation);
    w_u32(data + 0xC8, allocation);
    level2p_sub_80047EC8(owner);
    level2p_sub_8004DFBC(owner);
    return owner;
}


static void camera_load_matrix(uint32 address)
{
    uint32 first, second, third;
    first = r_u32(address); second = r_u32(address + 4);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    first = r_u32(address + 8); second = r_u32(address + 12); third = r_u32(address + 16);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
    first = r_u32(address + 20); second = r_u32(address + 24);
    xport_gte_write_control(5, first);
    third = r_u32(address + 28);
    xport_gte_write_control(6, second); xport_gte_write_control(7, third);
}

static void camera_push_matrix(const uint32 *matrix)
{
    uint32 stack, save, index, first, second;
    stack = r_u32(0x80099100);
    save = 0x80099104 + stack;
    for (index = 0; index < 8; index += 2)
    {
        first = xport_gte_read_control(index); second = xport_gte_read_control(index + 1);
        w_u32(save + index * 4, first); w_u32(save + (index + 1) * 4, second);
    }
    w_u32(0x80099100, stack + 32);
    for (index = 0; index < 8; ++index) xport_gte_write_control(index, matrix[index]);
}

static void camera_pop_matrix(void)
{
    uint32 stack, save, index, first, second;
    stack = r_u32(0x80099100) - 32;
    save = 0x80099104 + stack;
    second = r_u32(save + 4);
    w_u32(0x80099100, stack);
    first = r_u32(save);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    for (index = 2; index < 8; index += 2)
    {
        second = r_u32(save + (index + 1) * 4); first = r_u32(save + index * 4);
        xport_gte_write_control(index, first); xport_gte_write_control(index + 1, second);
    }
}

void level2p_sub_8004819C(uint32 owner, uint32 target)
{
    uint32 data, flags, matrix_address, first, second, third, x, y, z, next_x;
    uint32 shift, current, offset, destination, delta, cached_x, cached_y, cached_z;
    uint32 direction, angle, matrix_words[8];
    MATRIX rotation;
    VECTOR scale, translation, result;
    SVECTOR vector, second_vector;
    sint32 sdk_flags;
    FUNCTION_MARKER(0x8004819C, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    flags = r_u32(data + 0x9C);
    if (flags & 0x1800)
    {
        if (flags & 0x800) matrix_address = owner + 0x340;
        else matrix_address = r_u32(target + 0x388) + 0x154;
        camera_load_matrix(matrix_address);
        x = (uint32)(sint32)r_s16(data + 0x1A);
        y = (uint32)(sint32)r_s16(data + 0x1E);
        z = (uint32)(sint32)r_s16(data + 0x22);
        xport_gte_write_data(0, (x & 0xFFFF) | (y << 16));
        /* input high half is ignored by VZ0 */
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        w_u32(data, first << 16);
        w_u32(data + 4, second << 16);
        next_x = (uint32)(sint32)r_s16(data + 0x7A);
        w_u32(data + 8, third << 16);
        w_u32(data + 0x98, (uint32)(sint32)(sint16)second);
        y = (uint32)(sint32)r_s16(data + 0x7E);
        z = (uint32)(sint32)r_s16(data + 0x82);
        xport_gte_write_data(0, (next_x & 0xFFFF) | (y << 16));
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        w_u32(data + 0x6C, first << 16);
        w_u32(data + 0x70, second << 16);
        w_u32(data + 0x74, third << 16);
        return;
    }
    if (flags & 0x480)
    {
        memset(&translation, 0, sizeof(translation));
        vector.vx = r_s16(data + 0x1A); vector.vy = 0; vector.vz = r_s16(data + 0x22); vector.pad = 0;
        second_vector.vx = r_s16(data + 0x7A); second_vector.vy = 0; second_vector.vz = r_s16(data + 0x82); second_vector.pad = 0;
        first = r_u32(r_u32(target + 0x388) + 0x800);
        w_u32(data + 0xBC, first);
        memset(&rotation, 0, sizeof(rotation));
        rotation.m[0][0] = rotation.m[1][1] = rotation.m[2][2] = 0x1000;
        angle = (uint32)(sint32)r_s16(data + 0xBE);
        RotMatrixY((sint32)angle, &rotation);
        TransMatrix(&rotation, &translation);
        memcpy(matrix_words, &rotation, sizeof(matrix_words));
        camera_push_matrix(matrix_words);
        RotTransSV(&vector, &vector, &sdk_flags);
        RotTransSV(&second_vector, &second_vector, &sdk_flags);
        camera_pop_matrix();
        first = r_u32(target + 0x20C);
        w_u32(data, first + ((uint32)(uint16)vector.vx << 16));
        first = r_u32(target + 0x214);
        w_u32(data + 8, first + ((uint32)(uint16)vector.vz << 16));
        first = r_u32(target + 0x210); second = r_u32(data + 0x1C);
        w_u32(data + 4, first + second);
        first = r_u32(target + 0x20C);
        w_u32(data + 0x6C, first + ((uint32)(uint16)second_vector.vx << 16));
        first = r_u32(target + 0x214) + ((uint32)(uint16)second_vector.vz << 16);
        second = r_u32(data + 0x94);
        w_u32(data + 0x74, first);
        first = r_u32(target + 0x210);
        w_u32(data + 0x70, first + (second << 16));
        return;
    }
    if (flags & 0x10)
    {
        first = r_u32(target + 0x20C); second = r_u32(data + 0x18);
        current = r_u32(data); shift = (uint32)(sint32)r_s16(data + 0xDA) & 31;
        w_u32(data, current + (uint32)((sint32)(first + second - current) >> shift));
        first = r_u32(target + 0x210); second = r_u32(data + 0x1C); current = r_u32(data + 4);
        w_u32(data + 4, current + (uint32)((sint32)(first + second - current) >> shift));
        first = r_u32(target + 0x214); second = r_u32(data + 0x20); current = r_u32(data + 8);
        w_u32(data + 8, current + (uint32)((sint32)(first + second - current) >> shift));
        for (offset = 0; offset < 12; offset += 4)
        {
            first = r_u32(target + 0x20C + offset); second = r_u32(data + 0x78 + offset);
            current = r_u32(data + offset);
            shift = (uint32)(sint32)r_s16(data + 0xDA) & 31;
            destination = r_u32(data + 0x6C + offset);
            w_u32(data + 0x6C + offset, destination + (uint32)((sint32)(first + second - current) >> shift));
        }
        return;
    }
    if (flags & 8)
    {
        first = r_u32(data + 0x24); second = r_u32(data + 0x18);
        shift = (uint32)(sint32)r_s16(data + 0xDA) & 31; cached_y = r_u32(data + 0x1C);
        delta = (uint32)((sint32)(first - second) >> shift);
        current = r_u32(data); first = r_u32(data + 0x28);
        x = current + delta; shift = (uint32)(sint32)r_s16(data + 0xDA) & 31;
        delta = first - cached_y;
        w_u32(data, x);
        current = r_u32(data + 4); cached_x = r_u32(data + 0x18);
        delta = (uint32)((sint32)delta >> shift);
        first = r_u32(data + 0x2C); y = current + delta;
        w_u32(data + 4, y);
        second = r_u32(data + 0x20); shift = (uint32)(sint32)r_s16(data + 0xDA) & 31;
        delta = (uint32)((sint32)(first - second) >> shift);
        current = r_u32(data + 8); first = r_u32(data + 0x84);
        z = current + delta; shift = (uint32)(sint32)r_s16(data + 0xDA) & 31;
        delta = first - cached_x;
        w_u32(data + 8, z);
        current = r_u32(data + 0x6C); cached_z = r_u32(data + 0x20);
        delta = (uint32)((sint32)delta >> shift);
        first = r_u32(data + 0x88); x = current + delta;
        w_u32(data + 0x6C, x);
        second = r_u32(data + 0x1C); shift = (uint32)(sint32)r_s16(data + 0xDA) & 31;
        delta = (uint32)((sint32)(first - second) >> shift);
        current = r_u32(data + 0x70); first = r_u32(data + 0x8C);
        y = current + delta; shift = (uint32)(sint32)r_s16(data + 0xDA) & 31;
        delta = first - cached_z;
        w_u32(data + 0x70, y);
        current = r_u32(data + 0x74);
        w_u32(data + 0x74, current + (uint32)((sint32)delta >> shift));
        return;
    }
    if (!(flags & 0x120)) return;
    memset(&vector, 0, sizeof(vector));
    memset(&translation, 0, sizeof(translation));
    scale.vx = (sint32)r_u32(0x80039DB0); scale.vy = (sint32)r_u32(0x80039DB4); scale.vz = (sint32)r_u32(0x80039DB8);
    scale.pad = (sint32)r_u32(0x80039DBC);
    second_vector.vx = r_s16(data + 0x1A); second_vector.vy = r_s16(data + 0x1E); second_vector.vz = r_s16(data + 0x22); second_vector.pad = 0;
    if (r_u32(data + 0x9C) & 0x100)
    {
        first = r_u32(data + 0x30); direction = r_u32(target + 0x288);
        first *= direction;
        angle = r_u32(data + 0xBC);
        second = r_u32(data + 0x34); third = r_u32(data + 0x38);
        w_u32(data + 0x28, second); w_u32(data + 0x2C, third); w_u32(data + 0x24, first);
        direction = r_u32(target + 0x288);
    }
    else
    {
        direction = r_u32(target + 0x288); angle = r_u32(data + 0xBC);
    }
    first = r_u32(target + 0x22C);
    delta = first - (angle + (direction == 1 ? 0 : 0x8000000));
    while ((sint32)delta > 0x8000000) delta -= 0x10000000;
    while ((sint32)delta < -0x8000000) delta += 0x10000000;
    shift = r_u32(data + 0x14) & 31; current = r_u32(data + 0xBC);
    w_u32(data + 0xBC, current + (uint32)((sint32)delta >> shift));
    vector.vx = 0; angle = (uint32)(sint32)r_s16(data + 0xBE); vector.vz = 0; vector.vy = (sint16)angle;
    memset(&rotation, 0, sizeof(rotation));
    RotMatrix(&vector, &rotation);
    TransMatrix(&rotation, &translation);
    ScaleMatrix(&rotation, &scale);
    memcpy(matrix_words, &rotation, sizeof(matrix_words));
    camera_push_matrix(matrix_words);
    RotTrans(&second_vector, &result, &sdk_flags);
    camera_pop_matrix();
    first = (uint32)result.vx << 16; second = r_u32(target + 0x20C);
    current = r_u32(data); shift = (uint32)(sint32)r_s16(data + 0xDA) & 31;
    w_u32(data, current + (uint32)((sint32)(second + first - current) >> shift));
    first = (uint32)result.vz << 16; second = r_u32(target + 0x214); current = r_u32(data + 8);
    w_u32(data + 8, current + (uint32)((sint32)(second + first - current) >> shift));
    first = (uint32)result.vy << 16; second = r_u32(target + 0x210); current = r_u32(data + 4);
    w_u32(data + 4, current + (uint32)((sint32)(second + first - current) >> 1));
}


static void camera_update_yaw(uint32 data, uint32 target)
{
    uint32 first, second, third, direction, angle, delta, shift, current;
    if (r_u32(data + 0x9C) & 0x200)
    {
        first = r_u32(data + 0x60); direction = r_u32(target + 0x288);
        first *= direction;
        angle = r_u32(data + 0xB0);
        second = r_u32(data + 0x64); third = r_u32(data + 0x68);
        w_u32(data + 0x58, second); w_u32(data + 0x5C, third); w_u32(data + 0x54, first);
        direction = r_u32(target + 0x288);
    }
    else
    {
        direction = r_u32(target + 0x288); angle = r_u32(data + 0xB0);
    }
    first = r_u32(target + 0x22C);
    delta = first - (angle + (direction == 1 ? 0 : 0x8000000));
    while ((sint32)delta > 0x8000000) delta -= 0x10000000;
    while ((sint32)delta < -0x8000000) delta += 0x10000000;
    shift = r_u32(data + 0x14) & 31; current = r_u32(data + 0xB0);
    w_u32(data + 0xB0, current + (uint32)((sint32)delta >> shift));
}

void level2p_sub_80048B98(uint32 owner, uint32 target)
{
    static const uint32 reset_offsets[3] = { 0x54, 0x5C, 0x58 };
    uint32 data, flags, x, y, z, first, second, third, current, shift, index;
    uint32 matrix_address, angle, matrix_words[8], query[3];
    MATRIX rotation;
    VECTOR translation, result, other_result;
    SVECTOR vector, second_vector, axis;
    sint32 sdk_flags;
    uint32 height, previous, delta, vertical, old_flags, velocity, position;
    FUNCTION_MARKER(0x80048B98, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    flags = r_u32(data + 0x9C);
    if (flags & 0x800)
    {
        x = (uint32)(sint32)r_s16(data + 0x4A);
        y = (uint32)(sint32)r_s16(data + 0x4E);
        z = (uint32)(sint32)r_s16(data + 0x52);
        w_u32(data + 0x94, y);
        camera_load_matrix(owner + 0x340);
        xport_gte_write_data(0, (x & 0xFFFF) | (y << 16));
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        w_u32(data + 0x3C, first << 16); w_u32(data + 0x44, third << 16);
        height = r_u32(owner + 0x208);
        delta = (uint32)((sint32)height >> 16) - (uint32)(sint32)(sint16)second;
        if ((sint32)delta < 0x55) w_u32(data + 0x40, height - 0x550000);
        else w_u32(data + 0x40, second << 16);
        return;
    }
    if (flags & 0x80) goto copy_target_with_height;
    if (flags & 0x1000)
    {
        x = (uint32)(sint32)r_s16(data + 0x4A);
        matrix_address = r_u32(target + 0x388) + 0x154;
        y = (uint32)(sint32)r_s16(data + 0x4E);
        z = (uint32)(sint32)r_s16(data + 0x52);
        w_u32(data + 0x94, y);
        camera_load_matrix(matrix_address);
        xport_gte_write_data(0, (x & 0xFFFF) | (y << 16));
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        w_u32(data + 0x3C, first << 16); w_u32(data + 0x40, second << 16); w_u32(data + 0x44, third << 16);
        first = r_u32(target + 0x20C); w_u32(owner + 0x20C, first);
        first = r_u32(target + 0x210); w_u32(owner + 0x210, first);
        goto copy_target_z;
    }
    if (flags & 0x400) goto copy_target_with_height;
    if (flags & 2)
    {
        first = r_u32(target + 0x20C); second = r_u32(data + 0x48);
        current = r_u32(owner + 0x20C); shift = (uint32)(sint32)r_s16(data + 0xD8) & 31;
        w_u32(owner + 0x1F0, (uint32)((sint32)(first + second - current) >> shift));
        first = r_u32(target + 0x210); second = r_u32(data + 0x4C);
        current = r_u32(owner + 0x210); shift = (uint32)(sint32)r_s16(data + 0xD8) & 31;
        w_u32(owner + 0x1F4, (uint32)((sint32)(first + second - current) >> shift));
        first = r_u32(target + 0x214); second = r_u32(data + 0x50);
        first += second;
        goto write_velocity_z;
    }
    if (flags & 1)
    {
        first = r_u32(data + 0x54); current = r_u32(owner + 0x20C);
        shift = (uint32)(sint32)r_s16(data + 0xD8) & 31;
        w_u32(owner + 0x1F0, (uint32)((sint32)(first - current) >> shift));
        first = r_u32(data + 0x58); current = r_u32(owner + 0x210);
        shift = (uint32)(sint32)r_s16(data + 0xD8) & 31;
        w_u32(owner + 0x1F4, (uint32)((sint32)(first - current) >> shift));
        first = r_u32(data + 0x5C);
        goto write_velocity_z;
    }
    if (flags & 0x204)
    {
        memset(&translation, 0, sizeof(translation));
        memset(&axis, 0, sizeof(axis));
        vector.pad = second_vector.pad = 0;
        axis.vy = 0x1000;
        first = (uint32)(sint32)r_s16(data + 0x1A); second = (uint32)(sint32)r_s16(data + 0x4A); vector.vx = (sint16)(first - second);
        first = (uint32)(sint32)r_s16(data + 0x1E); second = (uint32)(sint32)r_s16(data + 0x4E); vector.vy = (sint16)(first - second);
        first = (uint32)(sint32)r_s16(data + 0x22); second = (uint32)(sint32)r_s16(data + 0x52); vector.vz = (sint16)(first - second);
        xport_gte_write_control(0, (uint32)(sint32)axis.vx);
        xport_gte_write_control(2, (uint32)(sint32)axis.vy);
        xport_gte_write_control(4, (uint32)(sint32)axis.vz);
        xport_gte_write_data(9, (uint32)(sint32)vector.vx);
        xport_gte_write_data(10, (uint32)(sint32)vector.vy);
        xport_gte_write_data(11, (uint32)(sint32)vector.vz);
        xport_gte_execute(0x178000C);
        second_vector.vx = (sint16)xport_gte_read_data(9);
        second_vector.vy = (sint16)xport_gte_read_data(10);
        second_vector.vz = (sint16)xport_gte_read_data(11);
        second_vector.vy = r_s16(data + 0x4E);
        vector.vx = r_s16(data + 0x4A); vector.vy = r_s16(data + 0x4E); vector.vz = r_s16(data + 0x52);
        camera_update_yaw(data, target);
        memset(&rotation, 0, sizeof(rotation));
        rotation.m[0][0] = rotation.m[1][1] = rotation.m[2][2] = 0x1000;
        angle = (uint32)(sint32)r_s16(data + 0xB2);
        RotMatrixY((sint32)angle, &rotation);
        TransMatrix(&rotation, &translation);
        memcpy(matrix_words, &rotation, sizeof(matrix_words));
        camera_push_matrix(matrix_words);
        RotTrans(&vector, &result, &sdk_flags);
        RotTrans(&second_vector, &other_result, &sdk_flags);
        camera_pop_matrix();
        x = r_u32(target + 0x20C); y = r_u32(target + 0x210); second = r_u32(data + 0x4C);
        z = r_u32(target + 0x214);
        level2p_sub_800684D4(owner, x + ((uint32)result.vx << 16), y + second, z + ((uint32)result.vz << 16));
        first = r_u32(target + 0x20C);
        w_u32(data + 0x6C, first + ((uint32)other_result.vx << 16));
        first = r_u32(owner + 0x210); w_u32(data + 0x70, first);
        first = r_u32(target + 0x214);
        w_u32(data + 0x74, first + ((uint32)other_result.vz << 16));
        return;
    }
    if (!(flags & 0x40)) return;
    memset(&translation, 0, sizeof(translation));
    vector.pad = 0;
    first = r_u32(target + 0x20C); second = r_u32(target + 0x258); third = r_u32(target + 0x260);
    x = (uint32)((sint32)(first - second) >> 16);
    first = r_u32(target + 0x214);
    if ((sint32)x < 0) x = 0 - x;
    z = (uint32)((sint32)(first - third) >> 16);
    if ((sint32)z < 0) z = 0 - z;
    if ((sint32)(x + z) >= 0x15)
    {
        for (index = 0; index < 3; ++index)
        {
            first = r_u32(data + reset_offsets[index]); second = r_u32(data + reset_offsets[index] + 12);
            if (first != second) w_u32(data + reset_offsets[index], second);
        }
    }
    previous = r_u32(target + 0x25C);
    first = (uint32)(sint32)r_s16(data + 0x4A); second = r_u16(data + 0xD0);
    current = r_u32(target + 0x210);
    vector.vx = (sint16)(first + second);
    first = (uint32)(sint32)r_s16(data + 0x4E); second = r_u16(data + 0xD2);
    vertical = previous - current;
    vector.vy = (sint16)(first + second);
    first = (uint32)(sint32)r_s16(data + 0x52); second = r_u16(data + 0xD4);
    vertical = (uint32)((sint32)vertical >> 16);
    vector.vz = (sint16)(first + second);
    if ((sint32)vertical < 0) vertical = 0 - vertical;
    camera_update_yaw(data, target);
    memset(&rotation, 0, sizeof(rotation));
    rotation.m[0][0] = rotation.m[1][1] = rotation.m[2][2] = 0x1000;
    angle = (uint32)(sint32)r_s16(data + 0xB2);
    RotMatrixY((sint32)angle, &rotation);
    TransMatrix(&rotation, &translation);
    memcpy(matrix_words, &rotation, sizeof(matrix_words));
    camera_push_matrix(matrix_words);
    RotTrans(&vector, &result, &sdk_flags);
    camera_pop_matrix();
    first = r_u32(target + 0x20C); query[0] = first + ((uint32)result.vx << 16);
    first = r_u32(target + 0x210); second = r_u32(data + 0x58); query[1] = first + second;
    first = r_u32(target + 0x214); query[2] = first + ((uint32)result.vz << 16);
    height = surface_floor_image_refs_native(1, xport_host_ref(query), xport_guest_ref(0), 1,
        xport_guest_ref(0), 0, 0) - 0x100;
    w_u16(data + 0xDC, height);
    first = (uint32)(sint32)r_s16(owner + 0x212);
    if ((sint32)(height << 16) < (sint32)((first - 0x100) << 16))
    {
        first = r_u16(data + 0xDE); w_u16(data + 0xDC, first);
    }
    first = (uint32)(sint32)r_s16(owner + 0x212); second = (uint32)(sint32)r_s16(data + 0xDC);
    delta = first - second;
    third = r_u16(data + 0xDC);
    if ((sint32)delta < 0x40) w_u16(data + 0xDC, third - 0x40);
    first = (uint32)(sint32)r_s16(target + 0x212); second = (uint32)(sint32)r_s16(data + 0xDC);
    if ((sint16)(first + 0x200) < (sint32)second) w_u16(data + 0xDC, first);
    first = r_u16(data + 0xDC); w_u16(data + 0xDE, first);
    if (r_u32(owner + 0x38) & 0x10000)
    {
        first = r_u32(target + 0x20C); shift = (uint32)(sint32)r_s16(data + 0xD8) & 31;
        current = r_u32(owner + 0x20C);
        w_u32(owner + 0x1F4, 0);
        w_u32(owner + 0x1F0, (uint32)((sint32)(first + ((uint32)result.vx << 16) - current) >> shift));
        first = r_u32(target + 0x214); current = r_u32(owner + 0x214);
        shift = (uint32)(sint32)r_s16(data + 0xD8) & 31;
        w_u32(owner + 0x1F8, (uint32)((sint32)(first + ((uint32)result.vz << 16) - current) >> shift));
        shift = (uint32)(sint32)r_s16(data + 0xE0) & 31;
        velocity = r_u32(owner + 0x1F0); position = r_u32(owner + 0x20C);
        position += (uint32)((sint32)velocity >> shift);
        old_flags = r_u32(owner + 0x38);
        w_u32(owner + 0x20C, position);
        shift = (uint32)(sint32)r_s16(data + 0xE0) & 31;
        w_u32(owner + 0x38, old_flags & 0xFFFEFFFF);
        velocity = r_u32(owner + 0x1F8); position = r_u32(owner + 0x214);
        w_u32(owner + 0x214, position + (uint32)((sint32)velocity >> shift));
        return;
    }
    first = r_u32(target + 0x20C); current = r_u32(owner + 0x20C);
    shift = (uint32)(sint32)r_s16(data + 0xD8) & 31;
    w_u32(owner + 0x1F0, (uint32)((sint32)(first + ((uint32)result.vx << 16) - current) >> shift));
    first = (uint32)(sint32)r_s16(data + 0xDC); second = r_u32(data + 0x58);
    current = r_u32(owner + 0x210);
    delta = ((first + (uint32)result.vy) << 16) - current + second;
    shift = (uint32)(sint32)r_s16(data + 0xD8) & 31; third = (uint32)(sint32)r_s16(data + 0xD2);
    w_u32(owner + 0x1F4, (uint32)((sint32)delta >> shift) + (third << 16) - (vertical << 16));
    first = r_u32(target + 0x214) + ((uint32)result.vz << 16);
write_velocity_z:
    current = r_u32(owner + 0x214); shift = (uint32)(sint32)r_s16(data + 0xD8) & 31;
    w_u32(owner + 0x1F8, (uint32)((sint32)(first - current) >> shift));
    return;
copy_target_with_height:
    first = r_u32(target + 0x20C); w_u32(owner + 0x20C, first);
    first = r_u32(data + 0x94); second = r_u32(target + 0x210);
    w_u32(owner + 0x210, second + (first << 16));
copy_target_z:
    first = r_u32(target + 0x214); w_u32(owner + 0x214, first);
}

void level2p_sub_80047BA0(uint32 owner)
{
    uint32 data, handle, related, flags, model, first, second, third, fourth, timer;
    FUNCTION_MARKER(0x80047BA0, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    handle = r_u32(data + 0xC);
    related = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    if (related)
    {
        flags = r_u32(data + 0x9C);
        if (flags & 0x800)
        {
            model = r_u32(owner + 0x100);
            if (!model || !r_u32(model + 8)) w_u32(data + 0x9C, (r_u32(data + 0x9C) & 0xFFFFF7FF) | 0x400);
            else
            {
                if (!r_u32(0x800968E8))
                {
                    level2p_sub_8003FF0C(owner);
                    level2p_sub_8003FC00(owner);
                }
                handle = r_u32(data + 0xC);
                related = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
                /* original resolves A1 even though the pose callee ignores it */
                (void)related;
                level2p_sub_80047678(owner);
            }
        }
        else if (flags & 0x1000)
        {
            handle = r_u32(data + 0xC);
            related = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
            level2p_sub_800470FC(owner, related);
        }
        level2p_sub_80046EAC(data);
        handle = r_u32(data + 0xC);
        related = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
        level2p_sub_8004819C(owner, related);
        handle = r_u32(data + 0xC);
        related = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
        level2p_sub_80048B98(owner, related);
    }
    if (r_s16(data + 0xCE) <= 0) return;
    first = (uint32)(sint32)r_s16(data + 0xCC); second = r_u32(owner + 0x210);
    w_u32(owner + 0x210, second + (first << 16));
    first = (uint32)(sint32)r_s16(data + 0xCC); second = r_u32(data + 4);
    third = (uint32)(sint32)r_s16(data + 0xCC);
    fourth = r_u32(data + 0x70);
    w_u32(data + 4, second + (first << 16));
    first = r_u16(data + 0xCC);
    w_u32(data + 0x70, fourth + (third << 16));
    timer = r_u16(data + 0xCE);
    w_u16(data + 0xCC, 0 - (uint32)((sint32)(sint16)first >> 1));
    w_u16(data + 0xCE, timer - 1);
}


void level2p_sub_800497AC(uint32 owner, uint32 target, uint32 offset)
{
    uint32 data, handle, previous, resolved, value;
    FUNCTION_MARKER(0x800497AC, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    handle = r_u32(data + 0xC);
    previous = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    handle = r_u32(data + 0xC);
    resolved = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    if (resolved && (r_u32(previous + 0xC) & 1)) level2p_sub_80068A04(r_u32(previous + 0x388) + 0xA0, 0);
    level2p_sub_80068A04(data + 0xC, target);
    if (offset)
    {
        value = r_u32(offset); w_u32(data + 0x18, value);
        value = r_u32(offset + 4); w_u32(data + 0x1C, value);
        value = r_u32(offset + 8); w_u32(data + 0x20, value);
    }
    /* TODO: Original requires a nonnull target for this flag read */
    if (r_u32(target + 0xC) & 1) level2p_sub_80068A04(r_u32(target + 0x388) + 0xA0, owner);
}

void level2p_sub_800498D0(uint32 view, uint32 owner)
{
    VECTOR difference = {0}, normalized = {0}, right = {0}, up = {0};
    VECTOR relative = {0}, reference = {0}, negative = {0}, translated = {0};
    uint32 state, first, second, components[3], axis, product;
    FUNCTION_MARKER(0x800498D0u, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388u);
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


static void camera_plane_distance(uint32 plane)
{
    uint32 index, normal, point, sum = 0;
    for (index = 0; index < 3; ++index)
    {
        normal = r_u32(plane + 12 + index * 4); point = r_u32(plane + index * 4);
        sum += (uint32)((sint32)normal >> 8) * (uint32)((sint32)point >> 8);
    }
    w_u32(plane + 24, 0 - sum);
}

static void camera_cross_local(const uint32 *first, const uint32 *second, uint32 *output)
{
    uint32 ax, ay, az, bx, by, bz;
    ax = (uint32)((sint32)first[0] >> 8); ay = (uint32)((sint32)first[1] >> 8); az = (uint32)((sint32)first[2] >> 8);
    bx = (uint32)((sint32)second[0] >> 8); by = (uint32)((sint32)second[1] >> 8); bz = (uint32)((sint32)second[2] >> 8);
    output[0] = ay * bz - az * by;
    output[1] = az * bx - ax * bz;
    output[2] = ax * by - ay * bx;
}

void level2p_sub_8008AEC8(uint32 input, uint32 output)
{
    uint32 first, value, mask = 0x40000000;
    sint32 bit = 30, shift;
    VECTOR scaled, normalized;
    FUNCTION_MARKER(0x8008AEC8, "LEVEL2P.BIN");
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

static void camera_normalize_local(uint32 *input, uint32 *output)
{
    camera_normalize_native(input, output);
}

void level2p_sub_8008B804(uint32 plane)
{
    FUNCTION_MARKER(0x8008B804, "LEVEL2P.BIN");
    camera_plane_distance(plane);
}

void level2p_sub_8008B028(uint32 output, uint32 first_point, uint32 origin, uint32 second_point)
{
    uint32 x, y, z, index, first, second, delta[3], first_normal[3], second_normal[3];
    FUNCTION_MARKER(0x8008B028, "LEVEL2P.BIN");
    x = r_u32(origin); y = r_u32(origin + 4); z = r_u32(origin + 8);
    w_u32(output, x); w_u32(output + 4, y); w_u32(output + 8, z);
    for (index = 0; index < 3; ++index)
    {
        first = r_u32(origin + index * 4); second = r_u32(first_point + index * 4);
        delta[index] = first - second;
    }
    camera_normalize_local(delta, first_normal);
    for (index = 0; index < 3; ++index)
    {
        first = r_u32(second_point + index * 4); second = r_u32(origin + index * 4);
        delta[index] = first - second;
    }
    camera_normalize_local(delta, second_normal);
    camera_cross_local(first_normal, second_normal, delta);
    camera_normalize_local(delta, first_normal);
    for (index = 0; index < 3; ++index) w_u32(output + 12 + index * 4, first_normal[index]);
    camera_plane_distance(output);
}

void level2p_sub_8008B2CC(uint32 view)
{
    uint32 delta[3], forward[3], up[3], right[3], scaled_up[3], scaled_right[3], center[3], corners[4][3], far_point[3];
    uint32 index, first, second, scale, neg_right[3], count, x, y, z;
    FUNCTION_MARKER(0x8008B2CC, "LEVEL2P.BIN");
    for (index = 0; index < 3; ++index)
    {
        first = r_u32(view + 12 + index * 4); second = r_u32(view + index * 4); delta[index] = first - second;
    }
    camera_normalize_local(delta, forward);
    for (index = 0; index < 3; ++index)
    {
        first = r_u32(view + 36 + index * 4); second = r_u32(view + index * 4); delta[index] = first - second;
    }
    camera_normalize_local(delta, up);
    camera_cross_local(forward, up, delta);
    camera_normalize_local(delta, right);
    camera_cross_local(right, forward, delta);
    camera_normalize_local(delta, up);
    for (index = 0; index < 3; ++index) neg_right[index] = 0 - right[index];
    scale = (uint32)((sint32)r_u32(view + 0x30) >> 9);
    for (index = 0; index < 3; ++index) scaled_up[index] = (uint32)((sint32)up[index] >> 8) * scale;
    scale = (uint32)((sint32)r_u32(view + 0x34) >> 9);
    for (index = 0; index < 3; ++index) scaled_right[index] = (uint32)((sint32)neg_right[index] >> 8) * scale;
    for (index = 0; index < 3; ++index)
    {
        scale = (uint32)((sint32)r_u32(view + 0x3C) >> 8);
        first = r_u32(view + index * 4);
        center[index] = first + scale * (uint32)((sint32)forward[index] >> 8);
        corners[0][index] = center[index] + scaled_right[index] - scaled_up[index];
        corners[1][index] = center[index] + scaled_right[index] + scaled_up[index];
        corners[2][index] = center[index] - scaled_right[index] - scaled_up[index];
        corners[3][index] = center[index] - scaled_right[index] + scaled_up[index];
    }
    camera_plane_corners_native(view + 0x60, corners[0], view, corners[2]);
    camera_plane_corners_native(view + 0x7C, corners[3], view, corners[1]);
    camera_plane_corners_native(view + 0x98, corners[1], view, corners[0]);
    camera_plane_corners_native(view + 0xB4, corners[2], view, corners[3]);
    x = r_u32(view); y = r_u32(view + 4); z = r_u32(view + 8);
    w_u32(view + 0x44, x); w_u32(view + 0x48, y); w_u32(view + 0x4C, z);
    w_u32(view + 0x50, forward[0]); w_u32(view + 0x54, forward[1]); w_u32(view + 0x58, forward[2]);
    level2p_sub_8008B804(view + 0x44);
    first = r_u32(view + 0x40);
    scale = (uint32)((sint32)first >> 8);
    if ((sint32)first > 0)
    {
        first = r_u32(view); far_point[0] = first + scale * (uint32)((sint32)forward[0] >> 8);
        scale = (uint32)((sint32)r_u32(view + 0x40) >> 8);
        first = r_u32(view + 4); far_point[1] = first + scale * (uint32)((sint32)forward[1] >> 8);
        scale = (uint32)((sint32)r_u32(view + 0x40) >> 8);
        first = r_u32(view + 8); far_point[2] = first + scale * (uint32)((sint32)forward[2] >> 8);
        w_u32(view + 0xD0, far_point[0]); w_u32(view + 0xD4, far_point[1]); w_u32(view + 0xD8, far_point[2]);
        w_u32(view + 0xDC, 0 - forward[0]); w_u32(view + 0xE0, 0 - forward[1]); w_u32(view + 0xE4, 0 - forward[2]);
        level2p_sub_8008B804(view + 0xD0);
        count = 6;
    }
    else count = 5;
    w_u32(view + 0xEC, count);
}

void level2p_sub_80049B20(uint32 object)
{
    uint32 state, view, source, output, value, handle, target, index;
    uint32 position[3], focus[3], ahead[3];
    FUNCTION_MARKER(0x80049B20, "LEVEL2P.BIN");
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
    level2p_sub_800498D0(view, object);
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
    target = handle ? r_u32(0x80099460u + (handle & 0xFFFF) * 4) : 0;
    /* retain the original unconditional attachment reads */
    target = r_u32(target + 0x388);
    value = r_u32(target + 0x678);
    output = r_u32(state + 0xC8);
    w_u32(output + 0x3C, value << 16);
    output = r_u32(state + 0xC8);
    level2p_sub_8008B2CC(output);
}


void level2p_sub_8004A164(uint32 offset, uint32 bytes, uint32 slot)
{
    FUNCTION_MARKER(0x8004A164, "LEVEL2P.BIN");
    file_stream_read_native(1, offset, bytes, slot);
}

void level2p_sub_80049D90(void)
{
    uint32 offset;
    FUNCTION_MARKER(0x80049D90, "LEVEL2P.BIN");
    if (!r_u8(0x8008FE10)) return;
    if (!r_u32(0x8008FCD0)) return;
    w_u32(0x8008FCD0, 0);
    offset = r_u32(0x8008FDF8);
    level2p_sub_8004A164(offset, 0x19000, 0);
}

void level2p_sub_80049DF8(void)
{
    FUNCTION_MARKER(0x80049DF8, "LEVEL2P.BIN");
    /* TODO: bind the extracted-file-backed SDK initialization */
    sdk_80019E20_native();
    ds_read_callback_image_guest(0x80049D90, "LEVEL2P.BIN");
}

void level2p_sub_8004A23C(uint32 slot, uint32 bytes)
{
    uint32 state = 0x8008FDF4 + slot * 32;
    FUNCTION_MARKER(0x8004A23C, "LEVEL2P.BIN");
    w_u8(state + 0x1D, 0);
    w_u32(state + 0x10, bytes);
    w_u32(state + 0x14, r_u32(state + 0x18));
    level2p_sub_8004A164(r_u32(state + 4), 0xA000, 1);
    w_u32(0x8008FCD0, 1);
    file_read_complete_native();
}


uint32 level2p_sub_80049E2C(uint32 output, uint32 input)
{
    FUNCTION_MARKER(0x80049E2C, "LEVEL2P.BIN");
    file_list_path_refs_native(xport_guest_ref(output), 0, input);
    return output;
}

uint32 level2p_sub_80049F28(uint32 filename)
{
    char path[128];
    uint32 tail, path_bytes;
    FUNCTION_MARKER(0x80049F28, "LEVEL2P.BIN");
    tail = r_u32(0x8008FDF0);
    path_bytes = level2p_file_list_path_native(filename, path, sizeof(path));
    return file_list_add_path_native(0x8008FDF0, tail, path, path_bytes);
}

uint32 level2p_sub_8004A29C(uint32 filename, uint32 slot, uint32 count, uint32 buffer)
{
    FUNCTION_MARKER(0x8004A29C, "LEVEL2P.BIN");
    return file_stream_begin_refs_native(1, xport_guest_ref(filename), 0, slot, count, buffer);
}

void level2p_sub_8004A484(void)
{
    uint8 result[8];
    sint32 status;
    FUNCTION_MARKER(0x8004A484, "LEVEL2P.BIN");
    /* TODO: bind the extracted-file-backed SDK completion query */
    do {
        status = sdk_800195D0_native(result);
    } while (status > 0);
}


uint32 level2p_sub_8004AB7C(uint32 filename)
{
    FUNCTION_MARKER(0x8004AB7C, "LEVEL2P.BIN");
    return file_cache_lookup_refs_native(1, xport_guest_ref(filename), 0);
}



uint32 level2p_sub_8004A4AC(uint32 filename, uint32 size_output, uint32 supplied_buffer)
{
    uint32 cached, lba, size, result;
    FUNCTION_MARKER(0x8004A4AC, "LEVEL2P.BIN");
    /* TODO: bind original normalization and cache lookup through the native adapter */
    cached = cached_file_info_native(1, filename);
    if (cached)
    {
        lba = r_u32(cached);
        size = r_u32(cached + 4);
        result = read_cached_asset(lba, size, supplied_buffer, &size);
    }
    else
    {
        result = read_asset(filename, supplied_buffer, &size);
    }
    if (size_output) w_u32(size_output, size);
    return result;
}


uint32 level2p_sub_8004ACE8(XportMemoryRef header, uint32 count_out)
{
    FUNCTION_MARKER(0x8004ACE8, "LEVEL2P.BIN");
    return bsd_choose_variant_refs_native(header, xport_guest_ref(count_out));
}

uint32 level2p_sub_8004AD5C(uint32 filename, uint32 count_out)
{
    FUNCTION_MARKER(0x8004AD5C, "LEVEL2P.BIN");
    return native_load_bsd_asset(filename, count_out, level2p_sub_8004ACE8);
}


void level2p_sub_8004B01C(void)
{
    static const uint32 offsets[10] = { 8, 0, 4, 9, 10, 15, 11, 12, 14, 13 };
    uint32 mission, level, music, volume, difficulty, life, perfect, stereo, parameter, index, value;
    FUNCTION_MARKER(0x8004B01C, "LEVEL2P.BIN");
    sub_8001AF68();
    w_u8(0x8008FCDC, 0); w_u8(0x8008FCE2, 1);
    mission = r_u32(0x80038660);
    w_u8(0x8008FCE4, 3); w_u8(0x8008FCE5, 0);
    w_u32(0x8008FCD4, mission + 1);
    level = r_u32(0x80038664); music = r_u8(0x8003864C); volume = r_u32(0x80038654);
    w_u32(0x8008FCD8, level + 1);
    w_u8(0x8008FCDD, music);
    difficulty = r_u8(0x800386DC); life = r_u8(0x80038668); perfect = r_u8(0x800386DE);
    w_u8(0x8008FCDE, volume * 42); w_u8(0x8008FCDF, difficulty);
    w_u8(0x8008FCE0, life); w_u8(0x8008FCE1, perfect);
    stereo = r_u32(0x80038650); parameter = r_u8(0x800386AC);
    w_u8(0x8008FCE3, stereo == 0); w_u8(0x8008FCE6, parameter);
    sub_80015B28(0x8003A18Cu);
    for (index = 0; index < 10; ++index)
    {
        if (index == 1 || index == 2) value = r_u32(0x8008FCD4 + offsets[index]);
        else value = r_u8(0x8008FCD4 + offsets[index]);
        sub_80015B28(0x8003A1B8u + index * 12u, value);
    }
}

void level2p_sub_8004B180(uint32 owner)
{
    uint32 index, offset, pointer, related;
    FUNCTION_MARKER(0x8004B180, "LEVEL2P.BIN");
    if (r_u16(owner + 0x36))
    {
        index = 0; offset = 0;
        do
        {
            pointer = r_u32(owner + 0x304);
            ++index;
            w_u32(pointer + offset, 0);
            offset += 0x48;
        } while (index < r_u16(owner + 0x36));
    }
    if (!(r_u32(owner + 12) & 1)) return;
    related = r_u32(r_u32(owner + 0x388) + 0xAC);
    if (r_u16(related + 0xBE))
    {
        index = 0; offset = 0;
        do
        {
            pointer = r_u32(related + 0xC0);
            ++index;
            w_u32(pointer + offset, 0);
            offset += 0x48;
        } while (index < r_u16(related + 0xBE));
    }
}





static void inverse_object_rotation_native(uint32 owner)
{
    SVECTOR angles = { 0 };
    MATRIX rotation;
    PsxGteContext context;
    uint32 value;
    value = r_s16(owner + 0x22A); angles.vx = (sint16)(0 - value);
    value = r_s16(owner + 0x22E); angles.vy = (sint16)(0 - value);
    value = r_s16(owner + 0x232); angles.vz = (sint16)(0 - value);
    memset(&rotation, 0, sizeof(rotation));
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &rotation);
    psx_gte_restore_context(&context);
    SetRotMatrix(&rotation);
}

void inverse_object_vector_native(uint32 owner, XportMemoryRef input, XportMemoryRef output)
{
    uint32 value, x, y, z;
    uint16 component, result[3];
    inverse_object_rotation_native(owner);
    if (input.kind == XPORT_MEMORY_REF_GUEST) {
        value = r_u32(input.guest_address);
        xport_gte_write_data(0, value);
        value = r_u32(input.guest_address + 4);
        xport_gte_write_data(1, value);
    } else {
        memcpy(&value, input.host_pointer, sizeof(value));
        xport_gte_write_data(0, value);
        memcpy(&component, (const uint8 *)input.host_pointer + 4, sizeof(component));
        xport_gte_write_data(1, component);
    }
    xport_gte_execute(0x486012);
    x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
    if (output.kind == XPORT_MEMORY_REF_GUEST) {
        w_u16(output.guest_address, x);
        w_u16(output.guest_address + 2, y);
        w_u16(output.guest_address + 4, z);
    } else {
        result[0] = (uint16)x; result[1] = (uint16)y; result[2] = (uint16)z;
        memcpy(output.host_pointer, result, sizeof(result));
    }
}

void level2p_sub_8004B820(uint32 owner, uint32 input, uint32 output)
{
    FUNCTION_MARKER(0x8004B820, "LEVEL2P.BIN");
    inverse_object_vector_native(owner, xport_guest_ref(input), xport_guest_ref(output));
}

static void inverse_object_point_array_native(uint32 owner, const XportMemoryRef *inputs,
    const XportMemoryRef *outputs, uint32 point_count)
{
    uint32 index, position, value, x, y, z;
    uint16 component, result[3];
    inverse_object_rotation_native(owner);
    for (index = 0; index < point_count; ++index) {
        position = r_s16(owner + 0x20E);
        if (inputs[index].kind == XPORT_MEMORY_REF_GUEST) value = r_u16(inputs[index].guest_address);
        else { memcpy(&component, inputs[index].host_pointer, sizeof(component)); value = component; }
        x = value - position;
        position = r_s16(owner + 0x212);
        if (inputs[index].kind == XPORT_MEMORY_REF_GUEST) value = r_u16(inputs[index].guest_address + 2);
        else { memcpy(&component, (const uint8 *)inputs[index].host_pointer + 2, sizeof(component)); value = component; }
        y = value - position;
        position = r_s16(owner + 0x216);
        if (inputs[index].kind == XPORT_MEMORY_REF_GUEST) value = r_u16(inputs[index].guest_address + 4);
        else { memcpy(&component, (const uint8 *)inputs[index].host_pointer + 4, sizeof(component)); value = component; }
        z = value - position;
        xport_gte_write_data(0, (x & 0xFFFF) | (y << 16));
        xport_gte_write_data(1, (sint16)z);
        xport_gte_execute(0x486012);
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        if (outputs[index].kind == XPORT_MEMORY_REF_GUEST) {
            w_u16(outputs[index].guest_address, x);
            w_u16(outputs[index].guest_address + 2, y);
            w_u16(outputs[index].guest_address + 4, z);
        } else {
            result[0] = (uint16)x; result[1] = (uint16)y; result[2] = (uint16)z;
            memcpy(outputs[index].host_pointer, result, sizeof(result));
        }
    }
}

void inverse_object_points_native(uint32 owner, XportMemoryRef first, XportMemoryRef first_output,
    XportMemoryRef second, XportMemoryRef second_output, XportMemoryRef third, XportMemoryRef third_output)
{
    XportMemoryRef inputs[3], outputs[3];
    inputs[0] = first; inputs[1] = second; inputs[2] = third;
    outputs[0] = first_output; outputs[1] = second_output; outputs[2] = third_output;
    inverse_object_point_array_native(owner, inputs, outputs, 3);
}

void inverse_object_point_pair_native(uint32 owner, XportMemoryRef first, XportMemoryRef first_output,
    XportMemoryRef second, XportMemoryRef second_output)
{
    XportMemoryRef inputs[2], outputs[2];
    inputs[0] = first; inputs[1] = second;
    outputs[0] = first_output; outputs[1] = second_output;
    inverse_object_point_array_native(owner, inputs, outputs, 2);
}

void level2p_sub_8004B8F8(uint32 owner, uint32 first, uint32 first_output, uint32 second, uint32 second_output, uint32 third, uint32 third_output)
{
    FUNCTION_MARKER(0x8004B8F8, "LEVEL2P.BIN");
    inverse_object_points_native(owner, xport_guest_ref(first), xport_guest_ref(first_output),
        xport_guest_ref(second), xport_guest_ref(second_output), xport_guest_ref(third), xport_guest_ref(third_output));
}


uint32 sub_8004BB48(uint32 start, uint32 end, uint32 owner, uint32 best, uint32 point_output, uint32 normal_output, uint32 flags_output)
{
    FUNCTION_MARKER(0x8004BB48, "LEVEL2P.BIN");
    return segment_planes_refs_native(xport_guest_ref(start), xport_guest_ref(end), owner,
        xport_guest_ref(best), xport_guest_ref(point_output), xport_guest_ref(normal_output), xport_guest_ref(flags_output), 0x8004BB48);
}

uint32 level2p_planes_native_points(const SVECTOR *start, const SVECTOR *end, uint32 owner, uint32 *best, SVECTOR *point_output, SVECTOR *normal_output, uint32 *flags_output)
{
    return segment_planes_refs_native(xport_host_ref((void *)start), xport_host_ref((void *)end), owner,
        xport_host_ref(best), xport_host_ref(point_output), xport_host_ref(normal_output), xport_host_ref(flags_output), 0x8004BB48);
}

uint32 moving_contact_refs_native(uint32 moving, uint32 owner, XportMemoryRef best,
    XportMemoryRef point, XportMemoryRef normal, XportMemoryRef flags, uint32 original_query_address)
{
    sint16 first[3], second[3];
    uint32 x, y, z;
    if (!r_u16(owner + 0x2EE)) return 0;
    if (r_u32(moving + 0x18) & 1) return 0;
    x = r_s16(moving + 0x25A); y = r_u32(moving + 0x25C); z = r_u32(moving + 0x260);
    first[0] = (sint16)x; first[2] = (sint16)(z >> 16); first[1] = (sint16)(y >> 16);
    x = r_s16(moving + 0x20E); y = r_u32(moving + 0x210); z = r_u32(moving + 0x214);
    second[1] = (sint16)(y >> 16); second[0] = (sint16)x; second[2] = (sint16)(z >> 16);
    return segment_planes_refs_native(xport_host_ref(first), xport_host_ref(second), owner,
        best, point, normal, flags, original_query_address);
}

uint32 sub_8004C07C(uint32 moving, uint32 owner, uint32 best, uint32 point, uint32 normal, uint32 flags)
{
    FUNCTION_MARKER(0x8004C07C, "LEVEL2P.BIN");
    return moving_contact_refs_native(moving, owner, xport_guest_ref(best), xport_guest_ref(point),
        xport_guest_ref(normal), xport_guest_ref(flags), 0x8004BB48);
}

uint32 segment_planes_refs_native(XportMemoryRef start, XportMemoryRef end, uint32 owner,
    XportMemoryRef best, XportMemoryRef point, XportMemoryRef normal, XportMemoryRef flags, uint32 original_address)
{
    SVECTOR first, second, delta, candidate_point;
    sint32 *distances = NULL, *grown;
    uint32 capacity = 0, prepared, count, planes, plane, index, crossings = 0, bit, hit = 0;
    uint32 x, y, z, a, b, value, numerator, fraction, inner, check, inner_count, rejected;
    uint32 words[2], position[3], matrix;
    uint16 coordinate, components[3];
    sint32 d0, d1, absolute_first, absolute_second, denominator, plane_distance, distance;
    value = 0x7FFFFFFF;
    if (best.kind == XPORT_MEMORY_REF_GUEST) w_u32(best.guest_address, value);
    else memcpy(best.host_pointer, &value, sizeof(value));
    planes = r_u32(owner + 0x300);
    /* legacy repair: omit the redundant inverse transform of an unproduced third point */
    inverse_object_point_pair_native(owner, start, xport_host_ref(&first), end, xport_host_ref(&second));
    delta.vx = (sint16)((uint16)second.vx - (uint16)first.vx);
    delta.vz = (sint16)((uint16)second.vz - (uint16)first.vz);
    delta.vy = (sint16)((uint16)second.vy - (uint16)first.vy);
    for (index = 0, plane = planes; ; ++index, plane += 28) {
        count = r_u16(owner + 0x2EE);
        if (index >= count) break;
        if (count > capacity) {
            grown = realloc(distances, count * 2 * sizeof(*distances));
            if (!grown) draft_fail_fast("native segment distance allocation failed", original_address);
            distances = grown;
            capacity = count;
        }
        value = (uint16)first.vx | ((uint32)(uint16)first.vy << 16);
        xport_gte_write_control(0, value);
        /* approved legacy repair: define only the private matrix row R21 */
        xport_gte_write_control(1, (uint16)first.vz);
        value = (uint16)second.vx | ((uint32)(uint16)second.vy << 16);
        xport_gte_write_control(3, value);
        xport_gte_write_control(4, (uint16)second.vz);
        x = r_u16(plane + 4); y = r_u16(plane + 6); z = r_u16(plane + 8);
        xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
        xport_gte_execute(0x41E012);
        a = xport_gte_read_data(25);
        b = xport_gte_read_data(27);
        plane_distance = r_s16(plane + 10);
        d0 = (sint32)((uint32)((sint32)a >> 15) - (uint32)plane_distance);
        distances[index * 2] = d0;
        plane_distance = r_s16(plane + 10);
        d1 = (sint32)((uint32)((sint32)b >> 15) - (uint32)plane_distance);
        distances[index * 2 + 1] = d1;
        if ((sint32)((uint32)d0 ^ (uint32)d1) < 0) crossings |= (uint32)1 << (index & 31);
    }
    prepared = index;
    for (index = 0, plane = planes; index < r_u16(owner + 0x2EE); ++index, plane += 28) {
        value = r_u32(plane);
        if (!(value & 3)) continue;
        bit = (uint32)1 << (index & 31);
        if (!(crossings & bit)) continue;
        if (index >= prepared) draft_fail_fast("segment plane count grew beyond produced distances", original_address);
        d0 = distances[index * 2];
        if (d0 < 0) continue;
        if (best.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(best.guest_address);
        else memcpy(&value, best.host_pointer, sizeof(value));
        absolute_first = d0;
        if (absolute_first < 0) absolute_first = -absolute_first;
        if (absolute_first >= (sint32)value) continue;
        d1 = distances[index * 2 + 1];
        absolute_second = d1;
        if (absolute_second < 0) absolute_second = -absolute_second;
        denominator = absolute_first + absolute_second;
        numerator = (uint32)absolute_first << 12;
        if (!denominator || (denominator == -1 && numerator == 0x80000000))
            draft_fail_fast("segment interpolation signed division trap", original_address);
        fraction = (sint32)numerator / denominator;
        xport_gte_write_data(8, fraction);
        x = (uint16)delta.vx; y = (uint16)delta.vy; z = (uint16)delta.vz;
        xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
        xport_gte_execute(0x198003D);
        x = xport_gte_read_data(9); y = xport_gte_read_data(10); z = xport_gte_read_data(11);
        candidate_point.vx = (sint16)x; candidate_point.vy = (sint16)y; candidate_point.vz = (sint16)z;
        candidate_point.vx = (sint16)((uint16)candidate_point.vx + (uint16)first.vx);
        candidate_point.vy = (sint16)((uint16)candidate_point.vy + (uint16)first.vy);
        candidate_point.vz = (sint16)((uint16)candidate_point.vz + (uint16)first.vz);
        inner_count = r_u16(owner + 0x2EE);
        rejected = 0;
        for (check = 0, inner = planes; check < inner_count; ++check, inner += 28) {
            if (check == index) continue;
            bit = (uint32)1 << (check & 31);
            value = r_u32(plane + 12);
            if (!(value & bit)) {
                value = r_u32(plane + 20);
                if (!(value & bit)) continue;
            }
            a = r_u32(inner + 4); b = r_u32(inner + 8);
            xport_gte_write_control(0, a); xport_gte_write_control(1, b);
            x = (uint16)candidate_point.vx; y = (uint16)candidate_point.vy; z = (uint16)candidate_point.vz;
            xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
            xport_gte_execute(0x41E012);
            value = xport_gte_read_data(25);
            plane_distance = r_s16(inner + 10);
            distance = (sint32)((uint32)((sint32)value >> 15) - (uint32)plane_distance);
            if (distance >= 0) { rejected = 1; break; }
        }
        if (rejected && check < r_u16(owner + 0x2EE)) continue;
        value = distances[index * 2];
        if ((sint32)value < 0) value = 0 - value;
        if (best.kind == XPORT_MEMORY_REF_GUEST) w_u32(best.guest_address, value);
        else memcpy(best.host_pointer, &value, sizeof(value));
        /* legacy repair: write produced XYZ only, preserving the destination point padding */
        words[0] = (uint16)candidate_point.vx | ((uint32)(uint16)candidate_point.vy << 16);
        coordinate = (uint16)candidate_point.vz;
        if (point.kind == XPORT_MEMORY_REF_GUEST) {
            resource_swl_swr(point.guest_address, words[0]);
            w_u16(point.guest_address + 4, coordinate);
        } else {
            memcpy(point.host_pointer, words, sizeof(words[0]));
            memcpy((uint8 *)point.host_pointer + 4, &coordinate, sizeof(coordinate));
        }
        words[0] = resource_lwl_lwr(plane + 4);
        words[1] = resource_lwl_lwr(plane + 8);
        if (normal.kind == XPORT_MEMORY_REF_GUEST) {
            resource_swl_swr(normal.guest_address, words[0]);
            resource_swl_swr(normal.guest_address + 4, words[1]);
        } else memcpy(normal.host_pointer, words, sizeof(words));
        value = r_u32(plane);
        hit = 1;
        if (flags.kind == XPORT_MEMORY_REF_GUEST) w_u32(flags.guest_address, value);
        else memcpy(flags.host_pointer, &value, sizeof(value));
    }
    if (hit) {
        matrix = owner + 0x340;
        a = r_u32(matrix); b = r_u32(matrix + 4);
        xport_gte_write_control(0, a); xport_gte_write_control(1, b);
        a = r_u32(matrix + 8); b = r_u32(matrix + 12); value = r_u32(matrix + 16);
        xport_gte_write_control(2, a); xport_gte_write_control(3, b); xport_gte_write_control(4, value);
        a = r_u32(matrix + 20); b = r_u32(matrix + 24);
        xport_gte_write_control(5, a); value = r_u32(matrix + 28);
        xport_gte_write_control(6, b); xport_gte_write_control(7, value);
        if (point.kind == XPORT_MEMORY_REF_GUEST) {
            value = r_u32(point.guest_address); xport_gte_write_data(0, value);
            value = r_u32(point.guest_address + 4); xport_gte_write_data(1, value);
        } else {
            memcpy(&value, point.host_pointer, sizeof(value)); xport_gte_write_data(0, value);
            memcpy(&coordinate, (const uint8 *)point.host_pointer + 4, sizeof(coordinate));
            xport_gte_write_data(1, coordinate);
        }
        xport_gte_execute(0x480012);
        position[0] = xport_gte_read_data(25);
        position[1] = xport_gte_read_data(26);
        position[2] = xport_gte_read_data(27);
        if (normal.kind == XPORT_MEMORY_REF_GUEST) {
            value = r_u32(normal.guest_address); xport_gte_write_data(0, value);
            value = r_u32(normal.guest_address + 4); xport_gte_write_data(1, value);
        } else {
            memcpy(&value, normal.host_pointer, sizeof(value)); xport_gte_write_data(0, value);
            memcpy(&value, (const uint8 *)normal.host_pointer + 4, sizeof(value)); xport_gte_write_data(1, value);
        }
        xport_gte_execute(0x486012);
        if (point.kind == XPORT_MEMORY_REF_GUEST) {
            w_u16(point.guest_address, position[0]);
            w_u16(point.guest_address + 2, position[1]);
            w_u16(point.guest_address + 4, position[2]);
        } else {
            components[0] = (uint16)position[0]; components[1] = (uint16)position[1]; components[2] = (uint16)position[2];
            memcpy(point.host_pointer, components, sizeof(components));
        }
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        if (normal.kind == XPORT_MEMORY_REF_GUEST) {
            w_u16(normal.guest_address, x); w_u16(normal.guest_address + 2, y); w_u16(normal.guest_address + 4, z);
        } else {
            components[0] = (uint16)x; components[1] = (uint16)y; components[2] = (uint16)z;
            memcpy(normal.host_pointer, components, sizeof(components));
        }
    }
    free(distances);
    return hit;
}
