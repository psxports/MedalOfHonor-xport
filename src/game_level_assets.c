#include "game_shell_signatures.h"
#include <string.h>
#include "game_level_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>

void sub_800563E8(void)
{
    FUNCTION_MARKER(0x800563E8, "LEVEL.BIN");
}

uint32 level_sub_80072704(uint32 effects)
{
    uint32 index, result = 0u, lifetime, position, step, red, green, blue;
    FUNCTION_MARKER(0x80072704u, "LEVEL.BIN");
    for (index = 0u; index < 5u; ++index, effects += 0x24u) {
        if (!(r_u32(effects) & 1u)) continue;
        lifetime = r_u32(effects + 4u) - 1u;
        result = 1u;
        w_u32(effects + 4u, lifetime);
        if ((sint32)lifetime <= 0) {
            w_u32(effects, 0u);
            w_u32(effects + 4u, 0u);
        } else {
            position = r_u32(effects + 0x14u);
            step = r_u32(effects + 12u);
            w_u32(effects + 0x14u, position - 0x10000u);
            position = r_u32(effects + 8u);
            red = r_u8(effects + 0x20u);
            w_u32(effects + 8u, position + step);
            green = r_u8(effects + 0x21u);
            w_u8(effects + 0x20u, red - (red >> 3));
            blue = r_u8(effects + 0x22u);
            w_u8(effects + 0x21u, green - (green >> 3));
            w_u8(effects + 0x22u, blue - (blue >> 3));
        }
    }
    return result;
}

uint32 sub_800599E4(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value;
    FUNCTION_MARKER(0x800599E4, "LEVEL.BIN");
    value = r_u32(command + 4);
    value = sub_8005D148(1, flags, value, owner);
    w_u32(owner + 0x234, value);
    value = r_u32(command + 8);
    value = sub_8005D148(2, flags, value, owner);
    w_u32(owner + 0x238, value);
    value = r_u32(command + 12);
    value = sub_8005D148(3, flags, value, owner);
    w_u32(owner + 0x23C, value);
    return command + 16;
}

sint32 sub_80057C8C(uint32 owner, uint32 index)
{
    sint16 difference[3];
    sint32 count, selected = -1;
    uint32 pointer, point, row = 0, best = 0x7FFF, first, second, distance;
    FUNCTION_MARKER(0x80057C8C, "LEVEL.BIN");
    count = r_s32(0x8009E28C);
    if (count < (sint32)index || (sint32)index < 0) sub_80089B04(4, 0x40);
    pointer = r_u32(0x8009E290) + (index << 3);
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

sint32 sub_80057C24(uint32 identifier)
{
    sint32 count, requested;
    uint32 pointer, index = 0;
    FUNCTION_MARKER(0x80057C24, "LEVEL.BIN");
    count = r_s32(0x8009E28C); pointer = r_u32(0x8009E290);
    if (count > 0) {
        requested = (sint16)identifier;
        do {
            if (r_s16(pointer) == requested) return (sint32)index;
            ++index; pointer += 8;
        } while ((sint32)index < count);
    }
    sub_80089B04(4, 0x40);
    return -1;
}

void sub_8005ABEC(uint32 extra)
{
    FUNCTION_MARKER(0x8005ABECu, "LEVEL.BIN");
    w_u32(extra + 4u, r_u32(extra + 4u) & 0xFFFFA3FCu);
}

void sub_8005ABA0(uint32 object)
{
    uint32 extra, speed;
    FUNCTION_MARKER(0x8005ABA0u, "LEVEL.BIN");
    extra = r_u32(object + 0x38Cu);
    w_u16(object + 0x2ECu, r_u16(extra + 0xC4u));
    w_u16(object + 0x2E8u, r_u16(extra + 0xC6u));
    w_u16(object + 0x3C8u, r_u16(extra + 0xCAu));
    w_u16(extra + 0xC0u, 0u);
    w_u16(extra + 0xC2u, 0u);
    w_u32(object + 0x224u, 0x10000u);
    speed = r_u16(extra + 0xD0u);
    w_u32(extra + 0xD8u, 0u);
    w_u16(extra + 0xCCu, speed);
}

void sub_8005AB04(uint32 owner)
{
    uint32 resource, pointer, table, handle, value;
    sint32 index;
    FUNCTION_MARKER(0x8005AB04, "LEVEL.BIN");
    resource = r_u32(owner + 0x38C);
    index = r_s16(resource + 0xB6);
    if (index < 0) return;
    pointer = r_u32(0x8009D648);
    pointer = r_u32(pointer + 0x388);
    table = r_u32(pointer + 8);
    handle = table + (uint32)index * 0x34 + 0x30;
    /* local-address adapter remains fail-fast: TODO */
    
    if (object_handle_equals_refs_native(handle, xport_host_ref(&owner), 0))
    {
        level_sub_8006D84C(handle, 0);
        value = r_u32(owner + 0x10);
        w_u32(owner + 0x10, value & 0xFFFFFF7F);
    }
}

uint32 sub_8005AC00(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, state, third, fourth, mode, value, mask, pointer, parameter;
    FUNCTION_MARKER(0x8005AC00, "LEVEL.BIN");
    /* original state pointers and command fields are unchecked */
    operand = r_u32(command + 4); state = r_u32(owner + 0x38C); third = r_u16(command + 12); fourth = r_u16(command + 14);
    mode = sub_8005D148(1, flags, operand, owner);
    switch (mode) {
    case 1:
    case 2:
    case 0x800:
    case 0x1000:
    case 0x4000:
        sub_8005ABEC(state); sub_8005AB04(owner); sub_8005ABA0(owner);
        value = r_u32(state + 4); w_u32(state + 4, value | mode);
        operand = r_u32(command + 8); value = sub_8005D148(2, flags, operand, owner);
        if (mode == 2) {
            value = sub_80057C24(value); w_u16(state + 0xB8, value);
            value = sub_8005D148(3, flags, (uint32)(sint32)(sint16)third, owner);
            parameter = (uint32)(sint32)r_s16(state + 0xB8); w_u16(state + 0xBA, value);
            value = sub_80057C8C(owner, parameter);
            parameter = (uint32)(sint32)r_s16(state + 0xBA); w_u16(state + 0xBC, value);
            if (parameter == 0 || parameter == 2) w_u16(state + 0xBE, 1);
            else if (parameter == 1) w_u16(state + 0xBE, 0xFFFF);
            else if (parameter == 0xFFFFFFFF) w_u16(state + 0xBA, 2);
            break;
        }
        if (mode == 0x800) w_u32(state + 0x3C, value);
        else if (mode == 0x1000) w_u32(state + 0x40, value);
        else w_u32(state + 0x10, value);
        value = sub_8005D148(3, flags, (uint32)(sint32)(sint16)third, owner);
        if (mode == 0x4000) { w_u32(state + 0x50, value); break; }
        if (mode == 1) w_u16(state + 0xC2, value);
        else if (mode == 0x800) w_u32(state + 0x7C, value);
        else w_u32(state + 0x80, value);
        value = sub_8005D148(4, flags, (uint32)(sint32)(sint16)fourth, owner);
        if (mode == 1) {
            w_u16(state + 0xD4, value);
            if ((sint16)value <= 0) w_u16(state + 0xD4, 0x100);
            break;
        }
        w_u16(state + 0xA8, value);
        if (mode == 0x800) {
            pointer = r_u32(owner + 0x38C); parameter = r_u32(pointer + 0x3C); sub_80057474(owner, pointer, parameter);
        }
        operand = r_u16(command); value = sub_8005D148(5, flags, operand, owner); w_u16(state + 0xC2, value);
        break;
    case 4:
        value = r_u32(state + 4); value |= 4; w_u32(state + 4, value);
        if (value == 4) sub_8005ABA0(owner);
        operand = r_u32(command + 8); value = sub_8005D148(2, flags, operand, owner);
        w_u32(state + 0x18, value); w_u32(state + 0xDC, value); w_u32(state, 0xFFFFFFF6);
        value = sub_8005D148(3, flags, (uint32)(sint32)(sint16)third, owner); w_u16(state + 0xC0, value);
        value = sub_8005D148(4, flags, (uint32)(sint32)(sint16)fourth, owner); w_u32(state + 0xD8, (uint32)(sint32)(sint16)value);
        break;
    case 0x2000: mask = 0xFFFFFFFD; goto clear_bits;
    case 0xFFFFE000:
        value = r_u32(state + 4); w_u32(state + 4, value | 2); break;
    case 0x8000:
        w_u32(state + 4, 0); sub_8005AB04(owner); sub_8005ABA0(owner); break;
    case 0xFFFFFFFF: mask = 0xFFFFFFFE; goto reset_then_clear;
    case 0xFFFFFFFE: mask = 0xFFFFFFFD; goto reset_then_clear;
    case 0xFFFFC000: mask = 0xFFFFBFFF; goto reset_then_clear;
    case 0xFFFFF000: mask = 0xFFFFEFFF; goto reset_then_clear;
    case 0xFFFFFFFC: mask = 0xFFFFFFFB; goto clear_bits;
    case 0xFFFFFC00: mask = 0xFFFFFBFF; goto clear_bits;
    case 0xFFFFF800:
        sub_8005ABA0(owner); sub_8005AB04(owner); mask = 0xFFFFF7FF; goto clear_bits;
reset_then_clear:
        sub_8005ABA0(owner);
clear_bits:
        value = r_u32(state + 4); w_u32(state + 4, value & mask); break;
    default: break;
    }
    return command + 16;
}

uint32 sub_80056EA0(uint32 value)
{
    FUNCTION_MARKER(0x80056EA0, "LEVEL.BIN");
    return (sint32)value < 0 ? 0 - value : value;
}

sint32 vector_magnitude_native(XportMemoryRef vector)
{
    uint32 values[3], index, first, second, third, temporary;
    sint16 component;
    if (vector.kind != XPORT_MEMORY_REF_GUEST && vector.kind != XPORT_MEMORY_REF_HOST)
        abort();
    if (vector.kind == XPORT_MEMORY_REF_HOST && !xport_memory_readable(vector.host_pointer, 6))
        abort();
    for (index = 0; index < 3; ++index) {
        if (vector.kind == XPORT_MEMORY_REF_GUEST)
            component = r_s16(vector.guest_address + index * 2);
        else
            memcpy(&component, (const uint8 *)vector.host_pointer + index * 2, sizeof(component));
        values[index] = sub_80056EA0((uint32)(sint32)component);
    }
    first = values[0];
    second = values[1];
    third = values[2];
    if (first < second) { temporary = first; first = second; second = temporary; }
    if (first < third) { temporary = first; first = third; third = temporary; }
    return first + ((second + third) >> 2);
}

sint32 sub_80056EB4(uint32 vector)
{
    FUNCTION_MARKER(0x80056EB4, "LEVEL.BIN");
    return vector_magnitude_native(xport_guest_ref(vector));
}

sint32 sub_80056E40(uint32 angle)
{
    FUNCTION_MARKER(0x80056E40, "LEVEL.BIN");
    while ((sint16)angle < -0x800) angle += 0x1000;
    while ((sint16)angle > 0x800) angle -= 0x1000;
    return (sint16)angle;
}

uint32 sub_8005A0C8(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result)
{
    SVECTOR origin, tip, offset, direction, relative;
    uint32 start[3], end[3], offset_words[2], values[3];
    uint32 height, flags, resource, bone, model, first, second, x, y, z, dx, dz;
    uint32 heading, delta, angle, sign, distance, current, candidate, radius, result, axis;
    sint32 limit;
    FUNCTION_MARKER(0x8005A0C8, "LEVEL.BIN");
    height = r_u32(target + 0x2D4);
    flags = r_u32(target + 0x10);
    resource = r_u32(owner + 0x38C);
    if (flags & 0x800) height = (uint32)((sint32)height >> 1);
    if (!resource) {
        result = sub_80056D08(owner, target, 3000);
        if (store_result) sub_8005C97C(owner, property, result);
        return result;
    }
    offset_words[0] = resource_lwl_lwr(0x8003C218);
    offset_words[1] = resource_lwl_lwr(0x8003C218 + 4);
    memcpy(&offset, offset_words, sizeof(offset));
    bone = (uint32)r_s16(resource + 0xAA);
    model = r_u32(owner + 0x100);
    /* legacy repair: a missing model cannot produce a visibility origin */
    if (!model) goto rejected;
    level_attachment_point_native(owner, model, bone, xport_host_ref(&origin), xport_guest_ref(0), xport_guest_ref(0));
    bone = (uint32)r_s16(resource + 0xAA);
    model = r_u32(owner + 0x100);
    if (!model) goto rejected;
    level_attachment_point_native(owner, model, bone, xport_host_ref(&tip), xport_host_ref(&offset), xport_guest_ref(0));
    dx = (uint32)(uint16)tip.vx - (uint16)origin.vx;
    dz = (uint32)(uint16)tip.vz - (uint16)origin.vz;
    offset.vx = (sint16)dx;
    offset.vz = (sint16)dz;
    offset.vy = (sint16)((uint16)tip.vy - (uint16)origin.vy);
    heading = ratan2((sint16)dx, (sint16)dz);
    x = (uint32)r_s16(target + 0x20E);
    dx = x - (uint16)origin.vx;
    direction.vx = (sint16)dx;
    first = r_u32(target + 0x210);
    second = (uint32)((sint32)(first - height) >> 16);
    direction.vy = (sint16)(second - (uint16)origin.vy);
    z = (uint32)r_s16(target + 0x216);
    dz = z - (uint16)origin.vz;
    direction.vz = (sint16)dz;
    first = ratan2((sint16)dx, (sint16)dz);
    delta = (uint32)(sint32)(sint16)(first - heading);
    sign = sub_80056E40(delta);
    angle = sub_80056E40(delta);
    if ((sint16)sign < 0) angle = 0 - angle;
    distance = vector_magnitude_native(xport_host_ref(&direction));
    limit = (sint16)range;
    if ((sint32)distance >= limit) goto rejected;
    second = (uint32)r_s16(resource + 0xB4);
    if ((sint16)angle >= (sint32)second) goto rejected;
    if (check_actors) {
        (void)VectorNormalSS(&direction, &direction);
        for (current = r_u32(0x8009D64C); current; current = r_u32(current + 4)) {
            flags = r_u32(current + 0x10);
            if (!(flags & 0x4000)) continue;
            flags = r_u32(current + 0xC);
            if (flags & 0x20080000) continue;
            first = r_u16(current + 0x2E0); relative.vx = (sint16)(first - (uint16)origin.vx);
            first = r_u16(current + 0x2E2); relative.vy = (sint16)(first - (uint16)origin.vy);
            first = r_u16(current + 0x2E4); relative.vz = (sint16)(first - (uint16)origin.vz);
            candidate = vector_magnitude_native(xport_host_ref(&relative));
            if ((sint32)candidate > limit || (sint32)candidate >= (sint32)distance) continue;
            first = (uint16)relative.vx | ((uint32)(uint16)relative.vy << 16);
            xport_gte_write_control(0, first);
            /* approved legacy repair: define only the private matrix row R21 */
            xport_gte_write_control(1, (uint16)relative.vz);
            x = (uint16)direction.vx; y = (uint16)direction.vy; z = (uint16)direction.vz;
            xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
            xport_gte_execute(0x41E012);
            first = xport_gte_read_data(25);
            if ((sint32)first <= 0) continue;
            x = (uint32)(sint32)relative.vx;
            y = (uint32)(sint32)relative.vy;
            xport_gte_write_control(0, x);
            z = (uint32)(sint32)relative.vz;
            xport_gte_write_control(2, y); xport_gte_write_control(4, z);
            x = (uint32)(sint32)direction.vx;
            y = (uint32)(sint32)direction.vy;
            z = (uint32)(sint32)direction.vz;
            xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
            xport_gte_execute(0x178000C);
            for (axis = 0; axis < 3; ++axis) values[axis] = xport_gte_read_data(9 + axis);
            relative.vx = (sint16)values[0]; relative.vy = (sint16)values[1]; relative.vz = (sint16)values[2];
            x = (uint16)relative.vx; y = (uint16)relative.vy; z = (uint16)relative.vz;
            xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
            xport_gte_execute(0xA00428);
            radius = r_u16(current + 0x2E8);
            radius *= radius;
            x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
            if ((sint32)(x + y + z) <= (sint32)radius) goto rejected;
        }
    }
    start[0] = (uint32)(sint32)origin.vx << 16;
    start[2] = (uint32)(sint32)origin.vz << 16;
    start[1] = (uint32)(sint32)origin.vy << 16;
    end[0] = r_u32(target + 0x20C);
    first = r_u32(target + 0x210);
    end[1] = first - height;
    end[2] = r_u32(target + 0x214);
    result = level_ray_query_native(xport_host_ref(start), xport_host_ref(end), xport_host_ref(&offset),
        xport_host_ref(&tip), xport_host_ref(&distance), xport_guest_ref(owner + 0x318), 0);
    if ((sint32)result < 0) {
        if (store_result) sub_8005C97C(owner, property, 1);
        return 1;
    }
rejected:
    if (store_result) sub_8005C97C(owner, property, 0);
    return 0;
}

uint32 sub_8005BF2C(uint32 owner, uint32 command, uint32 flags)
{
    sint32 current, operand, animation;
    uint32 value;
    FUNCTION_MARKER(0x8005BF2C, "LEVEL.BIN");
    current = r_s16(owner + 0x192);
    operand = r_s16(command);
    if (current != operand) {
        value = sub_8005D148(1, flags, operand, owner);
        animation = (sint16)value;
        level_sub_8003F454(owner, animation, 0, 1);
    }
    return command + 4;
}

void sub_80052AF4(uint32 object)
{
    uint32 cursor, destination = 0x80098160, kind;
    sint32 count = -1;
    FUNCTION_MARKER(0x80052AF4, "LEVEL.BIN");
    if (!(r_u32(object + 0x38) & 0x60)) return;
    level_sub_8006D84C(0x80098178, object);
    cursor = r_u32(0x8009D64C);
    w_u8(0x80098184, 0);
    for (; cursor; cursor = r_u32(cursor + 4)) {
        kind = r_u32(cursor + 8);
        if ((kind == 0x1402 || kind == 0x1405) && cursor != object && count < 4 &&
            level_sub_8005CBA8(0x109, cursor)) {
            destination += 4;
            ++count;
            level_sub_8006D84C(destination, cursor);
            w_u8(0x80098184, count + 1);
        }
    }
    w_u16(0x8009817C, r_u16(object + 0x20E));
    w_u16(0x8009817E, r_u16(object + 0x212));
    w_u16(0x80098180, r_u16(object + 0x216));
}

static uint32 enemy_rotate_toward(uint32 address, uint32 current, uint32 target)
{
    uint32 next;
    if (current == target) return 1u;
    if ((sint32)target < (sint32)current) {
        next = current - 0x2240000u;
        w_u32(address, next);
        if ((sint32)next < (sint32)target) w_u32(address, target);
    } else {
        next = current + 0x2240000u;
        w_u32(address, next);
        if ((sint32)target < (sint32)next) w_u32(address, target);
    }
    return 0u;
}

void sub_80055198(uint32 owner)
{
    uint32 state, block, rotation, table, index = 0, flags, resource, value, sound, bank, shift;
    uint32 random, range, current, desired, complete, second_complete, kind, pointer;
    sint32 floor_limit;
    FUNCTION_MARKER(0x80055198, "LEVEL.BIN");
    state = r_u32(owner + 0x388); block = state + 0x1C;
    rotation = state + 0x7C; table = 0x800980B0;
    while ((sint32)index < r_s32(state + 0x18))
    {
        flags = r_u32(block);
        if (flags & 2)
        {
            floor_limit = r_s32(owner + 0x210);
            value = sub_80050E34(block, floor_limit);
            if (value)
            {
                sound = r_u32(table + 0x24);
                if (sound != 0xFFFFFFFF)
                {
                    shift = r_u32(rotation - 0x50) - 1;
                    if ((sint32)shift < 0) shift = 0;
                    if ((sint32)sound >= 0)
                    {
                        range = r_u32(table + 0x28);
                        if (range)
                        {
                            random = sub_8001552C(); range = r_u32(table + 0x28);
                            sound += (uint32)((sint32)(random * range) >> 15);
                        }
                        bank = r_u32(table + 0x2C);
                        if ((sint32)bank < 0)
                        {
                            pointer = r_u32(owner + 0x100); pointer = r_u32(pointer + 8);
                            bank = r_u16(pointer + 0xC8);
                        }
                        level_sub_80041CE8((sint16)bank, (sint32)sound, owner,
                            0x10000 >> (shift & 31), 0, 0x10000, 0x1800, 0, 0, 0, 0);
                    }
                }
            }
        }
        else if ((flags & 1) && level_sub_8005CBA8(0xD, owner) == 0xFFFFFFFF)
        {
            resource = r_u32(table + 0x20);
            if (resource)
            {
                pointer = r_u32(rotation + 0x3C); value = r_u32(pointer);
                if (value != resource)
                {
                    sub_8006B234(block + 0x94, 0, 0);
                    level_sub_8006B1C4(block + 0x94, resource, 0x156, 0);
                }
            }
            level_sub_8006D84C(block + 0xE8, 0);
            w_u32(rotation + 0x8C, 0);
            flags = r_u32(block); w_u32(block, flags | 8);
        }
        flags = r_u32(block);
        if (flags & 0x10)
        {
            current = r_u32(rotation); desired = r_u32(table + 0x30);
            if ((sint32)current < 0)
            {
                if ((sint32)current < -0x4000000) desired -= 0x8000000;
            }
            else
            {
                if ((sint32)current > 0x4000000) desired += 0x8000000;
                current = r_u32(rotation);
            }
            complete = enemy_rotate_toward(rotation, current, desired);
            current = r_u32(rotation + 8); desired = r_u32(table + 0x38);
            if ((sint32)current < 0) desired = 0 - desired;
            second_complete = enemy_rotate_toward(rotation + 8, current, desired);
            if (complete && second_complete)
            {
                flags = r_u32(block); w_u32(block, flags & ~0x10u);
                if (flags & 0x40)
                {
                    pointer = r_u32(owner + 0x1C); pointer = r_u32(pointer + 4);
                    if (r_u32(pointer + 0x7C))
                    {
                        kind = level_sub_8005CBA8(0xF, owner) & 0xFF;
                        flags = r_u32(block); w_u32(block, (flags & ~1u) | 0x20);
                        value = r_u32(0x80097FF0 + kind * 0x30);
                        sub_80083728(owner, block + 0x3C, rotation, value, kind);
                    }
                }
            }
        }
        table += 0x3C; ++index; rotation += 0x144; block += 0x144;
    }
}

static uint32 enemy_firing_timer(uint32 table, uint32 range_offset, uint32 byte_offset)
{
    uint32 range, base, random;
    range = r_u32(table + range_offset); base = r_u8(table + byte_offset);
    if (range)
    {
        random = sub_8001552C(); range = r_u32(table + range_offset);
        base += (uint32)((sint32)(random * range) >> 15);
    }
    return base;
}

static uint32 enemy_firing_angle(uint32 angle, uint32 spread, uint32 narrow)
{
    sint32 range = (sint16)spread, delta, random;
    if (narrow)
    {
        delta = range >> 1;
        if (range)
        {
            random = sub_8001552C(); delta = (-range >> 1) + (random * range >> 15);
        }
    }
    else
    {
        delta = -range;
        if (range)
        {
            random = sub_8001552C(); delta = (random * (range * 2) >> 15) - range;
        }
    }
    return angle + ((uint32)delta << 16);
}

static void enemy_firing_point(uint32 target, SVECTOR *point)
{
    uint32 first, second, value;
    point->vx = r_s16(target + 0x20E);
    first = r_u32(target + 0x2D4); second = r_u32(target + 0x210);
    value = second - (uint32)((sint32)first >> 1); point->vy = (sint32)value >> 16;
    point->vz = r_s16(target + 0x216);
}

static uint32 enemy_firing_spawn(uint32 owner, uint32 table, XportMemoryRef point, uint32 model, uint32 resource, uint32 special)
{
    uint32 first, second, damage;
    if (special)
    {
        first = r_u32(table + 8); second = r_u32(table + 12);
        return rocket_create_point_refs_native(owner, first, second, point, 0, 0, 0, 0x13F1, 0x800, 0x10000, 0x08000451);
    }
    damage = r_u8(resource + 100) << 16; first = r_u32(table + 8); second = r_u32(table + 12);
    return bullet_create_point_refs_native(owner, first, second, point, model, 0, 0, damage, 0, 0, 0x13F4, 0x800, 0, 0x08000401);
}

static void enemy_firing_sound(uint32 owner, uint32 table, uint32 force_special)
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
    level_sub_80041CE8((sint16)bank, choice, owner, 0x10000, 0, 0x10000, 0x1800, 0, 0, flags, 0);
}

void sub_8005163C(uint32 owner, uint32 target, uint32 kind, uint32 model)
{
    SVECTOR point;
    uint32 data, pointer, resource, spread, mode, table, value, cached, first, second, special, projectile, shot_data;
    XportMemoryRef point_view;
    sint32 angle;
    FUNCTION_MARKER(0x8005163C, "LEVEL.BIN");
    data = r_u32(owner + 0x388); pointer = r_u32(owner + 0x1C); first = r_u32(owner + 0x38C);
    mode = r_u8(data + 0x11); resource = r_u32(pointer + 4); spread = r_u16(first + 200);
    table = 0x80097FF0 + (kind & 0xFF) * 48;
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
        enemy_firing_point(target, &point);
        point_view = xport_host_ref(&point);
        special = r_u32(table + 4) == 0x1773;
        projectile = enemy_firing_spawn(owner, table, point_view, model, resource, special);
        if (special)
        {
            if (projectile)
            {
                value = r_u32(projectile + 0x228); w_u32(projectile + 0x228, enemy_firing_angle(value, spread, 0));
                value = r_u32(projectile + 0x22C); w_u32(projectile + 0x22C, enemy_firing_angle(value, spread, 0));
                shot_data = r_u32(projectile + 0x388); w_u32(projectile + 0x200, 0x820000);
                value = r_u16(shot_data + 0x3A); w_u16(shot_data + 0x3A, value << 1);
                enemy_firing_sound(owner, table, 1);
            }
        }
        else if (projectile)
        {
            sub_800514E8(projectile, owner);
            pointer = r_u32(0x8009D654); pointer = r_u32(pointer + 0x388); first = r_u32(pointer);
            value = r_u32(projectile + 0x228); w_u32(projectile + 0x228, enemy_firing_angle(value, spread, (first & 2) != 0));
            value = r_u32(projectile + 0x22C); w_u32(projectile + 0x22C, enemy_firing_angle(value, spread, 0));
        }
        level_sub_8006DCA0(data + 0xB68); w_u8(data + 0x11, 0);
        goto finish;
    }
    if (mode != 1 && mode != 3 && mode != 4) goto finish;
    cached = r_u8(data + 0x12);
    if (!cached)
    {
        value = enemy_firing_timer(table, 0x24, 0x20); w_u8(data + 0x12, value);
        value = enemy_firing_timer(table, 0x1C, 0x18); w_u8(data + 0x13, value); w_u8(data + 0x14, 0);
        goto finish;
    }
    value = r_u8(data + 0x14);
    if (value) { w_u8(data + 0x14, value - 1); goto finish; }
    if (!r_u8(data + 0x13)) { w_u8(data + 0x12, cached - 1); goto finish; }
    value = enemy_firing_timer(table, 0x14, 0x10); w_u8(data + 0x14, value);
    first = sub_8003F858(owner, target); second = sub_8003F858(owner, target);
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
        enemy_firing_point(target, &point);
        point_view = xport_host_ref(&point);
    }
    special = r_u32(table + 4) == 0x1773;
    projectile = enemy_firing_spawn(owner, table, point_view, model, resource, special);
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
        else
        {
            /* original aimed-special path uses the returned address even when zero */
            value = r_u32(projectile + 0x228); w_u32(projectile + 0x228, enemy_firing_angle(value, spread, 0));
            value = r_u32(projectile + 0x22C); value = enemy_firing_angle(value, spread, 0);
            shot_data = r_u32(projectile + 0x388); w_u32(projectile + 0x22C, value);
            w_u32(projectile + 0x200, 0x960000);
            value = r_u16(shot_data + 0x3A); w_u16(shot_data + 0x3A, value << 1);
        }
    }
    else if (projectile)
    {
        sub_800514E8(projectile, owner);
        if (mode != 3)
        {
            pointer = r_u32(0x8009D654); pointer = r_u32(pointer + 0x388); first = r_u32(pointer);
            if (first & 2)
            {
                value = sub_8001552C(); value = (uint32)((sint32)(value * 40) >> 15) - 20;
                first = r_u32(projectile + 0x228); w_u32(projectile + 0x228, first + (value << 16));
                value = sub_8001552C(); value = (uint32)((sint32)(value * 180) >> 15) - 90;
                first = r_u32(projectile + 0x22C); w_u32(projectile + 0x22C, first + (value << 16));
            }
            else
            {
                value = r_u32(projectile + 0x228); w_u32(projectile + 0x228, enemy_firing_angle(value, spread, 0));
                value = r_u32(projectile + 0x22C); w_u32(projectile + 0x22C, enemy_firing_angle(value, spread, 0));
            }
        }
    }
    level_sub_8006DCA0(data + 0xB68); enemy_firing_sound(owner, table, 0);
    value = r_u8(data + 0x13) - 1; w_u8(data + 0x13, value);
    if (!(value & 0xFF))
    {
        value = r_u32(owner + 0x3C); w_u32(owner + 0x3C, value | 1); w_u8(data + 0x13, 0);
    }
finish:
    value = r_u8(data + 0x11); w_u8(data + 0x10, value);
}

void sub_80055528(uint32 owner)
{
    sint32 full, half, third;
    uint32 player, extra, flags;
    FUNCTION_MARKER(0x80055528, "LEVEL.BIN");
    if (!r_u32(0x80099B2C))
    {
        extra = r_u32(owner + 0x38C); full = r_s16(extra + 0xB2);
        w_u32(0x80099B2C, 1); w_u16(0x800AB930, full / 3);
    }
    player = r_u32(0x8009D654); player = r_u32(player + 0x388);
    extra = r_u32(owner + 0x38C); flags = r_u32(player);
    full = r_s16(extra + 0xB2);
    if (flags & 2)
    {
        third = full >> 2;
        half = (full >> 1) - (full >> 3);
        full -= third;
    }
    else
    {
        half = full >> 1; third = r_s16(0x800AB930);
    }
    sub_8005C97C(owner, 5, full);
    sub_8005C97C(owner, 6, half);
    sub_8005C97C(owner, 7, third);
}

void sub_80055628(uint32 owner)
{
    uint32 player, kind, state, handle, parent, checked, value, other;
    uint32 simple_effect, effect;
    FUNCTION_MARKER(0x80055628, "LEVEL.BIN");
    player = r_u32(0x8009D654);
    kind = level_sub_8005CBA8(0xF, owner);
    state = r_u32(owner + 0x388); simple_effect = state + 0x3E8; effect = state + 0x49C;
    if (r_s16(owner + 0xF6) <= 0)
    {
        handle = r_u32(owner + 0x30); w_u32(owner + 0xF4, 0);
        parent = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
        handle = r_u32(owner + 0x30);
        checked = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
        if (checked)
        {
            
            value = object_handle_equals_refs_native(parent + 0x30, xport_host_ref(&owner), 0);
            if (value) level_sub_8006D84C(parent + 0x30, 0);
        }
    }
    sub_80055528(owner);
    value = level_sub_8005CBA8(0x16, owner); w_u8(state + 0x11, value);
    sub_8005163C(owner, player, kind & 0xFF, state + 0x1C);
    value = r_u8(state + 0x11); sub_8005C97C(owner, 0x16, value);
    sub_80055198(owner);
    value = level_sub_8005CBA8(0x1A, owner);
    if (value)
    {
        value = level_sub_8005CBA8(0x1A, owner);
        other = level_sub_8005CBA8(0x1B, owner);
        sub_800523E4(owner, value, 0x800980B0, other);
    }
    sub_80052AF4(owner);
    level_sub_8003FBFC(owner);
    value = r_u32(owner + 0x22C); sub_8005C97C(owner, 0x13, value);
    level_sub_8003F8F0(owner);
    value = level_sub_8005CBA8(0x13, owner); w_u32(owner + 0x22C, value);
    value = level_sub_8005CBA8(0x1C, owner);
    if (value)
    {
        value = level_sub_8005CBA8(0xC, owner);
        sub_80052084(owner, owner + 0xBC, value, simple_effect, effect);
    }
    value = level_sub_80072704(simple_effect); w_u32(state + 4, value);
    value = level_sub_800730D4(owner, effect); w_u32(state, value);
    sub_800563E8();
}

uint32 sub_8005BF94(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x8005BF94, "LEVEL.BIN");
    w_u16(owner + 0x192, 0xFFFF);
    w_u16(owner + 0x190, 0xFFFF);
    w_u32(owner + 0x188, 0);
    return command + 4;
}

uint32 sub_8005BD70(uint32 command)
{
    uint32 context, depth, target;
    FUNCTION_MARKER(0x8005BD70, "LEVEL.BIN");
    context = r_u32(0x80099EC4);
    depth = r_u16(context + 0x1E) - 1;
    w_u16(context + 0x1E, depth);
    if ((sint16)depth < 0) {
        w_u16(context + 0x1E, 0);
        return command + 4;
    }
    depth = (sint16)depth;
    target = r_u32(context + (depth << 4) + 0x24);
    w_u32(context + 0x14, target);
    return target;
}

uint32 sub_8005BC74(uint32 owner, uint32 command, uint32 flags)
{
    uint32 context, depth, operand, index, model, saved, frame, table, value;
    FUNCTION_MARKER(0x8005BC74, "LEVEL.BIN");
    context = r_u32(0x80099EC4);
    depth = r_u16(context + 0x1E) + 1;
    w_u16(context + 0x1E, depth);
    if ((sint16)depth < 6) {
        operand = r_u16(command);
        index = sub_8005D148(1, flags, operand, owner);
        context = r_u32(0x80099EC4);
        model = r_u32(owner + 0x100);
        saved = r_u32(0x80099EBC);
        depth = r_s16(context + 0x1E);
        model = r_u32(model + 8);
        frame = context + (depth << 4) + 0x14;
        table = r_u32(model + 0xB8);
        w_u32(frame, command + 4);
        value = r_u32(saved + 12);
        table += index << 4;
        w_u32(frame + 4, value);
        value = r_u32(table + 12);
        w_u32(frame + 8, value);
        value = r_u16(table + 10);
        w_u16(frame + 12, value);
        value = r_u32(table + 12);
        w_u32(context + 0x14, value);
        return value;
    }
    sub_80089B04(5, 0x140);
    context = r_u32(0x80099EC4);
    w_u16(context + 0x1E, 5);
    return command + 4;
}

uint32 level_sub_8006D600(uint32 kind, uint32 id)
{
    uint32 object;
    sint8 byte_id;
    FUNCTION_MARKER(0x8006D600, "LEVEL.BIN");
    byte_id = (sint8)id;
    for (object = r_u32(0x8009D64C); object; object = r_u32(object + 4))
        if (r_u32(object + 8) == kind && r_s8(object + 0x35) == byte_id &&
            !(r_u32(object + 12) & 0x20080000)) return object;
    return 0;
}

uint32 sub_8005A574(uint32 owner, uint32 command, uint32 flags)
{
    uint16 delta_first[3], delta_second[3], position[3], *delta;
    uint32 field, kind, identifier, target, operand, mode, value, first, second, sign, limit, check_actors;
    uint32 data, handle, index, invalid;
    FUNCTION_MARKER(0x8005A574, "LEVEL.BIN");
    operand = r_u32(command + 4); field = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8); kind = sub_8005D148(2, flags, operand, owner);
    operand = r_u8(command + 1); identifier = sub_8005D148(3, flags, operand, owner);
    operand = r_u32(command + 12); target = sub_8005D148(4, flags, operand, owner);
    if (!target)
    {
        if (kind == 0xFFFFFFFF)
        {
            if ((sint8)identifier == -1) target = owner;
        }
        else if ((sint8)identifier == -1) target = sub_80057768(owner, kind);
        else target = level_sub_8006D600(kind, (uint32)(sint32)(sint8)identifier);
    }
    mode = r_u8(command);
    switch (mode)
    {
    case 1:
        value = r_u32(target + 0xF4); sub_8005C97C(owner, field, value);
        (void)r_u32(target + 0xF4);
        break;
    case 3: value = r_u32(target + 0x2D4); goto store_value;
    case 4: value = r_u32(target + 0x290); goto store_value;
    case 5: value = r_u32(target + 0x44); goto store_value;
    case 6: value = r_u32(target + 0x48); goto store_value;
    case 8: value = target; goto store_value;
    case 9:
    case 10:
        if (mode == 10 && !kind) break;
        delta = mode == 9 ? delta_first : delta_second;
        data = mode == 9 ? target : kind;
        first = r_u32(data + 0x20C); second = r_u32(owner + 0x20C);
        delta[0] = (uint16)((second - first) >> 16);
        first = r_u32(owner + 0x210); second = r_u32(data + 0x210);
        delta[1] = (uint16)((first - second) >> 16);
        first = r_u32(owner + 0x214); second = r_u32(data + 0x214);
        delta[2] = (uint16)((first - second) >> 16);
        value = vector_magnitude_native(xport_host_ref(delta)); goto store_value;
    case 11:
    case 16:
        first = r_u32(0x8009D654); first = r_u32(first + 0x388); first = r_u32(first);
        data = r_u32(owner + 0x38C);
        if (first & 2)
        {
            value = r_u16(data + (mode == 11 ? 0xB0 : 0xB2));
            second = (uint32)((sint32)(value << 16) >> 18);
            limit = (uint32)(sint32)(sint16)(value - second);
        }
        else limit = (uint32)(sint32)r_s16(data + (mode == 11 ? 0xB0 : 0xB2));
        check_actors = 1; goto check_visibility;
    case 12:
        sign = sub_8003F858(owner, target); first = sub_8003F858(owner, target);
        value = (uint32)(sint32)(sint16)first;
        if ((sint16)sign < 0) value = 0 - value;
        goto store_value;
    case 13: value = owner; goto store_value;
    case 14: first = r_u32(0x80099EB4); value = (uint32)(sint32)r_s16(first); goto store_value;
    case 15: value = sub_80056F38(owner); goto store_value;
    case 17:
        data = r_u32(owner + 0x38C); limit = 3000;
        if (data) limit = r_u16(data + 0xB0);
        sub_8005C97C(owner, field, 0);
        position[0] = (uint16)r_s16(owner + 0x20E);
        position[1] = (uint16)r_s16(owner + 0x212);
        position[2] = (uint16)r_s16(owner + 0x216);
        data = 0x80091190; handle = 0x80091194;
        for (index = 1; index < 24; ++index, data += 0x34, handle += 0x34)
        {
            first = r_u8(data + 0xE);
            if (first) continue;
            first = r_u8(0x800910D0 + index);
            if (!(first & 1)) continue;
            first = r_u16(data + 0x28);
            if (first >= 60) continue;
            first = r_u32(data);
            if (first & 3) continue;
            invalid = sub_8006D8AC(handle);
            if (!invalid && object_handle_equals_refs_native(handle, xport_host_ref(&owner), 0)) continue;
            first = position[0]; second = r_u16(data + 0x2C); delta_second[0] = (uint16)(first - second);
            first = position[1]; second = r_u16(data + 0x2E); delta_second[1] = (uint16)(first - second);
            first = position[2]; second = r_u16(data + 0x30); delta_second[2] = (uint16)(first - second);
            value = vector_magnitude_native(xport_host_ref(delta_second));
            if ((sint32)(value & 0xFFFF) < (sint32)(sint16)limit) sub_8005C97C(owner, field, 1);
        }
        break;
    case 18:
        data = r_u32(owner + 0x38C); limit = (uint32)(sint32)r_s16(data + 0xB2); check_actors = 0;
check_visibility:
        level_sub_8005A0C8(owner, target, field, limit, check_actors, 1);
        break;
    default: break;
store_value:
        sub_8005C97C(owner, field, value);
        break;
    }
    return command + 16;
}

uint32 sub_8008ED30(void)
{
    uint32 index, object, active, count;
    FUNCTION_MARKER(0x8008ED30, "LEVEL.BIN");
    object = 0x800C4378;
    for (index = 0; index < 5; ++index, object += 0x1308) {
        if (!r_u32(object + 0x1304)) continue;
        w_u32(object + 0x1300, 0xFFFFFFBD);
        w_u32(object + 0x1304, 0);
        sub_800158AC(object, 0, 0x1300);
        count = r_u32(0x800AB8D0);
        active = r_u32(0x800AB8CC);
        ++count;
        w_u32(0x800AB8D0, count);
        w_u32(0x800AB8C8, (sint32)active < (sint32)count ? count : active);
        return object;
    }
    return 0;
}

uint32 level_sub_8008EEF0(void)
{
    uint32 index, object, active, maximum, previous;
    FUNCTION_MARKER(0x8008EEF0, "LEVEL.BIN");
    object = 0x800B7B08;
    for (index = 0; index < 5; ++index, object += 0x2814) {
        if (!r_u32(object + 0x2810)) continue;
        w_u32(object + 0x280C, 0xFFFFFFBD);
        w_u32(object + 0x2810, 0);
        memset(psx_addr(object, 0x280C), 0, 0x280C);
        maximum = r_u32(0x800AB8D0);
        previous = r_u32(0x800AB8C8);
        active = r_u32(0x800AB8CC);
        w_u32(0x800AB8C8, previous + 1);
        w_u32(0x800AB8C8, (sint32)active < (sint32)maximum ? maximum : active);
        return object;
    }
    return 0;
}

uint32 level_sub_80045A78(uint32 owner, uint32 yaw, uint32 pitch, uint32 roll, uint32 offset, uint32 first, uint32 second, uint32 flags, uint32 spread, uint32 damage, uint32 resource, uint32 mode, uint32 extra, uint32 final)
{
    FUNCTION_MARKER(0x80045A78u, "LEVEL.BIN");
    return bullet_create_point_refs_native(owner, yaw, pitch, xport_guest_ref(roll), offset, first, second,
        flags, spread, damage, resource, mode, extra, final);
}

uint32 bullet_create_point_refs_native(uint32 owner, uint32 yaw, uint32 pitch, XportMemoryRef point, uint32 offset, uint32 first, uint32 second, uint32 flags, uint32 spread, uint32 damage, uint32 resource, uint32 mode, uint32 extra, uint32 final)
{
    uint32 object, state, random, speed, object_flags, mask, midpoint, dx, dy, dz;
    random = sub_8001552C();
    speed = (random % 70u + 600u) << 16;
    object = projectile_create_point_refs_native(owner, resource, 0xFFFFFFFFu, speed,
        yaw, pitch, point, 0x20u, flags, 0xFu, 0u, offset, first, second, damage, mode, extra, final);
    if (!object) return 0u;
    state = r_u32(object + 0x388u);
    w_u32(object + 0x37Cu, 0x80043AD4u);
    w_u16(state + 0x38u, 0u);
    if ((r_u32(owner + 0xCu) & 1u) && (r_u32(0x800386A4u) & 0x20u))
        w_u16(state + 0x38u, 0xA40u);
    level_sub_8004572C(object, 0xE6u, 0xB4u, 0x46u, 0x28u, 0x14u, 10u);
    object_flags = r_u32(object + 0x10u);
    w_u32(object + 0x10u, object_flags | 0x90004u);
    if (spread) {
        random = sub_8001552C();
        mask = (2u << (spread & 31u)) - 1u;
        midpoint = 1u << (spread & 31u);
        dx = (random & mask) - midpoint;
        random = sub_8001552C();
        dy = (random & mask) - midpoint;
        random = sub_8001552C();
        dz = (random & mask) - midpoint;
        w_u32(object + 0x228u, r_u32(object + 0x228u) + (dx << 9));
        w_u32(object + 0x22Cu, r_u32(object + 0x22Cu) + (dy << 9));
        w_u32(object + 0x230u, r_u32(object + 0x230u) + (dz << 9));
    }
    return object;
}

uint32 sub_80078350(uint32 point, uint32 radius, uint32 height, uint32 plane)
{
    FUNCTION_MARKER(0x80078350, "LEVEL.BIN");
    return collision_plane_query_refs_native(0, xport_guest_ref(point), radius, height, plane);
}

uint32 sub_8006A3BC(uint32 object, uint32 reference)
{
    uint32 state, handle, actor, limit, current, axis_x, axis_y, axis_z;
    sint32 first, second, dx, dy, dz, x, y, z, swap, distance;
    FUNCTION_MARKER(0x8006A3BC, "LEVEL.BIN");
    first = r_s16(object + 0x20E);
    second = r_s16(reference + 0x20E);
    state = r_u32(reference + 0x388);
    dx = (sint16)(first - second);
    first = r_s16(object + 0x212);
    second = r_s16(reference + 0x212);
    dy = (sint16)(first - second);
    first = r_s16(object + 0x216);
    second = r_s16(reference + 0x216);
    dz = (sint16)(first - second);
    x = dx < 0 ? -dx : dx;
    y = dy < 0 ? -dy : dy;
    z = dz < 0 ? -dz : dz;
    if (x < y) { swap = x; x = y; y = swap; }
    if (x < z) { swap = x; x = z; z = swap; }
    distance = x + ((y + z) >> 2);
    if (r_u32(object + 0x10) & 0x40000) {
        limit = r_u32(0x80097FEC);
        current = r_u32(0x80097FE8);
        if ((sint32)current >= (sint32)(limit - 1)) {
            if (r_u32(0x8009E288) && distance >= 0xDAD) {
                handle = r_u32(state + 0xC);
                actor = handle ? r_u32(0x8009D678 + (handle & 0xFFFF) * 4) : 0;
                axis_x = r_u16(actor + 0x344);
                axis_y = r_u16(actor + 0x34A);
                axis_z = r_u16(actor + 0x350);
                xport_gte_write_control(0, ((uint32)(uint16)dy << 16) | (uint16)dx);
                /* approved legacy repair: unproduced R21 is zero; later GTE observers remain unverified */
                xport_gte_write_control(1, (uint16)dz);
                xport_gte_write_data(9, axis_x);
                xport_gte_write_data(10, axis_y);
                xport_gte_write_data(11, axis_z);
                xport_gte_execute(0x41E012);
                if ((sint32)xport_gte_read_data(25) < 0) {
                    w_u32(object + 0x298, 1);
                    w_u32(object + 0x290, 1);
                    return 0;
                }
            }
        }
    }
    return distance <= r_s32(state + 0xC4);
}

void sub_8006A570(uint32 object)
{
    uint32 reference, life;
    FUNCTION_MARKER(0x8006A570, "LEVEL.BIN");
    reference = r_u32(0x8009D638);
    if (!level_sub_8006A3BC(object, reference)) {
        life = r_u32(object + 0x290);
        w_u32(object + 0x29C, 0);
        w_u32(object + 0x290, life - 1);
    }
}

uint32 actor_attachment_resources_refs_native(uint32 object, XportMemoryRef resources)
{
    uint32 state, count, first, second, value;
    if (resources.kind != XPORT_MEMORY_REF_GUEST &&
        (resources.kind != XPORT_MEMORY_REF_HOST ||
            !xport_memory_readable(resources.host_pointer, 16)))
        draft_fail_fast("Invalid native attachment resource table", 0x80050720);
    state = r_u32(object + 0x388);
    first = state + 0x1C;
    second = state + 0x24;
    w_u32(state + 0x18, 0);
    for (count = 0; ; ++count) {
        if (resources.kind == XPORT_MEMORY_REF_GUEST)
            value = r_u32(resources.guest_address + count * 4);
        else
            memcpy(&value, (const uint8 *)resources.host_pointer + count * 4, sizeof(value));
        if (!value) return 1;
        if (count == 3) return 0;
        w_u32(state + 0x18, r_u32(state + 0x18) + 1);
        if (resources.kind == XPORT_MEMORY_REF_GUEST)
            value = r_u32(resources.guest_address + count * 4);
        else
            memcpy(&value, (const uint8 *)resources.host_pointer + count * 4, sizeof(value));
        if (value != 0xFFFFFFFF)
            level_sub_8006B1C4(first + 0x94, value, 0x157, 0);
        level_sub_8006D84C(first + 0xE8, object);
        w_u32(second + 0xE4, r_u32(object + 0x100));
        w_u32(second + 0x1C, r_u32(object + 0x270));
        value = r_u32(object + 0x274);
        w_u32(second + 0x20, value);
        value = r_u32(object + 0x278);
        w_u32(second, 0);
        w_u32(second + 0x24, value);
        second += 0x144;
        w_u32(first, 0);
        first += 0x144;
    }
}

uint32 sub_80050720(uint32 object, uint32 resources)
{
    FUNCTION_MARKER(0x80050720, "LEVEL.BIN");
    return actor_attachment_resources_refs_native(object, xport_guest_ref(resources));
}

uint32 level_sub_8006D670(void)
{
    uint32 result;
    FUNCTION_MARKER(0x8006D670, "LEVEL.BIN");
    result = sub_80036DA0(0x124, 1);
    if (result) w_u32(result + 4, 0);
    return result;
}

void level_sub_80083F64(uint32 object, uint32 packet)
{
    uint32 list, count, value;
    FUNCTION_MARKER(0x80083F64u, "LEVEL.BIN");
    list = r_u32(r_u32(packet + 4u) + 0x3Cu);
    if (!list) return;
    count = r_u32(list);
    list += 4u;
    while (count) {
        value = r_u32(list);
        list += 4u;
        --count;
        sub_800662CC(value, 0u, packet, object);
    }
}

void level_sub_80083FE8(uint32 object, uint32 packet)
{
    uint32 list, count, value;
    FUNCTION_MARKER(0x80083FE8u, "LEVEL.BIN");
    list = r_u32(r_u32(packet + 4u) + 0x44u);
    if (!list) return;
    count = r_u32(list);
    list += 4u;
    while (count) {
        value = r_u32(list);
        list += 4u;
        --count;
        sub_800662CC(value, 0u, packet, object);
    }
}

void level_sub_80074DC4(uint32 packet)
{
    FUNCTION_MARKER(0x80074DC4u, "LEVEL.BIN");
    if (r_u32(r_u32(packet + 4u)) == 0x3011B913u)
        sub_80061518(packet);
}

void level_sub_8008406C(uint32 object, uint32 packet)
{
    uint32 flags;
    FUNCTION_MARKER(0x8008406Cu, "LEVEL.BIN");
    if (!r_u32(r_u32(packet + 4u) + 12u)) {
        level_sub_80074DC4(packet);
        return;
    }
    flags = r_u32(object + 12u);
    if (flags & 1u) level_sub_80083F64(object, packet);
    else if (flags & 0x50u) level_sub_80083FE8(object, packet);
}

uint32 sub_800563F0(uint32 trigger, uint32 definition)
{
    uint32 record, limit, defaults[4], owner, pointer, state, extra, kind, mode;
    uint32 value, health, id, counter;
    sint32 signed_value, numerator, divisor;
    FUNCTION_MARKER(0x800563F0, "LEVEL.BIN");
    record = r_u32(trigger + 4); limit = r_u32(0x80097FEC);
    defaults[0] = r_u32(0x8003C19C); defaults[1] = r_u32(0x8003C1A0);
    defaults[2] = r_u32(0x8003C1A4); defaults[3] = r_u32(0x8003C1A8);
    if ((sint32)limit > 0)
    {
        if (!record) return 0;
        if (r_s32(0x80097FE8) >= (sint32)limit) return 0;
    }
    if (r_s32(0x800AB8C8) >= 4) return 0;
    if (!r_u32(0x80097FEC)) return 0;
    /* reserve auxiliary state before publishing an actor or handle */
    extra = level_sub_8006D670();
    if (!extra) return 0;
    value = r_u8(0x80093A06) ? 0x285 : 0x85;
    health = r_u32(definition);
    owner = level_sub_8006B5B8(3, 0xBF0, health, value, 0, 0x28, 0, definition);
    if (!owner) {
        sub_80036E44(extra);
        return 0;
    }
    sub_8005C97C(owner, 0x101, 0);
    pointer = r_u32(record + 0x74);
    if (r_u32(pointer) >= 2)
    {
        defaults[0] = r_u32(pointer + 8);
        pointer = r_u32(record + 0x74);
        if (r_u32(pointer) >= 3)
        {
            value = r_u32(pointer + 12);
            if (value != 0x4CBF0BA5) defaults[1] = value;
        }
        pointer = r_u32(record + 0x74);
        if (r_u32(pointer) >= 4)
        {
            defaults[2] = 0x61282777;
            sub_8005C97C(owner, 0x101, 1);
        }
    }
    mode = defaults[1] == 0xFFFFFFFF ? 0x20 : 1;
    for (kind = 0; kind < 4; ++kind)
        if (r_u32(0x80097FF0 + kind * 0x30) == defaults[0]) break;
    state = r_u32(owner + 0x388);
    w_u32(owner + 0x38C, extra);
    w_u32(owner + 0xC, 0x1300903C); w_u32(owner + 0x14, 0x88204401);
    w_u32(owner + 8, 0x1402); w_u32(owner + 0x10, 0x68000);
    signed_value = r_s16(record + 0x68); id = r_u8(0x80099B30);
    w_u32(owner + 0x294, signed_value); w_u32(owner + 0x290, signed_value);
    health = r_u8(record + 0x61);
    w_u16(owner + 0x2DA, 0xFF88); w_u16(owner + 0x2E8, 0x96);
    w_u16(owner + 0x2EC, 0x3C); w_u16(owner + 0x3C8, 0x3C);
    w_u8(0x80099B30, id + 1); w_u8(owner + 0x35, id);
    health <<= 16; w_u32(owner + 0xF4, health); w_u32(owner + 0xF0, health);
    w_u32(state + 0x18, 0); level_sub_8006D84C(owner + 0x30, 0);
    w_u16(owner + 0x2EA, 0); sub_8005C97C(owner, 0xF, kind);
    health = r_u32(owner + 0xF4); divisor = r_s32(owner + 0xF0);
    numerator = (sint32)(health * 100);
    if (!divisor)
    {
        /* TODO: permitted native boundary for the original guest BREAK */
        draft_fail_fast("Original enemy constructor division BREAK 0x1C00", 0x800566C0);
        return 0;
    }
    if (divisor == -1 && numerator == (-2147483647 - 1))
    {
        draft_fail_fast("Original enemy constructor division BREAK 0x1800", 0x800566D8);
        return 0;
    }
    sub_8005C97C(owner, 0xD, numerator / divisor);
    signed_value = r_s16(record + 0x6E); sub_8005C97C(owner, 0x22, signed_value);
    sub_8005C97C(owner, 0x23, 0);
    value = r_u8(record + 0x5E); sub_8005C97C(owner, 0x10, value);
    value = r_u8(record + 0x5C);
    value = value == 0 ? 10 : value == 1 ? 20 : value == 2 ? 1000 : 100;
    sub_8005C97C(owner, 0x24, value);
    value = r_u8(record + 0x5B); value = value == 0 ? 33 : value == 2 ? 100 : 67;
    sub_8005C97C(owner, 8, value);
    w_u32(owner + 0x36C, 0x80055628); w_u32(owner + 0x370, 0x8005608C);
    w_u32(owner + 0x374, 0x80055864); w_u32(owner + 0x378, 0x80056250);
    w_u32(owner + 0x384, 0x80056288); w_u32(owner + 0x37C, 0x8005291C);
    w_u16(extra + 0xAA, 0xD);
    value = r_u16(record + 0x6C); w_u16(extra + 0xB0, value);
    value = r_u16(record + 0x70); w_u16(extra + 0xB2, value);
    if ((sint16)value < 10) w_u16(extra + 0xB2, 0xAF0);
    signed_value = r_s16(extra + 0xB2); sub_8005C97C(owner, 5, signed_value);
    signed_value = r_s16(extra + 0xB2); sub_8005C97C(owner, 6, signed_value >> 1);
    signed_value = r_s16(extra + 0xB2); sub_8005C97C(owner, 7, signed_value / 3);
    value = r_u8(record + 0x65); sub_8005C97C(owner, 0x26, value);
    value = r_u8(record + 0x66); value = value == 30 ? 1 : r_u8(record + 0x66);
    sub_8005C97C(owner, 0xB, value);
    value = r_u8(record + 0x63); w_u16(extra + 0xC8, value);
    signed_value = r_s16(record + 0x6A);
    w_u16(extra + 0xB6, 0xFFFF); w_u16(extra + 0xBE, 1); w_u16(extra + 0xBA, 2);
    w_u16(extra + 0xC0, 0); w_u16(extra + 0xC2, 0); w_u32(extra + 0xD8, 0);
    w_u16(extra + 0xB4, signed_value * 11);
    value = r_u16(owner + 0x2EC); w_u16(extra + 0xC4, value);
    value = r_u16(owner + 0x2E8); w_u16(extra + 0xC6, value);
    value = r_u16(owner + 0x3C8); w_u32(extra + 0xDC, 0x10000);
    w_u16(extra + 0xD0, 100); w_u16(extra + 0xCC, 100);
    w_u16(extra + 0xD2, 100); w_u16(extra + 0xCE, 100); w_u16(extra + 0xCA, value);
    actor_attachment_resources_refs_native(owner, xport_host_ref(defaults));
    w_u8(state + 0x11, 0); w_u8(state + 0x10, 0); w_u8(state + 0x14, 0); w_u8(state + 0x12, 0);
    w_u32(state + 0x1C, 0x41); w_u32(state + 0x24, 0x15);
    if (kind < 4)
    {
        w_u16(state + 0x30, kind == 0 ? 15 : kind == 2 ? 0 : 5);
        w_u16(state + 0x32, 0); w_u16(state + 0x34, kind == 0 ? 15 : kind == 2 ? 50 : 25);
    }
    w_u32(state + 0x168, 0xD); w_u16(state + 0x174, 0xFFF9); w_u16(state + 0x176, 1);
    w_u32(state + 0x160, mode); w_u16(state + 0x178, 0x24);
    w_u32(0x8009810C, defaults[1] == 0x8A522920 ? 0xAA1714FE : 0);
    w_u32(state + 0x2AC, 0x11);
    value = r_u16(0x80097FFC + kind * 0x30);
    level_sub_8006DCAC(state + 0xB68, owner, state + 0x1C, value, 0);
    counter = r_u32(0x80097FE8); w_u32(0x80097FE8, counter + 1);
    return owner;
}

uint32 sub_800540C8(uint32 texture)
{
    uint32 index;
    FUNCTION_MARKER(0x800540C8, "LEVEL.BIN");
    for (index = 0; index < 4; ++index)
        if (r_u32(0x80098970 + (index << 2)) == texture) return 1;
    return 0;
}

uint32 sub_80054238(uint32 texture)
{
    uint32 current, index;
    FUNCTION_MARKER(0x80054238, "LEVEL.BIN");
    current = r_u32(0x80099070);
    for (index = 0; index < 4; ++index)
        if ((uint32)r_s16(current + 0x30 + (index << 1)) == texture) return 0;
    return 1;
}

void sub_80054100(void)
{
    uint32 index, count = 0, resource, texture;
    FUNCTION_MARKER(0x80054100, "LEVEL.BIN");
    for (index = 4; index; --index) w_u32(0x80099074 + ((index - 1) << 2), 0xFFFFFFFF);
    resource = r_u32(0x80099070);
    if (!resource) return;
    for (index = 0; index < 4; ++index)
    {
        if (index) resource = r_u32(0x80099070);
        texture = (uint32)r_s16(resource + 0x30 + (index << 1));
        if (!sub_800540C8(texture))
        {
            resource = r_u32(0x80099070);
            texture = (uint32)r_s16(resource + 0x30 + (index << 1));
            w_u32(0x80099074 + (count << 2), texture); ++count;
        }
    }
    w_u32(0x80098964, count);
}

void sub_80054298(void)
{
    uint32 index, texture, count;
    FUNCTION_MARKER(0x80054298, "LEVEL.BIN");
    w_u32(0x80098968, 0);
    for (index = 4; index; --index) w_u32(0x80099084 + ((index - 1) << 2), 0xFFFFFFFF);
    if (!r_u32(0x80099070)) return;
    for (index = 0; index < 4; ++index)
    {
        texture = r_u32(0x80098970 + (index << 2));
        if (texture != 0xFFFFFFFF && sub_80054238(texture))
        {
            count = r_u32(0x80098968);
            w_u32(0x80099084 + (count << 2), index);
            w_u32(0x80098968, count + 1);
        }
    }
}

static void level_asset_copy_pair(uint32 destination, uint32 source)
{
    uint32 first = resource_lwl_lwr(source);
    uint32 second = resource_lwl_lwr(source + 4);
    resource_swl_swr(destination, first);
    resource_swl_swr(destination + 4, second);
}

static void level_asset_inherit(uint32 material, uint32 parent)
{
    static const uint32 inherited_words[12] = {
        8, 24, 32, 36, 40, 44, 48, 52, 56, 132, 156, 196
    };
    uint32 index, field, value;
    if (!r_u32(material + 176)) {
        w_u32(material + 176, r_u32(parent + 176));
        w_u32(material + 180, r_u32(parent + 180));
    }
    if (!r_u32(material + 160)) {
        value = r_u32(parent + 160);
        w_u32(material + 160, value);
        if (!value) w_u32(material + 160, r_u32(parent + 160));
    }
    if (!r_u32(material + 164) && !r_u32(material + 168) && !r_u32(material + 172)) {
        w_u32(material + 164, r_u32(parent + 164));
        w_u32(material + 168, r_u32(parent + 168));
        w_u32(material + 172, r_u32(parent + 172));
    }
    if (!r_u16(material + 200)) w_u16(material + 200, r_u16(parent + 200));
    if (!r_u32(material + 4)) {
        w_u32(material + 4, r_u32(parent + 4));
        level_asset_copy_pair(material + 60, parent + 60);
        for (index = 0; index < 8; ++index) {
            w_u16(material + 68 + index * 8, r_u16(parent + 68 + index * 8));
            w_u16(material + 70 + index * 8, r_u16(parent + 70 + index * 8));
            w_u16(material + 72 + index * 8, r_u16(parent + 72 + index * 8));
        }
        w_u32(material + 136, r_u32(parent + 136));
        w_u16(material + 140, r_u16(parent + 140));
        w_u16(material + 142, r_u16(parent + 142));
        w_u32(material + 144, r_u32(parent + 144));
        w_u16(material + 150, r_u16(parent + 150));
        w_u32(material + 152, r_u32(parent + 152));
        w_u16(material + 204, r_u16(parent + 204));
        w_u16(material + 206, r_u16(parent + 206));
        w_u16(material + 208, r_u16(parent + 208));
    }
    if (!r_u32(material + 12)) {
        w_u32(material + 12, r_u32(parent + 12));
        w_u16(material + 148, r_u16(parent + 148));
    }
    if (r_s16(material + 212) < 0) {
        w_u16(material + 212, r_u16(parent + 212));
        level_asset_copy_pair(material + 216, parent + 216);
        if (r_s16(material + 212) < 0) {
            w_u16(material + 214, r_u16(parent + 214));
            level_asset_copy_pair(material + 224, parent + 224);
        }
    }
    if (!r_u32(material + 192)) {
        w_u32(material + 192, r_u32(parent + 192));
        w_u16(material + 190, r_u16(parent + 190));
    }
    if (!r_u32(material + 184)) {
        w_u32(material + 184, r_u32(parent + 184));
        w_u16(material + 188, r_u16(parent + 188));
    }
    if (!r_u32(material + 16)) {
        w_u32(material + 16, r_u32(parent + 16));
        w_u32(material + 20, r_u32(parent + 20));
    }
    for (index = 0; index < 12; ++index) {
        field = inherited_words[index];
        if (!r_u32(material + field)) w_u32(material + field, r_u32(parent + field));
    }
    if (r_u32(material + 252) == 0xFFFFFFFF)
        w_u32(material + 252, r_u32(parent + 252));
    for (index = 0; index < 4; ++index) {
        if (r_u32(material + 236 + index * 4) == 0xFFFFFFFF) {
            for (index = 0; index < 4; ++index)
                w_u32(material + 236 + index * 4, r_u32(parent + 236 + index * 4));
            break;
        }
    }
}

static void level_asset_progress(sint16 width)
{
    PSX_RECT rectangle = {142, 207, width, 6};
    uint32 red, green, blue;
    red = r_u8(0x80039D27); green = r_u8(0x80039D28); blue = r_u8(0x80039D29);
    ClearImage(&rectangle, red, green, blue);
    DrawSync(0);
}

uint32 level_sub_80087308(uint32 mission, uint32 level)
{
    char filename[128];
    const char *prefix_view;
    uint32 selected;
    static const uint32 relocation_fields[9] = {
        0x544, 0x54C, 0x554, 0x55C, 0x564, 0x56C, 0x574, 0x57C, 0x584
    };
    uint32 file, asset, base, node, end, field, value, index;
    uint32 material, parent, parent_index, selected_count = 0, scene, scene_data, object;
    uint32 prefix, color[3], axis, parent_identity, material_identity;
    sint32 fog, mode;
    int length;
    FUNCTION_MARKER(0x80087308, "LEVEL.BIN");
    level_sub_80086B20(0);
    prefix = 0x800939E0;
    if (!r_u8(prefix)) {
        mode = r_s32(0x8009A618);
        length = snprintf(filename, sizeof(filename),
            (const char *)psx_addr(0x8003D3BC, 33),
            (long)(sint32)mission, (long)(sint32)level, (long)(sint32)mission,
            (long)(sint32)level, mode);
    } else {
        prefix_view = level_resource_prefix_native(0, prefix);
        length = snprintf(filename, sizeof(filename),
            (const char *)psx_addr(0x8003D3E0, 15),
            prefix_view, (long)(sint32)mission, (long)(sint32)level);
    }
    if (length < 0 || length >= 128) abort();
    file = resource_load_path_native(0, filename, length + 1);
    if (file) {
        value = level_sub_800869E0(file);
        level_sub_80086A94(value, 0);
        sub_80036E44(file);
    }
    level_asset_progress(90);
    if (!r_u8(prefix)) {
        length = snprintf(filename, sizeof(filename),
            (const char *)psx_addr(0x8003D3F0, 31),
            (long)(sint32)mission, (long)(sint32)level, (long)(sint32)mission, (long)(sint32)level);
    } else {
        prefix_view = level_resource_prefix_native(0, prefix);
        length = snprintf(filename, sizeof(filename),
            (const char *)psx_addr(0x8003D410, 15),
            prefix_view, (long)(sint32)mission, (long)(sint32)level);
    }
    if (length < 0 || length >= 128) abort();
    asset = bsd_load_path_native(0, filename, length + 1, &selected);
    level_asset_progress(120);
    w_u32(0x8009CC64, asset);
    level_sub_80087078();
    base = r_u32(0x8009CC64);
    if (r_u32(base + 160)) {
        for (index = 0; index < 4; ++index) w_u16(base + 176 + index * 2, 0);
    }
    w_u32(0x8009EC58, asset + 1448);
    base = r_u32(0x8009CC64);
    end = base + 800;
    w_u32(0x8009EC54, selected + 1);
    node = base;
    do {
        if (r_u32(node + 220)) w_u32(node + 224, asset + r_u32(node + 224));
        else w_u32(node + 224, 0);
        w_u32(node + 236, 0);
        node += 20;
    } while (node < end);
    base = r_u32(0x8009CC64);
    for (index = 0; index < 20; ++index) {
        w_u16(base + 1034 + index * 16, 0);
        w_u16(base + 1032 + index * 16, 0);
    }
    base = r_u32(0x8009CC64);
    for (index = 0; index < 9; ++index) {
        field = relocation_fields[index];
        value = r_u32(base + field);
        if (value) w_u32(base + field, asset + value);
        /* odd fields always refresh, even fields refresh after a store */
        if (index < 8 && ((index & 1) || value)) base = r_u32(0x8009CC64);
    }
    level_asset_progress(150);
    level_sub_80086C9C(r_u32(0x8009CC64));
    level_sub_80086D18(r_u32(0x8009CC64));
    level_sub_80086D8C(r_u32(0x8009CC64));
    level_sub_80086E34(r_u32(0x8009CC64));
    level_sub_80086EB0(r_u32(0x8009CC64));
    level_sub_80086F24(r_u32(0x8009CC64));
    for (index = 0; index < r_u32(0x8009EC54); ++index) {
        material = level_sub_8006A8FC(index);
        level_sub_80087080(material, r_u32(0x8009CC64), asset);
    }
    for (index = 0; index < r_u32(0x8009EC54); ++index) {
        material = level_sub_8006A8FC(index);
        if (r_u32(material + 232) != 0xFFFFFFFF) {
            parent = 0;
            for (parent_index = 0; parent_index < r_u32(0x8009EC54); ++parent_index) {
                parent = level_sub_8006A8FC(parent_index);
                parent_identity = r_u32(parent);
                value = r_u32(material + 232);
                if (parent_identity == value) break;
            }
            level_asset_inherit(material, parent);
        }
        if (r_u32(material + 252) == 1) {
            material_identity = r_u32(material);
            object = 0x80093640;
            for (parent_index = 0; parent_index < 13; ++parent_index, object += 68) {
                if (r_u32(object) == material_identity) {
                    w_u8(0x8009E878 + selected_count, parent_index);
                    ++selected_count;
                    w_u32(object + 64, material);
                    break;
                }
            }
        }
    }
    level_asset_progress(180);
    w_u32(0x8009E874, selected_count);
    scene = sub_80053E68();
    base = r_u32(0x8009CC64);
    scene_data = r_u32(scene + 904);
    value = r_u32(base + 1436);
    w_u32(0x8009D648, scene);
    if (value) w_u32(base + 1436, asset + value);
    base = r_u32(0x8009CC64);
    value = r_u32(base + 1340);
    if (value) {
        value += asset;
        object = r_u32(0x8009D648);
        w_u32(base + 1340, value);
        w_u32(scene_data, value);
        level_sub_8007529C(object);
        base = r_u32(0x8009CC64);
    }
    value = r_u32(base + 1432);
    if (value) {
        value += asset;
        w_u32(base + 1432, value);
        level_sub_80086F98(value);
    }
    base = r_u32(0x8009CC64);
    value = r_u32(base + 1344);
    if (value) {
        value += asset;
        w_u32(base + 1344, value);
        w_u32(scene_data + 4, value);
        w_u32(scene_data + 8, value + 8);
        w_u32(scene_data + 12, r_u32(value));
        base = r_u32(0x8009CC64);
    }
    value = r_u32(base + 1440);
    if (value) {
        value += asset;
        w_u32(base + 1440, value);
        level_sub_8007540C(value);
    } else {
        w_u32(0x8009E290, 0);
        w_u32(0x8009E28C, 0);
    }
    base = r_u32(0x8009CC64);
    fog = r_s16(base + 204);
    if (fog) {
        for (axis = 0; axis < 3; ++axis) color[axis] = r_u8(base + 206 + axis);
        for (axis = 0; axis < 3; ++axis) xport_gte_write_control(13 + axis, color[axis] << 4);
        if (r_s16(base + 212)) {
            for (axis = 0; axis < 3; ++axis) xport_gte_write_control(21 + axis, 0x800);
        } else {
            for (axis = 0; axis < 3; ++axis) color[axis] = r_u8(base + 206 + axis);
            for (axis = 0; axis < 3; ++axis) xport_gte_write_control(21 + axis, color[axis] << 4);
        }
        base = r_u32(0x8009CC64);
        fog = r_s16(base + 204);
    } else {
        for (axis = 0; axis < 3; ++axis) xport_gte_write_control(13 + axis, 0);
        for (axis = 0; axis < 3; ++axis) color[axis] = r_u8(base + 206 + axis);
        for (axis = 0; axis < 3; ++axis) xport_gte_write_control(21 + axis, color[axis] << 4);
    }
    SetFogNear(fog, 400);
    sub_80066108();
    level_sub_80087294();
    level_sub_8006B834(r_u32(0x8009D648));
    sub_80061130();
    level_asset_progress(210);
    level_sub_800412E0();
    w_u32(0x8009EC50, 1);
    return 0;
}



void level_sub_80086B20(uint32 mode)
{
    uint32 object, next, callback;
    FUNCTION_MARKER(0x80086B20, "LEVEL.BIN");
    if (!r_u32(0x8009EC50)) return;
    if (r_s32(0x800939F8) > 0) {
        /* missing printf adapters: TODO */
        printf_integer_guest(0x8003D2AC, 22, r_u32(0x80039D88) << 4);
        sub_80016B60(1);
        sub_80061160();
        level_sub_80086B18();
        printf_no_arguments_guest(0x8003D2C4, 26);
        sub_8005F260();
        for (object = r_u32(0x8009D64C); object; object = next) {
            callback = r_u32(object + 900);
            next = r_u32(object + 4);
            if (callback) {
                printf_integer_guest(0x8003D2E0, 26, r_u32(object + 8));
                callback = r_u32(object + 900);
                level_object_destroy_native(callback, object);
            }
        }
        printf_integer_guest(0x8003D2AC, 22, r_u32(0x80039D88) << 4);
        sub_80066290();
        w_u32(0x8009D64C, 0);
        w_u32(0x8009EC54, 0);
        printf_no_arguments_guest(0x8003D2FC, 25);
        level_sub_8008A634();
        level_sub_8008EA70();
        printf_no_arguments_guest(0x8003D318, 13);
        sub_80036AF8();
        printf_integer_guest(0x8003D2AC, 22, r_u32(0x80039D88) << 4);
        sub_8006463C(mode & 255);
        printf_no_arguments_guest(0x8003D328, 24);
        sub_800427CC();
    }
    w_u32(0x8009EC50, 0);
}

uint32 bsd_choose_variant_refs_native(XportMemoryRef header, XportMemoryRef count_out)
{
    uint32 count, offset, request, allocation;
    count = 0;
    if (count_out.kind == XPORT_MEMORY_REF_GUEST) w_u32(count_out.guest_address, count);
    else memcpy(count_out.host_pointer, &count, sizeof(count));
    count = header.kind == XPORT_MEMORY_REF_GUEST ?
        r_u32(header.guest_address) : ((const uint32 *)header.host_pointer)[0];
    if ((sint32)count <= 0) return 0;
    offset = count << 2;
    do
    {
        request = header.kind == XPORT_MEMORY_REF_GUEST ?
            r_u32(header.guest_address + offset) :
            ((const uint32 *)header.host_pointer)[offset >> 2];
        allocation = sub_80036BF0(request);
        if (allocation)
        {
            if (count_out.kind == XPORT_MEMORY_REF_GUEST) w_u32(count_out.guest_address, count);
            else memcpy(count_out.host_pointer, &count, sizeof(count));
            return allocation;
        }
        --count;
        offset -= 4;
    } while ((sint32)count > 0);
    return 0;
}

uint32 level_sub_8004A300(XportMemoryRef header, uint32 count_out)
{
    FUNCTION_MARKER(0x8004A300, "LEVEL.BIN");
    return bsd_choose_variant_refs_native(header, xport_guest_ref(count_out));
}

sint32 level_sub_800418E4(uint32 vab, uint32 bank)
{
    uint32 slot_index, field, header_bytes, total_bytes, sample_bytes, loaded;
    uint32 transfer_address, sample_data, destination, index, output, count, result, allocation;
    FUNCTION_MARKER(0x800418E4u, "LEVEL.BIN");
    slot_index = (uint32)(sint32)(sint16)bank;
    header_bytes = (uint32)r_u16(vab + 0x12u) * 0x200u + 0xA20u;
    field = 0x800910E8u + (slot_index << 2);
    total_bytes = r_u32(vab + 12u);
    loaded = r_u32(field + 0x40u);
    sample_bytes = total_bytes - header_bytes;
    if (!loaded) {
        if ((bank & 0xFFFFu) >= 8u) return -1;
        if (r_u32(vab) != 0x56414270u) return -1;
        transfer_address = r_u32(0x800A0130u);
        if ((sint32)(transfer_address + sample_bytes) > 0x7FFFF) {
            sub_80089B04(5u, 0x10u);
            return -1;
        }
        sample_data = vab + header_bytes;
        SpuSetTransferStartAddr(transfer_address);
        draft_missing_call(0x8001575Cu, sample_data, sample_bytes);
        SpuIsTransferCompleted(1);
        destination = 0x8009263Cu + (slot_index << 9);
        w_u32(field + 0x20u, destination);
        draft_missing_call(0x800154ECu, destination, sample_data - 0x200u, 0x200u);
        allocation = r_u32(0x800A0130u);
        w_u32(field, allocation);
        output = 0x8009163Cu + (slot_index << 1);
        for (index = 0u; index < 256u; ++index) {
            count = r_u16(vab + 0x12u);
            result = level_sub_8004270C(index, count, vab);
            w_u16(output, result);
            output += 0x10u;
        }
        allocation = r_u32(0x800A0130u);
        w_u32(0x800910E8u + (slot_index << 2) + 0x40u, 1u);
        w_u32(0x800A0130u, allocation + sample_bytes);
    }
    return r_s16(0x800910E8u + (slot_index << 1) + 0x60u);
}

static void level_asset_fixup_word(uint32 field, uint32 base, uint32 limit)
{
    uint32 offset = r_u32(field);
    w_u32(field, offset == 0xFFFFFFFF ? 0 : base + offset);
    if (r_u32(field) >= limit) xport_mips_break(0x3FF);
}

void level_sub_80086C9C(uint32 bsd)
{
    uint32 size, base, count, record, limit, index;
    FUNCTION_MARKER(0x80086C9C, "LEVEL.BIN");
    size = r_u32(bsd + 0x550);
    base = r_u32(bsd + 0x54C);
    count = r_u32(bsd + 0x548);
    record = r_u32(bsd + 0x544);
    limit = base + size * 20;
    for (index = 0; index < count; ++index, record += 8)
        level_asset_fixup_word(record + 4, base, limit);
}

void level_sub_80086D18(uint32 bsd)
{
    uint32 size, base, count, record, limit, index;
    FUNCTION_MARKER(0x80086D18, "LEVEL.BIN");
    size = r_u32(bsd + 0x558);
    base = r_u32(bsd + 0x554);
    count = r_u32(bsd + 0x550);
    record = r_u32(bsd + 0x54C);
    limit = base + size * 8;
    for (index = 0; index < count; ++index, record += 20)
        level_asset_fixup_word(record + 16, base, limit);
}

void level_sub_80086D8C(uint32 bsd)
{
    uint32 count, base, limit, record, index;
    FUNCTION_MARKER(0x80086D8C, "LEVEL.BIN");
    count = r_u32(bsd + 0x560);
    base = r_u32(bsd + 0x55C);
    limit = base + count * 20;
    record = base;
    for (index = 0; index < count; ++index, record += 20) {
        level_asset_fixup_word(record + 12, base, limit);
        level_asset_fixup_word(record + 16, base, limit);
    }
}

void level_sub_80086E34(uint32 bsd)
{
    uint32 size, base, count, record, limit, index;
    FUNCTION_MARKER(0x80086E34, "LEVEL.BIN");
    size = r_u32(bsd + 0x570);
    base = r_u32(bsd + 0x56C);
    count = r_u32(bsd + 0x568);
    record = r_u32(bsd + 0x564);
    limit = base + size * 28;
    for (index = 0; index < count; ++index, record += 8)
        level_asset_fixup_word(record, base, limit);
}

void level_sub_80086EB0(uint32 bsd)
{
    uint32 size, base, count, record, limit, index;
    FUNCTION_MARKER(0x80086EB0, "LEVEL.BIN");
    size = r_u32(bsd + 0x580);
    base = r_u32(bsd + 0x57C);
    count = r_u32(bsd + 0x578);
    record = r_u32(bsd + 0x574);
    limit = base + size * 8;
    for (index = 0; index < count; ++index, record += 8)
        level_asset_fixup_word(record, base, limit);
}

void level_sub_80086F24(uint32 bsd)
{
    uint32 size, base, count, record, limit, index;
    FUNCTION_MARKER(0x80086F24, "LEVEL.BIN");
    size = r_u32(bsd + 0x588);
    base = r_u32(bsd + 0x584);
    count = r_u32(bsd + 0x580);
    record = r_u32(bsd + 0x57C);
    limit = base + size * 8;
    for (index = 0; index < count; ++index, record += 8)
        level_asset_fixup_word(record, base, limit);
}

sint32 level_sub_8003F788(uint32 material)
{
    uint32 source, index, offset, base, entry, value;
    uint16 count, header_value;
    sint32 clear_count;
    FUNCTION_MARKER(0x8003F788, "LEVEL.BIN");
    source = r_u32(material + 12);
    if (!source) { w_u32(material + 12, 0); return -1; }
    clear_count = r_s32(material + 0xB0);
    if (clear_count > 0) {
        index = 0; offset = 0;
        do {
            base = r_u32(material + 0xB4); ++index;
            w_u32(base + offset, 0);
            clear_count = r_s32(material + 0xB0); offset += 60;
        } while ((sint32)index < clear_count);
    }
    count = r_u16(source); w_u16(material + 0xBC, count);
    header_value = r_u16(source + 4);
    w_u32(material + 0xB8, source + 8); w_u16(material + 0x94, header_value);
    if (count) {
        index = 0;
        do {
            base = r_u32(material + 0xB8); entry = base + index * 16;
            value = r_u32(entry + 12); w_u32(entry + 12, source + value);
            count = r_u16(material + 0xBC); ++index;
        } while (index < count);
    }
    return 0;
}

uint32 level_sub_8006D888(uint32 slot, uint32 generation)
{
    FUNCTION_MARKER(0x8006D888, "LEVEL.BIN");
    return (generation << 16) | (slot & 0xFFFF);
}

void level_sub_8006D930(uint32 handle_out, uint32 object)
{
    uint32 slot, generation, index, handle;
    FUNCTION_MARKER(0x8006D930, "LEVEL.BIN");
    slot = r_u32(0x8009D674);
    if (slot < 256) {
        w_u32(0x8009D678 + slot * 4, object);
        generation = r_u32(0x8009D670) + 1;
        w_u32(0x8009D670, generation);
        w_u32(0x8009DA78 + slot * 4, generation);
        handle = level_sub_8006D888(slot, generation);
        slot = r_u32(0x8009D674);
        w_u32(object, handle);
        w_u32(0x8009DE78 + slot * 4, 0);
        w_u32(0x8009D674, slot + 1);
    } else {
        for (index = 0; index < 256; ++index) {
            if (!r_u32(0x8009D678 + index * 4)) {
                generation = r_u32(0x8009D670) + 1;
                w_u32(0x8009D678 + index * 4, object);
                w_u32(0x8009D670, generation);
                w_u32(0x8009DA78 + index * 4, generation);
                w_u32(object, level_sub_8006D888(index, generation));
                w_u32(0x8009DE78 + index * 4, 0);
                break;
            }
        }
    }
    w_u32(handle_out, r_u32(object));
}

void level_sub_80075120(uint32 geometry)
{
    uint32 field, offset;
    FUNCTION_MARKER(0x80075120u, "LEVEL.BIN");
    for (field = 0x38u; field <= 0x50u; field += 4u) {
        offset = r_u32(geometry + field);
        if (offset) w_u32(geometry + field, geometry + offset);
    }
}

void level_sub_800751B4(uint32 geometry)
{
    uint32 offset;
    FUNCTION_MARKER(0x800751B4u, "LEVEL.BIN");
    offset = r_u32(geometry + 0x60u);
    if (offset) w_u32(geometry + 0x60u, geometry + offset);
}

void level_sub_800751D0(uint32 geometry)
{
    uint32 offset;
    FUNCTION_MARKER(0x800751D0u, "LEVEL.BIN");
    offset = r_u32(geometry + 0x60u);
    if (offset) w_u32(geometry + 0x60u, geometry + offset);
}

void level_sub_800751EC(uint32 geometry)
{
    uint32 offset;
    FUNCTION_MARKER(0x800751ECu, "LEVEL.BIN");
    offset = r_u32(geometry + 0x74u);
    if (offset) w_u32(geometry + 0x74u, geometry + offset);
}

uint32 sub_80066108(void)
{
    FUNCTION_MARKER(0x80066108u, "LEVEL.BIN");
    w_u32(0x8009D5ACu, r_u32(r_u32(0x8009CC64u) + 0x59Cu));
    if (!sub_80066790()) return 0u;
    w_u32(0x8009D5BCu, 0u);
    w_u32(0x8009D5B8u, 0u);
    memset(psx_addr(0x8009D5C0u, 0x58u), 0, 0x58u);
    w_u32(0x8009D5C0u, 0x80069514u);
    w_u32(0x8009D5C4u, 0x80069714u);
    w_u32(0x8009D5C8u, 0x800698F0u);
    w_u32(0x8009D5CCu, 0x80069A08u);
    w_u32(0x8009D5D0u, 0x80069A74u);
    w_u32(0x8009D5D4u, 0x80069ACCu);
    w_u32(0x8009D5D8u, 0x80069B14u);
    w_u32(0x8009D5F4u, 0x80069D04u);
    w_u32(0x8009D5F8u, 0x80069DECu);
    w_u32(0x8009D5FCu, 0x80069E44u);
    w_u32(0x8009D600u, 0x80069E84u);
    w_u32(0x8009D604u, 0x80069EC4u);
    w_u32(0x8009D5DCu, 0x80069D5Cu);
    w_u32(0x8009D5E0u, 0x80069FC4u);
    w_u32(0x8009D5E4u, 0x8006A038u);
    w_u32(0x8009D5E8u, 0x8006A0C8u);
    w_u32(0x8009D5ECu, 0x8006A184u);
    w_u32(0x8009D5F0u, 0x80069968u);
    w_u32(0x8009D608u, 0x80069F2Cu);
    w_u32(0x8009D614u, 0x80069F6Cu);
    w_u32(0x8009D60Cu, 0x80069B88u);
    w_u32(0x8009D610u, 0x80069CC4u);
    w_u32(0x80098628u, 120u);
    return 1u;
}

uint32 sub_80066790(void)
{
    uint32 source, count = 0u, handlers, index;
    FUNCTION_MARKER(0x80066790u, "LEVEL.BIN");
    source = r_u32(0x8009D5ACu);
    if (source) count = r_u32(source);
    sub_8006685C();
    handlers = sub_80036BF0(count << 2);
    w_u32(0x8009D5B0u, handlers);
    if (!handlers) {
        printf("CreateHandlerRegData: Can't malloc memory for g_pHandlerRegTable\n");
        return 0u;
    }
    for (index = 0u; index < count; ++index)
        w_u32(handlers + index * 4u, 0u);
    w_u32(0x8009D5B4u, 0x800AD460u);
    for (index = 0u; index < 1023u; ++index)
        w_u32(0x800AD460u + index * 36u + 32u, 0x800AD460u + (index + 1u) * 36u);
    w_u32(0x800B645Cu, 0u);
    return 1u;
}

void sub_8006685C(void)
{
    uint32 handlers;
    FUNCTION_MARKER(0x8006685Cu, "LEVEL.BIN");
    handlers = r_u32(0x8009D5B0u);
    if (handlers) {
        sub_80036E44(handlers);
        w_u32(0x8009D5B0u, 0u);
    }
}

uint32 level_sub_8004787C(void)
{
    sint32 resource, animation;
    uint32 object, material, data, allocation, flags;
    FUNCTION_MARKER(0x8004787C, "LEVEL.BIN");
    resource = (sint32)level_sub_8006A910(0xCBE42983u);
    if (resource <= 0)
    {
        object = level_sub_8006B5B8(0, 0x120, 0xFFFFFFFF, 0, 0, 0, 0, 0);
        if (!object) return 0;
        flags = r_u32(object + 0x10);
        w_u32(object + 0x370, 0);
        w_u32(object + 0x10, flags | 0x200);
    }
    else
    {
        material = level_sub_8006A8FC(resource);
        object = level_sub_8006B5B8(1, 0x120, 0xCBE42983u, 0x157, 0, 5, 0, material);
        if (!object) return 0;
        flags = r_u32(object + 0x10);
        material = r_u32(object + 0x100);
        w_u32(object + 0x10, flags | 0x200);
        if (!material || !r_u32(material + 8))
            w_u32(object + 0x370, 0);
        else
        {
            sub_8006A76C(object);
            material = r_u32(r_u32(object + 0x100) + 8);
            animation = r_s16(material + 0x94);
            if (animation >= 0)
            {
                level_sub_8003F454(object, animation, 1, 0);
                level_sub_8003F8F0(object);
            }
            w_u32(object + 0x370, 0x80046DD4);
        }
    }
    data = r_u32(object + 0x388);
    allocation = sub_80016718(0xF0);
    allocation = level_sub_8008CFE8(allocation);
    w_u32(data + 0xC8, allocation);
    level_sub_8004770C(object);
    return object;
}

uint32 level_sub_800754CC(sint32 id)
{
    uint32 data, record, geometry;
    sint32 count, index;
    FUNCTION_MARKER(0x800754CCu, "LEVEL.BIN");
    data = r_u32(r_u32(0x8009D648u) + 0x388u);
    count = (sint32)r_u32(data + 16u);
    record = r_u32(data + 20u);
    for (index = 0; index < count; ++index, record += 8u) {
        geometry = r_u32(record + 4u);
        if (r_u32(geometry) == 0x8877B646u && r_s16(geometry + 52u) == id)
            return record;
    }
    sub_80089B04(4u, 56u);
    return 0u;
}
