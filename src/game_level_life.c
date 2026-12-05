#include "batch.h"
#include "game_draft_signatures.h"
#include "game_level_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *tsp_filename_native(uint32 resource, sint32 number)
{
    const char *prefix = tsp_prefix_native(resource);
    size_t length = strlen(prefix), capacity = length + 16;
    char *filename;
    if (capacity < length)
    {
        draft_fail_fast("TSP filename size overflow", resource);
        return NULL;
    }
    filename = malloc(capacity);
    if (!filename)
    {
        draft_fail_fast("TSP filename allocation failed", resource);
        return NULL;
    }
    if (snprintf(filename, capacity, "%s%d.tsp", prefix, (int)number) < 0)
    {
        free(filename);
        draft_fail_fast("TSP filename formatting failed", resource);
        return NULL;
    }
    return filename;
}

void sub_80053AC0(void)
{
    uint32 resource, count, row = 0, entry, value, total, frame, table, current;
    FUNCTION_MARKER(0x80053AC0, "LEVEL.BIN");
    resource = r_u32(0x8009CC64); count = r_u32(resource + 0xD8);
    if (!count) return;
    do
    {
        entry = resource + 0xDC + row * 20;
        if (r_u32(entry))
        {
            value = r_u32(entry + 16) - 1; w_u32(entry + 16, value);
            if ((sint32)value <= 0)
            {
                frame = r_u32(entry + 8); total = r_u32(entry); ++frame; w_u32(entry + 8, frame);
                if (frame >= total) w_u32(entry + 8, 0);
                frame = r_u32(entry + 8); table = r_u32(entry + 4);
                value = r_u8(table + (frame << 2) + 3); w_u32(entry + 16, value);
                frame = r_u32(entry + 8); value = r_u32(table + (frame << 2)); w_u32(entry + 12, value);
            }
        }
        current = r_u32(0x8009CC64); count = r_u32(current + 0xD8); ++row;
    } while (row < count);
}

void sub_80053C00(uint32 object)
{
    FUNCTION_MARKER(0x80053C00, "LEVEL.BIN");

    sub_80053AC0();
}

void level_sub_80082E88(uint32 object)
{
    FUNCTION_MARKER(0x80082E88u, "LEVEL.BIN");

    /* original callback is empty */
}

void level_sub_8006B8F0(uint32 object)
{
    uint32 flags, owner, definition, retained, callback;
    sint32 type;
    FUNCTION_MARKER(0x8006B8F0u, "LEVEL.BIN");
    if (!object) return;
    flags = r_u32(object + 12u); if (flags & 0x80000u) return;
    owner = r_u32(object + 28u); w_u32(object + 12u, flags | 0x80000u);
    if (owner) {
        retained = (flags >> 29) & 1u; definition = r_u32(owner + 4u); type = (sint32)r_u32(definition + 12u);
        if (type == 2 || type == 3 || type == 6) { if (r_u32(definition + 48u) & 8u) retained = 0u; }
        else retained = 0u;
        if (retained) { owner = r_u32(object + 28u); w_u32(owner, r_u32(owner) | 2u); }
        owner = r_u32(object + 28u); w_u32(owner, r_u32(owner) & 0xFFFFFFFEu);
    }
    level_sub_80042524(object);
    level_sub_8006B89C(object);
    level_sub_8006DA50(object);
    callback = r_u32(object + 900u); if (callback) level_object_destroy_native(callback, object);
}

void sub_8004F488(uint32 object)
{
    uint32 state = r_u32(object + 904), value, first, second, third, index, destination;
    FUNCTION_MARKER(0x8004F488, "LEVEL.BIN");
    value = r_u32(state + 4);
    if ((sint32)value > 0) {
        --value; w_u32(state + 4, value);
        if (!value && (r_u32(state) & 1)) w_u32(object + 880, 0x8004F670);
        return;
    }
    if ((sint32)r_u32(state + 8) > 0) {
        if (r_u32(state) & 1) {
            value = r_u8(state + 24); first = r_u8(state + 16); second = r_u8(state + 18); third = r_u8(state + 20);
            w_u8(state + 24, value + first);
            value = r_u8(state + 25); first = r_u8(state + 26);
            w_u8(state + 25, value + second); w_u8(state + 26, first + third);
        }
        if (r_u32(state) & 4) {
            value = r_u32(state + 108); first = r_u32(state + 112);
            value -= first; w_u32(state + 108, value);
            if ((sint32)value < 0) value = 0;
            w_u32(state + 108, value);
        }
        w_u32(state + 8, r_u32(state + 8) - 1); return;
    }
    for (index = 0; index < 6; ++index) {
        value = r_u32(0x8009C83C); if (index >= 3) value = 1 - value;
        destination = state + value * 40 + 32 + index % 3;
        value = r_u8(state + 24 + index % 3); w_u8(destination, value);
    }
    value = r_u32(state + 12);
    if ((sint32)value > 0) w_u32(state + 12, value - 1);
    else level_sub_8006B8F0(object);
}

void sub_8004CEE4(uint32 object, uint32 material, uint32 matrix, uint32 records, uint32 count, uint32 camera_mode)
{
    uint32 record, index, axis, first_index, second_index, first, second;
    uint32 vertices, quaternion, actor, state, bias, packed0, packed1, words[8];
    uint32 products[3][3], radius, coordinate, value;
    uint16 point[3], offset[3], rotation[9];
    sint32 qx, qy, qz, qw, a, b, bound;
    FUNCTION_MARKER(0x8004CEE4, "LEVEL.BIN");
    count &= 0xFFFF;
    for (index = 0, record = records; index < count; ++index, record += 72) {
        if (!r_u32(record + 0x18)) continue;
        first_index = r_u16(record + 0x1C);
        second_index = r_u16(record + 0x1E);
        if (first_index == 0xFFFE) {
            actor = r_u32(0x8009D638);
            point[0] = r_u16(record + 0x40);
            state = r_u32(actor + 0x388);
            value = r_u16(record + 0x42);
            bias = r_u16(state + 0x94);
            point[1] = (uint16)(value + bias);
            point[2] = r_u16(record + 0x44);
        } else if (first_index == 0xFFFF) {
            point[0] = r_u16(record + 0x40);
            point[1] = r_u16(record + 0x42);
            point[2] = r_u16(record + 0x44);
        } else {
            if (r_u32(material + 0x84)) {
                offset[0] = offset[1] = offset[2] = 0;
                vertices = r_u32(material + 0x94);
                first = vertices + first_index * 8;
                second = vertices + second_index * 8;
                quaternion = 0;
                if (r_u32(record + 0x40) || r_s16(record + 0x44)) quaternion = r_u32(material + 0x88);
                if (quaternion) {
                    quaternion += first_index * 8;
                    packed0 = r_u32(quaternion);
                    packed1 = r_u32(quaternion + 4);
                    qx = (sint16)packed0;
                    qy = (sint16)(packed0 >> 16);
                    qz = (sint16)packed1;
                    qw = (sint16)(packed1 >> 16);
                    xport_gte_write_control(0, ((uint32)qw << 16) | (uint16)qx);
                    value = ((uint32)qy << 16) | (uint16)qz;
                    xport_gte_write_control(1, value);
                    xport_gte_write_control(3, value);
                    xport_gte_write_control(2, ((uint32)qw << 16) | (uint16)(-qz));
                    xport_gte_write_control(4, -qx);
                    xport_gte_write_data(0, ((uint32)qw << 17) | (uint16)(qx * 2));
                    xport_gte_write_data(1, 0);
                    xport_gte_execute(0x486012);
                    products[0][0] = xport_gte_read_data(25);
                    products[0][1] = xport_gte_read_data(26);
                    products[0][2] = xport_gte_read_data(27);
                    xport_gte_write_data(0, (uint16)(qy * 2));
                    xport_gte_write_data(1, qw * 2);
                    xport_gte_execute(0x486012);
                    products[1][0] = xport_gte_read_data(25);
                    products[1][1] = xport_gte_read_data(26);
                    products[1][2] = xport_gte_read_data(27);
                    xport_gte_write_data(0, (0u - ((uint32)qy << 1)) << 16);
                    xport_gte_write_data(1, qx * 2);
                    xport_gte_execute(0x486012);
                    products[2][0] = xport_gte_read_data(25);
                    products[2][1] = xport_gte_read_data(26);
                    rotation[0] = (uint16)(products[0][0] - 0x1000);
                    rotation[1] = (uint16)products[1][0];
                    rotation[2] = (uint16)products[2][0];
                    rotation[3] = (uint16)products[0][1];
                    rotation[4] = (uint16)(products[1][1] - 0x1000);
                    rotation[5] = (uint16)products[2][1];
                    rotation[6] = (uint16)products[0][2];
                    rotation[7] = (uint16)products[1][2];
                    rotation[8] = (uint16)((((qw * qw) >> 12) + ((qz * qz) >> 12)) * 2 - 0x1000);
                    for (axis = 0; axis < 4; ++axis) xport_gte_write_control(axis, rotation[axis * 2] | ((uint32)rotation[axis * 2 + 1] << 16));
                    xport_gte_write_control(4, rotation[8]);
                    xport_gte_write_control(5, 0);
                    xport_gte_write_control(6, 0);
                    xport_gte_write_control(7, 0);
                    xport_gte_write_data(0, r_u32(record + 0x40));
                    xport_gte_write_data(1, r_u32(record + 0x44));
                    xport_gte_execute(0x480012);
                    offset[0] = (uint16)xport_gte_read_data(25);
                    offset[1] = (uint16)xport_gte_read_data(26);
                    offset[2] = (uint16)xport_gte_read_data(27);
                }
                for (axis = 0; axis < 3; ++axis) {
                    a = r_s16(first + axis * 2);
                    b = r_s16(second + axis * 2);
                    point[axis] = (uint16)(offset[axis] + ((a + b) >> 1));
                }
            } else {
                vertices = r_u32(record + 0x18);
                vertices = r_u32(vertices + 0x2C);
                first = vertices + first_index * 8;
                second = vertices + second_index * 8;
                for (axis = 0; axis < 3; ++axis) {
                    a = r_s16(first + axis * 2);
                    b = r_s16(second + axis * 2);
                    point[axis] = (uint16)((a + b) >> 1);
                }
            }
            if (camera_mode) {
                actor = r_u32(0x8009D638);
                state = r_u32(actor + 0x388);
                bias = r_u16(state + 0x94);
                point[1] = (uint16)(point[1] + bias);
            }
        }
        words[0] = r_u32(matrix);
        words[1] = r_u32(matrix + 4);
        xport_gte_write_control(0, words[0]);
        xport_gte_write_control(1, words[1]);
        words[2] = r_u32(matrix + 8);
        words[3] = r_u32(matrix + 12);
        words[4] = r_u32(matrix + 16);
        xport_gte_write_control(2, words[2]);
        xport_gte_write_control(3, words[3]);
        xport_gte_write_control(4, words[4]);
        words[5] = r_u32(matrix + 20);
        words[6] = r_u32(matrix + 24);
        xport_gte_write_control(5, words[5]);
        words[7] = r_u32(matrix + 28);
        xport_gte_write_control(6, words[6]);
        xport_gte_write_control(7, words[7]);
        xport_gte_write_data(0, point[0] | ((uint32)point[1] << 16));
        xport_gte_write_data(1, point[2]);
        xport_gte_execute(0x480012);
        w_u32(record + 0x20, xport_gte_read_data(25));
        w_u32(record + 0x24, xport_gte_read_data(26));
        w_u32(record + 0x28, xport_gte_read_data(27));
        for (axis = 0; axis < 3; ++axis) {
            radius = (uint32)(sint32)r_s16(record + 0x34);
            coordinate = r_u32(record + 0x20 + axis * 4);
            bound = r_s16(object + 0x308 + axis * 2);
            value = coordinate - radius;
            if (bound < (sint32)value) value = (uint32)bound;
            w_u16(object + 0x308 + axis * 2, value);
        }
        for (axis = 0; axis < 3; ++axis) {
            radius = (uint32)(sint32)r_s16(record + 0x34);
            coordinate = r_u32(record + 0x20 + axis * 4);
            bound = r_s16(object + 0x30E + axis * 2);
            value = coordinate + radius;
            if ((sint32)value <= bound) value = (uint32)bound;
            w_u16(object + 0x30E + axis * 2, value);
        }
    }
}

void sub_8004D43C(uint32 object)
{
    MATRIX native_matrix = {0};
    uint32 rotation[3];
    uint32 matrix, use_native, count, camera_mode, material, records, words[8];
    uint32 x, y, z;
    sint32 bone;
    FUNCTION_MARKER(0x8004D43C, "LEVEL.BIN");
    bone = r_s16(object + 0x2EA);
    if (bone == -1) {
        use_native = r_u32(object + 0xC) & 1;
        if (use_native) {
            rotation[0] = 0;
            rotation[1] = r_u32(object + 0x22C);
            rotation[2] = r_u32(object + 0x230);
            level_scaled_matrix_inputs_native(object + 0x20C, rotation, object + 0x270, &native_matrix);
            memcpy(words, &native_matrix, sizeof(words));
        }
        matrix = object + 0x340;
        if (!use_native) {
            words[0] = r_u32(matrix);
            words[1] = r_u32(matrix + 4);
        }
        xport_gte_write_control(0, words[0]);
        xport_gte_write_control(1, words[1]);
        if (!use_native) {
            words[2] = r_u32(matrix + 8);
            words[3] = r_u32(matrix + 12);
            words[4] = r_u32(matrix + 16);
        }
        xport_gte_write_control(2, words[2]);
        xport_gte_write_control(3, words[3]);
        xport_gte_write_control(4, words[4]);
        if (!use_native) {
            words[5] = r_u32(matrix + 20);
            words[6] = r_u32(matrix + 24);
        }
        xport_gte_write_control(5, words[5]);
        if (!use_native) words[7] = r_u32(matrix + 28);
        xport_gte_write_control(6, words[6]);
        xport_gte_write_control(7, words[7]);
        xport_gte_write_data(0, r_u32(object + 0x2D8));
        xport_gte_write_data(1, r_u32(object + 0x2DC));
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        w_u16(object + 0x2E0, x);
        w_u16(object + 0x2E2, y);
        w_u16(object + 0x2E4, z);
    } else level_sub_8008E354(object, (uint32)bone, object + 0x2E0, 0, 0);
    if (r_u16(object + 0x36)) {
        count = r_u16(object + 0x36);
        w_u16(object + 0x308, 0x8001);
        w_u16(object + 0x30A, 0x8001);
        w_u16(object + 0x30C, 0x8001);
        w_u16(object + 0x30E, 0x7FFF);
        w_u16(object + 0x310, 0x7FFF);
        w_u16(object + 0x312, 0x7FFF);
        camera_mode = r_u32(object + 0xC) & 1;
        material = r_u32(object + 0x100);
        records = r_u32(object + 0x304);
        sub_8004CEE4(object, material, object + 0x340, records, count, camera_mode);
    }
}
void sub_80066290(void)
{
    FUNCTION_MARKER(0x80066290u, "LEVEL.BIN");
    if (r_u32(0x8009D5ACu)) w_u32(0x8009D5ACu, 0u);
    sub_8006685C();
    w_u32(0x8009D5BCu, 0u);
    w_u32(0x8009D5B8u, 0u);
}

void level_sub_8008A634(void)
{
    uint32 index = 0u;
    FUNCTION_MARKER(0x8008A634u, "LEVEL.BIN");
    while ((sint32)index < (sint32)r_u32(0x8009F888u)) {
        sub_80036E44(r_u32(0x8009F88Cu + index * 8u));
        ++index;
    }
    w_u32(0x8009F888u, 0u);
}

void sub_80061D08(uint32 player, uint32 mode)
{
    uint32 state, count, configured, mission, level, value;
    FUNCTION_MARKER(0x80061D08, "LEVEL.BIN");

    state = r_u32(player + 0x388);
    sub_80061A2C(player, state);
    w_u32(0x8009A594, 0);
    w_u32(0x8009A590, 0);
    count = r_u16(state + 0x140);
    w_u16(state + 0x142, 0);
    w_u32(state + 0x144, 0);
    w_u32(state + 0x148, 0);
    w_u32(state + 0x14C, 0);
    w_u32(0x8009A598, 0);
    w_u16(state + 0x140, count + 1);
    configured = r_u32(0x80038640);
    w_u32(0x8009A59C, 0);
    if (configured)
    {
        mission = r_u32(0x80038664);
        level = r_u32(0x80038660);
        value = r_u32(0x80038774 + mission * 36 + level * 152);
    }
    else value = 0x800000;
    w_u32(player + 0xF4, value);
    level_sub_8007555C(player);
    sub_8006A76C(player);
}

void level_sub_80074EA8(void)
{
    uint32 index;
    FUNCTION_MARKER(0x80074EA8u, "LEVEL.BIN");
    w_u32(0x8009E280u, 0u);
    w_u32(0x8009E284u, 0u);
    w_u32(0x8009E288u, 0u);
    for (index = 0u; index < 64u; ++index) w_u32(0x8009E390u - index * 4u, 0u);
}

void sub_800540AC(void)
{
    FUNCTION_MARKER(0x800540AC, "LEVEL.BIN");
    w_u32(0x80099070, 0); w_u32(0x80098964, 0); w_u32(0x80098968, 0);
}

void sub_80054580(void)
{
    uint32 index;
    FUNCTION_MARKER(0x80054580, "LEVEL.BIN");
    for (index = 0; index < 4; ++index) sub_80054554(index);
    index = 98;
    do { w_u8(0x80099AB8 + index, 0xFF); --index; } while ((sint32)index >= 0);
}

void level_sub_80075684(void)
{
    uint32 state, record, index;
    sint32 count;
    FUNCTION_MARKER(0x80075684u, "LEVEL.BIN");
    state = r_u32(r_u32(0x8009D648u) + 0x388u);
    count = (sint32)r_u32(state + 16u);
    record = r_u32(state + 20u);
    for (index = 0u; (sint32)index < count; ++index, record += 8u)
        w_u32(record, r_u32(record) & 0xFFFFFFFCu);
}

void level_sub_80075208(void)
{
    uint32 state, record, count, index = 0u;
    sint32 type;
    FUNCTION_MARKER(0x80075208u, "LEVEL.BIN");
    state = r_u32(r_u32(0x8009D648u) + 0x388u);
    count = r_u32(state + 0x10u);
    record = r_u32(state + 0x14u);
    while ((sint32)index < (sint32)count) {
        type = (sint32)r_u32(r_u32(record + 4u) + 12u);
        if (type > 0 && type < 7) sub_800665BC(0u, record);
        ++index;
        count = r_u32(state + 0x10u);
        record += 8u;
    }
}

void sub_80061158(void)
{
    FUNCTION_MARKER(0x80061158u, "LEVEL.BIN");
}

void sub_80052C18(void)
{
    FUNCTION_MARKER(0x80052C18, "LEVEL.BIN");
    w_u32(0x80097FE0, 0xFFFFFFFF);
    w_u32(0x80097FE4, 0);
    w_u8(0x80098184, 0);
}

void level_sub_800888C4(void)
{
    uint32 scene, z;
    sint32 coordinate;
    FUNCTION_MARKER(0x800888C4, "LEVEL.BIN");
    scene = r_u32(0x8009CC64);
    if (r_u32(scene + 0x594)) {
        coordinate = r_s16(scene + 0x594);
        printf_integer_hex_guest(0x8003D420, 38, coordinate, (uint32)coordinate);
        scene = r_u32(0x8009CC64);
        coordinate = r_s16(scene + 0x596);
        printf_integer_hex_guest(0x8003D448, 38, coordinate, (uint32)coordinate);
        scene = r_u32(0x8009CC64);
        w_u16(0x800B7AF0, 0);
        w_u16(0x800B7AF0 + 2, r_u16(scene + 0x594));
        z = r_u16(scene + 0x596);
        w_u32(0x8009EC68, 1);
        w_u16(0x800B7AF0 + 4, z);
        level_sub_80088170();
    } else {
        printf_no_arguments_guest(0x8003D470, 50);
    }
    level_sub_80088744(0x8009EC94, 255);
}

void level_sub_80088980(void)
{
    uint32 scene, packet = 0x800B7850, group, index, red, green, blue, y;
    FUNCTION_MARKER(0x80088980, "LEVEL.BIN");
    scene = r_u32(0x8009CC64);
    red = r_u8(scene + 0x58C);
    w_u8(0x800B7A91, red);
    green = r_u8(scene + 0x58E);
    w_u8(0x800B7A92, green);
    blue = r_u8(scene + 0x58D);
    w_u8(0x800B7A94, red >> 1);
    w_u8(0x800B7A95, green >> 1);
    w_u8(0x800B7A93, blue);
    w_u8(0x800B7A96, blue >> 1);
    for (group = 0; group < 2; ++group) {
        y = 210;
        for (index = 0; index < 8; ++index, packet += 36, y -= 30) {
            w_u16(packet + 10, y);
            w_u16(packet + 18, y);
            w_u8(packet + 3, 8);
            w_u8(packet + 7, 0x38);
            w_u16(packet + 8, 0);
            w_u16(packet + 16, 512);
            w_u16(packet + 24, 0);
            w_u16(packet + 26, y + 30);
            w_u16(packet + 32, 512);
            w_u16(packet + 34, y + 30);
        }
    }
}

void sub_80061DE0(void)
{
    uint32 index;
    FUNCTION_MARKER(0x80061DE0u, "LEVEL.BIN");
    w_u32(0x80093C58u, 0xFFFFFFFFu);
    for (index = 0u; index < 100u; ++index) w_u32(0x80096DDCu - index * 128u, 0u);
}

void sub_80053DB0(void)
{
    char *filename;
    uint32 resource, count, index = 0, identifier;
    uint32 source = 0x80099060, destination = 0x80098970;
    FUNCTION_MARKER(0x80053DB0, "LEVEL.BIN");
    resource = r_u32(0x8009CC64); count = r_u32(resource + 0x84);
    w_u32(0x80098984, count);
    if ((sint32)count <= 0) return;
    do
    {
        resource = r_u32(0x8009CC64); identifier = r_u32(source);
        filename = tsp_filename_native(resource, (sint32)identifier);
        tsp_material_load_refs_native(0, xport_host_ref(filename), (uint32)strlen(filename) + 1, index);
        free(filename);
        identifier = r_u32(source); source += 4; ++index;
        w_u32(destination, identifier);
        count = r_u32(0x80098984); destination += 4;
    } while ((sint32)index < (sint32)count);
}

uint32 sub_8004F748(uint32 flags, uint32 mode, uint32 duration, uint32 delay,
    uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue, uint32 rectangle)
{
    uint32 object, state, offset, copy, first, second;
    POLY_FT4 *first_packet, *second_packet;
    sint32 divisor, red_step, green_step, blue_step;
    FUNCTION_MARKER(0x8004F748, "LEVEL.BIN");
    red &= 255; green &= 255; blue &= 255;
    end_red &= 255; end_green &= 255; end_blue &= 255;
    object = level_sub_8006B5B8(0, 0x74, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!object) return 0;
    w_u32(object + 8, 50);
    w_u32(object + 12, 0x20000);
    w_u32(object + 16, 0x203);
    w_u32(object + 20, 0);
    w_u32(object + 0x36C, 0x8004F488);
    state = r_u32(object + 0x388);
    if (mode) w_u32(object + 0x370, 0);
    else if (flags & 1) w_u32(object + 0x370, 0x8004F670);
    divisor = (sint16)duration;
    if (!divisor) draft_fail_fast("Original fade duration divide trap", 0x8004F844);
    red_step = ((sint32)end_red - (sint32)red) / divisor;
    green_step = ((sint32)end_green - (sint32)green) / divisor;
    blue_step = ((sint32)end_blue - (sint32)blue) / divisor;
    w_u32(object + 0x374, 0);
    w_u32(object + 0x378, 0);
    w_u32(object + 0x384, 0x8006A318);
    w_u32(state, flags); w_u32(state + 4, mode);
    w_u32(state + 8, duration); w_u32(state + 12, delay);
    w_u8(state + 24, red); w_u8(state + 25, green); w_u8(state + 26, blue);
    w_u16(state + 16, red_step); w_u16(state + 18, green_step); w_u16(state + 20, blue_step);
    if (flags & 4) {
        if (!duration) draft_fail_fast("Original fade scale divide trap", 0x8004F934);
        w_u32(state + 108, 0x300000);
        w_u32(state + 112, 0x300000 / duration);
    } else { w_u32(state + 108, 0); w_u32(state + 112, 0); }
    first_packet = psx_addr(state + 28, sizeof(*first_packet));
    SetPolyFT4(first_packet);
    second_packet = psx_addr(state + 68, sizeof(*second_packet));
    SetPolyFT4(second_packet);
    w_u8(state + 32, red); w_u8(state + 33, green); w_u8(state + 34, blue);
    w_u8(state + 72, red); w_u8(state + 73, green); w_u8(state + 74, blue);
    for (copy = 0; copy < 2; ++copy) {
        offset = copy * 40;
        w_u8(state + offset + 40, 252); w_u8(state + offset + 41, 0);
        w_u8(state + offset + 48, 255); w_u8(state + offset + 49, 0);
        w_u8(state + offset + 56, 252); w_u8(state + offset + 57, 3);
        w_u8(state + offset + 64, 255); w_u8(state + offset + 65, 3);
    }
    w_u16(state + 50, GetTPage(0, 1, 960, 0));
    w_u16(state + 90, GetTPage(0, 1, 960, 0));
    SetSemiTrans(first_packet, 1);
    SetSemiTrans(second_packet, 1);
    { uint32 page0 = r_u16(state + 50), page1 = r_u16(state + 90);
      w_u16(state + 50, ((page0 & 0xFF9F) | 0x40));
      w_u16(state + 90, ((page1 & 0xFF9F) | 0x40)); }
    w_u16(state + 42, GetClut(992, 253));
    w_u16(state + 82, GetClut(992, 253));
    for (copy = 0; copy < 2; ++copy) {
        offset = state + copy * 40;
        if (rectangle) {
            w_u16(offset + 36, r_u16(rectangle));
            w_u16(offset + 38, r_u16(rectangle + 2));
            first = r_u16(rectangle); second = r_u16(rectangle + 4);
            w_u16(offset + 44, first + second);
            w_u16(offset + 46, r_u16(rectangle + 2));
            w_u16(offset + 52, r_u16(rectangle));
            first = r_u16(rectangle + 2); second = r_u16(rectangle + 6);
            w_u16(offset + 54, first + second);
            first = r_u16(rectangle); second = r_u16(rectangle + 4);
            w_u16(offset + 60, first + second);
            first = r_u16(rectangle + 2); second = r_u16(rectangle + 6);
            w_u16(offset + 62, first + second);
        } else {
            w_u16(offset + 36, 0); w_u16(offset + 38, 0);
            w_u16(offset + 44, 0); w_u16(offset + 46, 240);
            w_u16(offset + 52, 512); w_u16(offset + 54, 0);
            w_u16(offset + 60, 512); w_u16(offset + 62, 240);
        }
    }
    level_sub_8006B834(object);
    return object;
}

void sub_80054554(uint32 index)
{
    uint32 group = 0x80099098 + index * 0x288;
    FUNCTION_MARKER(0x80054554, "LEVEL.BIN");
    w_u32(group + 0x284, 0); w_u32(group + 0x280, 0);
}

void sub_80061A2C(uint32 player, uint32 state)
{
    uint32 index, count, weapon, record, amount, initial_health, unlimited;
    sint32 first = -1, special = -1;
    FUNCTION_MARKER(0x80061A2Cu, "LEVEL.BIN");
    sub_8006192C();
    initial_health = r_u32(player + 0xF0u);
    w_u32(player + 0x38u, 0u); w_u32(player + 0x3Cu, 0u); w_u32(player + 0x40u, 0u);
    w_u32(player + 0x284u, 0u); w_u32(player + 0xF4u, initial_health);
    level_sub_8007BC0C(player, 1u);
    count = r_u32(0x8009E874u);
    for (index = 0u; (sint32)index < (sint32)count; ++index) {
        weapon = 0x8009E878u + index;
        record = 0x80093640u + r_u8(weapon) * 68u;
        if (r_u16(record + 42u) & 1u) {
            w_u16(record + 6u, 0u);
            w_u16(0x80093648u + r_u8(weapon) * 68u, 0u);
        }
        unlimited = r_u32(0x800386A4u) & 64u;
        amount = r_u16(0x80093648u + r_u8(weapon) * 68u);
        w_u16(state + index * 2u + 94u, (uint16)amount);
        if (!unlimited)
            amount = r_u16(0x80093646u + r_u8(weapon) * 68u);
        w_u16(state + index * 2u + 86u, (uint16)amount);
        amount = r_u16(state + index * 2u + 86u);
        w_u16(state + index * 2u + 102u, 0u);
        if ((sint16)amount != -1) {
            if ((sint16)first == -1) first = (sint32)index;
            if ((sint16)special == -1 && (r_u16(0x8009366Au + r_u8(weapon) * 68u) & 8u))
                special = (sint32)index;
        }
    }
    if ((sint16)special == -1) {
        count = r_u32(0x8009E874u);
        for (index = 0u; (sint32)index < (sint32)count; ++index) {
            if (r_u16(0x8009366Au + r_u8(0x8009E878u + index) * 68u) & 8u) {
                w_u16(state + index * 2u + 86u, 0u);
                break;
            }
        }
    }
    if ((sint16)first == -1) {
        w_u16(state + 86u, 0u); w_u8(state + 84u, 0u);
    } else w_u8(state + 84u, (uint8)first);
    level_sub_8007BD1C(player);
    w_u32(player + 0x38u, r_u32(player + 0x38u) | 0x20000u);
    level_sub_8003FBFC(player);
    level_sub_8003F8F0(player);
    w_u32(player + 0x288u, 1u); w_u32(player + 0x28Cu, 1u); w_u32(player + 0x21Cu, 0u);
    level_sub_8007DD4C(player);
    level_sub_80080240(player, 0u);
}

void level_sub_80088744(uint32 positions, uint32 count)
{
    uint32 random, color = 0x8009EC6C, output = 0x8009F48C, step, index, bias, square, angle, root, product;
    sint32 y, cosine, sine;
    FUNCTION_MARKER(0x80088744, "LEVEL.BIN");
    random = sub_8001552C();
    step = (random >> 12) & 7;
    count &= 0xFFFF;
    for (index = 0; index < count; ++index, output += 4, positions += 8) {
        color += step;
        w_u8(output, r_u8(color));
        w_u8(output + 1, r_u8(color + 1));
        step = (step + 1) & 7;
        w_u8(output + 2, r_u8(color + 2));
        random = sub_8001552C();
        bias = r_u8(r_u32(0x8009CC64) + 0x58F);
        y = (sint16)(0 - ((bias << 8) + ((random * 0x5FFF) >> 15)));
        square = (0x6FFF - y) * (y + 0x6FFF);
        w_u16(positions + 2, y);
        random = sub_8001552C();
        angle = (random >> 3) & 0xFFFF;
        root = SquareRoot0PSX(square, 0x8003440C);
        cosine = rcos(angle);
        sine = rsin(angle);
        product = root * (uint32)cosine;
        w_u16(positions, (sint32)product >> 12);
        product = root * (uint32)sine;
        w_u16(positions + 4, (sint32)product >> 12);
    }
}

void sub_8006192C(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8006192Cu, "LEVEL.BIN");
    for (index = 0u; index < 27u; ++index) w_u32(0x80039CA8u + index * 4u, 0u);
    for (index = 0u; index < 13u; ++index) w_u16(0x800939A0u - index * 68u, 0u);
}

uint32 level_sub_8003FBFC(uint32 player)
{
    uint32 matched = 0, controller = 0, value, flags, stream, state, model_state, index, offset;
    uint32 entry, conditions, edge, mask, held, cursor, opcode, target;
    FUNCTION_MARKER(0x8003FBFC, "LEVEL.BIN");
    if (r_u32(player + 0xC) & 1) controller = r_u8(r_u32(player + 0x388) + 0x152);
    if (r_s32(player + 0x44) > 0) {
        flags = r_u32(player + 0x38); value = r_u32(player + 0x44);
        w_u32(player + 0x38, flags & 0xFFFFF9FF); w_u32(player + 0x44, value - 1);
    }
    if (r_s32(player + 0x48) > 0) {
        flags = r_u32(player + 0x38); value = r_u32(player + 0x48);
        w_u32(player + 0x38, flags & 0xFFE7FE1F); w_u32(player + 0x48, value - 1);
    }
    for (stream = 0; stream < 2; ++stream) {
        state = player + 0x104 + stream * 116;
        if (!r_u32(state + 16)) continue;
        model_state = r_u32(player + 0x100) + 0x5C;
        offset = 0;
        for (index = 0; index < r_u32(player + 0x1EC); ++index, offset += 60) {
            entry = r_u32(state + 32) + offset;
            conditions = r_u32(entry);
            if (!conditions) {
                if (matched) break;
                continue;
            }
            edge = (r_u32(entry + 4) & 0xC0) != 0;
            if ((conditions & 1) && !sub_8004D590(controller, r_u32(entry + 8), edge, 0)) continue;
            if ((conditions & 2) && edge) {
                entry = r_u32(state + 32) + offset;
                mask = r_u32(entry + 12);
                held = r_u32(0x80093B7C + controller * 4) & mask;
                if (held) continue;
                if (!(r_u32(0x80093B84 + controller * 4) & mask)) continue;
            }
            if (conditions & 4) {
                entry = r_u32(state + 32) + offset;
                mask = r_u32(entry + 16); value = r_u32(player + 0x38);
                if ((mask & value) != mask) continue;
            }
            if (conditions & 8) {
                entry = r_u32(state + 32) + offset;
                value = r_u32(player + 0x38); mask = r_u32(entry + 20);
                if (mask & value) continue;
            }
            if (conditions & 0x10) {
                entry = r_u32(state + 32) + offset;
                mask = r_u32(entry + 24); value = r_u32(player + 0x3C);
                if ((mask & value) != mask) continue;
            }
            if (conditions & 0x20) {
                entry = r_u32(state + 32) + offset;
                value = r_u32(player + 0x3C); mask = r_u32(entry + 28);
                if (mask & value) continue;
            }
            if (conditions & 0x40) {
                entry = r_u32(state + 32) + offset;
                mask = r_u32(entry + 32); value = r_u32(player + 0x40);
                if ((mask & value) != mask) continue;
            }
            if (conditions & 0x80) {
                entry = r_u32(state + 32) + offset;
                value = r_u32(player + 0x40); mask = r_u32(entry + 36);
                if (mask & value) continue;
            }
            entry = r_u32(state + 32) + offset;
            cursor = entry + 40;
            opcode = r_u8(entry + 43);
            if (opcode == 0x26) {
                target = r_u32(state + 16);
                value = r_u16(entry + 40);
                target = r_u32(target + 12);
                w_u16(state + 24, 0xFFFF); w_u16(state + 28, 0); w_u16(state + 30, 0);
                w_u32(state + 20, target + (value << 2));
            } else if (opcode != 0x38) {
                level_script_step_native(xport_host_ref(&cursor), player, state, model_state, 0, stream);
            }
            matched = 1;
            break;
        }
    }
    return matched;
}

void level_sub_8007DD4C(uint32 player)
{
    uint32 state, value, weapon, record, enabled, sound_flags, model, identity;
    sint32 slot, bank, sample;
    FUNCTION_MARKER(0x8007DD4Cu, "LEVEL.BIN");
    state = r_u32(player + 0x388u);
    if (r_u32(state) & 0x200040u) {
        value = r_u32(state + 0xA4u) >> 2;
        w_u32(state + 0xA4u, value);
        if (value < 400u) w_u32(state + 0xA4u, 400u);
        if (r_u32(0x800AA168u) != 250u) w_u32(0x800AA168u, 250u);
        w_u32(state, r_u32(state) & 0xFFDFFFBFu);
    }
    w_u32(state, r_u32(state) & 0xFFFFFFDFu);
    slot = (sint8)r_u8(state + 84u);
    w_u8(state + 85u, r_u8(0x8009E878u + (uint32)slot));
    sub_8006B234(r_u32(player + 0x100u), player, 0u);
    weapon = r_u8(state + 85u);
    record = 0x80093640u + weapon * 68u;
    w_u16(state + 0x156u, r_u16(record + 40u));
    w_u32(state + 64u, (uint32)(sint32)(sint16)r_u16(record + 4u));
    model = r_u32(player + 0x100u);
    identity = r_u32(record);
    level_sub_8006B1C4(model, identity, 0x147u, player);
    level_sub_8003F454(player, 2, 1u, 0u);
    level_sub_8003F8F0(player);
    level_sub_80046574(player);
    slot = (sint8)r_u8(state + 84u);
    enabled = 0u;
    if (!r_u16(state + (uint32)slot * 2u + 102u)) {
        weapon = r_u8(0x8009E878u + (uint32)slot);
        enabled = (r_u16(0x8009366Au + weapon * 68u) & 1u) == 0u;
    }
    sub_8005C97C(player, 16u, enabled);
    level_sub_8004249C(player, 10u);
    record = 0x80093640u + r_u8(state + 85u) * 68u;
    sound_flags = (r_u16(record + 42u) >> 3) & 2u;
    sample = (sint16)r_u16(record + 24u);
    if (sample >= 0) {
        bank = (sint16)r_u16(record + 26u);
        if (bank < 0) bank = (sint16)r_u16(r_u32(r_u32(player + 0x100u) + 8u) + 200u);
        level_sub_80041CE8((uint32)bank, sample, player, 0x10000u,
            0u, 0x8000u, 0x3334u, 0u, 0u, 0u, sound_flags);
    }
    sub_8005C97C(player, 17u, 0u);
    value = r_u32(state);
    w_u32(state + 0x13Cu, 0u);
    if (value & 2u) w_u32(player + 0x2D4u, 0x500000u);
    record = 0x80093640u + r_u8(state + 85u) * 68u;
    level_sub_8006DCAC(state + 0x1D4u, player, 0u, (uint32)r_u16(record + 52u), record + 54u);
    w_u32(r_u32(player + 0x304u) + 16u, 0x50000u);
    w_u32(r_u32(player + 0x304u) + 20u, 0x50000u);
}

void level_sub_80080240(uint32 object, uint32 delta)
{
    uint32 state, total, amount, record;
    sint32 weapon;
    FUNCTION_MARKER(0x80080240u, "LEVEL.BIN");
    state = r_u32(r_u32(0x8009D654u) + 0x388u);
    if (!delta) return;
    total = r_u32(0x80039CB8u) + delta;
    amount = r_u16(state + 0x142u) + delta;
    w_u16(state + 0x142u, (uint16)amount);
    w_u32(0x80039CB8u, total);
    if ((sint16)amount < 0) { w_u32(0x80039CB8u, 0u); w_u16(state + 0x142u, 0u); }
    weapon = (sint16)r_u16(object + 0x3CAu);
    if (weapon == -1) {
        if (!(r_u32(object + 12u) & 1u)) return;
        weapon = r_u8(state + 85u);
    } else if (weapon >= 13) return;
    record = 0x80093670u + (uint32)weapon * 68u;
    w_u16(record, (uint16)(r_u16(record) + 1u));
}

void sub_8006B234(uint32 instance, uint32 object, uint32 deferred)
{
    uint32 index, offset, data, allocation, flags, type;
    FUNCTION_MARKER(0x8006B234, "LEVEL.BIN");
    if (!instance) return;
    if (object && r_u16(object + 0x36)) {
        index = 0;
        offset = 0;
        do {
            data = r_u32(object + 0x304);
            allocation = r_u32(data + offset + 0x3C);
            ++index;
            sub_8006B234(allocation, 0, 2);
            offset += 0x48;
        } while ((sint32)index < (sint32)r_u16(object + 0x36));
    }
    flags = r_u32(instance + 4);
    if (flags & 8) {
        data = r_u32(instance + 8);
        w_u32(instance + 4, flags & 0xFFFFFFF7);
        w_u32(data + 0x1C, 0);
    }
    /* the original reads guest address 8 even when the recursive owner is zero */
    type = r_u32(object + 8);
    if (type == 0x1402 || type == 0x1405) {
        allocation = r_u32(instance);
        sub_8008ECA0(allocation, deferred);
    } else {
        allocation = r_u32(instance);
        if (allocation) sub_8008A4F8(r_u32(instance), deferred);
        w_u32(instance, 0);
    }
}

uint32 level_sub_8006B1C4(uint32 instance, uint32 identity, uint32 flags, uint32 object)
{
    uint32 index, material;
    FUNCTION_MARKER(0x8006B1C4, "LEVEL.BIN");
    index = level_sub_8006A910(identity);
    if ((sint32)index < 0) {
        w_u32(instance, 0);
        return 0;
    }
    material = level_sub_8006A8FC(index);
    return level_sub_8006A96C(instance, material, flags, object);
}

void level_sub_8004249C(uint32 object, uint32 value)
{
    uint32 channel, record;
    FUNCTION_MARKER(0x8004249Cu, "LEVEL.BIN");
    /* input adapter TODO: retain this initialized four-byte word through the loop */
    
    for (channel = 1u; channel < 24u; ++channel) {
        record = 0x8009115Cu + channel * 52u;
        if (object_handle_equals_refs_native(record + 4u, xport_host_ref(&object), 0)) {
            w_u8(record + 0xFu, 0u);
            w_u8(record + 0x11u, value);
            w_u8(record + 0x12u, value);
        }
    }
}

void level_sub_8006DCAC(uint32 destination, uint32 object, uint32 mode, uint32 kind, uint32 values)
{
    uint32 words[2], index, address, tail, shift, high, low;
    FUNCTION_MARKER(0x8006DCAC, "LEVEL.BIN");
    w_u16(destination, kind);
    w_u16(destination + 2, 0);
    /* retain both unaligned loads before either destination word */
    for (index = 0; index < 2; ++index) {
        address = values + index * 4;
        tail = (address + 3) & 3;
        high = r_masked_u32((address + 3) & 0xFFFFFFFC, (1 << (tail + 1)) - 1);
        shift = (address & 3) * 8;
        low = r_masked_u32(address & 0xFFFFFFFC, (15 << (address & 3)) & 15);
        words[index] = shift ? (low >> shift) | (high << (32 - shift)) : low;
    }
    for (index = 0; index < 2; ++index) {
        address = destination + 4 + index * 4;
        tail = (address + 3) & 3;
        w_masked_u32((address + 3) & 0xFFFFFFFC, words[index] >> (24 - tail * 8), (1 << (tail + 1)) - 1);
        shift = (address & 3) * 8;
        w_masked_u32(address & 0xFFFFFFFC, words[index] << shift, (15 << (address & 3)) & 15);
    }
    level_sub_8006D84C(destination + 0x18, object);
    w_u32(destination + 0x1C, mode);
    level_sub_8006E004(destination + 0x70, 0x3F0, 0x80, 0x1F, 0x1F, 8, 0x3E0, 0xF9, 2, 1);
}

uint32 object_handle_equals_refs_native(uint32 handle, XportMemoryRef object, uint32 peer_overlay)
{
    uint32 invalid, reference, resolved = 0, value;
    if (peer_overlay) invalid = sub_80068A64(handle);
    else invalid = sub_8006D8AC(handle);
    if (!invalid) {
        reference = r_u32(handle);
        if (reference) resolved = r_u32((peer_overlay ? 0x80099460 : 0x8009D678) + (reference & 0xFFFF) * 4);
    }
    if (object.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(object.guest_address);
    else memcpy(&value, object.host_pointer, sizeof(value));
    return value == resolved;
}

uint32 sub_8006D7D0(uint32 handle, uint32 object_view)
{
    FUNCTION_MARKER(0x8006D7D0, "LEVEL.BIN");
    return object_handle_equals_refs_native(handle, xport_guest_ref(object_view), 0);
}

void level_sub_8006E004(uint32 destination, uint32 x, uint32 y, uint32 width,
    uint32 height, uint32 depth, uint32 clut_x, uint32 clut_y, uint32 mode, uint32 enabled)
{
    FUNCTION_MARKER(0x8006E004, "LEVEL.BIN");
    w_u16(destination, 0);
    w_u16(destination + 16, width); w_u16(destination + 2, width);
    w_u16(destination + 6, x); w_u16(destination + 8, y);
    w_u8(destination + 22, 0); w_u8(destination + 23, 0);
    w_u16(destination + 18, height); w_u16(destination + 4, height);
    w_u16(destination + 10, depth); w_u16(destination + 12, clut_x);
    w_u16(destination + 14, clut_y);
    w_u8(destination + 20, mode); w_u8(destination + 21, enabled);
}

void sub_8008A4F8(uint32 allocation, uint32 deferred)
{
    uint32 count;
    FUNCTION_MARKER(0x8008A4F8u, "LEVEL.BIN");
    if (!deferred) { sub_80036E44(allocation); return; }
    count = r_u32(0x8009F888u);
    w_u32(0x8009F88Cu + count * 8u, allocation);
    w_u32(0x8009F890u + count * 8u, deferred);
    w_u32(0x8009F888u, count + 1u);
}

sint32 level_sub_80041AA0(void)
{
    uint32 voice, state;
    FUNCTION_MARKER(0x80041AA0u, "LEVEL.BIN");
    for (voice = 1u; voice < 24u; ++voice) {
        if (r_u8(0x8009115Cu + voice * 52u + 14u)) continue;
        state = r_u8(0x800910D0u + voice);
        if (!state || state == 3u) return (sint32)voice;
    }
    return -1;
}

sint32 level_sub_80041CE8(uint32 bank, sint32 sample, uint32 object, uint32 volume, uint32 volume_random, uint32 pitch, uint32 pitch_random, uint32 state, uint32 priority, uint32 distance, uint32 flags)
{
    uint32 channel, record, scaled, spread, divisor, random, value;
    sint16 left = 0, right = 0;
    FUNCTION_MARKER(0x80041CE8u, "LEVEL.BIN");
    bank &= 0xFFFFu;
    if (bank >= 8u || sample < 0) return -1;
    if (!r_u32(0x80091128u + (bank << 2))) return -1;
    channel = (uint32)level_sub_80041AA0();
    if (channel == 0xFFFFFFFFu) return -1;
    record = 0x8009115Cu + channel * 52u;
    w_u16(record + 0xCu, bank);
    w_u32(record + 8u, (uint32)sample);
    scaled = volume << 7;
    w_u32(record + 0x14u, scaled);
    if ((sint32)scaled > 0xFF0000) w_u32(record + 0x14u, 0xFF0000u);
    w_u32(record + 0x18u, volume);
    w_u32(record + 0x1Cu, volume_random);
    w_u32(record + 0x20u, pitch);
    w_u8(record + 0xEu, priority);
    w_u16(record + 0x28u, 0u);
    w_u32(record + 0x24u, pitch_random);
    w_u8(record + 0x13u, distance);
    if (volume_random) {
        random = sub_8001552C();
        scaled = r_u32(record + 0x14u);
        spread = scaled * volume_random;
        divisor = spread << 1;
        if (!divisor)
            draft_fail_fast("Original sound division BREAK 0x1C00", 0x80041E3Cu);
        if (divisor == 0xFFFFFFFFu && random == 0x80000000u)
            draft_fail_fast("Original sound division BREAK 0x1800", 0x80041E54u);
        value = spread - (uint32)((sint32)random % (sint32)divisor);
        w_u32(record + 0x14u, scaled + value);
    }
    w_u8(record + 0xFu, state);
    w_u8(record + 0x12u, 0u);
    w_u8(record + 0x10u, 0u);
    level_sub_8006D84C(record + 4u, object);
    w_u32(record, flags);
    if (!object || (r_u32(object + 0xCu) & 0x40000000u)) {
        scaled = r_u32(record + 0x14u);
        w_u16(record + 0x2Cu, 0u);
        w_u16(record + 0x2Eu, 0u);
        w_u16(record + 0x30u, 0u);
        value = r_u8(0x800939FEu);
        scaled = (uint32)((sint32)scaled >> 10) * value;
        value = r_u32(record);
        w_u32(record, value | 1u);
        left = (sint16)((sint32)scaled >> 8);
        right = left;
    } else {
        value = r_u16(object + 0x20Eu);
        w_u16(record + 0x2Cu, value);
        value = r_u16(object + 0x212u);
        w_u16(record + 0x2Eu, value);
        value = r_u16(object + 0x216u);
        w_u16(record + 0x30u, value);
        sound_pan_refs_native(channel, xport_host_ref(&left), xport_host_ref(&right), (sint32)distance);
        if (!left && !right) {
            right = 1;
            left = 1;
        }
    }
    level_sub_80041B04(bank, sample, channel, left, right, pitch, pitch_random);
    return channel;
}

void level_sub_80041B04(sint32 bank, sint32 sample, uint32 voice, sint32 left, sint32 right, uint32 pitch, uint32 pitch_random)
{
    uint32 bank_index, sample_index, table, value, product, base_pitch, random;
    uint32 cursor, index, offset = 0u, address, flags;
    sint32 sample_number, variation;
    FUNCTION_MARKER(0x80041B04u, "LEVEL.BIN");
    bank_index = (uint32)bank;
    sample_index = (uint32)sample;
    sample_number = sample;
    table = r_u32(0x800910E8u + (bank_index << 2) + 0x20u);
    value = r_u16(table + (sample_index << 1) + 2u);
    if (value < 13u) return;
    SpuSetVoiceVolume((sint32)voice, (sint16)((uint32)left & 0x7FFFu), (sint16)((uint32)right & 0x7FFFu));
    value = (uint32)(sint32)r_s16(0x8009163Cu + (bank_index << 1) + (sample_index << 4));
    product = value * pitch;
    base_pitch = (uint32)((sint32)product >> 16);
    product = base_pitch * pitch_random;
    variation = (sint32)product >> 15;
    if (variation) {
        random = sub_8001552C();
        if (variation == -1 && random == 0x80000000u)
            draft_fail_fast("Original voice pitch division BREAK 0x1800", 0x80041BF8u);
        base_pitch += (uint32)((sint32)product >> 16) - (uint32)((sint32)random % variation);
    }
    SpuSetVoicePitch((sint32)voice, (uint16)base_pitch);
    if (sample_number >= 0) {
        cursor = r_u32(0x800910E8u + (bank_index << 2) + 0x20u);
        index = 0u;
        do {
            value = r_u16(cursor);
            ++index;
            offset += value << 3;
            cursor += 2u;
        } while ((sint32)index <= sample_number);
    }
    address = r_u32(0x800910E8u + (bank_index << 2));
    draft_missing_call(0x80015D38u, voice, address + offset);
    draft_missing_call(0x8001559Cu, voice, 0u, 0u, 0u, 3u, 15u, 1u, 1u, 3u);
    flags = r_u32(0x80090FC8u);
    w_u32(0x80090FC8u, flags | (1u << (voice & 31u)));
    w_u8(0x800910D0u + voice, 1u);
}

static sint32 life_fixed_reduce(uint32 product)
{
    if ((sint32)product < 0) product += 4095u;
    return (sint32)product >> 12;
}

static void sound_relative_position_native(uint32 camera, uint32 position, XportMemoryRef output)
{
    uint32 state, handle, origin, first, second, third, x, y, z;
    uint16 input, dx, dy, dz, coordinates[3];
    sint32 coordinate;
    state = r_u32(camera + 0x388);
    handle = r_u32(state + 12);
    origin = handle ? r_u32(0x8009D678 + (handle & 0xFFFF) * 4) : 0;
    if (origin) {
        handle = r_u32(state + 12);
        origin = handle ? r_u32(0x8009D678 + (handle & 0xFFFF) * 4) : 0;
    } else origin = camera;
    coordinate = r_s16(origin + 0x20E); input = r_u16(position); dx = (uint16)(input - coordinate);
    coordinate = r_s16(origin + 0x212); input = r_u16(position + 2); dy = (uint16)(input - coordinate);
    coordinate = r_s16(origin + 0x216); input = r_u16(position + 4); dz = (uint16)(input - coordinate);
    first = r_u32(state + 0x100); second = r_u32(state + 0x104);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    first = r_u32(state + 0x108); second = r_u32(state + 0x10C); third = r_u32(state + 0x110);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
    xport_gte_write_control(5, 0); xport_gte_write_control(6, 0); xport_gte_write_control(7, 0);
    xport_gte_write_data(0, dx | ((uint32)dy << 16));
    /* vz0 discards the original word's unused upper half */
    xport_gte_write_data(1, dz);
    xport_gte_execute(0x486012);
    x = xport_gte_read_data(9); y = xport_gte_read_data(10); z = xport_gte_read_data(11);
    if (output.kind == XPORT_MEMORY_REF_GUEST) {
        w_u16(output.guest_address, x); w_u16(output.guest_address + 2, y); w_u16(output.guest_address + 4, z);
    } else {
        coordinates[0] = (uint16)x; coordinates[1] = (uint16)y; coordinates[2] = (uint16)z;
        memcpy(output.host_pointer, coordinates, sizeof(coordinates));
    }
}

void level_sub_800427F4(uint32 camera, uint32 position, uint32 output)
{
    FUNCTION_MARKER(0x800427F4, "LEVEL.BIN");
    sound_relative_position_native(camera, position, xport_guest_ref(output));
}

sint32 level_sub_80042998(sint32 distance, sint32 mode)
{
    uint32 multiplier, shift, correction, master;
    sint32 numerator, high, quotient, amount;
    sint64 product;
    FUNCTION_MARKER(0x80042998, "LEVEL.BIN");
    if (distance < 256) distance = 256;
    numerator = (sint32)(((uint32)distance - 256) << 12);
    if (mode == 1) { multiplier = 0x84210843; shift = 12; }
    else if (mode == 2) { multiplier = 0xEA0EA0EB; shift = 13; }
    else if (mode == 3) { multiplier = 0xD20D20D3; shift = 13; }
    else { multiplier = 0x4BDA12F7; shift = 11; }
    product = (sint64)numerator * (sint32)multiplier;
    high = (sint32)(product >> 32);
    correction = (uint32)high;
    if (mode == 1 || mode == 2 || mode == 3) correction += (uint32)numerator;
    quotient = ((sint32)correction >> shift) - (numerator >> 31);
    amount = 4096 - quotient;
    if (amount <= 0) amount = 0;
    master = r_u8(0x800939FE);
    return (sint32)((uint32)amount * master) >> 7;
}

void sound_pan_refs_native(uint32 voice, XportMemoryRef left_out, XportMemoryRef right_out, sint32 mode)
{
    sint16 vector[3];
    uint16 output;
    uint32 depth, base, camera, first_word, second_word;
    sint32 x, y, z, largest, other, last, temporary, distance, magnitude, volume, left, right, scale;
    depth = r_u32(0x8009D320); base = 0x8009D324 + depth;
    first_word = xport_gte_read_control(0); second_word = xport_gte_read_control(1);
    w_u32(base, first_word); w_u32(base + 4, second_word);
    first_word = xport_gte_read_control(2); second_word = xport_gte_read_control(3);
    w_u32(base + 8, first_word); w_u32(base + 12, second_word);
    first_word = xport_gte_read_control(4); second_word = xport_gte_read_control(5);
    w_u32(base + 16, first_word); w_u32(base + 20, second_word);
    first_word = xport_gte_read_control(6); second_word = xport_gte_read_control(7);
    camera = r_u32(0x8009D638);
    w_u32(0x8009D320, depth + 32);
    w_u32(base + 24, first_word); w_u32(base + 28, second_word);
    sound_relative_position_native(camera, 0x80091188 + voice * 52, xport_host_ref(vector));
    depth = r_u32(0x8009D320) - 32; base = 0x8009D324 + depth;
    second_word = r_u32(base + 4); w_u32(0x8009D320, depth);
    first_word = r_u32(base);
    xport_gte_write_control(0, first_word); xport_gte_write_control(1, second_word);
    second_word = r_u32(base + 12); first_word = r_u32(base + 8);
    xport_gte_write_control(2, first_word); xport_gte_write_control(3, second_word);
    second_word = r_u32(base + 20); first_word = r_u32(base + 16);
    xport_gte_write_control(4, first_word); xport_gte_write_control(5, second_word);
    second_word = r_u32(base + 28); first_word = r_u32(base + 24);
    xport_gte_write_control(6, first_word); xport_gte_write_control(7, second_word);
    x = vector[0]; y = vector[1]; z = vector[2];
    largest = x < 0 ? -x : x; other = y < 0 ? -y : y; last = z < 0 ? -z : z;
    if (largest < other) { temporary = largest; largest = other; other = temporary; }
    if (largest < last) { temporary = largest; largest = last; last = temporary; }
    distance = largest + ((other + last) >> 2);
    volume = level_sub_80042998(distance, mode);
    z = vector[2];
    if (z > 400) vector[0] = (sint16)(vector[0] / (z - 400));
    x = vector[0]; magnitude = x < 0 ? -x : x;
    if (magnitude > 1024) {
        if (x > 0) { left = 0; right = volume; }
        else { left = volume; right = 0; }
    } else {
        /* bounded pan factors and volume keep these products within signed32 */
        right = (2048 + x * 2) * volume / 4096;
        left = (2048 - x * 2) * volume / 4096;
    }
    if (!r_u8(0x80093A03)) { right = (left + right) >> 1; left = right; }
    scale = r_s16(0x80091172 + voice * 52);
    right = right * scale / 4096; left = left * scale / 4096;
    output = (uint16)((uint32)left << 6);
    if (left_out.kind == XPORT_MEMORY_REF_GUEST) w_u16(left_out.guest_address, output);
    else memcpy(left_out.host_pointer, &output, sizeof(output));
    output = (uint16)((uint32)right << 6);
    if (right_out.kind == XPORT_MEMORY_REF_GUEST) w_u16(right_out.guest_address, output);
    else memcpy(right_out.host_pointer, &output, sizeof(output));
}

void level_sub_80042AA4(uint32 voice, uint32 left_out, uint32 right_out, sint32 mode)
{
    FUNCTION_MARKER(0x80042AA4, "LEVEL.BIN");
    sound_pan_refs_native(voice, xport_guest_ref(left_out), xport_guest_ref(right_out), mode);
}

void sub_80069D04(void)
{
    uint32 index, first, second;
    FUNCTION_MARKER(0x80069D04, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    w_u32(0x8009D5A8, index - 2);
    first = r_u32(0x800AD264 + ((index - 1) << 3));
    second = r_u32(0x800AD264 + (index << 3));
    sub_80052DC4(first, second);
}

void music_start_current_path_native(void)
{
    char filename[65];
    const char *format;
    uint32 mission, level;
    int length;
    format = r_u32(0x80038658) ? "\\data\\msn%d\\lvl%d\\m%d_%da.vb" : "\\data\\msn%d\\lvl%d\\m%d_%d.vb";
    mission = r_u32(0x800939F4); level = r_u32(0x800939F8);
    /* four signed32 decimal fields require at most sixty-five bytes including nul */
    length = snprintf(filename, sizeof(filename), format, (sint32)mission, (sint32)level, (sint32)mission, (sint32)level);
    music_stream_start_path_native(0, filename, length + 1);
}

void sub_80052DC4(uint32 operation, uint32 value)
{
    uint32 pointer, active;
    FUNCTION_MARKER(0x80052DC4, "LEVEL.BIN");
    switch (operation) {
    case 0:
        pointer = r_u32(0x8009CC64);
        w_u16(pointer + 0xCC, value);
        sub_8001C6D8((sint16)value, 400);
        return;
    case 1:
        if (r_u32(0x8009A60C)) {
            w_u32(0x8009A608, 1);
            return;
        }
        active = r_u32(0x8009CC74);
        w_u32(0x8009CC70, 1);
        if (active) {
            printf("\nWARNING: Tried to reactivate music a second time. Ayo needs to know...\n");
            return;
        }
        w_u32(0x8009CC74, 1);
        sub_8001C698(0x8008A7B8);
        music_start_current_path_native();
        return;
    case 2:
        w_u32(0x80098624, value);
        return;
    case 3:
        w_u32(0x8009C840, r_u32(0x8009C840) | 0x24);
        return;
    case 4:
        sub_8005F068(value);
        return;
    default:
        return;
    }
}

void sub_80069DEC(void)
{
    uint32 index, first, second;
    FUNCTION_MARKER(0x80069DEC, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    w_u32(0x8009D5A8, index - 2);
    first = r_u32(0x800AD264 + (index << 3));
    second = r_u32(0x800AD264 + ((index - 1) << 3));
    sub_8005372C(first, second);
}

void sub_8005372C(uint32 id, uint32 text_id)
{
    uint32 count, index, offset, text;
    FUNCTION_MARKER(0x8005372C, "LEVEL.BIN");
    count = r_u32(0x80098620);
    if ((sint32)count > 0)
    {
        for (index = 0; (sint32)index < (sint32)count; ++index)
        {
            offset = index << 2;
            if (r_u32(0x8009892C + offset) != id) continue;
            w_u32(0x800988DC + offset, 0);
            text = r_u32(0x80098188 + (text_id << 2));
            w_u32(0x80098904 + offset, text);
            w_u32(0x8009892C + offset, id);
            return;
        }
    }
    count = r_u32(0x80098620);
    offset = count << 2;
    w_u32(0x80098620, count + 1);
    w_u32(0x800988DC + offset, 0);
    text = r_u32(0x80098188 + (text_id << 2));
    w_u32(0x80098904 + offset, text);
    w_u32(0x8009892C + offset, id);
}

void sub_80069A74(void)
{
    uint32 index, first, second;
    FUNCTION_MARKER(0x80069A74, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    w_u32(0x8009D5A8, index - 2);
    first = r_u32(0x800AD264 + (index << 3));
    second = r_u32(0x800AD264 + ((index - 1) << 3));
    (void)second;
    sub_80052D70(first);
}

void sub_80052D70(uint32 trigger)
{
    uint32 flags;
    FUNCTION_MARKER(0x80052D70, "LEVEL.BIN");
    flags = r_u32(trigger);
    if (!(flags & 1)) {
        w_u32(trigger, flags | 1);
        level_sub_8007505C(trigger);
    }
}

void level_sub_8007505C(uint32 trigger)
{
    uint32 geometry, value, pending = 0u;
    sint32 type;
    FUNCTION_MARKER(0x8007505Cu, "LEVEL.BIN");
    geometry = r_u32(trigger + 4u);
    type = (sint32)r_u32(geometry + 12u);
    if (type == 2 || type == 6) {
        value = r_u32(geometry + 96u);
        pending = level_sub_80074C54(r_u32(value + 4u), trigger);
    } else if (type == 3) {
        value = r_u32(geometry + 116u);
        pending = level_sub_80074C54(r_u32(value + 4u), trigger);
    } else if (type == 4) pending = level_sub_80074CE8(r_u32(geometry + 96u), trigger);
    if (pending) level_sub_80074EE8(trigger);
}

uint32 level_sub_80074C54(uint32 identity, uint32 trigger)
{
    sint32 resource;
    uint32 material, object;
    FUNCTION_MARKER(0x80074C54u, "LEVEL.BIN");
    resource = (sint32)level_sub_8006A910(identity);
    if (resource < 0) sub_80089B04(2u, 24u);
    material = level_sub_8006A8FC((uint32)resource);
    object = level_sub_8006D6F0(material, trigger);
    if (!object) return 1u;
    level_sub_8006B834(object);
    w_u32(trigger, r_u32(trigger) | 1u); w_u32(object + 28u, trigger);
    sub_800665BC(object, 0u);
    level_sub_80074AD8(object, trigger);
    return 0u;
}

uint32 level_sub_80074CE8(uint32 identity, uint32 trigger)
{
    uint32 object, material;
    sint32 animation;
    FUNCTION_MARKER(0x80074CE8u, "LEVEL.BIN");
    object = level_sub_80083960(trigger, identity, 0xFFFFFFFFu);
    if (!object) return 1u;
    level_sub_80074AD8(object, trigger);
    material = r_u32(object + 0x100u);
    if (material && r_u32(material + 8u)) {
        sub_8006A76C(object);
        animation = (sint16)r_u16(r_u32(r_u32(object + 0x100u) + 8u) + 148u);
        if (animation >= 0) { level_sub_8003F454(object, animation, 1u, 0u); level_sub_8003F8F0(object); }
    }
    level_sub_8006B834(object);
    w_u32(trigger, r_u32(trigger) | 1u); w_u32(object + 28u, trigger);
    sub_800665BC(object, 0u);
    return 0u;
}

void level_sub_80074EE8(uint32 trigger)
{
    uint32 count, index;
    FUNCTION_MARKER(0x80074EE8u, "LEVEL.BIN");
    if (r_u32(0x8009E288u) >= 64u) {
        sub_80089B04(4u, 40u);
        index = r_u32(0x8009E280u);
        w_u32(0x8009E294u + index * 4u, 0u);
        count = r_u32(0x8009E288u);
        w_u32(0x8009E280u, index + 1u); w_u32(0x8009E288u, count - 1u);
    }
    count = r_u32(0x8009E288u); index = r_u32(0x8009E284u);
    w_u32(0x8009E288u, count + 1u);
    w_u32(0x8009E294u + index * 4u, trigger);
    w_u32(0x8009E284u, index + 1u);
    if (index + 1u >= 64u) w_u32(0x8009E284u, index - 63u);
}

void level_sub_8008335C(uint32 identity, uint32 index_out, uint32 resource_out)
{
    uint32 index, row = 0x8009E8E8;
    FUNCTION_MARKER(0x8008335C, "LEVEL.BIN");
    for (index = 0; index < 20; ++index, row += 20) {
        if (r_u32(row) == identity) {
            w_u32(index_out, index);
            w_u32(resource_out, r_u32(row + 4));
            return;
        }
    }
}

static void level_pickup_parameter_refs_native(XportMemoryRef geometry, uint32 state)
{
    uint32 value;
    if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_u8(geometry.guest_address + 0x5C);
    else {
        if (!geometry.host_pointer)
            draft_fail_fast("LEVEL pickup descriptor absent", state);
        value = ((const uint8 *)geometry.host_pointer)[0x5C];
    }
    w_u32(state + 0x14, value);
}

void level_sub_800830B0(uint32 object, uint32 mode, uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x800830B0, "LEVEL.BIN");

    level_pickup_parameter_refs_native(xport_guest_ref(geometry), state);
}

static void level_pickup_initializer_refs_native(uint32 callback, uint32 object, uint32 mode, XportMemoryRef geometry, uint32 state)
{
    switch (callback) {
    case 0x80083058: sub_80083058(object, mode, 0, state); return;
    case 0x800830B0: level_pickup_parameter_refs_native(geometry, state); return;
    case 0x800832B8: sub_800832B8(object, mode, 0, state); return;
    default: draft_fail_fast("LEVEL pickup initializer unavailable", callback);
    }
}

void level_pickup_initialize_native(uint32 callback, uint32 object, uint32 mode, uint8 geometry[100], uint32 state)
{
    level_pickup_initializer_refs_native(callback, object, mode, xport_host_ref(geometry), state);
}

uint32 level_pickup_identity_native(uint32 identity, uint32 *index, uint32 *resource)
{
    uint32 current, row = 0x8009E8E8;
    for (current = 0; current < 20; ++current, row += 20) {
        if (r_u32(row) == identity) {
            *index = current;
            *resource = r_u32(row + 4);
            return 1;
        }
    }
    return 0;
}

uint32 level_pickup_construct_native(XportMemoryRef geometry, uint32 identity, uint32 resource, uint32 mode)
{
    uint32 index, lookup_resource, row, object, value, first, second, material, state, callback, axis;
    uint32 ignored_normal[2];
    sint32 height, delta, dimensions[3], maximum;
    sint16 half;
    /* legacy repair: a missing identity cannot supply a valid table index */
    if (!level_pickup_identity_native(identity, &index, &lookup_resource))
        draft_fail_fast("LEVEL pickup identity absent from constructor table", identity);
    if (resource == 0xFFFFFFFF) resource = lookup_resource;
    row = 0x8009E8E8 + index * 20;
    value = r_u16(row + 8);
    object = level_sub_8006B5B8(3, value, resource, 0x157, 0, 0, 0, 0);
    if (!object) { sub_80089B04(2, 8); return 0; }
    w_u32(object + 8, 0x65); w_u32(object + 0x36C, 0x80082E88);
    w_u32(object + 0xC, 0x47028200); w_u32(object + 0x10, 0x40211); w_u32(object + 0x374, 0);
    w_u32(object + 0x370, 0x8006A5B4); w_u32(object + 0x378, 0);
    value = r_u32(row + 0x10);
    w_u32(object + 0x384, 0x8006A37C); w_u32(object + 0x14, 1); w_u32(object + 0x37C, value);
    for (axis = 0; axis < 3; ++axis) {
        if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_s16(geometry.guest_address + 0x10 + axis * 2);
        else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x10 + axis * 2, sizeof(half)); value = half; }
        w_u32(object + 0x20C + axis * 4, value << 16);
    }
    for (axis = 0; axis < 3; ++axis) {
        if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_s16(geometry.guest_address + 0x18 + axis * 2);
        else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x18 + axis * 2, sizeof(half)); value = half; }
        w_u32(object + 0x228 + axis * 4, value << 16);
    }
    height = (sint16)level_ground_owner_native(object, ignored_normal);
    if (geometry.kind == XPORT_MEMORY_REF_GUEST) delta = r_s16(geometry.guest_address + 0x12);
    else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x12, sizeof(half)); delta = half; }
    delta -= height;
    if (delta < 0) delta = -delta;
    if (delta < 55) {
        if (geometry.kind == XPORT_MEMORY_REF_GUEST) w_u16(geometry.guest_address + 0x12, height);
        else { half = (sint16)height; memcpy((uint8 *)geometry.host_pointer + 0x12, &half, sizeof(half)); }
        w_u32(object + 0x210, (uint32)height << 16);
    }
    first = r_u32(object + 0x100);
    w_u16(object + 0x2EC, 0); w_u16(object + 0x36, 0);
    material = r_u32(first + 8);
    for (axis = 0; axis < 3; ++axis) {
        delta = r_s16(material + 0x7C + axis * 2);
        height = r_s16(material + 0x44 + axis * 2);
        delta -= height;
        if (delta < 0) delta = -delta;
        dimensions[axis] = (sint16)delta;
    }
    maximum = dimensions[0] > dimensions[1] ? dimensions[0] : dimensions[1];
    if (dimensions[2] > maximum) maximum = dimensions[2];
    w_u16(object + 0x2E8, (maximum + 30) >> 1);
    for (axis = 0; axis < 3; ++axis) {
        first = r_u16(material + 0x44 + axis * 2);
        second = (uint32)(dimensions[axis] >> 1);
        w_u16(object + 0x2D8 + axis * 2, first + second);
    }
    if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(geometry.guest_address + 0x58);
    else memcpy(&value, (uint8 *)geometry.host_pointer + 0x58, sizeof(value));
    if (value & 1) {
        value = r_u32(object + 0xC); w_u32(object + 0xC, value | 0x8000);
        if (geometry.kind == XPORT_MEMORY_REF_GUEST) delta = r_s16(geometry.guest_address + 0x5E);
        else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x5E, sizeof(half)); delta = half; }
        w_u32(object + 0x294, delta); w_u32(object + 0x290, delta);
    }
    state = r_u32(object + 0x388);
    w_u32(state, index); w_u32(state + 4, resource); w_u32(state + 8, 900);
    if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(geometry.guest_address + 0x30);
    else memcpy(&value, (uint8 *)geometry.host_pointer + 0x30, sizeof(value));
    value &= 8;
    if (value) {
        if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_s16(geometry.guest_address + 0x36);
        else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x36, sizeof(half)); value = half; }
    } else value = 0xFFFFFFFF;
    w_u32(state + 0xC, value);
    callback = r_u32(row + 0xC);
    level_pickup_initializer_refs_native(callback, object, mode, geometry, state);
    return object;
}

uint32 sub_800833A0(uint32 geometry, uint32 identity, uint32 resource, uint32 mode)
{
    FUNCTION_MARKER(0x800833A0, "LEVEL.BIN");
    return level_pickup_construct_native(xport_guest_ref(geometry), identity, resource, mode);
}

uint32 level_sub_80083960(uint32 trigger, uint32 identity, uint32 resource)
{
    FUNCTION_MARKER(0x80083960u, "LEVEL.BIN");
    return level_sub_800833A0(r_u32(trigger + 4u), identity, resource, 0u);
}

void sub_8005FB20(void)
{
    sint32 count = (sint32)r_u32(0x80098984u), excluded;
    uint32 index, slot;
    FUNCTION_MARKER(0x8005FB20u, "LEVEL.BIN");
    w_u32(0x800AB940u, 0u);
    if (count <= 0) return;
    excluded = (sint32)r_u32(0x800AA184u);
    for (index = 0u; (sint32)index < count; ++index) if ((sint32)index != excluded) {
        slot = r_u32(0x800AB940u);
        w_u32(0x800AB950u + slot * 4u, 0x80090DE8u + index * 40u);
        w_u32(0x800AB940u, slot + 1u);
    }
}

uint32 sub_8005FB94(sint32 x, sint32 z, uint32 index)
{
    uint32 record = r_u32(0x800AB950u + index * 4u);
    sint32 minimum, maximum;
    FUNCTION_MARKER(0x8005FB94u, "LEVEL.BIN");
    minimum = (sint16)r_u16(record); maximum = (sint16)r_u16(record + 4u);
    if (x < minimum || maximum < x) return 0u;
    minimum = (sint16)r_u16(record + 2u); maximum = (sint16)r_u16(record + 6u);
    return z < minimum || maximum < z ? 0u : record;
}

uint32 sub_8005FC00(uint32 point, uint32 polygon)
{
    uint32 group, vertices, first, second_offset;
    sint32 index0, index1, x;
    FUNCTION_MARKER(0x8005FC00, "LEVEL.BIN");
    index0 = r_s16(polygon);
    group = r_u32(0x800AB960);
    index1 = r_s16(polygon + 2);
    x = r_s16(point);
    vertices = r_u32(group + 0x1C);
    first = vertices + ((uint32)index0 << 3);
    second_offset = (uint32)index1 << 3;
    return sub_8005FC28(point, polygon, vertices, group, second_offset, x, first);
}

sint32 sub_8005FDCC(uint32 polygon, uint32 point)
{
    uint32 group, normal, vertex, normal_base, vertex_base, sum;
    sint32 vertex_index, normal_index, divisor, magnitude, nx, px, nz, pz, distance, numerator;
    FUNCTION_MARKER(0x8005FDCC, "LEVEL.BIN");
    vertex_index = r_s16(polygon);
    group = r_u32(0x800AB960);
    normal_index = r_s16(polygon + 6);
    normal_base = r_u32(group + 0x20); vertex_base = r_u32(group + 0x1C);
    normal = normal_base + (uint32)normal_index * 8;
    vertex = vertex_base + (uint32)vertex_index * 8;
    divisor = r_s16(normal + 2); magnitude = divisor < 0 ? -divisor : divisor;
    if (magnitude <= 256) return r_s16(vertex + 2);
    nx = r_s16(normal); px = r_s16(point);
    nz = r_s16(normal + 4); pz = r_s16(point + 4);
    distance = r_s16(polygon + 8);
    sum = (uint32)nx * (uint32)px + (uint32)nz * (uint32)pz + ((uint32)distance << 15);
    numerator = (sint32)(0u - sum);
    /* magnitude admission excludes both original division traps */
    return (sint16)(numerator / divisor);
}

sint32 ground_faces_native(uint32 image, XportMemoryRef point, uint32 polygons, uint32 indices, sint32 count, uint32 face_out)
{
    sint32 best = -32767, selected = -1, distance = 32767, index, height, y, delta;
    uint32 polygon;
    sint16 component;
    int selected_above = 0, selected_within = 0, above, within, replace;
    if (image > 1) draft_fail_fast("Unknown native ground image", image);
    count = (sint16)count;
    for (index = 0; index < count; ++index, indices += 2u) {
        polygon = polygons + (uint32)(sint32)(sint16)r_u16(indices) * 10u;
        if (!ground_face_contains_native(image, point, polygon)) continue;
        polygon = polygons + (uint32)(sint32)(sint16)r_u16(indices) * 10u;
        height = (sint16)ground_face_height_native(image, polygon, point);
        if (point.kind == XPORT_MEMORY_REF_GUEST) y = r_s16(point.guest_address + 2u);
        else { memcpy(&component, (const uint8 *)point.host_pointer + 2, sizeof(component)); y = component; }
        delta = height - y;
        if (delta < 0) delta = -delta;
        above = y < height; within = !above && y <= height + 32; replace = 0;
        if (above || within) {
            if (selected_above) replace = above ? height < best : 1;
            else replace = selected_within ? delta < distance : 1;
        }
        if (replace) {
            selected_above = above; selected_within = within; distance = delta; best = height;
            selected = (sint16)r_u16(indices);
        }
    }
    w_u32(face_out, (uint32)selected);
    return best;
}

sint32 sub_8005FEA0(uint32 point, uint32 polygons, uint32 indices, sint32 count, uint32 face_out)
{
    FUNCTION_MARKER(0x8005FEA0u, "LEVEL.BIN");
    return ground_faces_native(0, xport_guest_ref(point), polygons, indices, count, face_out);
}

sint32 ground_tree_refs_native(uint32 image, XportMemoryRef point, XportMemoryRef leaf_out, uint32 face_out)
{
    uint32 group, tree, node, polygons, indices, origin_x, origin_z, boundary, value;
    sint32 x, z, left, right, count;
    sint16 component;
    uint32 group_address;
    if (image > 1) draft_fail_fast("Unknown native ground image", image);
    group_address = image ? 0x800AADE8 : 0x800AB960;
    if (point.kind == XPORT_MEMORY_REF_GUEST) x = r_s16(point.guest_address);
    else { memcpy(&component, point.host_pointer, sizeof(component)); x = component; }
    group = r_u32(group_address);
    if (point.kind == XPORT_MEMORY_REF_GUEST) z = r_s16(point.guest_address + 4);
    else { memcpy(&component, (const uint8 *)point.host_pointer + 4, sizeof(component)); z = component; }
    origin_x = r_s16(group);
    origin_z = r_s16(group + 2);
    tree = r_u32(group + 20);
    polygons = r_u32(group + 36);
    node = tree;
    for (;;)
    {
        left = r_s16(node);
        if (left < 0)
        {
            value = r_u16(node + 6);
            if (leaf_out.kind == XPORT_MEMORY_REF_GUEST) w_u32(leaf_out.guest_address, value);
            else memcpy(leaf_out.host_pointer, &value, sizeof(value));
            group = r_u32(group_address);
            right = r_s16(node + 2);
            count = (sint16)~r_u16(node);
            indices = r_u32(group + 24) + ((uint32)right << 1);
            return ground_faces_native(image, point, polygons, indices, count, face_out);
        }
        right = r_s16(node + 2);
        value = r_u16(node + 4);
        if (right >= 0)
        {
            boundary = origin_x + value;
            if (x < (sint32)boundary) node = tree + ((uint32)left << 3);
            else
            {
                origin_x = boundary;
                node = tree + ((uint32)right << 3);
            }
        }
        else
        {
            boundary = origin_z + value;
            if (z < (sint32)boundary) node = tree + ((uint32)left << 3);
            else
            {
                origin_z = boundary;
                node = tree + ((~(uint32)right) << 3);
            }
        }
    }
}

sint32 ground_tree_point_native(uint32 image, const sint16 *point, uint32 leaf_out, uint32 face_out)
{
    return ground_tree_refs_native(image, xport_host_ref((void *)point), xport_guest_ref(leaf_out), face_out);
}

sint32 sub_80060034(uint32 point, uint32 leaf_out, uint32 face_out)
{
    FUNCTION_MARKER(0x80060034, "LEVEL.BIN");
    return ground_tree_refs_native(0, xport_guest_ref(point), xport_guest_ref(leaf_out), face_out);
}

sint32 ground_candidate_refs_native(uint32 image, XportMemoryRef position, uint32 position_alias, XportMemoryRef leaf_out, XportMemoryRef normal_out)
{
    sint16 point[3], halfword;
    uint16 metadata;
    uint32 group, face, normal, face_index, first, second;
    uint32 group_address, face_address, position_address;
    sint32 height, normal_index, x, y, z, maximum;

    if (image > 1) draft_fail_fast("Unknown native ground image", image);
    group_address = image ? 0x800AADE8 : 0x800AB960;
    face_address = image ? 0x800AADEC : 0x800AB964;
    position_address = image ? 0x800AADF0 : 0x800AB968;
    if (position.kind == XPORT_MEMORY_REF_GUEST) {
        point[0] = r_s16(position.guest_address + 2);
        point[1] = r_s16(position.guest_address + 6);
        point[2] = r_s16(position.guest_address + 10);
    } else {
        memcpy(&point[0], (const uint8 *)position.host_pointer + 2, sizeof(point[0]));
        memcpy(&point[1], (const uint8 *)position.host_pointer + 6, sizeof(point[1]));
        memcpy(&point[2], (const uint8 *)position.host_pointer + 10, sizeof(point[2]));
    }
    w_u32(position_address, position_alias);
    height = ground_tree_refs_native(image, xport_host_ref(point), leaf_out, face_address);
    if (((normal_out.kind == XPORT_MEMORY_REF_GUEST && normal_out.guest_address) ||
         (normal_out.kind == XPORT_MEMORY_REF_HOST && normal_out.host_pointer)) && height != -32767)
    {
        face_index = r_u32(face_address);
        group = r_u32(group_address);
        face = r_u32(group + 36) + face_index * 10;
        normal_index = r_s16(face + 6);
        normal = r_u32(group + 32) + ((uint32)normal_index << 3);
        first = r_u32(normal);
        second = r_u32(normal + 4);
        if (normal_out.kind == XPORT_MEMORY_REF_GUEST) {
            w_u32(normal_out.guest_address, first);
            w_u32(normal_out.guest_address + 4, second);
            y = r_s16(normal_out.guest_address + 2);
            w_u16(normal_out.guest_address + 6, 0);
        } else {
            memcpy(normal_out.host_pointer, &first, sizeof(first));
            memcpy((uint8 *)normal_out.host_pointer + 4, &second, sizeof(second));
            memcpy(&halfword, (const uint8 *)normal_out.host_pointer + 2, sizeof(halfword));
            y = halfword;
            metadata = 0;
            memcpy((uint8 *)normal_out.host_pointer + 6, &metadata, sizeof(metadata));
        }
        if (y < 0)
        {
            if (normal_out.kind == XPORT_MEMORY_REF_GUEST) {
                z = r_s16(normal_out.guest_address + 4);
                x = r_s16(normal_out.guest_address);
            } else {
                memcpy(&halfword, (const uint8 *)normal_out.host_pointer + 4, sizeof(halfword));
                z = halfword;
                memcpy(&halfword, normal_out.host_pointer, sizeof(halfword));
                x = halfword;
            }
            if (z < 0) z = -z;
            if (x < 0) x = -x;
            maximum = (sint16)(x < z ? z : x);
            if (maximum > 0 && (-y * 16) / maximum < 28) {
                if (normal_out.kind == XPORT_MEMORY_REF_GUEST)
                    w_u16(normal_out.guest_address + 6, 1);
                else {
                    metadata = 1;
                    memcpy((uint8 *)normal_out.host_pointer + 6, &metadata, sizeof(metadata));
                }
            }
        }
    }
    return height;
}

sint16 ground_candidate_native(uint32 image, uint32 position, uint32 *leaf, uint32 *normal)
{
    return (sint16)ground_candidate_refs_native(image, xport_guest_ref(position), position, xport_host_ref(leaf), xport_host_ref(normal));
}

sint32 sub_80060138(uint32 position, uint32 leaf_out, uint32 normal_out)
{
    FUNCTION_MARKER(0x80060138, "LEVEL.BIN");
    return ground_candidate_refs_native(0, xport_guest_ref(position), position, xport_guest_ref(leaf_out), xport_guest_ref(normal_out));
}



sint32 ground_query_refs_native(uint32 image, XportMemoryRef position, uint32 position_alias, uint32 index_out, XportMemoryRef normal_out)
{
    uint32 index = 0, candidate, leaf, normal[2], first, second;
    uint32 count_address, group_address;
    sint32 best = -32767, height, x, z, reference, difference, distance;
    sint16 component;
    int replace;

    if (image > 1) draft_fail_fast("Unknown native ground image", image);
    count_address = image ? 0x800AADC8 : 0x800AB940;
    group_address = image ? 0x800AADE8 : 0x800AB960;
    if (image) sub_8005B490(); else sub_8005FB20();
    while ((sint32)index < r_s32(count_address))
    {
        if (position.kind == XPORT_MEMORY_REF_GUEST) {
            x = r_s16(position.guest_address + 2);
            z = r_s16(position.guest_address + 10);
        } else {
            memcpy(&component, (const uint8 *)position.host_pointer + 2, sizeof(component)); x = component;
            memcpy(&component, (const uint8 *)position.host_pointer + 10, sizeof(component)); z = component;
        }
        candidate = image ? sub_8005B504(x, z, index) : sub_8005FB94(x, z, index);
        w_u32(group_address, candidate);
        if (candidate)
        {
            height = (sint16)ground_candidate_refs_native(image, position, position_alias,
                xport_host_ref(&leaf), xport_host_ref(normal));
            if (height != -32767)
            {
                replace = best == -32767;
                if (!replace)
                {
                    if (position.kind == XPORT_MEMORY_REF_GUEST) reference = r_s32(position.guest_address + 4);
                    else memcpy(&reference, (const uint8 *)position.host_pointer + 4, sizeof(reference));
                    /* original SUBU wraps rather than trapping signed overflow */
                    difference = (sint32)((uint32)height - (uint32)reference);
                    if (reference < height && reference < best)
                        replace = height < best;
                    else
                    {
                        distance = (sint32)((uint32)best - (uint32)reference);
                        if (distance < 0) distance = (sint32)(0u - (uint32)distance);
                        replace = difference < distance;
                    }
                }
                if (replace)
                {
                    if (index_out) w_u32(index_out, leaf);
                    best = height;
                    if ((normal_out.kind == XPORT_MEMORY_REF_GUEST && normal_out.guest_address) ||
                        (normal_out.kind == XPORT_MEMORY_REF_HOST && normal_out.host_pointer))
                    {
                        first = normal[0]; second = normal[1];
                        if (normal_out.kind == XPORT_MEMORY_REF_GUEST) {
                            w_u32(normal_out.guest_address, first);
                            w_u32(normal_out.guest_address + 4, second);
                        } else {
                            memcpy(normal_out.host_pointer, &first, sizeof(first));
                            memcpy((uint8 *)normal_out.host_pointer + 4, &second, sizeof(second));
                        }
                    }
                }
            }
        }
        ++index;
    }
    return best;
}

sint16 ground_query_position_native(uint32 image, const uint32 *position, uint32 index_out, uint32 *normal, uint32 position_alias)
{
    return (sint16)ground_query_refs_native(image, xport_host_ref((void *)position), position_alias,
        index_out, xport_host_ref(normal));
}

sint32 level_sub_8006028C(uint32 position, uint32 index_out, uint32 normal_out)
{
    FUNCTION_MARKER(0x8006028C, "LEVEL.BIN");
    return ground_query_refs_native(0, xport_guest_ref(position), position, index_out, xport_guest_ref(normal_out));
}

sint32 ground_owner_refs_native(uint32 image, uint32 object, XportMemoryRef normal_out)
{
    uint32 position[3], normal[2], index, first, second, index_address;
    sint32 height;

    if (image > 1) draft_fail_fast("Unknown native ground image", image);
    index_address = image ? 0x800AADF4 : 0x800AB96C;
    position[0] = r_u32(object + 0x20C);
    position[1] = r_u32(object + 0x210);
    position[2] = r_u32(object + 0x214);
    w_u32(index_address, 0xFFFF);
    /* publish the live actor origin while calculating from its captured coordinates */
    height = ground_query_position_native(image, position, index_address, normal, object + 0x20C);
    index = r_u32(index_address);
    if (height != -32767)
    {
        first = normal[0]; second = normal[1];
        if (normal_out.kind == XPORT_MEMORY_REF_GUEST) {
            w_u32(normal_out.guest_address, first);
            w_u32(normal_out.guest_address + 4, second);
        } else {
            memcpy(normal_out.host_pointer, &first, sizeof(first));
            memcpy((uint8 *)normal_out.host_pointer + 4, &second, sizeof(second));
        }
    }
    w_u32(object + 0x390, index);
    return height;
}

sint32 level_ground_owner_native(uint32 object, uint32 *normal_output)
{
    return (sint16)ground_owner_refs_native(0, object, xport_host_ref(normal_output));
}

sint32 level2p_ground_owner_native(uint32 object, uint32 *normal_output)
{
    return (sint16)ground_owner_refs_native(1, object, xport_host_ref(normal_output));
}

sint32 level_sub_800603DC(uint32 object, uint32 normal_out)
{
    FUNCTION_MARKER(0x800603DC, "LEVEL.BIN");
    return ground_owner_refs_native(0, object, xport_guest_ref(normal_out));
}

sint32 level_sub_80060474(uint32 object, uint32 normal_out)
{
    FUNCTION_MARKER(0x80060474u, "LEVEL.BIN");
    /* native calls omit the original CPU scratchpad stack switch */
    return (sint16)level_sub_800603DC(object, normal_out);
}

void level_sub_80088170(void)
{
    uint32 index, packet = 0x800B7AA0, x, y, z;
    sint32 size;
    FUNCTION_MARKER(0x80088170, "LEVEL.BIN");
    size = (r_s16(0x800B7AF4) * 32) / 200;
    for (index = 0; index < 2; ++index, packet += 40) {
        w_u8(packet + 3, 9); w_u8(packet + 7, 0x2C);
        w_u16(packet + 22, 15); w_u16(packet + 14, 0x3FBF);
        w_u8(packet + 12, 0xC0); w_u8(packet + 13, 0x60);
        w_u8(packet + 20, 0xDF); w_u8(packet + 21, 0x60);
        w_u8(packet + 28, 0xC0); w_u8(packet + 29, 0x7F);
        w_u8(packet + 36, 0xDF); w_u8(packet + 37, 0x7F);
        w_u8(packet + 4, 0x80); w_u8(packet + 5, 0x80); w_u8(packet + 6, 0x80);
    }
    x = r_u16(0x800B7AF0);
    w_u16(0x800B7AF8, (uint16)(x + ((size * 2731) >> 12)));
    y = r_u16(0x800B7AF2); z = r_u16(0x800B7AF4);
    w_u16(0x800B7AFA, y); w_u16(0x800B7AFC, z);
    w_u16(0x800B7B00, x); w_u16(0x800B7B02, (uint16)(y + size));
    w_u16(0x800B7B04, z);
}

void tsp_material_load_refs_native(uint32 peer_overlay, XportMemoryRef filename, uint32 filename_bytes, uint32 index)
{
    uint32 size = 0, buffer, data, material;
    tsp_resource_register_native(peer_overlay, index, 0, 0, 0);
    buffer = r_u32((peer_overlay ? 0x8009532C : 0x8009904C) + index * 4);
    data = file_load_refs_native(peer_overlay, filename, filename_bytes, &size, buffer);
    tsp_resource_register_native(peer_overlay, index, data, size, 0);
    material = (peer_overlay ? 0x80094C6C : 0x8009898C) + index * 256;
    w_u32(material + 16, data);
    if (peer_overlay) {
        if (!level2p_sub_8008AA78(material, index))
            printf_no_arguments_guest(0x8003D974, 19);
        level2p_sub_80065C9C(0x8009506C + index * 176, material, 22, 0);
    } else {
        if (!level_sub_8008C514(material, index))
            printf_no_arguments_guest(0x8003D66C, 19);
        level_sub_8006A96C(0x80098D8C + index * 176, material, 22, 0);
    }
}

void level_sub_8008C850(uint32 filename, uint32 index)
{
    FUNCTION_MARKER(0x8008C850, "LEVEL.BIN");
    tsp_material_load_refs_native(0, xport_guest_ref(filename), 0, index);
}

uint32 level_sub_8008C514(uint32 material, uint32 index)
{
    uint32 data, animation_offset, animations, absp, base, cursor, entry, offset, count, source_offset, source_count, leaf_offset;
    sint32 maximum = 0, first, value;
    FUNCTION_MARKER(0x8008C514, "LEVEL.BIN");
    data = r_u32(material + 16);
    w_u32(material + 4, 0); w_u32(material + 12, 0); w_u32(material + 152, 0);
    w_u32(material + 144, 0); w_u32(material + 196, 0); w_u32(material + 136, 0);
    for (offset = 52; offset >= 32; offset -= 4) w_u32(material + offset, 0);
    w_u16(material + 140, 0); w_u32(material + 136, 0);
    w_u16(material + 142, 0); w_u32(material + 144, 0); w_u32(material + 24, 0);
    if (!data) return 0;
    w_u32(material + 20, data + r_u32(data + 8));
    count = r_u16(data + 20);
    animation_offset = r_u32(data + 16);
    w_u16(material + 140, count);
    w_u32(material + 136, data + r_u32(data + 24));
    w_u16(material + 142, r_u16(data + 28));
    w_u32(material + 144, data + r_u32(data + 32));
    animations = data + animation_offset;
    w_u32(material + 24, data + r_u32(data + 40));
    source_offset = r_u32(data + 56);
    source_count = r_u32(data + 52);
    sub_800545D8(data + source_offset, source_count, index);
    absp = data + r_u32(data + 60);
    base = r_u32(material + 20);
    cursor = base;
    entry = base + 24;
    do {
        if (!r_u32(entry - 12)) {
            first = r_s32(entry);
            if (maximum < first) maximum = first;
            value = r_s32(entry + 4);
            if (maximum < value) maximum = value;
            value = r_s32(entry + 8);
            if (maximum < value) maximum = value;
            w_u32(entry, first < 0 ? 0 : base + first);
            value = r_s32(entry + 8);
            w_u32(entry + 8, value < 0 ? 0 : base + value);
            value = r_s32(entry + 4);
            w_u32(entry + 4, value < 0 ? 0 : base + value);
            entry += 36;
            cursor += 36;
        } else {
            leaf_offset = r_u32(entry);
            cursor += 28;
            w_u32(entry, animations + leaf_offset);
            entry += 28;
        }
    } while ((sint32)(cursor - base) <= maximum);
    if (!level_sub_8003F1B8(absp, index)) {
        printf_no_arguments_guest(0x8003D5F0, 30);
        return 0;
    }
    return 1;
}

void sub_800545D8(uint32 resource, uint32 count, uint32 index)
{
    uint32 row = 0, group, entry, value, identifier, slot;
    FUNCTION_MARKER(0x800545D8, "LEVEL.BIN");
    if (!count) { sub_80054554(index); return; }
    if (index >= 4) sub_80089B04(5, 0x20);
    group = 0x80099098 + index * 0x288;
    w_u32(group + 0x280, count); w_u32(group + 0x284, 1);
    do
    {
        entry = group + row * 20; w_u32(entry, resource);
        value = r_u16(resource + 0x16); w_u32(entry + 8, resource + value);
        value = r_u16(resource + 0x14); w_u32(entry + 16, 1); w_u32(entry + 4, resource + value);
        identifier = r_u32(resource + 12);
        if (identifier < 99)
        {
            slot = 0x80099AB8 + identifier; value = r_u8(slot);
            if (value == 0xFF) { w_u8(slot, 0); w_u32(entry + 12, 0); }
            else
            {
                value = r_u8(slot); w_u32(entry + 12, value); sub_80054498(entry, index);
            }
        }
        else w_u32(entry + 12, 0);
        value = r_u32(resource); ++row; resource += value;
    } while (row < count);
}

uint32 level_sub_8003EB44(uint32 data)
{
    uint32 output, offset, nodes, indices, vertices, normals;
    uint16 value;
    sint32 node_count, index_count, vertex_count, normal_count;
    FUNCTION_MARKER(0x8003EB44, "LEVEL.BIN");
    output = r_u32(0x800AB8F8);
    for (offset = 0; offset < 10; offset += 2) w_u16(output + offset, r_u16(data + offset));
    value = r_u16(data + 10); node_count = r_s16(output + 8);
    w_u16(output + 10, value);
    value = r_u16(data + 12); nodes = data + 18; w_u16(output + 14, value);
    value = r_u16(data + 14); w_u16(output + 16, value);
    indices = nodes + (uint32)node_count * 8;
    index_count = r_s16(output + 10); value = r_u16(data + 16);
    w_u32(output + 0x14, nodes); w_u32(output + 0x18, indices);
    vertices = indices + (uint32)index_count * 2;
    w_u16(output + 12, value);
    if (vertices & 3) vertices += 2;
    vertex_count = r_s16(output + 14); normal_count = r_s16(output + 16);
    w_u32(output + 0x1C, vertices);
    normals = vertices + (uint32)vertex_count * 8; w_u32(output + 0x20, normals);
    w_u32(output + 0x24, normals + (uint32)normal_count * 8);
    return 1;
}

uint32 level_sub_8003F1B8(uint32 data, uint32 index)
{
    FUNCTION_MARKER(0x8003F1B8u, "LEVEL.BIN");
    w_u32(0x800AB8F8u, 0x80090DE8u + index * 40u);
    return level_sub_8003EB44(data);
}

uint32 sub_8004F700(void)
{
    uint32 object = r_u32(0x8009D64C);
    FUNCTION_MARKER(0x8004F700, "LEVEL.BIN");
    while (object) {
        if (r_u32(object + 8) == 50) return object;
        object = r_u32(object + 4);
    }
    return 0;
}

void level_sub_8008A580(void)
{
    uint32 index = 0, entry = 0x8009F88C, count, last, value;
    sint32 remaining;
    FUNCTION_MARKER(0x8008A580, "LEVEL.BIN");
    if ((sint32)r_u32(0x8009F888) <= 0) return;
    do {
        remaining = (sint32)(r_u32(entry + 4) - 1); w_u32(entry + 4, remaining);
        if (remaining <= 0) {
            sub_80036E44(r_u32(entry));
            count = r_u32(0x8009F888) - 1; last = 0x8009F88C + count * 8;
            w_u32(entry, r_u32(last)); value = r_u32(last + 4);
            w_u32(0x8009F888, count); w_u32(entry + 4, value);
        }
        ++index; entry += 8;
    } while ((sint32)index < (sint32)r_u32(0x8009F888));
}

void level_sub_8008EAC8(void)
{
    uint32 index, first = 0x800B7B08, second = 0x800C4378, value, minimum, current;
    FUNCTION_MARKER(0x8008EAC8, "LEVEL.BIN");
    for (index = 0; index < 5; ++index, first += 0x2814, second += 0x1308) {
        if (!r_u32(first + 0x2810)) {
            value = r_u32(first + 0x280C);
            if ((sint32)value > 0) w_u32(first + 0x280C, value - 1);
            if (!r_u32(first + 0x280C)) {
                value = r_u32(0x800AB8D0);
                current = r_u32(0x800AB8C8);
                minimum = r_u32(0x800AB8CC);
                w_u32(0x800AB8C8, current - 1);
                w_u32(0x800AB8C8, (sint32)value > (sint32)minimum ? value : minimum);
                level_sub_8008EDDC(index);
            }
        }
        if (!r_u32(second + 0x1304)) {
            value = r_u32(second + 0x1300);
            if ((sint32)value > 0) w_u32(second + 0x1300, value - 1);
            if (!r_u32(second + 0x1300)) {
                value = r_u32(0x800AB8D0) - 1; minimum = r_u32(0x800AB8CC);
                w_u32(0x800AB8D0, value);
                w_u32(0x800AB8C8, (sint32)value > (sint32)minimum ? value : minimum);
                sub_8008EC14(index);
            }
        }
    }
}

void sub_8004D974(void)
{
    uint32 index, offset, packet, kind, status, analog, buttons, value, state;
    uint32 timer, vibration, high, low;
    sint32 port;
    FUNCTION_MARKER(0x8004D974, "LEVEL.BIN");
    for (index = 0; index < 2; ++index) {
        offset = index * 4;
        port = index * 16;
        packet = 0x80093BA0 + index * 36;
        buttons = r_u32(0x80093B7C + offset);
        status = r_u8(packet);
        analog = r_u32(0x80093B70 + offset);
        kind = status ? 0 : r_u8(packet + 1) >> 4;
        w_u32(0x80093B84 + offset, buttons);
        w_u32(0x80093B98 + offset, analog);
        w_u8(0x80093B94 + index, kind);
        w_u8(0x80093B78 + index, 0);
        if (!r_u32(0x80093B68 + offset)) {
            w_u32(0x80093B68 + offset, 1);
            value = PadSetMainMode(port, 1, 0);
            /* TODO: guest printf boundary remains permitted fail-fast */
            draft_missing_call(0x80015B28, value ? 0x8003A310 : 0x8003A344, index + 1);
        }
        if (kind == 2 || kind == 7) {
            value = r_u32(packet + 4);
            w_u32(0x80093B70 + offset, value);
            w_u8(0x80093B78 + index, 1);
            value = PadInfoMode(port, 2, 0);
            w_u32(0x80093BEC + offset, value);
            value = r_u32(index && value ? 0x800386C4 : 0x800386B0);
            w_u32(0x80093BEC + offset, value);
            state = PadGetState(port);
            if (state == 1) {
                w_u32(0x80093B70 + offset, 0x80808080);
                w_u32(0x80093B60 + offset, 1);
            }
            if (r_u32(0x80093B60 + offset)) {
                vibration = 0x80093BE8 + index * 2;
                PadSetAct(port, (uint8 *)psx_addr(vibration, 2), 2);
                if (state == 2) {
                    w_u32(0x80093B60 + offset, 0);
                    w_u32(0x80093BEC + offset, 0);
                } else if (state == 6 && r_u32(index ? 0x800386C4 : 0x800386B0)) {
                    if (PadSetActAlign(port, (uint8 *)psx_addr(0x80093B58, 6))) {
                        w_u32(0x80093B60 + offset, 0);
                        w_u32(0x80093BEC + offset, 1);
                    }
                }
            }
        }
        if (kind == 2 || kind == 4 || kind == 7) {
            if (!index && r_u32(0x8009A600)) {
                w_u32(0x8009A600, 0);
                value = PadSetMainMode(0, 1, 0);
                draft_missing_call(0x80015B28, value ? 0x8003A310 : 0x8003A344, 1);
            }
            high = r_u8(packet + 2);
            low = r_u8(packet + 3);
            buttons = ~((high << 8) | low);
            w_u32(0x80093B8C + offset, buttons);
            w_u32(0x80093B7C + offset, buttons);
        } else if (!kind) {
            if (!index) w_u32(0x8009A600, 1);
            w_u32(0x80093B8C + offset, 0);
            w_u32(0x80093B7C + offset, 0);
        }
        timer = r_u32(0x80093BFC + offset);
        vibration = 0x80093BE8 + index * 2;
        if (!timer) {
            w_u8(vibration, 0);
            w_u8(vibration + 1, 0);
        } else {
            --timer;
            w_u32(0x80093BFC + offset, timer);
            value = r_u32(0x80093BF4 + offset);
            if (timer & value) {
                value = r_u8(vibration + 1);
                w_u8(vibration + 1, value >> 1);
            }
        }
    }
}

void sub_8004D7DC(uint32 index, uint32 buttons)
{
    uint32 base, first, second, third, fourth;
    sint32 cursor = 9;
    FUNCTION_MARKER(0x8004D7DCu, "LEVEL.BIN");
    base = 0x80093C04u + index * 40u;
    do {
        first = r_u32(base + (uint32)(cursor - 1) * 4u); second = r_u32(base + (uint32)(cursor - 2) * 4u);
        third = r_u32(base + (uint32)(cursor - 3) * 4u); fourth = r_u32(base + (uint32)(cursor - 4) * 4u);
        w_u32(base + (uint32)cursor * 4u, first); w_u32(base + (uint32)(cursor - 1) * 4u, second);
        w_u32(base + (uint32)(cursor - 2) * 4u, third); w_u32(base + (uint32)(cursor - 3) * 4u, fourth);
        cursor -= 4;
    } while (cursor >= 4);
    while (cursor > 0) { w_u32(base + (uint32)cursor * 4u, r_u32(base + (uint32)(cursor - 1) * 4u)); --cursor; }
    w_u32(base, buttons);
}

void level_sub_8004DE3C(void)
{
    FUNCTION_MARKER(0x8004DE3Cu, "LEVEL.BIN");
    sub_8004D974();
    sub_8004D7DC(0u, r_u32(0x80093B7Cu));
    sub_8004D7DC(1u, r_u32(0x80093B80u));
}

static uint32 life_resolve_handle(uint32 handle)
{
    return handle ? r_u32(0x8009D678u + (handle & 0xFFFFu) * 4u) : 0u;
}

void sub_80052C38(void)
{
    uint32 count, first, second, result = 0, pointer;
    sint32 range;
    FUNCTION_MARKER(0x80052C38, "LEVEL.BIN");
    count = r_u8(0x80098184);
    if (!count) return;
    first = life_resolve_handle(r_u32(0x80098178));
    second = life_resolve_handle(r_u32(0x80098164 + (count - 1) * 4));
    if (!sub_8006D8AC(first) && !sub_8006D8AC(second)) {
        pointer = r_u32(first + 0x38C); range = r_s16(pointer + 0xB2);
        result = level_sub_8005A0C8(second, first, 0, range, 1, 0);
    }
    if (result) w_u32(second + 0x3C, r_u32(second + 0x3C) | 0x10000);
    w_u8(0x80098184, r_u8(0x80098184) - 1);
}

void level_sub_8004A828(uint32 object)
{
    uint32 index = 0u, offset = 0u;
    FUNCTION_MARKER(0x8004A828u, "LEVEL.BIN");
    if (!r_u16(object + 54u)) return;
    do {
        w_u32(r_u32(object + 0x304u) + offset, 0u);
        ++index; offset += 72u;
    } while ((sint32)index < r_u16(object + 54u));
}

void level_sub_8006BA20(uint32 object)
{
    uint32 pending[16], depth = 0, next, parent, check, flags, callback, result, attachment, material;
    uint32 axis, rotation[3], transformed[3], packed, delta, x, y, z;
    MATRIX matrix;
    uint32 matrix_words[8];
    SVECTOR angles, point = {0};
    sint32 bone;
    sint32 relative[3];
    FUNCTION_MARKER(0x8006BA20, "LEVEL.BIN");
    w_u32(0x8009D61C, r_u32(0x8009D61C) + 1);
    sub_80052C38();
    while (object) {
        check = r_u32(0x8009D61C); next = r_u32(object + 4); flags = r_u32(object + 40);
        if (flags != check) {
            for (;;) {
                parent = life_resolve_handle(r_u32(object + 44));
                check = life_resolve_handle(r_u32(object + 44));
                if (!check) { check = r_u32(0x8009D61C); break; }
                flags = r_u32(parent + 40); check = r_u32(0x8009D61C);
                if (flags == check) break;
                /* reject unsupported depth or cycles before the original sixteen-word area overflows */
                if (depth >= 16) draft_fail_fast("Object parent dependency overflow", 0x8006BA20);
                pending[depth++] = object; object = parent;
            }
            w_u32(object + 40, check);
            level_sub_8004A828(object);
            parent = life_resolve_handle(r_u32(object + 44));
            if (parent) {
                parent = life_resolve_handle(r_u32(object + 44)); flags = r_u32(object + 24);
                if (!(flags & 1) || (r_u32(parent + 12) & 0x80000)) {
                    w_u32(object + 24, 0); level_sub_8006D84C(object + 44, 0);
                } else if (!(flags & 32)) {
                    parent = life_resolve_handle(r_u32(object + 44));
                    for (axis = 0; axis < 3; ++axis) {
                        x = r_u32(parent + 0x20C + axis * 4); y = r_u32(parent + 0x258 + axis * 4);
                        delta = r_u32(object + 0x1F0 + axis * 4);
                        w_u32(object + 0x1F0 + axis * 4, delta + (x - y));
                    }
                    x = r_u32(parent + 0x228); y = r_u32(parent + 0x264);
                    z = r_u32(parent + 0x22C); packed = r_u32(parent + 0x230);
                    rotation[0] = x - y; x = r_u32(parent + 0x268); y = r_u32(parent + 0x26C);
                    rotation[1] = z - x; rotation[2] = packed - y;
                    if (rotation[0] || rotation[1] || rotation[2]) {
                        angles.vx = (sint16)(rotation[0] >> 16);
                        angles.vy = (sint16)(rotation[1] >> 16);
                        angles.vz = (sint16)(rotation[2] >> 16); angles.pad = 0;
                        memset(&matrix, 0, sizeof(matrix));
                        RotMatrix(&angles, &matrix);
                        matrix.t[2] = 0; matrix.t[1] = 0; matrix.t[0] = 0;
                        memcpy(matrix_words, &matrix, sizeof(matrix_words));
                        for (axis = 0; axis < 8; ++axis) xport_gte_write_control(axis, matrix_words[axis]);
                        for (axis = 0; axis < 3; ++axis) {
                            x = r_u32(object + 0x20C + axis * 4); y = r_u32(parent + 0x258 + axis * 4);
                            relative[axis] = (sint16)((x - y) >> 16);
                        }
                        packed = (uint16)relative[0] | ((uint32)(uint16)relative[1] << 16);
                        xport_gte_write_data(0, packed); xport_gte_write_data(1, (uint16)relative[2]);
                        xport_gte_execute(0x486012);
                        for (axis = 0; axis < 3; ++axis) transformed[axis] = xport_gte_read_data(25 + axis);
                        delta = r_u32(object + 0x228); packed = r_u32(object + 0x230);
                        w_u32(object + 0x228, delta + rotation[0]);
                        delta = r_u32(object + 0x22C); w_u32(object + 0x230, packed + rotation[2]);
                        w_u32(object + 0x22C, delta + rotation[1]);
                        for (axis = 0; axis < 3; ++axis)
                            w_u32(object + 0x1F0 + axis * 4, r_u32(object + 0x1F0 + axis * 4) + ((transformed[axis] - relative[axis]) << 16));
                    }
                    w_u32(object + 24, r_u32(object + 24) & 0xFFFFFFFB);
                }
            }
            callback = r_u32(object + 0x36C);
            if (callback) {
                level_object_update_native(callback, object);
                check = r_u32(object + 48);
                w_u32(object + 56, 0); w_u32(object + 60, 0); w_u32(object + 64, 0);
                attachment = life_resolve_handle(check);
                if (attachment) {
                    attachment = life_resolve_handle(r_u32(object + 48));
                    if (sub_8006D8AC(object + 48) || (r_u32(attachment + 12) & 0x80000))
                        level_sub_8006D84C(object + 48, 0);
                    else {
                        attachment = life_resolve_handle(r_u32(object + 48));
                        parent = life_resolve_handle(r_u32(object + 48));
                        bone = r_s8(object + 52); material = r_u32(attachment + 0x100);
                        /* a null model leaves the original point output unwritten */
                        if (!material) abort();
                        level_attachment_point_native(parent, material, bone, xport_host_ref(&point), xport_guest_ref(0), xport_guest_ref(0));
                        w_u32(object + 0x20C, (uint32)point.vx << 16);
                        w_u32(object + 0x210, (uint32)point.vy << 16);
                        w_u32(object + 0x214, (uint32)point.vz << 16);
                    }
                }
                attachment = life_resolve_handle(r_u32(object + 48));
                if (!attachment && !(r_u32(object + 12) & 0x20000)) {
                    result = draft_missing_call(0x8006C83C, object);
                    if (r_u32(object + 12) & 5) draft_missing_call(0x800845A8, object);
                    if (result && (callback = r_u32(object + 0x378)) != 0) level_object_events_native(callback, object, result);
                }
                if (!(r_u32(object + 12) & 0x80000) && r_u32(object + 0x38C)) draft_missing_call(0x80040DF4, object);
            }
            flags = r_u32(object + 24);
            if (!(flags & 2)) w_u32(object + 24, flags & 0xFFFFFFFE);
            sub_8006A76C(object);
            if (r_u32(object + 12) & 1) draft_missing_call(0x8007B350, object);
            draft_missing_call(0x8004D43C, object);
        }
        if (r_u32(object + 8) == 2) draft_missing_call(0x8004913C, object);
        object = depth ? pending[--depth] : next;
    }
}
