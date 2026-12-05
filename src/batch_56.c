#include "batch.h"
#include "psx_gte.h"

static void query_load_target_matrix(uint32 matrix)
{
    uint32 first, second, third;
    first = r_u32(matrix); second = r_u32(matrix + 4);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    first = r_u32(matrix + 8); second = r_u32(matrix + 12); third = r_u32(matrix + 16);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
    first = r_u32(matrix + 20); second = r_u32(matrix + 24);
    xport_gte_write_control(5, first); third = r_u32(matrix + 28);
    xport_gte_write_control(6, second); xport_gte_write_control(7, third);
}

uint32 sub_80056F38(uint32 owner)
{
    FUNCTION_MARKER(0x80056F38, "LEVEL.BIN");
    return sub_80056F60(owner, r_u32(0x8009D654));
}

uint32 sub_80056F60(uint32 owner, uint32 target)
{
    MATRIX matrix;
    SVECTOR point0, point1, direction, displacement;
    uint32 distance, state, model, extra, resource, global_owner, global_state;
    uint32 offset, pointer, first, second, value, a, b, c, d;
    uint32 twice_a, twice_b, twice_d, c_square, d_square, x, y, z, bone;
    uint32 target_x, target_y, target_z, owner_x, owner_y, owner_z, sum;
    FUNCTION_MARKER(0x80056F60, "LEVEL.BIN");
    distance = r_u16(owner + 0x2E8);
    state = r_u32(target + 0x388);
    if (!distance) {
        extra = r_u32(owner + 0x38C);
        if (extra) distance = r_u16(extra + 0xC6);
    }
    model = r_u32(target + 0x100);
    if (r_u32(model + 0x84)) {
        resource = r_u32(model + 8);
        global_owner = r_u32(0x8009D638);
        bone = (uint32)(sint32)r_s16(resource + 0xD6);
        pointer = r_u32(model + 0x88);
        global_state = r_u32(global_owner + 0x388);
        offset = bone << 3;
        first = r_u32(pointer + offset); second = r_u32(pointer + offset + 4);
        a = (uint32)(sint16)first; b = (uint32)((sint32)first >> 16);
        c = (uint32)(sint16)second; d = (uint32)((sint32)second >> 16);
        xport_gte_write_control(0, (d << 16) | (a & 0xFFFF));
        value = (b << 16) | (c & 0xFFFF);
        xport_gte_write_control(1, value); xport_gte_write_control(3, value);
        xport_gte_write_control(2, (d << 16) | ((0 - c) & 0xFFFF));
        xport_gte_write_control(4, 0 - a);
        twice_a = a << 1; twice_b = b << 1; twice_d = d << 1;
        xport_gte_write_data(0, (d << 17) | (twice_a & 0xFFFF)); xport_gte_write_data(1, 0);
        xport_gte_execute(0x486012);
        d_square = d * d;
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        xport_gte_write_data(0, twice_b & 0xFFFF); xport_gte_write_data(1, twice_d);
        xport_gte_execute(0x486012);
        matrix.m[0][0] = x - 0x1000; matrix.m[1][0] = y; matrix.m[2][0] = z;
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        c_square = c * c;
        xport_gte_write_data(0, (0 - twice_b) << 16); xport_gte_write_data(1, twice_a);
        xport_gte_execute(0x486012);
        value = (((uint32)((sint32)c_square >> 12) + (uint32)((sint32)d_square >> 12)) << 1) - 0x1000;
        matrix.m[0][1] = x; matrix.m[1][1] = y - 0x1000; matrix.m[2][1] = z;
        x = xport_gte_read_data(25); y = xport_gte_read_data(26);
        matrix.m[0][2] = x; matrix.m[1][2] = y; matrix.m[2][2] = value;
        pointer = r_u32(model + 0x94); matrix.t[0] = r_s16(pointer + offset);
        pointer = r_u32(model + 0x94); matrix.t[1] = r_s16(pointer + offset + 2);
        pointer = r_u32(model + 0x94); matrix.t[2] = r_s16(pointer + offset + 4);
        /* matrix padding and vertex padding only enter discarded GTE high halves */
        gte_SetRotMatrix(&matrix); gte_SetTransMatrix(&matrix);
        resource = r_u32(model + 8);
        xport_gte_write_data(0, r_u32(resource + 0xE0));
        xport_gte_write_data(1, r_u32(resource + 0xE4));
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        point0.vx = x; point0.vy = y; point0.vz = z;
        point1.vx = point0.vx; point1.vy = point0.vy; point1.vz = point0.vz + 100;
        query_load_target_matrix(target + 0x340);
        xport_gte_write_data(0, (uint32)(uint16)point0.vx | ((uint32)(uint16)point0.vy << 16));
        xport_gte_write_data(1, (uint16)point0.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        point0.vx = x; point0.vy = y; point0.vz = z;
        point0.vy += r_u16(global_state + 0x94);
        xport_gte_write_data(0, (uint32)(uint16)point1.vx | ((uint32)(uint16)point1.vy << 16));
        xport_gte_write_data(1, (uint16)point1.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        point1.vx = x; point1.vy = y; point1.vz = z;
        point1.vy += r_u16(global_state + 0x94);
    } else {
        bone = (uint32)(sint32)r_s16(0x8009364C + r_u8(state + 0x55) * 0x44);
        model = r_u32(target + 0x100);
        /* pending adapter TODO: original wrapper adds model and forwards two zero arguments */
        attachment_point_native(0x8008DABC, target, model, bone, &point0, 0, 0);
        bone = (uint32)(sint32)r_s16(0x8009364E + r_u8(state + 0x55) * 0x44);
        model = r_u32(target + 0x100);
        attachment_point_native(0x8008DABC, target, model, bone, &point1, 0, 0);
    }
    direction.vx = point1.vx - point0.vx;
    direction.vy = point1.vy - point0.vy;
    direction.vz = point1.vz - point0.vz;
    attachment_normalize_native(&direction);
    target_x = r_u16(target + 0x2E0); target_y = r_u16(target + 0x2E2); target_z = r_u16(target + 0x2E4);
    owner_x = r_u16(owner + 0x2E0); owner_y = r_u16(owner + 0x2E2); owner_z = r_u16(owner + 0x2E4);
    displacement.vx = owner_x - target_x;
    displacement.vy = owner_y - target_y;
    displacement.vz = owner_z - target_z;
    xport_gte_write_control(0, (uint32)(sint32)displacement.vx);
    xport_gte_write_control(2, (uint32)(sint32)displacement.vy);
    xport_gte_write_control(4, (uint32)(sint32)displacement.vz);
    xport_gte_write_data(9, (uint32)(sint32)direction.vx);
    xport_gte_write_data(10, (uint32)(sint32)direction.vy);
    xport_gte_write_data(11, (uint32)(sint32)direction.vz);
    xport_gte_execute(0x178000C);
    x = xport_gte_read_data(9); y = xport_gte_read_data(10); z = xport_gte_read_data(11);
    displacement.vx = x; displacement.vy = y; displacement.vz = z;
    xport_gte_write_data(9, (uint16)displacement.vx);
    xport_gte_write_data(10, (uint16)displacement.vy);
    xport_gte_write_data(11, (uint16)displacement.vz);
    xport_gte_execute(0xA00428);
    x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
    sum = x + y + z;
    return (sint32)(distance * distance) >= (sint32)sum;
}
