#include <stdlib.h>
#include <string.h>
#include "batch.h"
#include "game_level2p_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include "psx_gte.h"

static void attachment_load_matrix(uint32 matrix)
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

static void attachment_difference(uint32 destination, uint32 first_point, uint32 second_point)
{
    uint32 x, first, y, z, second, third;
    x = r_u16(second_point); first = r_u16(first_point); y = r_u16(first_point + 2); z = r_u16(first_point + 4);
    w_u16(destination, x - first);
    second = r_u16(second_point + 2); third = r_u16(second_point + 4);
    w_u16(destination + 2, second - y); w_u16(destination + 4, third - z);
}

static void attachment_cross(uint32 axis, uint32 vector, uint32 output)
{
    uint32 x, y, z;
    x = (uint32)(sint32)r_s16(axis); y = (uint32)(sint32)r_s16(axis + 2);
    xport_gte_write_control(0, x); z = (uint32)(sint32)r_s16(axis + 4);
    xport_gte_write_control(2, y); xport_gte_write_control(4, z);
    x = (uint32)(sint32)r_s16(vector); y = (uint32)(sint32)r_s16(vector + 2); z = (uint32)(sint32)r_s16(vector + 4);
    xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
    xport_gte_execute(0x178000C);
    x = xport_gte_read_data(9); y = xport_gte_read_data(10); z = xport_gte_read_data(11);
    w_u16(output, x); w_u16(output + 2, y); w_u16(output + 4, z);
}

void attachment_point_native(uint32 target, uint32 owner, uint32 model, uint32 bone, SVECTOR *point, uint32 zero0, uint32 zero1)
{
    if (!model || !point)
        draft_fail_fast("Missing model or native attachment output", target);
    switch (target) {
    case 0x8008DABC:
        level_attachment_point_native(owner, model, bone, xport_host_ref(point), xport_guest_ref(zero0), xport_guest_ref(zero1));
        return;
    case 0x8008BCF0:
        level2p_attachment_point_native(owner, model, bone, xport_host_ref(point), xport_guest_ref(zero0), xport_guest_ref(zero1));
        return;
    default:
        draft_fail_fast("Unknown native attachment point target", target);
        return;
    }
}

void attachment_scale_native(MATRIX *matrix, VECTOR *scale)
{
    VECTOR factors;
    uint32 packed_tail;
    if (!matrix || !scale) {
        draft_fail_fast("Missing native attachment scale buffer", 0x800165D8);
        return;
    }
    factors.vx = scale->vx;
    factors.vy = scale->vy;
    factors.vz = scale->vz;
    packed_tail = (uint32)(sint32)matrix->m[2][2] * (uint32)factors.vz;
    packed_tail = (uint32)((sint32)packed_tail >> 12);
    ScaleMatrix(matrix, &factors);
    /* preserve the original full-word output, including matrix padding */
    memcpy((uint8 *)matrix + 16, &packed_tail, sizeof(packed_tail));
}

void attachment_normalize_native(SVECTOR *vector)
{
    xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
    VectorNormalSS(vector, vector);
}

void sub_80051840(uint32 owner, uint32 model, uint32 attachment, uint32 bone)
{
    MATRIX matrix = {0};
    SVECTOR point0 = {0}, point1 = {0}, primary = {0}, secondary = {0}, cross = {0};
    VECTOR projected = {0}, rotated = {0}, translation = {0}, scale = {0};
    uint32 first, second, third, value, pointer, offset, a, b, c, d;
    uint32 twice_a, twice_b, twice_d, c_square, d_square, x, y, z, destination;
    FUNCTION_MARKER(0x80051840, "LEVEL2P.BIN");
    if (!attachment) return;
    first = r_u32(attachment + 0x3C); second = r_u32(attachment + 0x40); third = r_u32(attachment + 0x44);
    w_u32(attachment + 0x48, first); w_u32(attachment + 0x4C, second); w_u32(attachment + 0x50, third);
    if (r_u32(model + 0x84)) {
        value = r_u32(owner + 0x228); w_u32(attachment + 0x60, value);
        value = r_u32(owner + 0x22C); w_u32(attachment + 0x64, value);
        value = r_u32(owner + 0x230); w_u32(attachment + 0x68, value);
        pointer = r_u32(model + 0x88); offset = bone << 3;
        if (!pointer) return;
        first = r_u32(pointer + offset); second = r_u32(pointer + offset + 4);
        a = (uint32)(sint16)first; b = (uint32)((sint32)first >> 16);
        c = (uint32)(sint16)second; d = (uint32)((sint32)second >> 16);
        xport_gte_write_control(0, (d << 16) | (a & 0xFFFF));
        value = (b << 16) | (c & 0xFFFF);
        xport_gte_write_control(1, value); xport_gte_write_control(3, value);
        xport_gte_write_control(2, ((0 - c) & 0xFFFF) | (d << 16));
        xport_gte_write_control(4, 0 - a);
        twice_a = a << 1; twice_b = b << 1; twice_d = d << 1;
        xport_gte_write_data(0, (d << 17) | (twice_a & 0xFFFF)); xport_gte_write_data(1, 0);
        xport_gte_execute(0x486012); d_square = d * d;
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
        SetRotMatrix(&matrix); SetTransMatrix(&matrix);
        xport_gte_write_data(0, r_u32(attachment + 0x14)); xport_gte_write_data(1, r_u32(attachment + 0x18));
        xport_gte_execute(0x480012);
        matrix.t[0] = xport_gte_read_data(25); matrix.t[1] = xport_gte_read_data(26); matrix.t[2] = xport_gte_read_data(27);
        projected.vx = matrix.t[0]; projected.vy = matrix.t[1]; projected.vz = matrix.t[2];
        ApplyMatrixLV(psx_addr(owner + 0x340, sizeof(MATRIX)), &projected, &rotated);
        MulMatrix2(psx_addr(owner + 0x340, sizeof(MATRIX)), &matrix);
        x = (uint32)rotated.vx + r_u32(owner + 0x354);
        y = (uint32)rotated.vy + r_u32(owner + 0x358);
        z = (uint32)rotated.vz + r_u32(owner + 0x35C);
        matrix.t[0] = x; matrix.t[1] = y; matrix.t[2] = z;
        w_u32(attachment + 0x3C, x << 16);
        w_u32(attachment + 0x40, (uint32)matrix.t[1] << 16);
        w_u32(attachment + 0x44, (uint32)matrix.t[2] << 16);
    } else {
        attachment_point_native(0x8008BCF0, owner, model, bone, &point0, 0, 0);
        w_u32(attachment + 0x3C, (uint32)point0.vx << 16);
        w_u32(attachment + 0x40, (uint32)point0.vy << 16);
        w_u32(attachment + 0x44, (uint32)point0.vz << 16);
        value = r_u32(owner + 0x228); w_u32(attachment + 0x60, value);
        value = r_u32(owner + 0x22C); w_u32(attachment + 0x64, value);
        value = r_u32(owner + 0x230); w_u32(attachment + 0x68, value);
        if (!bone) return;
        value = (uint32)r_s16(attachment + 0x70);
        attachment_point_native(0x8008BCF0, owner, model, value, &point0, 0, 0);
        value = (uint32)r_s16(attachment + 0x72);
        attachment_point_native(0x8008BCF0, owner, model, value, &point1, 0, 0);
        primary.vx = (uint32)(uint16)point1.vx - (uint16)point0.vx;
        primary.vy = (uint32)(uint16)point1.vy - (uint16)point0.vy;
        primary.vz = (uint32)(uint16)point1.vz - (uint16)point0.vz;
        attachment_normalize_native(&primary);
        value = (uint32)r_s16(attachment + 0x6C);
        attachment_point_native(0x8008BCF0, owner, model, value, &point0, 0, 0);
        value = (uint32)r_s16(attachment + 0x6E);
        attachment_point_native(0x8008BCF0, owner, model, value, &point1, 0, 0);
        secondary.vx = (uint32)(uint16)point1.vx - (uint16)point0.vx;
        secondary.vy = (uint32)(uint16)point1.vy - (uint16)point0.vy;
        secondary.vz = (uint32)(uint16)point1.vz - (uint16)point0.vz;
        attachment_normalize_native(&secondary);
        xport_gte_write_control(0, primary.vx); xport_gte_write_control(2, primary.vy); xport_gte_write_control(4, primary.vz);
        xport_gte_write_data(9, secondary.vx); xport_gte_write_data(10, secondary.vy); xport_gte_write_data(11, secondary.vz);
        xport_gte_execute(0x178000C);
        cross.vx = xport_gte_read_data(9); cross.vy = xport_gte_read_data(10); cross.vz = xport_gte_read_data(11);
        xport_gte_write_control(0, primary.vx); xport_gte_write_control(2, primary.vy); xport_gte_write_control(4, primary.vz);
        xport_gte_write_data(9, cross.vx); xport_gte_write_data(10, cross.vy); xport_gte_write_data(11, cross.vz);
        xport_gte_execute(0x178000C);
        secondary.vx = xport_gte_read_data(9); secondary.vy = xport_gte_read_data(10); secondary.vz = xport_gte_read_data(11);
        matrix.m[0][0] = secondary.vx; matrix.m[1][0] = secondary.vy; matrix.m[2][0] = secondary.vz;
        matrix.m[0][1] = cross.vx; matrix.m[1][1] = cross.vy; matrix.m[2][1] = cross.vz;
        matrix.m[0][2] = primary.vx; matrix.m[1][2] = primary.vy; matrix.m[2][2] = primary.vz;
        translation.vx = r_s16(attachment + 0x3E); translation.vy = r_s16(attachment + 0x42); translation.vz = r_s16(attachment + 0x46);
        TransMatrix(&matrix, &translation);
        scale.vx = r_s32(attachment + 0x24) >> 4; scale.vy = r_s32(attachment + 0x28) >> 4; scale.vz = r_s32(attachment + 0x2C) >> 4;
        attachment_scale_native(&matrix, &scale);
    }
    destination = attachment + 0x74;
    if (destination) memcpy(psx_addr(destination, sizeof(matrix)), &matrix, sizeof(matrix));
}

static uint32 firing_timer(uint32 table, uint32 range_offset, uint32 byte_offset)
{
    uint32 range, base, random;
    range = r_u32(table + range_offset); base = r_u8(table + byte_offset);
    if (range)
    {
        random = random_next(); range = r_u32(table + range_offset);
        base += (uint32)((sint32)(random * range) >> 15);
    }
    return base;
}

static uint32 firing_angle(uint32 angle, uint32 spread, uint32 narrow)
{
    sint32 range = (sint16)spread, delta, random;
    if (narrow)
    {
        delta = range >> 1;
        if (range)
        {
            random = random_next(); delta = (-range >> 1) + (random * range >> 15);
        }
    }
    else
    {
        delta = -range;
        if (range)
        {
            random = random_next(); delta = (random * (range * 2) >> 15) - range;
        }
    }
    return angle + ((uint32)delta << 16);
}

static void firing_point(uint32 target, SVECTOR *point)
{
    uint32 first, second, value;
    point->vx = r_s16(target + 0x20E);
    first = r_u32(target + 0x2D4); second = r_u32(target + 0x210);
    value = second - (uint32)((sint32)first >> 1); point->vy = (sint32)value >> 16;
    point->vz = r_s16(target + 0x216);
}

static uint32 firing_spawn(uint32 owner, uint32 table, XportMemoryRef point, uint32 model, uint32 resource, uint32 special)
{
    uint32 first, second, damage;
    if (special)
    {
        first = r_u32(table + 8); second = r_u32(table + 12);
        return level2p_rocket_create_point_refs_native(owner, first, second, point, 0, 0, 0, 0x13F1, 0x800, 0x10000, 0x08000451);
    }
    damage = r_u8(resource + 100) << 16; first = r_u32(table + 8); second = r_u32(table + 12);
    return level2p_bullet_create_point_refs_native(owner, first, second, point, model, 0, 0, damage, 0, 0, 0x13F4, 0x800, 0, 0x08000401);
}

static void firing_sound(uint32 owner, uint32 table, uint32 force_special)
{
    uint32 choice, bank, pointer, flags;
    choice = r_u32(table + 0x28);
    if ((sint32)choice < 0) return;
    bank = r_u32(table + 0x2C);
    if ((sint32)bank < 0)
    {
        pointer = r_u32(owner + 0x100); pointer = r_u32(pointer + 8); bank = r_u16(pointer + 200);
    }
    flags = force_special ? 3 : (r_u32(table + 4) == 0x1773 ? 3 : 0);
    multiplayer_play_voice((sint16)bank, choice, owner, 0x10000, 0, 0x10000, 0x1800, 0, 0, flags, 0);
}

void sub_80051F80(uint32 owner, uint32 target, uint32 kind, uint32 model)
{
    SVECTOR point;
    uint32 data, pointer, resource, spread, mode, table, value, cached, first, second, special, projectile, shot_data;
    XportMemoryRef point_view;
    sint32 angle;
    FUNCTION_MARKER(0x80051F80, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388); pointer = r_u32(owner + 0x1C); first = r_u32(owner + 0x38C);
    mode = r_u8(data + 0x11); resource = r_u32(pointer + 4); spread = r_u16(first + 200);
    table = 0x800942D0 + (kind & 0xFF) * 48;
    if (mode == 0)
    {
        value = r_u8(data + 0x14); value = value ? value - 1 : 0;
        first = r_u8(data + 0x13); w_u8(data + 0x14, value);
        if (!first)
        {
            value = r_u8(data + 0x12); if (value) w_u8(data + 0x12, value - 1);
        }
        goto finish;
    }
    if (mode == 2)
    {
        firing_point(target, &point);
        point_view = xport_host_ref(&point);
        special = r_u32(table + 4) == 0x1773;
        projectile = firing_spawn(owner, table, point_view, model, resource, special);
        if (special)
        {
            if (projectile)
            {
                value = r_u32(projectile + 0x228); w_u32(projectile + 0x228, firing_angle(value, spread, 0));
                value = r_u32(projectile + 0x22C); w_u32(projectile + 0x22C, firing_angle(value, spread, 0));
                shot_data = r_u32(projectile + 0x388); w_u32(projectile + 0x200, 0x820000);
                value = r_u16(shot_data + 0x3A); w_u16(shot_data + 0x3A, value << 1);
                firing_sound(owner, table, 1);
            }
        }
        else if (projectile)
        {
            sub_80051E2C(projectile, owner);
            pointer = r_u32(0x8009943C); pointer = r_u32(pointer + 0x388); first = r_u32(pointer);
            value = r_u32(projectile + 0x228); w_u32(projectile + 0x228, firing_angle(value, spread, (first & 2) != 0));
            value = r_u32(projectile + 0x22C); w_u32(projectile + 0x22C, firing_angle(value, spread, 0));
        }
        level2p_sub_80068E58(data + 0xB68); w_u8(data + 0x11, 0);
        goto finish;
    }
    if (mode != 1 && mode != 3 && mode != 4) goto finish;
    cached = r_u8(data + 0x12);
    if (!cached)
    {
        value = firing_timer(table, 0x24, 0x20); w_u8(data + 0x12, value);
        value = firing_timer(table, 0x1C, 0x18); w_u8(data + 0x13, value); w_u8(data + 0x14, 0);
        goto finish;
    }
    value = r_u8(data + 0x14);
    if (value) { w_u8(data + 0x14, value - 1); goto finish; }
    if (!r_u8(data + 0x13)) { w_u8(data + 0x12, cached - 1); goto finish; }
    value = firing_timer(table, 0x14, 0x10); w_u8(data + 0x14, value);
    first = level2p_sub_8003FB68(owner, target); second = level2p_sub_8003FB68(owner, target);
    angle = (sint16)second; if ((sint16)first < 0) angle = -angle;
    if (angle < 350) mode = r_u8(data + 0x11);
    else
    {
        mode = r_u8(data + 0x11);
        if (mode != 4)
        {
            if (mode != 3) goto finish;
            mode = r_u8(data + 0x11);
        }
    }
    point_view = xport_guest_ref(0);
    if (mode != 3)
    {
        firing_point(target, &point);
        point_view = xport_host_ref(&point);
    }
    special = r_u32(table + 4) == 0x1773;
    projectile = firing_spawn(owner, table, point_view, model, resource, special);
    if (special)
    {
        if (mode == 3)
        {
            if (projectile)
            {
                shot_data = r_u32(projectile + 0x388); w_u32(projectile + 0x200, 0x960000);
                value = r_u16(shot_data + 0x3A); w_u16(shot_data + 0x3A, value << 1);
            }
        }
        else if (projectile)
        {
            value = r_u32(projectile + 0x228); w_u32(projectile + 0x228, firing_angle(value, spread, 0));
            value = r_u32(projectile + 0x22C); value = firing_angle(value, spread, 0);
            shot_data = r_u32(projectile + 0x388); w_u32(projectile + 0x22C, value);
            w_u32(projectile + 0x200, 0x960000);
            value = r_u16(shot_data + 0x3A); w_u16(shot_data + 0x3A, value << 1);
        }
    }
    else if (projectile)
    {
        sub_80051E2C(projectile, owner);
        if (mode != 3)
        {
            pointer = r_u32(0x8009943C); pointer = r_u32(pointer + 0x388); first = r_u32(pointer);
            if (first & 2)
            {
                value = random_next(); value = (uint32)((sint32)(value * 40) >> 15) - 20;
                first = r_u32(projectile + 0x228); w_u32(projectile + 0x228, first + (value << 16));
                value = random_next(); value = (uint32)((sint32)(value * 180) >> 15) - 90;
                first = r_u32(projectile + 0x22C); w_u32(projectile + 0x22C, first + (value << 16));
            }
            else
            {
                value = r_u32(projectile + 0x228); w_u32(projectile + 0x228, firing_angle(value, spread, 0));
                value = r_u32(projectile + 0x22C); w_u32(projectile + 0x22C, firing_angle(value, spread, 0));
            }
        }
    }
    level2p_sub_80068E58(data + 0xB68); firing_sound(owner, table, 0);
    value = r_u8(data + 0x13) - 1; w_u8(data + 0x13, value);
    if (!(value & 0xFF))
    {
        value = r_u32(owner + 0x3C); w_u32(owner + 0x3C, value | 1); w_u8(data + 0x13, 0);
    }
finish:
    value = r_u8(data + 0x11); w_u8(data + 0x10, value);
}

void sub_80053548(void)
{
    uint32 resource, count, row = 0, entry, value, total, frame, table, current;
    FUNCTION_MARKER(0x80053548, "LEVEL2P.BIN");
    resource = r_u32(0x80098FB0); count = r_u32(resource + 0xD8);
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
        current = r_u32(0x80098FB0); count = r_u32(current + 0xD8); ++row;
    } while (row < count);
}

void sub_80053688(void)
{
    FUNCTION_MARKER(0x80053688, "LEVEL2P.BIN");
    sub_80053548();
}

void multiplayer_clear_compartment(uint32 index)
{
    FUNCTION_MARKER(0x80053748, "LEVEL2P.BIN");
    if (compartments.loaded[index] != 0xFFFFFFFF) level2p_sub_8008AE58(index);
    compartments.loaded[index] = 0xFFFFFFFFu;
}

void multiplayer_clear_file_cache(void)
{
    FUNCTION_MARKER(0x8004A0BC, "LEVEL2P.BIN");
    clear_file_cache();
}

void multiplayer_release_compartments(uint32 owner)
{
    uint32 index = 0, count;
    FUNCTION_MARKER(0x80053798, "LEVEL2P.BIN");
    count = compartments.slot_count;
    if ((sint32)count > 0)
    {
        do
        {
            multiplayer_clear_compartment(index); count = compartments.slot_count; ++index;
        } while ((sint32)index < (sint32)count);
    }
    multiplayer_clear_file_cache(); sub_800653D8(owner);
}

void sub_800536A8(uint32 owner, uint32 view)
{
    uint32 index = 0, count, table, buffer;
    FUNCTION_MARKER(0x800536A8, "LEVEL2P.BIN");
    sub_8008BA7C(owner); count = compartments.slot_count;
    if ((sint32)count > 0)
    {
        do
        {
            if (index != compartments.reading)
            {
                table = r_u32(view + 0x2218); buffer = r_u32(view + 0x221C);
                level2p_sub_8008A440(0x8009506C + index * 0xB0, table, buffer, index);
            }
            count = compartments.slot_count; ++index;
        } while ((sint32)index < (sint32)count);
    }
    w_u32(0x800A94A8, 0); level2p_sub_8008A62C();
}

void level2p_sub_8008A560(uint32 packet, uint32 u, uint32 v, uint32 width, uint32 height, uint32 clut_x, uint32 clut_y)
{
    uint32 left, right;
    uint16 page, clut;
    FUNCTION_MARKER(0x8008A560, "LEVEL2P.BIN");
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

static uint32 effect_clip_code(sint32 x, sint32 y, sint32 width, sint32 height)
{
    uint32 code = x < 0 ? 1 : (x >= width ? 2 : 0);
    if (y < 0) code += 4; else if (y >= height) code += 8;
    return code;
}

void level2p_sub_8008A62C(void)
{
    uint32 buffer, table, width, height, index, record, flags, packet, bit, i, value, first, second, third, depth, slot;
    uint32 u, v, texture_width, texture_height, clut_x, clut_y, code0, code1, code2;
    sint32 a, b, c, minimum, maximum, x0, y0, x1, y1, x2, y2;
    FUNCTION_MARKER(0x8008A62C, "LEVEL2P.BIN");
    buffer = r_u32(0x80098B88); table = r_u32(0x80098B84); width = r_u32(0x80098B74); height = r_u32(0x80098B78);
    w_u32(0x1F8003CC, 0x7FF98000); w_u32(0x1F8003BC, table); w_u32(0x1F800398, width); w_u32(0x1F80039C, height);
    for (index = 0; index < 100; ++index)
    {
        record = 0x8008FF3C + (index << 7); flags = r_u32(record);
        if (!(flags & 1)) continue;
        for (i = 0; i < 6; ++i) { value = r_u32(record + 4 + i * 4); xport_gte_write_data(i, value); }
        xport_gte_execute(0x280030); packet = record + buffer * 40 + 0x30; bit = buffer ? 4 : 2;
        if (flags & bit)
        {
            texture_height = r_u16(record + 0x2A); u = r_u16(record + 0x24); v = r_u16(record + 0x26); texture_width = r_u16(record + 0x28);
            clut_x = r_u16(record + 0x2C); clut_y = r_u16(record + 0x2E);
            level2p_sub_8008A560(packet, u, v, texture_width, texture_height, clut_x, clut_y);
            w_u32(record, r_u32(record) & ~bit);
        }
        flags = xport_gte_read_control(31); xport_gte_execute(0x1400006);
        if ((sint32)flags < 0 && (flags & r_u32(0x1F8003CC))) continue;
        if ((sint32)xport_gte_read_data(24) <= 0) continue;
        value = xport_gte_read_data(12); w_u32(0x1F8003A0, value);
        value = xport_gte_read_data(13); w_u32(0x1F8003A4, value);
        value = xport_gte_read_data(14); w_u32(0x1F8003A8, value);
        a = (sint32)xport_gte_read_data(17); b = (sint32)xport_gte_read_data(18); c = (sint32)xport_gte_read_data(19);
        minimum = a < b ? a : b; if (c < minimum) minimum = c;
        maximum = a < b ? b : a; if (maximum < c) maximum = c;
        depth = (uint32)((sint32)((uint32)maximum * 3 + (uint32)minimum) >> 4);
        if ((sint32)depth < 16)
        {
            a = (sint32)xport_gte_read_data(17); b = (sint32)xport_gte_read_data(18); c = (sint32)xport_gte_read_data(19);
            maximum = a < b ? b : a; if (maximum < c) maximum = c;
            if (maximum < 10) continue;
        }
        if ((depth >> 2) >= 0x200) continue;
        x0 = r_s16(0x1F8003A0); y0 = r_s16(0x1F8003A2); x1 = r_s16(0x1F8003A4); y1 = r_s16(0x1F8003A6);
        x2 = r_s16(0x1F8003A8); y2 = r_s16(0x1F8003AA); width = r_u32(0x1F800398); height = r_u32(0x1F80039C);
        w_u32(0x1F80037C, depth);
        code0 = effect_clip_code(x0, y0, (sint32)width, (sint32)height);
        if (code0)
        {
            code1 = effect_clip_code(x1, y1, (sint32)width, (sint32)height);
            if (code1)
            {
                code2 = effect_clip_code(x2, y2, (sint32)width, (sint32)height);
                if (code2 && (code0 & code1 & code2)) continue;
            }
        }
        value = r_u32(record + 0x1C); xport_gte_write_data(0, value);
        value = r_u32(record + 0x20); xport_gte_write_data(1, value); xport_gte_execute(0x180001);
        first = r_u32(0x1F8003A0); second = r_u32(0x1F8003A4); third = r_u32(0x1F8003A8);
        w_u32(packet + 8, first); w_u32(packet + 16, second); w_u32(packet + 24, third);
        value = r_u32(0x1F80037C) - 35; w_u32(0x1F80037C, value);
        if ((sint32)value < 0) w_u32(0x1F80037C, 35);
        value = xport_gte_read_data(14); w_u32(packet + 32, value);
        depth = r_u32(0x1F80037C); table = r_u32(0x1F8003BC); slot = table + ((uint32)((sint32)depth >> 2) << 2);
        first = r_u32(packet); second = r_u32(slot); w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
        depth = r_u32(0x1F80037C); table = r_u32(0x1F8003BC); slot = table + ((uint32)((sint32)depth >> 2) << 2);
        first = r_u32(slot); w_u32(slot, (first & 0xFF000000) | (packet & 0xFFFFFF));
    }
}

uint32 level2p_sub_8008A440(uint32 resource, uint32 ordering_table, uint32 buffer, uint32 index)
{
    uint32 cursor, limit, data, node;
    FUNCTION_MARKER(0x8008A440, "LEVEL2P.BIN");
    cursor = sub_8005365C(buffer, &limit);
    w_u32(0x800A94D8, 0); w_u32(0x800A94DC, 0); w_u32(0x800A94E0, 0);
    w_u32(0x800AA484, 0); limit -= 40;
    /* the original stack swap is private to native callees */
    data = r_u32(resource + 8); node = r_u32(data + 0x14);
    if (r_u32(0x800A94A4)) sub_80013698(node);
    else sub_80089E98(node);
    if (r_u32(0x800A94A0)) cursor = level2p_sub_80088818(cursor, limit, resource, ordering_table, index);
    else cursor = sub_800126A8(cursor, limit, resource, ordering_table);
    sub_8005367C(cursor);
    return r_u32(0x80094C38);
}

static void debug_triangle_input(uint32 vertices)
{
    uint32 first, second, third, value;
    first = vertices + r_u16(0x1F8003EE) * 8; second = vertices + r_u16(0x1F8003F0) * 8;
    third = vertices + r_u16(0x1F8003F2) * 8;
    value = r_u32(first); xport_gte_write_data(0, value); value = r_u32(first + 4); xport_gte_write_data(1, value);
    value = r_u32(second); xport_gte_write_data(2, value); value = r_u32(second + 4); xport_gte_write_data(3, value);
    value = r_u32(third); xport_gte_write_data(4, value); value = r_u32(third + 4); xport_gte_write_data(5, value);
}

static uint32 debug_triangle_visible(uint32 flags)
{
    uint32 value, depth, near_depth, mask = 0, width, height, code0, code1, code2;
    sint32 a, b, c, minimum, maximum, x0, y0, x1, y1, x2, y2;
    if ((sint32)flags < 0 && (flags & r_u32(0x1F8003CC))) return 0;
    if ((sint32)xport_gte_read_data(24) <= 0) return 0;
    value = xport_gte_read_data(12); w_u32(0x1F8003A0, value);
    value = xport_gte_read_data(13); w_u32(0x1F8003A4, value);
    value = xport_gte_read_data(14); w_u32(0x1F8003A8, value);
    a = (sint32)xport_gte_read_data(17); b = (sint32)xport_gte_read_data(18); c = (sint32)xport_gte_read_data(19);
    minimum = a < b ? a : b; if (c < minimum) minimum = c;
    maximum = a < b ? b : a; if (maximum < c) maximum = c;
    depth = (uint32)((sint32)((uint32)maximum * 3 + (uint32)minimum) >> 4); near_depth = r_u32(0x1F80038C) << 2;
    w_u32(0x1F800380, (uint32)a); w_u32(0x1F800384, (uint32)b); w_u32(0x1F800388, (uint32)c);
    if (a < (sint32)near_depth) { mask |= 1; if (a < 200) mask |= 8; }
    if (b < (sint32)near_depth) { mask |= 2; if (b < 200) mask |= 16; }
    if (c < (sint32)near_depth) { mask |= 4; if (c < 200) mask |= 32; }
    if ((sint32)depth < 16)
    {
        a = (sint32)xport_gte_read_data(17); b = (sint32)xport_gte_read_data(18); c = (sint32)xport_gte_read_data(19);
        maximum = a < b ? b : a; if (maximum < c) maximum = c;
        if (maximum < 10) return 0;
    }
    if ((depth >> 2) >= 512) return 0;
    x0 = r_s16(0x1F8003A0); y0 = r_s16(0x1F8003A2); x1 = r_s16(0x1F8003A4);
    w_u32(0x1F80037C, depth);
    y1 = r_s16(0x1F8003A6); x2 = r_s16(0x1F8003A8); y2 = r_s16(0x1F8003AA);
    width = r_u32(0x1F800398); height = r_u32(0x1F80039C);
    code0 = effect_clip_code(x0, y0, (sint32)width, (sint32)height);
    if (code0)
    {
        code1 = effect_clip_code(x1, y1, (sint32)width, (sint32)height);
        if (code1)
        {
            code2 = effect_clip_code(x2, y2, (sint32)width, (sint32)height);
            if (code2 && (code0 & code1 & code2)) return 0;
        }
    }
    return mask ? mask << 1 : 1;
}

static void debug_triangle_color(uint32 cursor, uint32 node_slot, uint32 mode, uint32 index)
{
    uint32 i, node, bits, wanted, found = 0, bit = 0, selected = 0, quotient, remainder, color;
    if (mode == 1)
    {
        w_u32(cursor + 4, 0); w_u32(cursor + 12, 0); w_u32(cursor + 20, 0); w_u32(cursor + 28, 0);
        if (index == 0 || index == 3) for (i = 0; i < 4; ++i) w_u8(cursor + 4 + i * 8, 255);
        if (index == 1 || index == 3) for (i = 0; i < 4; ++i) w_u8(cursor + 5 + i * 8, 255);
        if (index == 2) for (i = 0; i < 4; ++i) w_u8(cursor + 6 + i * 8, 255);
        return;
    }
    node = r_u32(node_slot); bits = r_u32(node + (mode == 2 ? 16 : 20)); color = 0xFFFFFF00;
    if (bits)
    {
        wanted = ((r_u32(0x800968E4) >> 5) & 31) + 1;
        do
        {
            if (bits & (1u << bit)) { ++found; selected = bit; }
            bit = (bit + 1) & 31;
        } while (found < wanted);
        w_u8(cursor + 4, selected); w_u8(cursor + 7, 0);
        quotient = (selected + 1) / 6; remainder = (selected + 1) % 6;
        w_u8(cursor + 6, quotient * 51); w_u8(cursor + 5, remainder * 51); color = r_u32(cursor + 4);
        if (color != selected + (remainder * 51 << 8) + (quotient * 51 << 16))
            printf_no_arguments_guest(0x8003D830, 17);
    }
    w_u32(cursor + 4, color); w_u32(cursor + 12, color); w_u32(cursor + 20, color); w_u32(cursor + 28, color);
}

uint32 level2p_sub_80088818(uint32 cursor, uint32 limit, uint32 resource, uint32 ordering_table, uint32 index)
{
    uint32 total, row = 0, level, focus, near_depth, vertices, data, fog, colors, width, height, node_slot, node, triangle, remaining;
    uint32 value, pair, z, flags, visible, first, second, third, color0, color1, color2, mode, depth, table, slot;
    FUNCTION_MARKER(0x80088818, "LEVEL2P.BIN");
    total = r_u32(0x800A94E0); level = r_u32(0x80098FB0); focus = r_u32(0x80099438); near_depth = r_u32(0x800A94B0);
    vertices = r_u32(resource + 0x2C); data = r_u32(resource + 8); fog = r_s16(level + 0xCC); colors = r_u32(data + 0x18);
    w_u32(0x1F8003BC, ordering_table); width = r_u32(0x80098B74); height = r_u32(0x80098B78);
    w_u32(0x1F8003C8, level + 0xDC); w_u32(0x1F8003CC, 0x7FF98000);
    w_u32(0x1F8003F4, 0); w_u32(0x1F8003F8, 0); w_u32(0x1F8003FC, focus);
    w_u32(0x1F800398, width); w_u32(0x1F80039C, height); w_u32(0x1F80038C, near_depth); w_u32(0x1F8003C4, fog);
    /* TODO: Original packet admission only compares the cursor, without reserving 40 bytes */
    while (row < total && cursor < limit)
    {
        node_slot = 0x800A94E4 + (row << 2); node = r_u32(node_slot); triangle = r_u32(node + 24);
        pair = resource_lwl_lwr(triangle); z = r_s16(triangle + 4);
        resource_swl_swr(0x1F8003EE, pair); w_u16(0x1F8003F2, z); xport_gte_read_control(31);
        debug_triangle_input(vertices); node = r_u32(node_slot); remaining = r_u32(node + 12);
        value = r_u32(0x1F8003F8); w_u32(0x1F8003F8, value + remaining); xport_gte_execute(0x280030);
        while ((sint32)remaining > 0 && cursor < limit)
        {
            --remaining; pair = resource_lwl_lwr(0x1F8003EE); z = r_s16(0x1F8003F2);
            resource_swl_swr(0x1F8003E8, pair); w_u16(0x1F8003EC, z);
            if ((sint32)remaining > 0) triangle += 16;
            data = r_u32(resource + 0x2C); flags = xport_gte_read_control(31); xport_gte_execute(0x1400006);
            pair = resource_lwl_lwr(triangle); z = r_s16(triangle + 4);
            resource_swl_swr(0x1F8003EE, pair); w_u16(0x1F8003F2, z); debug_triangle_input(data);
            visible = debug_triangle_visible(flags);
            if (!visible) { xport_gte_execute(0x280030); continue; }
            value = r_u32(0x1F8003F4); first = r_u16(0x1F8003E8); second = r_u16(0x1F8003EA);
            value += 1; second = colors + second * 4;
            first = colors + first * 4; pair = r_u32(0x1F8003A4); z = r_u32(0x1F8003A8);
            w_u32(0x1F8003F4, value); third = r_u16(0x1F8003EC);
            color0 = r_u32(first); color1 = r_u32(second); color2 = r_u32(colors + third * 4); value = r_u32(0x1F8003A0);
            w_u32(0x1F8003B0, color0); w_u32(0x1F8003B4, color1); w_u32(0x1F8003B8, color2);
            w_u32(cursor + 8, value); w_u32(cursor + 32, value); w_u32(cursor + 16, pair); w_u32(cursor + 24, z);
            mode = r_u32(0x800A94A0); debug_triangle_color(cursor, node_slot, mode, index);
            depth = r_u32(0x1F80037C); table = r_u32(0x1F8003BC); slot = table + ((uint32)((sint32)depth >> 2) << 2);
            first = r_u32(cursor); second = r_u32(slot); w_u32(cursor, (first & 0xFF000000) | second); w_u32(slot, cursor & 0xFFFFFF);
            xport_gte_execute(0x280030); w_u8(cursor + 3, 9); w_u8(cursor + 7, 0x5C); w_u32(cursor + 36, 0x55555555);
            w_u8(cursor + 23, 0); w_u8(cursor + 31, 0); cursor += 40;
        }
        ++row;
    }
    return cursor;
}







uint32 sub_800126A8(uint32 packet, uint32 end, uint32 region, uint32 ordering_table)
{
    uint32 count, radius, light, vertices, position[3], index, leaf, triangle, remaining, packed;
    uint32 ids[3], point[3], xy[3], z[3], colors[3], screens[3], depths[3];
    uint32 parameters, next_triangle, classification, table, counter, uv, fog_depth, fog;
    uint32 factor, texture, command, tag, header, recursion_depth, near;
    FUNCTION_MARKER(0x800126A8, "SLUS_009.74");
    count = r_u32(0x800A94E0);
    radius = r_u16(0x800A94D0);
    light = r_u32(0x80099438);
    w_u16(0x1F8003B8, 0); w_u16(0x1F8003BA, 0);
    vertices = r_u32(region + 0x2C);
    if (light) {
        for (index = 0; index < 3; ++index) position[index] = (sint32)r_u32(light + 0x20C + index * 4) >> 16;
        for (index = 0; index < 3; ++index) w_u16(0x1F800390 + index * 2, position[index]);
        for (index = 0; index < 3; ++index) w_u16(0x1F800396 + index * 2, position[index] - radius);
        for (index = 0; index < 3; ++index) w_u16(0x1F80039C + index * 2, position[index] + radius);
    }
    near = r_u32(0x800A94B0);
    w_u32(0x1F8003A4, near);
    xy[0] = r_u32(0x80098B74); xy[1] = r_u32(0x80098B78);
    w_u32(0x1F800000, 0x1F800050);
    w_u16(0x1F8003CC, xy[0]); w_u16(0x1F8003CE, xy[1]);
    parameters = r_u32(0x80098FB0);
    for (;;) {
        --count;
        if ((sint32)count < 0 || packet + 640 >= end) return packet;
        leaf = r_u32(0x800A94E4 + count * 4);
        if (light) w_u32(0x8001366C, sub_800135F8(leaf, 0x1F800000));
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
            classification = sub_80012D5C(next_triangle, vertices, 0x1F800000);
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
            if (light && (sint32)(r_u32(0x8001366C) - 1) >= 0)
                sub_80012FF8(region, vertices, 0x1F800000, colors);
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
                recursion_depth = r_u32(0x800A94AC);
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
                packet = sub_80011B48(0x1F800014, packet, classification >> 1, recursion_depth - 1);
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

uint32 multiplayer_create_compartments(void)
{
    char *filename;
    uint32 owner, flags, resource, value, next_id = 1, selected = 0;
    FILE_ENTRY *found;
    uint32 scanned = 0, identifier, count, size, row = 0, destination = 0x8009532C;
    FUNCTION_MARKER(0x800538C0, "LEVEL2P.BIN");
    compartments.largest_file = 0;
    owner = level2p_sub_80066934(0, 0x1C, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner) return 0;
    w_u32(owner + 8, 3); w_u32(owner + 0x10, 0x203);
    w_u32(owner + 0x36C, 0x80053688); w_u32(owner + 0x370, 0x800536A8);
    w_u32(owner + 0x384, 0x80053798);
    w_u32(owner + 0x270, 0x10000); w_u32(owner + 0x274, 0x10000); w_u32(owner + 0x278, 0x10000);
    flags = r_u32(owner + 0xC); resource = r_u32(0x80098FB0);
    w_u32(owner + 0x14, 0); w_u32(owner + 0x374, 0); w_u32(owner + 0x378, 0);
    w_u32(owner + 0x20C, 0); w_u32(owner + 0x210, 0); w_u32(owner + 0x214, 0);
    w_u32(owner + 0x228, 0); w_u32(owner + 0x22C, 0); w_u32(owner + 0x230, 0);
    w_u32(owner + 0x284, 1); w_u32(owner + 0xC, flags | 0x08020000);
    value = r_u32(resource + 0x98); value = sub_80036BF0(value << 1);
    resource = r_u32(0x80098FB0); w_u32(0x80094C60, value);
    value = r_u32(resource + 0x80); compartments.file_count = value;
    value = r_u32(resource + 0x84); if (value > 4u) draft_fail_fast("Invalid compartment count", value);
    compartments.slot_count = value;
    while ((sint32)scanned < (sint32)compartments.file_count)
    {
        do
        {
            identifier = next_id++; resource = r_u32(0x80098FB0);
            filename = tsp_filename_native(resource, (sint32)identifier);
            found = file_list_add_name_native(filename, (uint32)strlen(filename) + 1);
            free(filename);
        } while (!found);
        resource = r_u32(0x80098FB0); value = r_u32(resource + 0x88);
        if ((sint32)value < (sint32)next_id)
        {
            count = r_u32(resource + 0x84);
            if ((sint32)selected < (sint32)count)
            {
                compartments.initial[selected] = next_id - 1; ++selected;
            }
        }
        size = found->size; value = compartments.largest_file;
        if (value < size) compartments.largest_file = size;
        ++scanned;
    }
    count = compartments.slot_count;
    if ((sint32)count > 0)
    {
        do
        {
            value = compartments.largest_file; ++row;
            value = sub_80036BF0(value + 0x7FF);
            w_u32(destination, value);
            count = compartments.slot_count; destination += 4;
        } while ((sint32)row < (sint32)count);
    }
    return owner;
}

void multiplayer_reset_compartment_request(void)
{
    FUNCTION_MARKER(0x80053B04, "LEVEL2P.BIN");
    w_u32(0x80095350, 0); compartments.missing_count = 0; compartments.replaceable_count = 0;
}

void level2p_sub_80053DD0(uint32 value)
{
    FUNCTION_MARKER(0x80053DD0, "LEVEL2P.BIN");
    w_u32(0x80095350, value); multiplayer_update_compartments();
}

void multiplayer_reset_face_animations(void)
{
    uint32 index;
    FUNCTION_MARKER(0x80053FD8, "LEVEL2P.BIN");
    for (index = 0; index < 4; ++index) {
        multiplayer_clear_face_animations(index);
    }
    index = 98;
    do { compartments.frames[index] = 0xFFu; --index; } while ((sint32)index >= 0);
}

uint32 sub_80054510(uint32 owner, uint32 point, uint32 angle_output)
{
    FUNCTION_MARKER(0x80054510, "LEVEL2P.BIN");
    return relative_bearing_refs_native(owner, xport_guest_ref(point), xport_guest_ref(angle_output));
}

uint32 sub_80054718(uint32 owner, uint32 target, uint32 limit)
{
    sint16 difference[3];
    SVECTOR bone;
    uint8 normal[8] = {0}, impact[8];
    uint32 fraction, start[3], end[3], data, model, first, second, third, bone_index, value;
    FUNCTION_MARKER(0x80054718, "LEVEL2P.BIN");
    data = r_u32(owner + 0x38C);
    first = r_u32(owner + 0x20C); second = r_u32(target + 0x20C);
    difference[0] = (sint32)(first - second) >> 16;
    first = r_u32(owner + 0x210); second = r_u32(target + 0x210);
    difference[1] = (sint32)(first - second) >> 16;
    first = r_u32(owner + 0x214); second = r_u32(target + 0x214);
    difference[2] = (sint32)(first - second) >> 16;
    bone_index = r_s16(data + 0xAA); model = r_u32(owner + 0x100);
    attachment_point_native(0x8008BCF0, owner, model, bone_index, &bone, 0, 0);
    first = (uint32)bone.vx; third = (uint32)bone.vz; start[0] = first << 16;
    second = (uint32)bone.vy; start[2] = third << 16; start[1] = second << 16;
    end[0] = r_u32(target + 0x20C);
    first = r_u32(target + 0x210); second = r_u32(target + 0x2D4); end[1] = first - second;
    end[2] = r_u32(target + 0x214);
    
    value = vector_magnitude_native(xport_host_ref(difference));
    if ((sint32)value >= (sint32)limit) return 0;
    value = level2p_ray_query_native(xport_host_ref(start), xport_host_ref(end),
        xport_host_ref(normal), xport_host_ref(impact), xport_host_ref(&fraction),
        xport_guest_ref(owner + 0x318), 0);
    return value >> 31;
}

uint32 sub_80054850(uint32 angle)
{
    FUNCTION_MARKER(0x80054850, "LEVEL2P.BIN");
    while ((sint16)angle < -0x800) angle += 0x1000;
    while ((sint16)angle > 0x800) angle -= 0x1000;
    return (uint32)(sint16)angle;
}

uint32 level2p_sub_8007D038(uint32 owner)
{
    uint32 target, first, second;
    FUNCTION_MARKER(0x8007D038, "LEVEL2P.BIN");
    target = r_u32(0x8009943C); first = sub_800517E8(owner, target);
    target = r_u32(0x80099440); second = sub_800517E8(owner, target);
    if ((sint32)second < (sint32)first) return r_u32(0x80099440);
    return r_u32(0x8009943C);
}

uint32 level2p_sub_80054948(uint32 owner)
{
    uint32 target;
    FUNCTION_MARKER(0x80054948, "LEVEL2P.BIN");
    target = level2p_sub_8007D038(owner); return level2p_sub_80054978(owner, target);
}

static void collision_transform_point(uint32 point)
{
    uint32 x, y, z;
    x = r_u32(point); xport_gte_write_data(0, x); x = r_u32(point + 4); xport_gte_write_data(1, x);
    xport_gte_execute(0x480012);
    x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
    w_u16(point, x); w_u16(point + 2, y); w_u16(point + 4, z);
}

uint32 sub_80054978(uint32 owner, uint32 target)
{
    SVECTOR first, second, direction, delta;
    MATRIX matrix;
    uint32 radius, data, model, value, reference, reference_data, offset, pointer;
    uint32 word0, word1, q0, q1, q2, q3, square2, square3, diagonal, index;
    uint32 x, y, z, a, b, c;
    FUNCTION_MARKER(0x80054978, "LEVEL2P.BIN");
    radius = r_u16(owner + 0x2E8);
    data = r_u32(target + 0x388);
    if (!radius) {
        pointer = r_u32(owner + 0x38C);
        if (pointer) radius = r_u16(pointer + 0xC6);
    }
    model = r_u32(target + 0x100);
    /* legacy repair: a missing model cannot define the query axis */
    if (!model) return 0;
    value = r_u32(model + 0x84);
    if (value) {
        pointer = r_u32(owner + 0x388);
        data = r_u32(model + 8);
        value = r_u32(pointer + 0xA0);
        offset = r_s16(data + 0xD6);
        reference = 0;
        if (value) reference = r_u32(0x80099460 + (value & 0xFFFF) * 4);
        offset <<= 3;
        pointer = r_u32(model + 0x88);
        /* legacy repair: reject an absent resolved quaternion owner */
        if (!reference) return 0;
        reference_data = r_u32(reference + 0x388);
        pointer += offset;
        word0 = r_u32(pointer);
        word1 = r_u32(pointer + 4);
        q0 = (sint16)word0;
        q1 = (sint32)word0 >> 16;
        q2 = (sint16)word1;
        q3 = (sint32)word1 >> 16;
        xport_gte_write_control(0, (q3 << 16) | (q0 & 0xFFFF));
        value = (q1 << 16) | (q2 & 0xFFFF);
        xport_gte_write_control(1, value);
        xport_gte_write_control(3, value);
        xport_gte_write_control(2, ((0 - q2) & 0xFFFF) | (q3 << 16));
        xport_gte_write_control(4, 0 - q0);
        xport_gte_write_data(0, (q3 << 17) | ((q0 << 1) & 0xFFFF));
        xport_gte_write_data(1, 0);
        xport_gte_execute(0x486012);
        square3 = q3 * q3;
        a = xport_gte_read_data(25);
        b = xport_gte_read_data(26);
        c = xport_gte_read_data(27);
        xport_gte_write_data(0, (q1 << 1) & 0xFFFF);
        xport_gte_write_data(1, q3 << 1);
        a -= 0x1000;
        xport_gte_execute(0x486012);
        matrix.m[0][0] = (sint16)a;
        matrix.m[1][0] = (sint16)b;
        matrix.m[2][0] = (sint16)c;
        a = xport_gte_read_data(25);
        b = xport_gte_read_data(26);
        c = xport_gte_read_data(27);
        square2 = q2 * q2;
        xport_gte_write_data(0, (0 - (q1 << 1)) << 16);
        xport_gte_write_data(1, q0 << 1);
        b -= 0x1000;
        xport_gte_execute(0x486012);
        diagonal = (((uint32)((sint32)square2 >> 12) + (uint32)((sint32)square3 >> 12)) << 1) - 0x1000;
        matrix.m[0][1] = (sint16)a;
        matrix.m[1][1] = (sint16)b;
        matrix.m[2][1] = (sint16)c;
        a = xport_gte_read_data(25);
        b = xport_gte_read_data(26);
        matrix.m[0][2] = (sint16)a;
        matrix.m[1][2] = (sint16)b;
        matrix.m[2][2] = (sint16)diagonal;
        pointer = r_u32(model + 0x94);
        matrix.t[0] = r_s16(pointer + offset);
        pointer = r_u32(model + 0x94);
        matrix.t[1] = r_s16(pointer + offset + 2);
        pointer = r_u32(model + 0x94);
        matrix.t[2] = r_s16(pointer + offset + 4);
        gte_SetRotMatrix(&matrix);
        gte_SetTransMatrix(&matrix);
        pointer = r_u32(model + 8);
        value = r_u32(pointer + 0xE0);
        xport_gte_write_data(0, value);
        value = r_u32(pointer + 0xE4);
        xport_gte_write_data(1, value);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        first.vx = (sint16)x;
        first.vy = (sint16)y;
        first.vz = (sint16)z;
        x = (uint16)first.vx;
        z = (uint16)first.vz;
        y = (uint16)first.vy;
        second.vz = (sint16)(z + 100);
        second.vx = (sint16)x;
        second.vy = (sint16)y;
        attachment_load_matrix(target + 0x340);
        xport_gte_write_data(0, (uint16)first.vx | ((uint32)(uint16)first.vy << 16));
        xport_gte_write_data(1, (uint16)first.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        first.vx = (sint16)x;
        first.vy = (sint16)y;
        first.vz = (sint16)z;
        value = (uint16)first.vy;
        a = r_u16(reference_data + 0x94);
        first.vy = (sint16)(value + a);
        xport_gte_write_data(0, (uint16)second.vx | ((uint32)(uint16)second.vy << 16));
        xport_gte_write_data(1, (uint16)second.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        second.vx = (sint16)x;
        second.vy = (sint16)y;
        second.vz = (sint16)z;
        value = (uint16)second.vy;
        a = r_u16(reference_data + 0x94);
        second.vy = (sint16)(value + a);
    } else {
        index = r_u8(data + 0x55);
        value = r_s16(0x8008F92C + index * 68);
        model = r_u32(target + 0x100);
        if (!model) return 0;
        level2p_attachment_point_native(target, model, value, xport_host_ref(&first), xport_guest_ref(0), xport_guest_ref(0));
        index = r_u8(data + 0x55);
        value = r_s16(0x8008F92E + index * 68);
        model = r_u32(target + 0x100);
        if (!model) return 0;
        level2p_attachment_point_native(target, model, value, xport_host_ref(&second), xport_guest_ref(0), xport_guest_ref(0));
    }
    direction.vx = (sint16)((uint16)second.vx - (uint16)first.vx);
    direction.vy = (sint16)((uint16)second.vy - (uint16)first.vy);
    direction.vz = (sint16)((uint16)second.vz - (uint16)first.vz);
    attachment_normalize_native(&direction);
    x = r_u16(target + 0x2E0);
    first.vx = (sint16)x;
    y = r_u16(target + 0x2E2);
    first.vy = (sint16)y;
    z = r_u16(target + 0x2E4);
    first.vz = (sint16)z;
    a = r_u16(owner + 0x2E0);
    second.vx = (sint16)a;
    b = r_u16(owner + 0x2E2);
    second.vy = (sint16)b;
    value = a - x;
    c = r_u16(owner + 0x2E4);
    delta.vx = (sint16)value;
    delta.vy = (sint16)(b - y);
    second.vz = (sint16)c;
    delta.vz = (sint16)(c - z);
    x = delta.vx;
    y = delta.vy;
    xport_gte_write_control(0, x);
    z = delta.vz;
    xport_gte_write_control(2, y);
    xport_gte_write_control(4, z);
    x = direction.vx;
    y = direction.vy;
    z = direction.vz;
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x178000C);
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    delta.vx = (sint16)x;
    delta.vy = (sint16)y;
    delta.vz = (sint16)z;
    x = (uint16)delta.vx;
    y = (uint16)delta.vy;
    z = (uint16)delta.vz;
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);
    radius *= radius;
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    return (sint32)(x + y + z) <= (sint32)radius;
}

uint32 sub_80054EB0(uint32 owner, uint32 state, uint32 index)
{
    FUNCTION_MARKER(0x80054EB0, "LEVEL2P.BIN");
    return record_bearing_state_refs_native(1, owner, xport_guest_ref(state), index);
}

uint32 sub_800551A4(uint32 owner, uint32 kind)
{
    sint16 difference[3];
    sint32 vertical;
    uint32 current, best = 0x7FFF, selected = 0, first, second, distance;
    FUNCTION_MARKER(0x800551A4, "LEVEL2P.BIN");
    current = r_u32(0x80099434);
    while (current) {
        if (r_u32(current + 8) == kind && current != owner && !(r_u32(current + 0xC) & 0x20080000)) {
            first = r_u32(owner + 0x20C); second = r_u32(current + 0x20C);
            difference[0] = (sint32)(first - second) >> 16;
            first = r_u32(owner + 0x210); second = r_u32(current + 0x210);
            difference[1] = (sint32)(first - second) >> 16;
            first = r_u32(owner + 0x214); second = r_u32(current + 0x214);
            difference[2] = (sint32)(first - second) >> 16;
            /* pending adapter TODO: readonly six-byte difference */
            distance = vector_magnitude_native(xport_host_ref(difference));
            if ((uint16)distance < (uint16)best) {
                vertical = difference[1];
                if (vertical < 0) vertical = -vertical;
                if (vertical < 1000) { selected = current; best = distance; }
            }
        }
        current = r_u32(current + 4);
    }
    return selected;
}

uint32 sub_80055430(uint32 owner, uint32 flags, uint32 step)
{
    SVECTOR vector = {0};
    uint32 start[3], end[3], normal[2], impact[2], fraction = 0;
    uint32 height, y, z, x, result;
    sint32 floor;
    FUNCTION_MARKER(0x80055430, "LEVEL2P.BIN");
    switch (flags & 0xF) {
    case 1: vector.vx = 0 - step; break;
    case 2: vector.vx = step; break;
    case 4: vector.vz = step; break;
    case 8: vector.vz = 0 - step; break;
    default: return 0;
    }
    attachment_load_matrix(owner + 0x340);
    xport_gte_write_data(0, (uint32)(uint16)vector.vx | ((uint32)(uint16)vector.vy << 16));
    xport_gte_write_data(1, (uint16)vector.vz);
    xport_gte_execute(0x480012);
    x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
    vector.vx = x; vector.vy = y; vector.vz = z;
    xport_gte_read_control(31);
    height = r_u32(owner + 0x2D4);
    if (!(flags & 0x10)) height = (uint32)((sint32)height >> 1);
    end[0] = r_u32(owner + 0x20C);
    y = r_u32(owner + 0x210); y -= height;
    end[1] = y;
    z = r_u32(owner + 0x214);
    start[0] = (uint32)(sint32)vector.vx << 16;
    start[1] = y;
    start[2] = (uint32)(sint32)vector.vz << 16;
    end[2] = z;
    result = level2p_ray_query_native(xport_host_ref(start), xport_host_ref(end),
        xport_host_ref(normal), xport_host_ref(impact), xport_host_ref(&fraction),
        xport_guest_ref(owner + 0x318), 0);
    if ((sint32)result >= 0) return 0;
    if (r_u32(owner + 0x10) & 0x200000) {
        floor = surface_floor_image_refs_native(1, xport_host_ref(start), xport_guest_ref(0),
            1, xport_guest_ref(0), 0, 1);
        w_u16(0x800AADC0, floor);
        if (r_s16(owner + 0x212) - (sint16)floor < -400) return 0;
    }
    return step + 1;
}

uint32 sub_80055660(uint32 identifier)
{
    sint32 count, requested;
    uint32 pointer, index = 0;
    FUNCTION_MARKER(0x80055660, "LEVEL2P.BIN");
    count = r_s32(0x8009A07C); pointer = r_u32(0x8009A080);
    if (count > 0) {
        requested = (sint16)identifier;
        do {
            if (r_s16(pointer) == requested) return (sint32)index;
            ++index; pointer += 8;
        } while ((sint32)index < count);
    }
    level2p_sub_800885B8(4, 0x40);
    return -1;
}

uint32 sub_800556C8(uint32 owner, uint32 index)
{
    sint16 difference[3];
    sint32 count, selected = -1;
    uint32 pointer, point, row = 0, best = 0x7FFF, first, second, distance;
    FUNCTION_MARKER(0x800556C8, "LEVEL2P.BIN");
    count = r_s32(0x8009A07C);
    if (count < (sint32)index || (sint32)index < 0) level2p_sub_800885B8(4, 0x40);
    pointer = r_u32(0x8009A080) + (index << 3);
    count = r_s16(pointer + 2); point = r_u32(pointer + 4);
    while ((sint32)row < count) {
        first = (uint32)(sint32)r_s16(owner + 0x20E); second = r_u16(point);
        difference[0] = first - second;
        first = (uint32)(sint32)r_s16(owner + 0x212); second = r_u16(point + 2);
        difference[1] = first - second;
        first = (uint32)(sint32)r_s16(owner + 0x216); second = r_u16(point + 4);
        difference[2] = first - second;
        /* pending adapter TODO: length consumes only six defined local bytes */
        distance = vector_magnitude_native(xport_host_ref(difference));
        if ((uint16)distance < (uint16)best) { selected = (sint32)row; best = distance; }
        ++row; point += 0x14;
    }
    return selected;
}

uint32 sub_800557D8(uint32 owner, uint32 command)
{
    uint32 packed, model, animation, pointer, header, state, value, end, count;
    uint32 source, destination, length, first, second, data, index, words[2];
    uint32 word, address, lane, left, right;
    sint32 mode, countdown;
    FUNCTION_MARKER(0x800557D8, "LEVEL2P.BIN");
    packed = r_u16(command); model = r_u32(owner + 0x100);
    mode = (sint16)packed >> 12; animation = packed & 0xFFF;
    pointer = r_u32(model + 0x78); value = r_u32(pointer + animation * 4);
    if (!value) level2p_sub_800885B8(1, 0x100);
    header = r_u32(0x8009617C); w_u16(header, animation);
    count = r_u16(command + 4); w_u16(header + 2, count);
    if ((sint16)count < 3) count = 3;
    state = r_u32(0x8009618C); w_u16(header + 4, count);
    end = (uint32)(sint32)r_s16(command + 6); w_u16(state + 0x18, end);
    if (end == 0xFFFFFFFF) {
        if (r_u32(model + 0x74)) {
            pointer = r_u32(model + 0x78); pointer = r_u32(pointer + animation * 4);
            value = r_u8(pointer);
        } else {
            pointer = r_u32(model + 8); pointer = r_u32(pointer + 0x98);
            value = r_u16(pointer + animation * 0x10 + 4);
        }
        w_u16(state + 0x18, value - 1);
    } else if (end == (uint32)(sint32)r_s16(header + 2)) w_u16(state + 0x18, 0xFFFF);
    if (!r_u32(0x80096178)) {
        if (mode == 1) {
            if (r_u32(model + 0x74)) {
                pointer = r_u32(owner + 0x100);
                for (word = 0; word < 2; ++word) {
                    address = pointer + 0x98 + word * 4; lane = address & 3;
                    left = r_masked_u32((address + 3) & ~3U, (1U << (((address + 3) & 3) + 1)) - 1);
                    right = r_masked_u32(address & ~3U, (15U << lane) & 15);
                    words[word] = lane ? (right >> (lane * 8)) | (left << ((4 - lane) * 8)) : right;
                }
                for (word = 0; word < 2; ++word) {
                    address = pointer + 0xA0 + word * 4; lane = (address + 3) & 3;
                    w_masked_u32((address + 3) & ~3U, words[word] >> ((3 - lane) * 8), (1U << (lane + 1)) - 1);
                    lane = address & 3;
                    w_masked_u32(address & ~3U, words[word] << (lane * 8), (15U << lane) & 15);
                }
                pointer = r_u32(owner + 0x100); source = r_u32(pointer + 0x88);
                if (source) {
                    length = r_u16(pointer + 0x72); destination = r_u32(pointer + 0x8C);
                    /* sdk boundary retains the existing forward byte-copy adapter */
                    draft_missing_call(0x800154EC, destination, source, length << 3);
                }
            } else {
                destination = r_u32(model + 0x30); length = r_u16(model + 0x3C); source = r_u32(model + 0x2C);
                draft_missing_call(0x800154EC, destination, source, length << 3);
            }
            w_u16(model + 0x3E, 4); w_u16(model + 0x40, 0xFFFF);
        } else if (mode == 2) w_u16(model + 0x3E, 0);
        else {
            countdown = r_s16(model + 0x3E); value = r_u16(model + 0x3E);
            if (countdown > 0) w_u16(model + 0x3E, value - 1);
        }
    }
    if (r_u32(model + 0x74)) {
        pointer = r_u32(model + 0x78); pointer = r_u32(pointer + animation * 4); value = r_u8(pointer + 2);
        if (value) {
            data = r_u32(model + 8); value = r_u32(data + (value - 1) * 4 + 0xEC);
            index = level2p_sub_80065BF8(value);
            if ((sint32)index < 0) level2p_sub_800885B8(2, 0x18);
            data = level2p_sub_80065BB8(index);
            value = r_u32(data + 0x38); w_u32(model + 0x7C, value);
            value = r_u32(data + 0x84); w_u32(model + 0x80, value);
        } else {
            first = r_u32(model + 8); second = r_u32(model + 8);
            value = r_u32(first + 0x38); w_u32(model + 0x7C, value);
            value = r_u32(second + 0x84); w_u32(model + 0x80, value);
        }
    } else {
        pointer = r_u32(model + 8); pointer = r_u32(pointer + 0x98);
        value = r_u16(pointer + animation * 0x10 + 4);
        if (!value) level2p_sub_800885B8(1, 0x100);
    }
    level2p_sub_8003F508(owner);
    state = r_u32(0x8009618C); w_u16(state + 0x1C, 0);
    w_u32(owner + 0x248, 0); w_u32(owner + 0x244, 0); w_u32(owner + 0x240, 0);
    w_u32(0x80096188, 1);
    return command + 8;
}

static void command_mask_update(uint32 owner, uint32 command, uint32 flags, uint32 offset, uint32 set)
{
    uint32 operand, mask, state, value;
    operand = r_u32(command + 4); mask = sub_8005A984(1, flags, operand, owner);
    state = r_u32(0x8009618C); value = r_u32(state + offset);
    w_u32(state + offset, set ? value | mask : value & ~mask);
}

uint32 sub_80055B0C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, first, offset;
    FUNCTION_MARKER(0x80055B0C, "LEVEL2P.BIN");
    mode = r_u8(command);
    if (mode >= 5) return command + 8;
    first = mode ? (mode - 1) * 4 : 0;
    command_mask_update(owner, command, flags, first, mode != 0);
    for (offset = 0; offset < 16; offset += 4)
        if (offset != first) command_mask_update(owner, command, flags, offset, 0);
    return command + 8;
}

uint32 sub_80055E5C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, pitch, range, volume, parameter, bank, mode, special;
    uint32 quarter, left, right, gain;
    sint32 sound, voice;
    FUNCTION_MARKER(0x80055E5C, "LEVEL2P.BIN");
    value = r_u8(command); sound = (sint32)sub_8005A984(1, flags, value, owner);
    value = r_u32(command + 4); pitch = sub_8005A984(2, flags, value, owner);
    value = r_u32(command + 8); range = sub_8005A984(3, flags, value, owner);
    value = r_u32(command + 0xC); volume = sub_8005A984(4, flags, value, owner);
    value = r_u32(command + 0x10); parameter = sub_8005A984(5, flags, value, owner);
    value = r_u32(command + 0x14); bank = sub_8005A984(6, flags, value, owner);
    if (r_u32(0x80096178) || sound < 0) return command + 0x18;
    mode = r_u8(command + 1); special = (mode & 0x20) != 0;
    if (!(mode & 3)) {
        if (bank == 0xFFFFFFFF) {
            value = r_u32(owner + 0x100); value = r_u32(value + 8);
            bank = value ? r_u16(value + 0xC8) : 0;
        }
        voice = (sint32)multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, volume, parameter, pitch, range, 0, special, 0, 0);
        w_u32(owner + 0xFC, voice);
        return command + 0x18;
    }
    voice = (sint32)multiplayer_play_voice(0, sound, owner, volume, parameter, pitch, range, 0, special, 0, 0);
    if (voice < 0) return command + 0x18;
    mode = r_u8(command + 1); quarter = (uint32)((sint32)volume >> 2);
    if (mode & 2) {
        left = 0;
        if (quarter) { value = random_next(); left = (value * quarter) >> 15; }
        right = 0;
        if (quarter) { value = random_next(); right = (value * quarter) >> 15; }
    } else { left = quarter; right = quarter; }
    gain = r_u8(0x8008FCDE);
    if (!gain) { left = 0; right = 0; }
    else if (gain == 1) {
        left = (uint32)((sint32)(sint16)left >> 1);
        right = (uint32)((sint32)(sint16)right >> 1);
    } else if (gain == 3) { left <<= 1; right <<= 1; }
    if ((sint16)left > 0x3FFF) left = 0x3FFF;
    if ((sint16)right > 0x3FFF) right = 0x3FFF;
    /* original SDK masks bit fifteen after the caller's signed clamps */
    SpuSetVoiceVolume(voice, (sint16)(left & 0x7FFF), (sint16)(right & 0x7FFF));
    return command + 0x18;
}

uint32 sub_80056128(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value;
    FUNCTION_MARKER(0x80056128, "LEVEL2P.BIN");
    value = r_u32(command + 4); value = sub_8005A984(1, flags, value, owner); w_u32(owner + 0x1FC, value);
    return command + 8;
}

uint32 sub_80056170(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, mode;
    FUNCTION_MARKER(0x80056170, "LEVEL2P.BIN");
    if (!(r_u32(command) & 4))
    {
        value = r_u32(command + 4); value = sub_8005A984(1, flags, value, owner); w_u32(owner + 0x200, value);
    }
    if (!(r_u32(command) & 8))
    {
        value = r_u32(command + 8); value = sub_8005A984(2, flags, value, owner); w_u32(owner + 0x21C, value);
    }
    mode = r_u32(command); if (mode & 2) return command + 12;
    if (!(mode & 16))
    {
        value = r_u32(command + 12); value = sub_8005A984(3, flags, value, owner); w_u32(owner + 0x218, value);
    }
    return command + 16;
}

uint32 sub_80056238(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, current, maximum;
    FUNCTION_MARKER(0x80056238, "LEVEL2P.BIN");
    if (!(r_u32(command) & 2)) return command + 16;
    value = r_u32(command + 8); value = sub_8005A984(2, flags, value, owner);
    current = r_u32(owner + 0x21C); w_u32(owner + 0x21C, current + value);
    value = r_u32(command + 4); value = sub_8005A984(1, flags, value, owner);
    current = r_u32(owner + 0x200); maximum = r_u32(owner + 0x204); current += value;
    if (maximum && (sint32)current >= (sint32)maximum) current = maximum;
    w_u32(owner + 0x200, current); return command + 12;
}

uint32 sub_800562F0(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, subtract = 0, value, current;
    FUNCTION_MARKER(0x800562F0, "LEVEL2P.BIN");
    mode = r_u32(command); if (!(mode & 2)) return command + 16;
    if (mode & 1) subtract = (sint32)r_u32(owner + 0x288) < 0;
    value = r_u32(command + 4); value = sub_8005A984(1, flags, value, owner);
    current = r_u32(owner + 0x20C); w_u32(owner + 0x20C, subtract ? current - value : current + value);
    value = r_u32(command + 8); value = sub_8005A984(2, flags, value, owner);
    current = r_u32(owner + 0x210); w_u32(owner + 0x210, current + value); return command + 12;
}

uint32 sub_80056424(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, mode;
    FUNCTION_MARKER(0x80056424, "LEVEL2P.BIN");
    value = r_u16(command); value = sub_8005A984(1, flags, value, owner);
    mode = r_u32(0x80096180); value = level2p_sub_8003F764(owner, (uint32)(sint32)(sint16)value, 0, mode);
    if (!value) return command + 4;
    mode = r_u32(0x80096180); return r_u32(owner + mode * 116 + 0x118);
}

uint32 level2p_sub_8007D408(uint32 owner)
{
    uint32 flags, data, value;
    FUNCTION_MARKER(0x8007D408, "LEVEL2P.BIN");
    flags = r_u32(owner + 12); data = r_u32(owner + 0x388); w_u32(owner + 12, flags | 0x10000000);
    value = r_u32(data + 0x720) + 1; w_u32(data + 0x720, value); return value;
}

uint32 sub_800564F0(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, first = 0, second = 0, third = 0, value;
    FUNCTION_MARKER(0x800564F0, "LEVEL2P.BIN");
    mode = r_u32(command);
    if (mode & 2) first = 0xFFFFFFFF;
    else
    {
        if (mode & 1) { value = r_u32(command + 8); first = sub_8005A984(2, flags, value, owner); }
        mode = r_u32(command);
    }
    if (mode & 8) second = 0xFFFFFFFF;
    else if (mode & 4) { value = r_u32(command + 12); second = sub_8005A984(3, flags, value, owner); }
    mode = r_u32(command);
    if (mode & 32) third = 0xFFFFFFFF;
    else if (mode & 16) { value = r_u32(command + 16); third = sub_8005A984(4, flags, value, owner); }
    value = r_u32(command + 4); value = sub_8005A984(1, flags, value, owner);
    sub_8004D148(owner, value, first, second, third << 16);
    if (r_u32(owner + 8) == 1)
    {
        if (first == 9 || first == 5 || first == 6) level2p_sub_8007D408(owner);
        else { value = r_u32(owner + 12); w_u32(owner + 12, value & 0xEFFFFFFF); }
    }
    return command + 20;
}

uint32 sub_80056674(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80056674, "LEVEL2P.BIN");
    return sub_800566B4(owner, command);
}

uint32 sub_80056694(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80056694, "LEVEL2P.BIN");
    return sub_800566B4(owner, command);
}

uint32 sub_800566B4(uint32 owner, uint32 command)
{
    static const uint32 match_order[8] = {0, 1, 2, 4, 3, 5, 7, 6};
    uint32 arguments[8] = {0}, words = 1, selected = 0xFFFFFFFF, header, count, index, kind, model, data, state, table, entry, row, type;
    uint32 value, field, payload, payload_type, payload_words;
    FUNCTION_MARKER(0x800566B4, "LEVEL2P.BIN");
    header = r_u32(command); count = r_u32(owner + 0x1EC); kind = header & 255;
    for (index = 0; index < 8; ++index)
        if (header & (1U << index)) { arguments[index] = r_u32(command + words * 4); ++words; }
    model = r_u32(owner + 0x100); data = r_u32(model + 8); value = 0;
    if (data)
    {
        state = r_u32(0x8009618C); field = (uint32)(sint32)r_s16(state + 0x1A); type = (uint32)(sint32)r_s16(data + 0x94);
        value = field == type;
    }
    if (value) { table = r_u32(data + 0xB4); count = r_u32(data + 0xB0); }
    else if (r_u8(command + 3) == 14) table = r_u32(owner + 0x124);
    else { state = r_u32(0x8009618C); table = r_u32(state + 0x20); }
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
    payload = command + words * 4; payload_type = r_u8(payload + 3); payload_words = r_u32(0x8008D170 + payload_type * 4);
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

uint32 sub_800569C0(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, value, current, offset;
    FUNCTION_MARKER(0x800569C0, "LEVEL2P.BIN");
    mode = r_u8(command); offset = mode ? 16 : 12;
    value = r_u32(command + 4); value = sub_8005A984(1, flags, value, owner);
    current = r_u32(owner + offset); w_u32(owner + offset, current | value);
    return command + 8;
}

uint32 sub_80056A44(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, value, offset, current;
    FUNCTION_MARKER(0x80056A44, "LEVEL2P.BIN");
    mode = r_u8(command); offset = mode ? 16 : 12; value = r_u32(command + 4);
    value = sub_8005A984(1, flags, value, owner); current = r_u32(owner + offset); w_u32(owner + offset, current & ~value);
    return command + 8;
}

uint32 sub_80056AC8(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80056AC8, "LEVEL2P.BIN");
    level2p_sub_8006F44C(owner); return command + 4;
}

uint32 sub_80056AF0(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, field;
    FUNCTION_MARKER(0x80056AF0, "LEVEL2P.BIN");
    value = r_u16(command); field = sub_8005A984(1, flags, value, owner);
    value = r_u32(command + 4); value = sub_8005A984(2, flags, value, owner); sub_8005A1B8(owner, field, value);
    return command + 8;
}

uint32 sub_80056B68(uint32 owner, uint32 command, uint32 flags)
{
    uint32 pointer, index, value;
    FUNCTION_MARKER(0x80056B68, "LEVEL2P.BIN");
    pointer = r_u32(owner + 0x100); pointer = r_u32(pointer + 8);
    if (pointer)
    {
        value = r_u32(command + 4); index = sub_8005A984(1, flags, value, owner);
        value = r_u16(command); value = sub_8005A984(2, flags, value, owner);
        pointer = r_u32(owner + 0x100); pointer = r_u32(pointer + 8); pointer = r_u32(pointer + 0xB8);
        /* original command trusts the evaluated resource index */
        w_u16(pointer + (index << 4) + 4, value);
    }
    return command + 8;
}

uint32 level2p_sub_80068740(uint32 kind, uint32 parameter)
{
    uint32 object, pointer;
    sint32 animation;
    FUNCTION_MARKER(0x80068740, "LEVEL2P.BIN");
    object = sub_8005C838(kind, parameter);
    if (object)
    {
        pointer = r_u32(object + 0x100);
        if (pointer && r_u32(pointer + 8))
        {
            sub_8006591C(object); pointer = r_u32(object + 0x100); pointer = r_u32(pointer + 8);
            animation = r_s16(pointer + 0x94);
            if (animation >= 0) { level2p_sub_8003F764(object, animation, 1, 0); level2p_sub_8003FC00(object); }
        }
    }
    return object;
}

uint32 sub_80056C00(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, object;
    FUNCTION_MARKER(0x80056C00, "LEVEL2P.BIN");
    value = r_u8(command); value = sub_8005A984(1, flags, value, owner); object = level2p_sub_80068740(value, 0);
    if (object) level2p_sub_80066BA8(object);
    return command + 8;
}

uint32 sub_80056C54(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, state;
    FUNCTION_MARKER(0x80056C54, "LEVEL2P.BIN");
    value = r_u16(command); value = sub_8005A984(1, flags, value, owner); state = r_u32(0x8009618C);
    w_u16(state + 0x1C, value - 1); w_u32(0x80096188, 1); return command + 4;
}

uint32 sub_80056CA8(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80056CA8, "LEVEL2P.BIN");
    level2p_sub_80066C64(owner); w_u32(0x80096188, 1); return command + 4;
}

static uint32 command_halfword_triplet(uint32 owner, uint32 command, uint32 flags, uint32 offset)
{
    uint32 value, index, destination;
    value = r_u16(command); index = sub_8005A984(1, flags, value, owner);
    value = r_u32(command + 4); value = sub_8005A984(2, flags, value, owner);
    destination = owner + (index << 4) + offset; w_u16(destination, value);
    value = r_u32(command + 8); value = sub_8005A984(3, flags, value, owner); w_u16(destination + 2, value);
    value = r_u32(command + 12); value = sub_8005A984(4, flags, value, owner); w_u16(destination + 4, value);
    return command + 16;
}

uint32 sub_80056CDC(uint32 owner, uint32 command, uint32 flags)
{
    FUNCTION_MARKER(0x80056CDC, "LEVEL2P.BIN");
    /* original evaluated owner slot index is unchecked */
    return command_halfword_triplet(owner, command, flags, 0x2A4);
}

uint32 sub_80056D8C(uint32 owner, uint32 command, uint32 flags)
{
    FUNCTION_MARKER(0x80056D8C, "LEVEL2P.BIN");
    /* original evaluated owner slot index is unchecked */
    return command_halfword_triplet(owner, command, flags, 0x2AC);
}

uint32 sub_80056E3C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, index;
    FUNCTION_MARKER(0x80056E3C, "LEVEL2P.BIN");
    for (index = 0; index < 3; ++index)
    {
        value = r_u32(command + 4 + index * 4); value = sub_8005A984(index + 1, flags, value, owner);
        w_u8(owner + 0x2A0 + index, value);
    }
    return command + 16;
}

void level2p_sub_80068710(uint32 owner)
{
    FUNCTION_MARKER(0x80068710, "LEVEL2P.BIN");
    /* original callee ignores all six input carriers */
    (void)owner; level2p_sub_8008BCD4();
}

uint32 sub_80056EC0(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80056EC0, "LEVEL2P.BIN");
    level2p_sub_80068710(owner); return command + 4;
}

void sub_8008BCDC(uint32 model, uint32 value)
{
    FUNCTION_MARKER(0x8008BCDC, "LEVEL2P.BIN");
    if (model) w_u32(model + 0x68, value);
}

uint32 sub_80056EE8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, model;
    FUNCTION_MARKER(0x80056EE8, "LEVEL2P.BIN");
    if (owner)
    {
        value = r_u8(command); value = sub_8005A984(1, flags, value, owner); model = r_u32(owner + 0x100);
        sub_8008BCDC(model, value);
    }
    return command + 4;
}

uint32 sub_80056F3C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, mode;
    FUNCTION_MARKER(0x80056F3C, "LEVEL2P.BIN");
    value = r_u16(command); value = sub_8005A984(1, flags, value, owner); mode = r_u32(0x80096180);
    value = level2p_sub_8003F764(owner, (uint32)(sint32)(sint16)value, 1, mode);
    if (!value) return command + 4;
    mode = r_u32(0x80096180); return r_u32(owner + mode * 116 + 0x118);
}

static uint32 command_signed_remainder(uint32 value, uint32 divisor, uint32 address)
{
    /* TODO: Original BREAK exceptions terminate through the native fail-fast boundary */
    if (!divisor) draft_fail_fast("Original division by zero BREAK", address);
    if (divisor == 0xFFFFFFFF && value == 0x80000000) draft_fail_fast("Original signed division overflow BREAK", address);
    return (uint32)((sint32)value % (sint32)divisor);
}

uint32 sub_80056FD8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 random, value, invalid = 0, field, low, high;
    FUNCTION_MARKER(0x80056FD8, "LEVEL2P.BIN");
    random = random_next(); random = (uint32)((sint32)random % 100);
    value = r_u8(command + 1); value = sub_8005A984(4, flags, value, owner);
    if ((sint32)value < (sint32)random)
    {
        value = r_u8(command + 1); invalid = sub_8005A984(4, flags, value, owner) != 0;
    }
    if (invalid) { value = r_u8(command); field = sub_8005A984(1, flags, value, owner); value = 0xFFFFFFFF; }
    else
    {
        value = (uint32)(sint32)r_s16(command + 4); low = sub_8005A984(2, flags, value, owner);
        value = (uint32)(sint32)r_s16(command + 6); high = sub_8005A984(3, flags, value, owner);
        value = r_u8(command); field = sub_8005A984(1, flags, value, owner); random = random_next();
        value = low + command_signed_remainder(random, high - low + 1, 0x80056FD8);
    }
    sub_8005A1B8(owner, field, value); return command + 8;
}

uint32 sub_800572D8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, divisor, random, low, high, field;
    FUNCTION_MARKER(0x800572D8, "LEVEL2P.BIN");
    value = r_u8(command + 1); value = sub_8005A984(4, flags, value, owner); divisor = value * 480; random = random_next();
    if (!divisor) draft_fail_fast("Original unsigned division by zero BREAK", 0x800572D8);
    if (random % divisor < 16)
    {
        value = r_u32(command + 4); low = sub_8005A984(2, flags, value, owner);
        value = r_u32(command + 8); high = sub_8005A984(3, flags, value, owner);
        value = r_u8(command); field = sub_8005A984(1, flags, value, owner); random = random_next();
        value = low + command_signed_remainder(random, high - low + 1, 0x800572D8);
    }
    else { value = r_u8(command); field = sub_8005A984(1, flags, value, owner); value = 0xFFFFFFFF; }
    sub_8005A1B8(owner, field, value); return command + 12;
}

uint32 level2p_sub_800687CC(uint32 kind, uint32 identifier)
{
    uint32 current;
    sint8 byte_id;
    FUNCTION_MARKER(0x800687CC, "LEVEL2P.BIN");
    byte_id = (sint8)identifier;
    current = r_u32(0x80099434);
    /* original list walk has no cycle bound */
    while (current)
    {
        if (r_u32(current + 8) == kind && r_s8(current + 0x35) == byte_id && !(r_u32(current + 12) & 0x20080000)) return current;
        current = r_u32(current + 4);
    }
    return 0;
}

uint32 sub_80057154(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, target_kind, identifier, target, operand, mode, shifted;
    FUNCTION_MARKER(0x80057154, "LEVEL2P.BIN");
    operand = r_u32(command + 4); value = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8); target_kind = sub_8005A984(2, flags, operand, owner);
    operand = r_u8(command + 1); identifier = sub_8005A984(3, flags, operand, owner);
    operand = r_u32(command + 12); target = sub_8005A984(4, flags, operand, owner);
    if (!target)
    {
        target = owner;
        if (target_kind != 0xFFFFFFFF && (sint8)identifier != -1) target = level2p_sub_800687CC(target_kind, (uint32)(sint32)(sint8)identifier);
    }
    /* original setters also use a null lookup result */
    mode = r_u8(command); shifted = (uint32)((sint32)value >> 16);
    switch (mode)
    {
    case 1: w_u32(target + 0xF4, value); break;
    case 2: w_u32(target + 0x270, value); w_u32(target + 0x274, value); w_u32(target + 0x278, value); break;
    case 3: w_u32(target + 0x2D4, value); break;
    case 4: w_u32(target + 0x294, shifted); w_u32(target + 0x290, shifted); break;
    case 5: w_u32(target + 0x44, shifted); break;
    case 6: w_u32(target + 0x48, shifted); break;
    case 19: w_u16(target + 0x2E8, shifted); break;
    case 20: w_u16(target + 0x2EC, shifted); break;
    }
    return command + 16;
}

static uint32 command_motion_words(uint32 owner, uint32 command, uint32 flags, uint32 offset, uint32 add)
{
    uint32 index, value, current;
    for (index = 0; index < 3; ++index)
    {
        value = r_u32(command + 4 + index * 4); value = sub_8005A984(index + 1, flags, value, owner);
        if (add) { current = r_u32(owner + offset + index * 4); value += current; }
        w_u32(owner + offset + index * 4, value);
    }
    return command + 16;
}

uint32 sub_80057420(uint32 owner, uint32 command, uint32 flags)
{
    FUNCTION_MARKER(0x80057420, "LEVEL2P.BIN");
    return command_motion_words(owner, command, flags, 0x234, 0);
}

uint32 sub_800574A4(uint32 owner, uint32 command, uint32 flags)
{
    FUNCTION_MARKER(0x800574A4, "LEVEL2P.BIN");
    return command_motion_words(owner, command, flags, 0x234, 1);
}

uint32 sub_80057544(uint32 owner, uint32 command, uint32 flags)
{
    FUNCTION_MARKER(0x80057544, "LEVEL2P.BIN");
    return command_motion_words(owner, command, flags, 0x228, 0);
}

uint32 sub_800575C8(uint32 owner, uint32 command, uint32 flags)
{
    FUNCTION_MARKER(0x800575C8, "LEVEL2P.BIN");
    return command_motion_words(owner, command, flags, 0x228, 1);
}

static void bounds_prepare(uint16 point[3], const uint32 *plane, const uint32 *minimum, const uint32 *maximum)
{
    uint32 axis;
    for (axis = 0; axis < 3; ++axis)
        point[axis] = (uint16)((sint32)plane[axis] < 0 ? minimum[axis] : maximum[axis]);
}

static void bounds_project(const uint16 point[3])
{
    xport_gte_write_data(0, point[0] | ((uint32)point[1] << 16));
    xport_gte_write_data(1, point[2]);
    xport_gte_execute(0x180001);
}

void sub_80089E98(uint32 root)
{
    uint32 pending[32], planes[6][3], minimum[3], maximum[3];
    uint16 point[3];
    uint32 output_remaining;
    uint32 owner, height, width, data, depth_limit, top = 0, count = 0, node, value, axis, plane, flags, accepted;
    FUNCTION_MARKER(0x80089E98, "LEVEL2P.BIN");
    output_remaining = bsp_require_native_resource(root, 32, 0x800A94E4);
    owner = r_u32(0x80099428); height = r_u32(0x80098B78);
    owner = r_u32(owner + 0x388); width = r_u32(0x80098B74); data = r_u32(owner + 200);
    for (plane = 0; plane < 6; ++plane)
        for (axis = 0; axis < 3; ++axis) planes[plane][axis] = r_u32(data + 0x50 + plane * 28 + axis * 4);
    depth_limit = r_u32(data + 0x40); pending[0] = root;
    /* resource admission keeps the bounded graph stable through the walk */
    while ((sint32)top >= 0)
    {
        node = pending[top]; --top;
        value = resource_lwl_lwr(node); minimum[0] = (uint16)value; minimum[1] = value >> 16;
        minimum[2] = (uint32)r_s16(node + 4);
        value = resource_lwl_lwr(node + 6); maximum[0] = (uint16)value; maximum[1] = value >> 16;
        maximum[2] = (uint32)r_s16(node + 10);
        accepted = 0;
        bounds_prepare(point, planes[3], minimum, maximum); bounds_project(point);
        bounds_prepare(point, planes[2], minimum, maximum);
        value = xport_gte_read_data(14); if ((sint16)(value >> 16) < 0) goto classify;
        bounds_project(point); bounds_prepare(point, planes[1], minimum, maximum);
        value = xport_gte_read_data(14); if ((sint32)width < (sint16)value) goto classify;
        bounds_project(point); bounds_prepare(point, planes[5], minimum, maximum);
        value = xport_gte_read_data(14); if ((sint16)value < 0) goto classify;
        bounds_project(point); bounds_prepare(point, planes[4], minimum, maximum);
        flags = xport_gte_read_control(31); value = xport_gte_read_data(27);
        if ((sint32)depth_limit < (sint32)(value << 16) || (flags & 0x400000)) goto classify;
        bounds_project(point); bounds_prepare(point, planes[0], minimum, maximum);
        value = xport_gte_read_data(14); if ((sint32)height < (sint16)(value >> 16)) goto classify;
        bounds_project(point); flags = xport_gte_read_control(31);
        accepted = (flags & 0x40000) == 0;
classify:
        if (!accepted) continue;
        if (r_s32(node + 12) > 0)
        {
            if (!output_remaining) xport_unimplemented_failfast();
            w_u32(0x800A94E4 + (count << 2), node); ++count; --output_remaining;
            continue;
        }
        value = r_u32(node + 24); if (value) { ++top; if (top >= 32) xport_unimplemented_failfast(); pending[top] = value; }
        value = r_u32(node + 32); if (value) { ++top; if (top >= 32) xport_unimplemented_failfast(); pending[top] = value; }
        value = r_u32(node + 28); if (value) { ++top; if (top >= 32) xport_unimplemented_failfast(); pending[top] = value; }
    }
    w_u32(0x800AA484, 0); w_u32(0x800A94E0, count);
}

uint32 level2p_sub_8008AA78(uint32 state, uint32 index)
{
    uint32 data, value, data_offset, relocated, resource, count, bsp, base, cursor, field, maximum = 0, first;
    FUNCTION_MARKER(0x8008AA78, "LEVEL2P.BIN");
    data = r_u32(state + 0x10);
    w_u32(state + 4, 0); w_u32(state + 12, 0); w_u32(state + 0x98, 0); w_u32(state + 0x90, 0);
    w_u32(state + 0xC4, 0); w_u32(state + 0x88, 0); w_u32(state + 0x34, 0); w_u32(state + 0x30, 0);
    w_u32(state + 0x2C, 0); w_u32(state + 0x28, 0); w_u32(state + 0x24, 0); w_u32(state + 0x20, 0);
    w_u16(state + 0x8C, 0); w_u32(state + 0x88, 0); w_u16(state + 0x8E, 0);
    w_u32(state + 0x90, 0); w_u32(state + 0x18, 0);
    if (!data) return 0;
    value = r_u32(data + 8); w_u32(state + 0x14, data + value);
    value = r_u16(data + 0x14); data_offset = r_u32(data + 0x10); w_u16(state + 0x8C, value);
    value = r_u32(data + 0x18); w_u32(state + 0x88, data + value);
    value = r_u16(data + 0x1C); w_u16(state + 0x8E, value);
    value = r_u32(data + 0x20); w_u32(state + 0x90, data + value);
    value = r_u32(data + 0x28); relocated = data + data_offset; w_u32(state + 0x18, data + value);
    resource = r_u32(data + 0x38); count = r_u32(data + 0x34);
    multiplayer_load_face_animations(data, resource, count, index);
    value = r_u32(data + 0x3C); base = r_u32(state + 0x14); bsp = data + value;
    cursor = base; field = base + 0x18;
    /* TODO: Original relocation walk trusts offsets and has no independent count bound */
    do
    {
        if (!r_u32(field - 12))
        {
            first = r_u32(field); if ((sint32)maximum < (sint32)first) maximum = first;
            value = r_u32(field + 4); if ((sint32)maximum < (sint32)value) maximum = value;
            value = r_u32(field + 8); if ((sint32)maximum < (sint32)value) maximum = value;
            w_u32(field, (sint32)first < 0 ? 0 : base + first);
            value = r_u32(field + 8); w_u32(field + 8, (sint32)value < 0 ? 0 : base + value);
            value = r_u32(field + 4); w_u32(field + 4, (sint32)value < 0 ? 0 : base + value);
            field += 36; cursor += 36;
        }
        else
        {
            value = r_u32(field); cursor += 28; w_u32(field, relocated + value); field += 28;
        }
    } while ((sint32)(cursor - base) <= (sint32)maximum);
    if (level2p_sub_8003F4C8(bsp, index)) return 1;
    printf_no_arguments_guest(0x8003D8F8, 30);
    return 0;
}

void level2p_sub_8008ADB4(uint32 filename, uint32 index)
{
    FUNCTION_MARKER(0x8008ADB4, "LEVEL2P.BIN");
    tsp_material_load_refs_native(1, xport_guest_ref(filename), 0, index);
}

void multiplayer_clear_face_animations(uint32 index)
{
    FUNCTION_MARKER(0x80053FAC, "LEVEL2P.BIN");
    if (index >= 4u) draft_fail_fast("Invalid compartment index", index);
    compartments.animations[index].count = 0;
}

void multiplayer_load_face_animations(uint32 data, uint32 offset, uint32 count, uint32 index)
{
    uint32 row = 0, resource, identifier;
    TSP_ANIMATIONS *group;
    FUNCTION_MARKER(0x80054030, "LEVEL2P.BIN");
    if (!count) { multiplayer_clear_face_animations(index); return; }
    if (index >= 4) level2p_sub_800885B8(5, 0x20);
    if (count > 32u) draft_fail_fast("Invalid face animation count", count);
    group = &compartments.animations[index];
    group->count = count;
    do
    {
        TSP_ANIMATION *entry = &group->entries[row];
        resource = data + offset;
        entry->frames_offset = offset + r_u16(resource + 0x16);
        entry->indices_offset = offset + r_u16(resource + 0x14);
        entry->step = 1;
        entry->mode = r_u32(resource + 8);
        entry->frame_count = r_u16(resource + 0x10);
        entry->face_count = r_u16(resource + 0x12);
        identifier = r_u32(resource + 12);
        entry->id = identifier;
        entry->frame = 0;
        if (identifier < 99)
        {
            if (compartments.frames[identifier] == 0xFF)
                compartments.frames[identifier] = 0;
            else
            {
                entry->frame = compartments.frames[identifier];
                multiplayer_apply_face_frame(entry, index);
            }
        }
        ++row;
        offset += r_u32(resource);
    } while (row < count);
}

void multiplayer_load_initial_compartments(void)
{
    char *filename;
    uint32 resource, count, index = 0, identifier;
    FUNCTION_MARKER(0x80053808, "LEVEL2P.BIN");
    resource = r_u32(0x80098FB0); count = r_u32(resource + 0x84);
    if (count > 4u) draft_fail_fast("Invalid compartment count", count);
    compartments.slot_count = count;
    if ((sint32)count <= 0) return;
    do
    {
        resource = r_u32(0x80098FB0); identifier = compartments.initial[index];
        filename = tsp_filename_native(resource, (sint32)identifier);
        tsp_material_load_refs_native(1, xport_host_ref(filename), (uint32)strlen(filename) + 1, index);
        free(filename);
        compartments.loaded[index] = compartments.initial[index];
        ++index;
        count = compartments.slot_count;
    } while ((sint32)index < (sint32)count);
}
