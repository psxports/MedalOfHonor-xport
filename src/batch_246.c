#include "batch.h"
#include "psx.h"
#include <string.h>

static uint32 aim_metric(uint32 x, uint32 y, uint32 z)
{
    uint32 swap;
    if ((sint32)x < 0) x = 0 - x;
    if ((sint32)y < 0) y = 0 - y;
    if ((sint32)z < 0) z = 0 - z;
    if ((sint32)x < (sint32)y) { swap = x; x = y; y = swap; }
    if ((sint32)x < (sint32)z) { swap = x; x = z; z = swap; }
    return x + (uint32)((sint32)(y + z) >> 2);
}

static uint32 aim_flat_metric(uint32 x, uint32 z)
{
    uint32 smaller;
    x = (uint32)((sint32)x >> 2);
    z = (uint32)((sint32)z >> 2);
    if ((sint32)x < 0) x = 0 - x;
    if ((sint32)z < 0) z = 0 - z;
    smaller = x < z ? x : z;
    return x + z - (smaller >> 1);
}

static uint32 aim_turn(uint32 difference, uint32 distance)
{
    difference &= 0xFFF;
    if (difference > 0x800) difference -= 0x1000;
    if ((sint32)distance <= 0x0257FFFF) difference = (uint32)((sint32)difference >> 2);
    else if ((sint32)distance <= 0x063FFFFF) difference = (uint32)((sint32)difference >> 1);
    else if ((sint32)distance <= 0x0C7FFFFF) difference -= (uint32)((sint32)difference >> 2);
    if ((sint32)sub_8001DB60(difference) < 8) difference = (uint32)((sint32)difference >> 2);
    return difference;
}

static void aim_push_controls(uint32 offset)
{
    uint32 index, first, second;
    for (index = 0; index < 8; index += 2) {
        first = xport_gte_read_control(index);
        second = xport_gte_read_control(index + 1);
        w_u32(0x80099104 + offset + index * 4, first);
        w_u32(0x80099104 + offset + (index + 1) * 4, second);
    }
    w_u32(0x80099100, offset + 32);
}

static void aim_pop_controls(void)
{
    uint32 offset, index, first, second;
    offset = r_u32(0x80099100) - 32;
    second = r_u32(0x80099108 + offset);
    w_u32(0x80099100, offset);
    first = r_u32(0x80099104 + offset);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    for (index = 2; index < 8; index += 2) {
        second = r_u32(0x80099104 + offset + (index + 1) * 4);
        first = r_u32(0x80099104 + offset + index * 4);
        xport_gte_write_control(index, first);
        xport_gte_write_control(index + 1, second);
    }
}

void level2p_sub_8007ABB4(uint32 owner, uint32 state)
{
    MATRIX inverse;
    SVECTOR point, direction, shape_start, shape_point, shape_normal, first_bone_point, second_bone_point;
    VECTOR transformed, desired_direction, bone_direction;
    uint32 origin[3], endpoint[3], near_point[3], middle_point[3], attachment[3];
    uint8 query_normal[8], query_hit[40];
    uint32 flags, value, mode, first, second, third, base, gain, related, handle, matrix, offset;
    uint32 x, y, z, dx, dy, dz, raw_dx, raw_dy, distance, nearest, squared, result, axis;
    uint32 current, next, shape_index, shape_flags, shape_best, fraction;
    uint32 model, asset, first_bone, second_bone, first_parameter, second_parameter;
    uint32 related_x, related_z, attachment_x, attachment_z, near_distance, bone_distance, full_distance;
    uint32 screen, angle, turn, root, numerator, divisor;
    sint32 difference, clamped;
    FUNCTION_MARKER(0x8007ABB4, "LEVEL2P.BIN");
    value = r_u32(state + 0x678);
    if (value > 400) {
        flags = r_u32(state);
        if (!(flags & 0x200000)) {
            w_u32(owner + 0x234, 0);
            w_u32(owner + 0x238, 0);
            return;
        }
    }
    flags = r_u32(state);
    if (flags & 0x800000) {
        mode = r_u32(state + 0x844);
        if (mode < 2) {
            gain = r_u32(state + 0x7F8); base = r_u32(state + 0x7F4);
            first = r_u32(state + 0x7FC); second = r_u32(owner + 0x228);
            w_u32(owner + 0x234, base - (gain << 2) + first - second);
            gain = r_u32(state + 0x804); base = r_u32(state + 0x800);
            base += gain << 3;
        } else {
            base = r_u32(state + 0x7F4); first = r_u32(state + 0x7FC); second = r_u32(owner + 0x228);
            w_u32(owner + 0x234, base + first - second);
            base = r_u32(state + 0x800);
        }
        first = r_u32(state + 0x808); second = r_u32(owner + 0x22C);
        w_u32(owner + 0x238, base + first - second);
        return;
    }
    value = r_u32(owner + 0x388); handle = r_u32(value + 0xA0);
    related = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    matrix = r_u32(related + 0x388) + 0x100;
    memset(&inverse, 0, sizeof(inverse));
    TransposeMatrix(psx_addr(matrix, 18), &inverse);
    inverse.t[0] = 0; inverse.t[1] = 0; inverse.t[2] = 0;
    for (axis = 0; axis < 3; ++axis) inverse.m[axis][1] = (sint16)(inverse.m[axis][1] * 64 / 25);
    offset = r_u32(0x80099100);
    x = r_s16(state + 0x80C); first = r_s16(state + 0x4E); y = r_s16(state + 0x80E);
    second = r_u32(matrix + 0x14); third = r_u32(matrix + 0x1C);
    x = ((x - 256) << 6) - second;
    y = (y - (first + 60)) << 6;
    z = r_u32(state + 0x678); second = r_u32(matrix + 0x18);
    point.vx = (sint16)((sint32)x >> 2);
    y -= second; z = (z << 6) - third;
    point.vy = (sint16)((sint32)y >> 2); point.vz = (sint16)((sint32)z >> 2);
    aim_push_controls(offset);
    SetRotMatrix(&inverse); SetTransMatrix(&inverse);
    xport_gte_write_data(0, (uint16)point.vx | ((uint32)(uint16)point.vy << 16));
    xport_gte_write_data(1, (uint16)point.vz);
    xport_gte_execute(0x486012);
    transformed.vx = xport_gte_read_data(25);
    transformed.vy = xport_gte_read_data(26);
    transformed.vz = xport_gte_read_data(27);
    aim_pop_controls();
    origin[0] = r_u32(related + 0x20C);
    origin[1] = r_u32(related + 0x210);
    origin[2] = r_u32(related + 0x214);
    value = sub_8001DB60(transformed.vx);
    if ((sint32)value <= 0x4000) {
        value = sub_8001DB60(transformed.vy);
        if ((sint32)value <= 0x4000) value = sub_8001DB60(transformed.vz);
    }
    for (axis = 0; axis < 3; ++axis) {
        x = axis == 0 ? transformed.vx : axis == 1 ? transformed.vy : transformed.vz;
        if ((sint32)value > 0x4000) {
            x = ((uint32)((sint32)x >> 2) << 16) - (uint32)((sint32)origin[axis] >> 2);
            endpoint[axis] = origin[axis] + (x << 1);
        } else {
            x = (x << 16) - origin[axis];
            endpoint[axis] = origin[axis] + (uint32)((sint32)x >> 1);
        }
        x = endpoint[axis] - origin[axis];
        near_point[axis] = origin[axis] + (uint32)((sint32)x >> 3);
        middle_point[axis] = origin[axis] + (uint32)((sint32)x >> 1);
    }
    result = level2p_ray_native_points(near_point, origin, query_normal, &point, &fraction, query_hit, 0);
    if ((sint32)result < 0) {
        result = level2p_ray_native_points(middle_point, near_point, query_normal, &point, &fraction, query_hit, 0);
        if ((sint32)result < 0) {
            result = level2p_ray_native_points(endpoint, middle_point, query_normal, &point, &fraction, query_hit, 0);
            if ((sint32)result < 0) {
                point.vx = (sint16)(endpoint[0] >> 16);
                point.vy = (sint16)(endpoint[1] >> 16);
                point.vz = (sint16)(endpoint[2] >> 16);
            }
        }
    }
    flags = r_u32(state); w_u32(state, flags & 0x7FEFFFFF);
    dx = (uint32)((sint32)point.vx - (sint16)(origin[0] >> 16));
    dy = (uint32)((sint32)point.vy - (sint16)(origin[1] >> 16));
    dz = (uint32)((sint32)point.vz - (sint16)(origin[2] >> 16));
    raw_dx = dx; raw_dy = dy;
    direction.vx = (sint16)dx; direction.vy = (sint16)dy; direction.vz = (sint16)dz; direction.pad = 0;
    distance = aim_metric(dx, dy, dz);
    xport_gte_write_data(9, (uint16)direction.vx);
    xport_gte_write_data(10, (uint16)direction.vy);
    xport_gte_write_data(11, (uint16)direction.vz);
    xport_gte_execute(0xA00428);
    first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
    squared = first + second + third;
    xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
    VectorNormalSS(&direction, &direction);
    nearest = distance; current = r_u32(0x80099434);
    /* TODO: original actor list assumes no cycles */
    while (current) {
        next = r_u32(current + 4);
        if (current != owner) {
            flags = r_u32(current + 0xC);
            if (!(flags & 0x20000000)) {
                flags = r_u32(current + 0x10);
                if (!(flags & 0x206) && sphere_line_native_points(origin, current, &direction, 0)) {
                    result = 1; flags = r_u32(current + 0xC);
                    if (flags & 0x10400) {
                        value = r_u16(current + 0x2EE);
                        if (value) {
                            shape_start.vx = (sint16)(origin[0] >> 16);
                            shape_start.vy = (sint16)(origin[1] >> 16);
                            shape_start.vz = (sint16)(origin[2] >> 16);
                            result = level2p_planes_native_points(&shape_start, &point, current, &shape_best, &shape_point, &shape_normal, &shape_flags);
                        } else result = shape_line_native_points(origin, &direction, squared, current, &shape_index);
                    }
                    if (result) {
                        x = r_u32(current + 0x20C); dx = (uint32)((sint32)(origin[0] - x) >> 16);
                        y = r_u32(current + 0x210); dy = (uint32)((sint32)(origin[1] - y) >> 16);
                        z = r_u32(current + 0x214); dz = (uint32)((sint32)(origin[2] - z) >> 16);
                        value = aim_metric(dx, dy, dz);
                        if ((sint32)value < (sint32)nearest) {
                            nearest = value;
                            if ((sint32)value >= 1200) {
                                flags = r_u32(current + 0xC);
                                if (flags & 1) {
                                    flags = r_u32(state); w_u32(state, flags | 0x100000);
                                    if ((sint32)value >= 2750) w_u32(state, flags | 0x80100000);
                                }
                            }
                        }
                    }
                }
            }
        }
        current = next;
    }
    if (nearest != distance) {
        dx = (uint32)((sint32)point.vx - (sint16)(origin[0] >> 16));
        dy = (uint32)((sint32)point.vy - (sint16)(origin[1] >> 16));
        dz = (uint32)((sint32)point.vz - (sint16)(origin[2] >> 16));
        divisor = aim_metric(dx, dy, dz) + 1;
        /* signed16 differences bound the positive divisor to 1..98303 */
        numerator = dx * nearest; x = (uint32)((sint32)numerator / (sint32)divisor);
        numerator = dy * nearest; y = (uint32)((sint32)numerator / (sint32)divisor);
        numerator = dz * nearest; z = (uint32)((sint32)numerator / (sint32)divisor);
        point.vx = (sint16)((uint32)(sint32)(sint16)(origin[0] >> 16) + x);
        point.vy = (sint16)((uint32)(sint32)(sint16)(origin[1] >> 16) + y);
        point.vz = (sint16)((uint32)(sint32)(sint16)(origin[2] >> 16) + z);
    }
    w_u32(state + 0x820, (uint32)(sint32)point.vx << 16);
    w_u32(state + 0x824, (uint32)(sint32)point.vy << 16);
    w_u32(state + 0x828, (uint32)(sint32)point.vz << 16);
    model = r_u32(owner + 0x100); asset = r_u32(model + 8);
    first_bone = r_s16(asset + 0xD4); second_bone = r_s16(asset + 0xD6);
    model = r_u32(owner + 0x100); asset = r_u32(model + 8); first_parameter = asset + 0xD8;
    model = r_u32(owner + 0x100); asset = r_u32(model + 8); second_parameter = asset + 0xE0;
    first_bone_point = direction;
    /* retain prior packed values if an attachment helper leaves its output unchanged */
    second_bone_point.vx = (sint16)raw_dx;
    second_bone_point.vy = (sint16)(raw_dx >> 16);
    second_bone_point.vz = (sint16)raw_dy;
    level2p_attachment_native_points(owner, attachment, first_bone, second_bone, 0, first_parameter, second_parameter, &first_bone_point, &second_bone_point);
    related_x = r_u32(related + 0x20C); x = r_u32(state + 0x820);
    related_z = r_u32(related + 0x214); dx = related_x - x;
    z = r_u32(state + 0x828); near_distance = aim_flat_metric(dx, related_z - z);
    attachment_x = attachment[0]; attachment_z = attachment[2];
    bone_distance = aim_flat_metric(related_x - attachment_x, related_z - attachment_z);
    y = r_u32(related + 0x210); second = r_u32(state + 0x824); dy = y - second;
    z = r_u32(related + 0x214); third = r_u32(state + 0x828); dz = z - third;
    full_distance = aim_metric(dx, dy, dz);
    /* retain original guest reads whose private difference results are later dead */
    (void)r_u32(related + 0x20C);
    (void)r_u32(related + 0x210);
    (void)r_u32(related + 0x214);
    if ((sint32)near_distance < (sint32)(bone_distance + 0x140000)) {
        w_u32(state + 0x814, origin[0]); w_u32(state + 0x818, origin[1]); w_u32(state + 0x81C, origin[2]);
        flags = r_u32(state); w_u32(state, flags | 0x20000);
        bone_install_controls(matrix);
        xport_gte_write_data(0, (uint16)second_bone_point.vx | ((uint32)(uint16)second_bone_point.vy << 16));
        xport_gte_write_data(1, (uint16)second_bone_point.vz);
        xport_gte_execute(0x180001);
        screen = xport_gte_read_data(14);
        value = r_s16(state + 0x80C);
        difference = (sint32)value - (sint16)screen;
        result = sub_8001DB60(difference);
        x = (uint32)difference << 16;
        if ((sint32)result < 9) x = (uint32)((sint32)x >> 1);
        w_u32(owner + 0x238, x);
        value = r_s16(state + 0x80E);
        difference = (sint16)(screen >> 16) - (sint32)value;
        result = sub_8001DB60(difference);
        if ((sint32)result >= 9) x = ((uint32)difference + (uint32)(difference >> 2)) << 16;
        else {
            result = sub_8001DB60(difference);
            x = (uint32)difference << 16;
            if ((sint32)result < 5) x = (uint32)((sint32)x >> 1);
        }
        w_u32(owner + 0x234, x);
    } else {
        flags = r_u32(state);
        if (flags & 0x200000) {
            w_u32(state + 0x814, origin[0]); w_u32(state + 0x818, origin[1]); w_u32(state + 0x81C, origin[2]);
        } else {
            w_u32(state + 0x814, attachment[0]); w_u32(state + 0x818, attachment[1]); w_u32(state + 0x81C, attachment[2]);
        }
        flags = r_u32(state); w_u32(state, flags & 0xFFFDFFFF);
        bone_direction.vx = (sint32)second_bone_point.vx - first_bone_point.vx;
        bone_direction.vy = (sint32)second_bone_point.vy - first_bone_point.vy;
        bone_direction.vz = (sint32)second_bone_point.vz - first_bone_point.vz;
        desired_direction.vx = (sint32)point.vx - first_bone_point.vx;
        desired_direction.vy = (sint32)point.vy - first_bone_point.vy;
        desired_direction.vz = (sint32)point.vz - first_bone_point.vz;
        desired_direction.pad = 0; bone_direction.pad = 0;
        xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
        VectorNormal(&desired_direction, &desired_direction);
        VectorNormal(&bone_direction, &bone_direction);
        angle = ratan2(bone_direction.vz, bone_direction.vx);
        value = ratan2(desired_direction.vz, desired_direction.vx);
        turn = aim_turn(angle - value, full_distance);
        w_u32(owner + 0x238, turn << 16);
        xport_gte_write_data(9, bone_direction.vx); xport_gte_write_data(10, bone_direction.vy); xport_gte_write_data(11, bone_direction.vz);
        xport_gte_execute(0xA00428);
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        root = SquareRoot0PSX(first + third, 0x8003440C);
        angle = ratan2(bone_direction.vy, root);
        xport_gte_write_data(9, desired_direction.vx); xport_gte_write_data(10, desired_direction.vy); xport_gte_write_data(11, desired_direction.vz);
        xport_gte_execute(0xA00428);
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        root = SquareRoot0PSX(first + third, 0x8003440C);
        value = ratan2(desired_direction.vy, root);
        turn = aim_turn(angle - value, full_distance);
        first = r_u32(owner + 0x228); x = first + (turn << 16);
        clamped = (sint32)x;
        if (clamped > 0x02AA0000) clamped = 0x02AA0000;
        if (clamped <= -0x02AA0000) clamped = -0x02AA0000;
        x = (uint32)clamped;
        x = first + (x << 3) - x;
        x = (uint32)((sint32)x >> 3) - first;
        w_u32(owner + 0x234, x);
    }
    mode = r_u32(state + 0x844);
    first = r_u32(owner + 0x228); second = r_u32(owner + 0x234);
    if (mode < 2) {
        gain = r_u32(state + 0x7F8); base = r_u32(state + 0x7F4);
        w_u32(state + 0x7FC, first + second - (base - (gain << 2)));
        first = r_u32(owner + 0x22C); second = r_u32(owner + 0x238);
        gain = r_u32(state + 0x804); base = r_u32(state + 0x800);
        w_u32(state + 0x808, first + second - (base + (gain << 3)));
    } else {
        base = r_u32(state + 0x7F4); w_u32(state + 0x7FC, first + second - base);
        first = r_u32(owner + 0x22C); second = r_u32(owner + 0x238); base = r_u32(state + 0x800);
        w_u32(state + 0x808, first + second - base);
    }
}
