#include "batch.h"
#include "game_level2p_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdlib.h>
#include <string.h>

uint32 sub_80057B04(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result)
{
    SVECTOR origin, tip, offset, direction, relative;
    uint32 start[3], end[3], offset_words[2], values[3];
    uint32 height, flags, resource, bone, model, first, second, x, y, z, dx, dz;
    uint32 heading, delta, angle, sign, distance, current, candidate, radius, result, axis;
    sint32 limit;
    FUNCTION_MARKER(0x80057B04, "LEVEL2P.BIN");
    height = r_u32(target + 0x2D4);
    flags = r_u32(target + 0x10);
    resource = r_u32(owner + 0x38C);
    if (flags & 0x800) height = (uint32)((sint32)height >> 1);
    if (!resource) {
        result = sub_80054718(owner, target, 3000);
        if (store_result) sub_8005A1B8(owner, property, result);
        return result;
    }
    offset_words[0] = resource_lwl_lwr(0x8003C138);
    offset_words[1] = resource_lwl_lwr(0x8003C138 + 4);
    memcpy(&offset, offset_words, sizeof(offset));
    bone = (uint32)r_s16(resource + 0xAA);
    model = r_u32(owner + 0x100);
    /* legacy repair: a missing model cannot produce a visibility origin */
    if (!model) goto rejected;
    level2p_attachment_point_native(owner, model, bone, xport_host_ref(&origin), xport_guest_ref(0), xport_guest_ref(0));
    bone = (uint32)r_s16(resource + 0xAA);
    model = r_u32(owner + 0x100);
    if (!model) goto rejected;
    level2p_attachment_point_native(owner, model, bone, xport_host_ref(&tip), xport_host_ref(&offset), xport_guest_ref(0));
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
    sign = sub_80054850(delta);
    angle = sub_80054850(delta);
    if ((sint16)sign < 0) angle = 0 - angle;
    distance = vector_magnitude_native(xport_host_ref(&direction));
    limit = (sint16)range;
    if ((sint32)distance >= limit) goto rejected;
    second = (uint32)r_s16(resource + 0xB4);
    if ((sint16)angle >= (sint32)second) goto rejected;
    if (check_actors) {
        (void)VectorNormalSS(&direction, &direction);
        for (current = r_u32(0x80099434); current; current = r_u32(current + 4)) {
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
    result = level2p_ray_query_native(xport_host_ref(start), xport_host_ref(end), xport_host_ref(&offset),
        xport_host_ref(&tip), xport_host_ref(&distance), xport_guest_ref(owner + 0x318), 0);
    if ((sint32)result < 0) {
        if (store_result) sub_8005A1B8(owner, property, 1);
        return 1;
    }
rejected:
    if (store_result) sub_8005A1B8(owner, property, 0);
    return 0;
}

uint32 sub_80057FB0(uint32 owner, uint32 command, uint32 flags)
{
    uint16 delta_first[3], delta_second[3], position[3];
    uint16 *delta;
    uint32 field, kind, identifier, target, operand, mode, value, first, second, sign, limit, check_actors;
    uint32 data, handle, index, invalid;
    FUNCTION_MARKER(0x80057FB0, "LEVEL2P.BIN");
    operand = r_u32(command + 4); field = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8); kind = sub_8005A984(2, flags, operand, owner);
    operand = r_u8(command + 1); identifier = sub_8005A984(3, flags, operand, owner);
    operand = r_u32(command + 12); target = sub_8005A984(4, flags, operand, owner);
    if (!target)
    {
        if (kind == 0xFFFFFFFF)
        {
            if ((sint8)identifier == -1) target = owner;
        }
        else if ((sint8)identifier == -1) target = sub_800551A4(owner, kind);
        else target = level2p_sub_800687CC(kind, (uint32)(sint32)(sint8)identifier);
    }
    mode = r_u8(command);
    switch (mode)
    {
    case 1:
        value = r_u32(target + 0xF4); sub_8005A1B8(owner, field, value);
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
        delta[0] = (uint32)((sint32)(second - first) >> 16);
        first = r_u32(owner + 0x210); second = r_u32(data + 0x210);
        delta[1] = (uint32)((sint32)(first - second) >> 16);
        first = r_u32(owner + 0x214); second = r_u32(data + 0x214);
        delta[2] = (uint32)((sint32)(first - second) >> 16);
        value = vector_magnitude_native(xport_host_ref(delta)); goto store_value;
    case 11:
    case 16:
        first = r_u32(0x8009943C); first = r_u32(first + 0x388); first = r_u32(first);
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
        sign = level2p_sub_8003FB68(owner, target); first = level2p_sub_8003FB68(owner, target);
        value = (uint32)(sint32)(sint16)first;
        if ((sint16)sign < 0) value = 0 - value;
        goto store_value;
    case 13: value = owner; goto store_value;
    case 14: first = r_u32(0x8009617C); value = (uint32)(sint32)r_s16(first); goto store_value;
    case 15: value = level2p_sub_80054948(owner); goto store_value;
    case 17:
        data = r_u32(owner + 0x38C); limit = 3000;
        if (data) limit = r_u16(data + 0xB0);
        sub_8005A1B8(owner, field, 0);
        first = (uint32)(sint32)r_s16(owner + 0x20E); position[0] = first;
        first = (uint32)(sint32)r_s16(owner + 0x212); position[1] = first;
        first = (uint32)(sint32)r_s16(owner + 0x216); position[2] = first;
        data = 0x8008D474; handle = 0x8008D478;
        for (index = 1; index < 24; ++index, data += 0x34, handle += 0x34)
        {
            first = r_u8(data + 0xE);
            if (first) continue;
            first = r_u8(0x8008D3B4 + index);
            if (!(first & 1)) continue;
            first = r_u16(data + 0x28);
            if (first >= 60) continue;
            first = r_u32(data);
            if (first & 3) continue;
            invalid = sub_80068A64(handle);
            if (!invalid && object_handle_equals_refs_native(handle, xport_host_ref(&owner), 1)) continue;
            first = position[0]; second = r_u16(data + 0x2C); delta_second[0] = first - second;
            first = position[1]; second = r_u16(data + 0x2E); delta_second[1] = first - second;
            first = position[2]; second = r_u16(data + 0x30); delta_second[2] = first - second;
            value = vector_magnitude_native(xport_host_ref(delta_second));
            if ((sint32)(value & 0xFFFF) < (sint32)(sint16)limit) sub_8005A1B8(owner, field, 1);
        }
        break;
    case 18:
        data = r_u32(owner + 0x38C); limit = (uint32)(sint32)r_s16(data + 0xB2); check_actors = 0;
check_visibility:
        level2p_sub_80057B04(owner, target, field, limit, check_actors, 1);
        break;
    default: break;
store_value:
        sub_8005A1B8(owner, field, value);
        break;
    }
    return command + 16;
}

void sub_80058540(uint32 owner)
{
    uint32 resource, index, pointer, table, handle, value;
    FUNCTION_MARKER(0x80058540, "LEVEL2P.BIN");
    resource = r_u32(owner + 0x38C); index = (uint32)(sint32)r_s16(resource + 0xB6);
    if ((sint32)index < 0) return;
    pointer = r_u32(0x80099430); pointer = r_u32(pointer + 0x388); table = r_u32(pointer + 8); handle = table + index * 0x34 + 0x30;
    /* local-address adapter remains fail-fast: TODO */
    
    if (object_handle_equals_refs_native(handle, xport_host_ref(&owner), 1)) {
        level2p_sub_80068A04(handle, 0); value = r_u32(owner + 0x10); w_u32(owner + 0x10, value & 0xFFFFFF7F);
    }
}

void sub_800585DC(uint32 owner)
{
    uint32 resource, value;
    FUNCTION_MARKER(0x800585DC, "LEVEL2P.BIN");
    /* original resource pointer is unchecked */
    resource = r_u32(owner + 0x38C);
    value = r_u16(resource + 0xC4); w_u16(owner + 0x2EC, value);
    value = r_u16(resource + 0xC6); w_u16(owner + 0x2E8, value);
    value = r_u16(resource + 0xCA); w_u16(owner + 0x3CC, value);
    w_u16(resource + 0xC0, 0); w_u16(resource + 0xC2, 0); w_u32(owner + 0x224, 0x10000);
    value = r_u16(resource + 0xD0); w_u32(resource + 0xD8, 0); w_u16(resource + 0xCC, value);
}

void sub_80058628(uint32 state)
{
    uint32 value;
    FUNCTION_MARKER(0x80058628, "LEVEL2P.BIN");
    value = r_u32(state + 4); w_u32(state + 4, value & 0xFFFFA3FC);
}

uint32 sub_8005863C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, state, third, fourth, mode, value, mask, pointer, parameter;
    FUNCTION_MARKER(0x8005863C, "LEVEL2P.BIN");
    /* original state pointers and command fields are unchecked */
    operand = r_u32(command + 4); state = r_u32(owner + 0x38C); third = r_u16(command + 12); fourth = r_u16(command + 14);
    mode = sub_8005A984(1, flags, operand, owner);
    switch (mode) {
    case 1:
    case 2:
    case 0x800:
    case 0x1000:
    case 0x4000:
        sub_80058628(state); sub_80058540(owner); sub_800585DC(owner);
        value = r_u32(state + 4); w_u32(state + 4, value | mode);
        operand = r_u32(command + 8); value = sub_8005A984(2, flags, operand, owner);
        if (mode == 2) {
            value = sub_80055660(value); w_u16(state + 0xB8, value);
            value = sub_8005A984(3, flags, (uint32)(sint32)(sint16)third, owner);
            parameter = (uint32)(sint32)r_s16(state + 0xB8); w_u16(state + 0xBA, value);
            value = sub_800556C8(owner, parameter);
            parameter = (uint32)(sint32)r_s16(state + 0xBA); w_u16(state + 0xBC, value);
            if (parameter == 0 || parameter == 2) w_u16(state + 0xBE, 1);
            else if (parameter == 1) w_u16(state + 0xBE, 0xFFFF);
            else if (parameter == 0xFFFFFFFF) w_u16(state + 0xBA, 2);
            break;
        }
        if (mode == 0x800) w_u32(state + 0x3C, value);
        else if (mode == 0x1000) w_u32(state + 0x40, value);
        else w_u32(state + 0x10, value);
        value = sub_8005A984(3, flags, (uint32)(sint32)(sint16)third, owner);
        if (mode == 0x4000) { w_u32(state + 0x50, value); break; }
        if (mode == 1) w_u16(state + 0xC2, value);
        else if (mode == 0x800) w_u32(state + 0x7C, value);
        else w_u32(state + 0x80, value);
        value = sub_8005A984(4, flags, (uint32)(sint32)(sint16)fourth, owner);
        if (mode == 1) {
            w_u16(state + 0xD4, value);
            if ((sint16)value <= 0) w_u16(state + 0xD4, 0x100);
            break;
        }
        w_u16(state + 0xA8, value);
        if (mode == 0x800) {
            pointer = r_u32(owner + 0x38C); parameter = r_u32(pointer + 0x3C); sub_80054EB0(owner, pointer, parameter);
        }
        operand = r_u16(command); value = sub_8005A984(5, flags, operand, owner); w_u16(state + 0xC2, value);
        break;
    case 4:
        value = r_u32(state + 4); value |= 4; w_u32(state + 4, value);
        if (value == 4) sub_800585DC(owner);
        operand = r_u32(command + 8); value = sub_8005A984(2, flags, operand, owner);
        w_u32(state + 0x18, value); w_u32(state + 0xDC, value); w_u32(state, 0xFFFFFFF6);
        value = sub_8005A984(3, flags, (uint32)(sint32)(sint16)third, owner); w_u16(state + 0xC0, value);
        value = sub_8005A984(4, flags, (uint32)(sint32)(sint16)fourth, owner); w_u32(state + 0xD8, (uint32)(sint32)(sint16)value);
        break;
    case 0x2000: mask = 0xFFFFFFFD; goto clear_bits;
    case 0xFFFFE000:
        value = r_u32(state + 4); w_u32(state + 4, value | 2); break;
    case 0x8000:
        w_u32(state + 4, 0); sub_80058540(owner); sub_800585DC(owner); break;
    case 0xFFFFFFFF: mask = 0xFFFFFFFE; goto reset_then_clear;
    case 0xFFFFFFFE: mask = 0xFFFFFFFD; goto reset_then_clear;
    case 0xFFFFC000: mask = 0xFFFFBFFF; goto reset_then_clear;
    case 0xFFFFF000: mask = 0xFFFFEFFF; goto reset_then_clear;
    case 0xFFFFFFFC: mask = 0xFFFFFFFB; goto clear_bits;
    case 0xFFFFFC00: mask = 0xFFFFFBFF; goto clear_bits;
    case 0xFFFFF800:
        sub_800585DC(owner); sub_80058540(owner); mask = 0xFFFFF7FF; goto clear_bits;
reset_then_clear:
        sub_800585DC(owner);
clear_bits:
        value = r_u32(state + 4); w_u32(state + 4, value & mask); break;
    default: break;
    }
    return command + 16;
}

static uint32 record_distance_native(uint32 object, uint32 record, sint16 *vector, uint32 record_x_first)
{
    uint32 first, second, x, y, z, temporary;
    if (record_x_first) { second = r_u16(record + 0x14); first = (uint32)(sint32)r_s16(object + 0x20E); }
    else { first = (uint32)(sint32)r_s16(object + 0x20E); second = r_u16(record + 0x14); }
    x = first - second; vector[0] = (sint16)x; x = (uint32)(sint32)(sint16)x;
    first = (uint32)(sint32)r_s16(object + 0x212); second = r_u16(record + 0x16); vector[1] = (sint16)(first - second);
    first = (uint32)(sint32)r_s16(object + 0x216); second = r_u16(record + 0x18); vector[2] = (sint16)(first - second);
    y = (uint32)(sint32)vector[1]; z = (uint32)(sint32)vector[2];
    if ((sint32)x < 0) x = 0 - x;
    if ((sint32)y < 0) y = 0 - y;
    if ((sint32)z < 0) z = 0 - z;
    if ((sint32)x < (sint32)y) { temporary = x; x = y; y = temporary; }
    if ((sint32)x < (sint32)z) { temporary = x; x = z; z = temporary; }
    return x + (uint32)((sint32)(y + z) >> 2);
}

uint32 sub_80041258(uint32 owner, uint32 range, uint32 excluded_index, uint32 mask)
{
    sint16 vector[3];
    uint32 pointer, record, count, index, selected, distance, player, first_distance, second_distance, first, second;
    FUNCTION_MARKER(0x80041258, "LEVEL2P.BIN");
    pointer = r_u32(0x80099430);
    selected = 0xFFFFFFFF;
    if ((sint32)range < 0) range = 0 - range;
    pointer = r_u32(pointer + 0x388); record = r_u32(pointer + 8); count = r_u32(pointer + 12);
    for (index = 0; (sint32)index < (sint32)count; ++index, record += 0x34) {
        if (index == excluded_index) continue;
        first = sub_80068A64(record + 0x30);
        if (!first && excluded_index != 0xFFFFFFFF) continue;
        distance = record_distance_native(owner, record, vector, 0);
        if ((sint32)distance > (sint32)range) continue;
        first = r_u32(record + 0xC);
        if (!(first & mask) && mask != 0xFFFFFFFF) continue;
        player = r_u32(0x8009943C);
        first_distance = record_distance_native(player, record, vector, 1);
        second_distance = record_distance_native(player, record, vector, 0);
        if ((sint32)first_distance < (sint32)second_distance) second_distance = first_distance;
        if ((sint32)distance >= (sint32)second_distance && mask != 8) continue;
        if ((sint32)second_distance >= 10000) continue;
        first = resource_lwl_lwr(record + 0x24);
        second = resource_lwl_lwr(record + 0x28);
        vector[1] = 0;
        xport_gte_write_control(0, (uint16)vector[0]);
        /* approved legacy repair: private R21 is zero, own dot consumes only MAC1 */
        xport_gte_write_control(1, (uint16)vector[2]);
        xport_gte_write_data(9, first & 0xFFFF);
        xport_gte_write_data(10, 0);
        xport_gte_write_data(11, second & 0xFFFF);
        xport_gte_execute(0x41E012);
        first = xport_gte_read_data(25);
        if (((sint32)first >> 12) > 100 || mask == 8) { selected = index; range = distance; }
    }
    return selected;
}

uint32 sub_80058BF4(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, kind, target;
    FUNCTION_MARKER(0x80058BF4, "LEVEL2P.BIN");
    operand = r_u32(command + 4); field = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8); kind = sub_8005A984(2, flags, operand, owner);
    target = sub_800551A4(owner, kind); sub_8005A1B8(owner, field, target);
    return command + 12;
}

uint32 level2p_sub_80058C78(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, range, excluded_index, mask, result, field;
    FUNCTION_MARKER(0x80058C78, "LEVEL2P.BIN");
    operand = r_u32(command + 8); range = sub_8005A984(2, flags, operand, owner);
    operand = r_u32(command + 12); excluded_index = sub_8005A984(3, flags, operand, owner);
    operand = r_u32(command + 16); mask = sub_8005A984(4, flags, operand, owner);
    operand = r_u32(command + 20); (void)sub_8005A984(5, flags, operand, owner);
    result = sub_80041258(owner, range, excluded_index, mask);
    operand = r_u32(command + 4); field = sub_8005A984(1, flags, operand, owner); sub_8005A1B8(owner, field, result);
    return command + 24;
}

static uint32 saved_position_delta_native(uint32 object, const uint32 position[2], sint16 vector[3], uint32 position_x_first)
{
    uint32 first, second, dy;
    if (position_x_first) { second = (uint16)position[0]; first = (uint32)r_s16(object + 0x20E); }
    else { first = (uint32)r_s16(object + 0x20E); second = (uint16)position[0]; }
    vector[0] = (sint16)(first - second);
    first = (uint32)r_s16(object + 0x212); second = position[0] >> 16;
    dy = first - second; vector[1] = (sint16)dy;
    first = (uint32)r_s16(object + 0x216); second = (uint16)position[1]; vector[2] = (sint16)(first - second);
    return dy;
}

uint32 sub_80058D68(uint32 owner, uint32 command, uint32 flags)
{
    sint16 vector[3];
    uint32 position[2];
    uint32 pointer, state, records, operand, index, field, count, mode, record, value, first, dy;
    uint32 x, y, z, player, heading, delta, sign, angle;
    sint32 owner_distance, first_distance, minimum, limit, direction_x, direction_z;
    FUNCTION_MARKER(0x80058D68, "LEVEL2P.BIN");
    pointer = r_u32(0x80099430); state = r_u32(pointer + 0x388);
    operand = r_u32(command + 4); records = r_u32(state + 8);
    index = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8); field = sub_8005A984(2, flags, operand, owner);
    count = r_u32(state + 12);
    if (index >= count) { value = 0xFFFFFFFF; goto store_value; }
    mode = r_u8(command);
    if (mode < 1 || mode > 7) return command + 12;
    record = records + index * 0x34;
    if (mode <= 5) { value = r_u32(record + (mode - 1) * 4); goto store_value; }
    if (mode == 6) {
        first = r_u32(record + 0x30); value = 0;
        if (first) value = r_u32(0x80099460 + (first & 0xFFFF) * 4);
        goto store_value;
    }
    first = r_u32(record + 4);
    if (first) {
        first = r_u32(record + 0x2C);
        if ((sint32)first >= 0) {
            pointer = r_u32(0x80099430); pointer = r_u32(pointer + 0x388); pointer = r_u32(pointer + 0x14);
            first = r_u32(pointer + first * 8);
            if (first & 2) { value = 0x7FFF; goto store_value; }
        }
    }
    pointer = r_u32(owner + 0x38C);
    first = (uint32)r_s16(pointer + 0xB6);
    pointer = (sint32)first == (sint16)index ? pointer + 0xA0 : record + 0x14;
    position[0] = resource_lwl_lwr(pointer); position[1] = resource_lwl_lwr(pointer + 4);
    dy = saved_position_delta_native(owner, position, vector, 0);
    first = r_u32(record + 4);
    if ((sint32)first >= 500) {
        dy = (uint32)(sint32)(sint16)dy;
        if ((sint32)dy < 0) dy = 0 - dy;
        if (dy >= 201) { value = 0x7FFE; goto store_value; }
        first = (uint16)vector[0] | ((uint32)(uint16)vector[1] << 16);
        xport_gte_write_control(0, first);
        /* approved legacy repair: define the private row coefficient R21 */
        xport_gte_write_control(1, (uint16)vector[2]);
        x = r_u16(record + 0x24); y = r_u16(record + 0x26); z = r_u16(record + 0x28);
        xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
        xport_gte_execute(0x41E012);
        first = xport_gte_read_data(25);
        if (((sint32)first >> 12) >= 101) { value = 0x7FFE; goto store_value; }
    }
    owner_distance = vector_magnitude_native(xport_host_ref(vector));
    player = r_u32(0x8009943C); saved_position_delta_native(player, position, vector, 1);
    first_distance = vector_magnitude_native(xport_host_ref(vector));
    if (first_distance < 600) { value = 0x7FFE; goto store_value; }
    player = r_u32(0x80099440); saved_position_delta_native(player, position, vector, 1);
    minimum = vector_magnitude_native(xport_host_ref(vector));
    if (first_distance < minimum) minimum = first_distance;
    direction_x = r_s16(record + 0x24); direction_z = r_s16(record + 0x28);
    heading = ratan2(direction_x, direction_z);
    first = ratan2(vector[0], vector[2]);
    delta = (uint32)(sint32)(sint16)(first - heading);
    sign = sub_80054850(delta); angle = sub_80054850(delta);
    if ((sint16)sign < 0) angle = 0 - angle;
    first = r_u32(record + 12); limit = first == 16 ? 7000 : 3500;
    value = 0x7FFD;
    if (minimum < limit && owner_distance < minimum && (sint16)angle < 1024) value = (uint32)(sint32)(sint16)angle;
store_value:
    sub_8005A1B8(owner, field, value);
    return command + 12;
}

uint32 sub_80059288(uint32 owner, uint32 command, uint32 flags)
{
    uint32 pointer, state, records, operand, index, value, count, mode;
    FUNCTION_MARKER(0x80059288, "LEVEL2P.BIN");
    pointer = r_u32(0x80099430);
    state = r_u32(pointer + 0x388);
    operand = r_u32(command + 4);
    records = r_u32(state + 8);
    index = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8);
    value = sub_8005A984(2, flags, operand, owner);
    count = r_u32(state + 12);
    if (index < count) {
        mode = r_u8(command);
        if (mode == 1) w_u32(records + index * 0x34, value);
        else if (mode == 6) level2p_sub_80068A04(records + index * 0x34 + 0x30, value);
    }
    return command + 12;
}

uint32 sub_80059384(uint32 owner, uint32 command, uint32 flags)
{
    uint32 pointer, state, records, operand, index, field, mode, value, resource, next_resource;
    sint32 half, x, z;
    FUNCTION_MARKER(0x80059384, "LEVEL2P.BIN");
    pointer = r_u32(0x80099430);
    state = r_u32(pointer + 0x388);
    operand = r_u32(command + 4);
    records = r_u32(state + 8);
    index = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8);
    field = sub_8005A984(2, flags, operand, owner);
    operand = r_u32(command + 12);
    mode = sub_8005A984(3, flags, operand, owner);
    value = r_u32(state + 12);
    if (index >= value) return command + 16;
    value = r_u32(records + index * 0x34 + 4);
    if (value) {
        resource = r_u32(owner + 0x38C);
        value = r_u16(resource + 0xC6);
        next_resource = r_u32(owner + 0x38C);
        half = (sint16)value;
        w_u16(owner + 0x2E8, half >> 1);
        value = r_u16(next_resource + 0xCA);
        half = (sint16)value;
        w_u16(owner + 0x3CC, half >> 1);
    }
    if (!mode || (mode & 1)) {
        resource = r_u32(owner + 0x38C);
        value = r_s16(resource + 0xA0);
        next_resource = r_u32(owner + 0x38C);
        w_u32(owner + 0x20C, value << 16);
        value = r_s16(next_resource + 0xA4);
        w_u32(owner + 0x214, value << 16);
    }
    if (!mode || (mode & 2)) {
        value = r_s16(records + index * 0x34 + 0x1E);
        value <<= 16;
        w_u32(owner + 0x22C, value);
        sub_8005A1B8(owner, field, value);
    } else if (mode & 4) {
        pointer = records + index * 0x34;
        x = r_s16(pointer + 0x24);
        z = r_s16(pointer + 0x28);
        value = ratan2(x, z);
        value <<= 16;
        w_u32(owner + 0x22C, value);
        sub_8005A1B8(owner, field, value);
    }
    value = r_u32(owner + 0x10);
    w_u32(owner + 0x10, value | 0x80);
    return command + 16;
}

uint32 sub_8005955C(uint32 owner, uint32 command, uint32 flags)
{
    SVECTOR point = {0};
    uint32 angle, operand, kind, identifier, field, angle_field, target, value;
    sint32 signed_identifier;
    FUNCTION_MARKER(0x8005955C, "LEVEL2P.BIN");
    operand = r_u32(command + 4);
    kind = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8);
    identifier = sub_8005A984(2, flags, operand, owner);
    operand = r_u32(command + 16);
    field = sub_8005A984(4, flags, operand, owner);
    operand = r_u32(command + 20);
    angle_field = sub_8005A984(5, flags, operand, owner);
    if (kind == 0xFFFFFFFF) {
        operand = r_u32(command + 12);
        target = sub_8005A984(3, flags, operand, owner);
    } else {
        signed_identifier = (sint8)identifier;
        target = level2p_sub_800687CC(kind, signed_identifier == -1 ? 0 : signed_identifier);
    }
    if (!target) {
        sub_8005A1B8(owner, field, 0);
        value = 0;
    } else {
        point.vx = r_s16(target + 0x20E);
        point.vy = r_s16(target + 0x212);
        point.vz = r_s16(target + 0x216);
        value = relative_bearing_refs_native(owner, xport_host_ref(&point), xport_host_ref(&angle));
        sub_8005A1B8(owner, field, value);
        value = angle;
    }
    sub_8005A1B8(owner, angle_field, value);
    return command + 24;
}

uint32 sub_8005970C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 context, depth, operand, index, model, saved, frame, table, value;
    FUNCTION_MARKER(0x8005970C, "LEVEL2P.BIN");
    context = r_u32(0x8009618C);
    depth = r_u16(context + 0x1E) + 1;
    w_u16(context + 0x1E, depth);
    if ((sint16)depth < 6) {
        operand = r_u16(command);
        index = sub_8005A984(1, flags, operand, owner);
        context = r_u32(0x8009618C);
        model = r_u32(owner + 0x100);
        saved = r_u32(0x80096184);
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
    level2p_sub_800885B8(5, 0x140);
    context = r_u32(0x8009618C);
    w_u16(context + 0x1E, 5);
    return command + 4;
}

uint32 sub_8005985C(uint32 owner, uint32 command, uint32 flags)
{
    uint8 state[0xB8];
    SVECTOR point = {0};
    XportMemoryRef selected_point;
    uint32 angle, pointer, records, operand, index, field, angle_field, value, first;
    FUNCTION_MARKER(0x8005985C, "LEVEL2P.BIN");
    pointer = r_u32(0x80099430);
    pointer = r_u32(pointer + 0x388);
    operand = r_u32(command + 4);
    records = r_u32(pointer + 8);
    index = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8);
    field = sub_8005A984(2, flags, operand, owner);
    operand = r_u32(command + 12);
    angle_field = sub_8005A984(3, flags, operand, owner);
    value = record_bearing_state_refs_native(1, owner, xport_host_ref(state), index);
    if (value) {
        memcpy(&point.vx, state + 0xAC, sizeof(point.vx));
        first = r_u16(records + index * 0x34 + 0x16);
        memcpy(&point.vz, state + 0xAE, sizeof(point.vz));
        point.vy = first;
        selected_point = xport_host_ref(&point);
    } else {
        /* only the produced x and z halfwords are consumed */
        selected_point = xport_host_ref(state + 0xA0);
    }
    value = relative_bearing_refs_native(owner, selected_point, xport_host_ref(&angle));
    sub_8005A1B8(owner, field, value);
    value = angle;
    sub_8005A1B8(owner, angle_field, value);
    return command + 16;
}

uint32 sub_800599C4(uint32 owner, uint32 command, uint32 flags)
{
    sint32 current, operand, animation;
    uint32 value;
    FUNCTION_MARKER(0x800599C4, "LEVEL2P.BIN");
    current = r_s16(owner + 0x192);
    operand = r_s16(command);
    if (current != operand) {
        value = sub_8005A984(1, flags, operand, owner);
        animation = (sint16)value;
        level2p_sub_8003F764(owner, animation, 0, 1);
    }
    return command + 4;
}

uint32 sub_80059A44(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, value;
    FUNCTION_MARKER(0x80059A44, "LEVEL2P.BIN");
    operand = r_u16(command);
    field = sub_8005A984(1, flags, operand, owner);
    value = r_s16(owner + 0x192);
    sub_8005A1B8(owner, field, value);
    return command + 4;
}

uint32 sub_80059A98(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, raw_mode, mode, step, value;
    FUNCTION_MARKER(0x80059A98, "LEVEL2P.BIN");
    operand = r_u8(command);
    field = sub_8005A984(1, flags, operand, owner);
    operand = r_u8(command + 1);
    raw_mode = sub_8005A984(2, flags, operand, owner);
    mode = (sint16)raw_mode;
    operand = r_u32(command + 4);
    step = sub_8005A984(3, flags, operand, owner);
    value = sub_80055430(owner, mode, step);
    sub_8005A1B8(owner, field, value);
    return command + 8;
}

uint32 sub_80059B44(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, target, value, current;
    FUNCTION_MARKER(0x80059B44, "LEVEL2P.BIN");
    operand = r_u32(command + 4);
    target = sub_8005A984(1, flags, operand, owner);
    if (target) {
        operand = r_u32(command + 8);
        value = sub_8005A984(2, flags, operand, owner);
        current = r_u32(target + 0x3C);
        w_u32(target + 0x3C, current | value);
    }
    return command + 12;
}

uint32 sub_80059BC8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, target, value, current;
    FUNCTION_MARKER(0x80059BC8, "LEVEL2P.BIN");
    operand = r_u32(command + 4);
    target = sub_8005A984(1, flags, operand, owner);
    if (target) {
        operand = r_u32(command + 8);
        value = sub_8005A984(2, flags, operand, owner);
        current = r_u32(target + 0x38);
        w_u32(target + 0x38, current | value);
    }
    return command + 12;
}

uint32 sub_80059C4C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 model, operand, value;
    FUNCTION_MARKER(0x80059C4C, "LEVEL2P.BIN");
    model = r_u32(owner + 0x100);
    if (model) {
        operand = r_u8(command);
        value = sub_8005A984(1, flags, operand, owner);
        model = r_u32(owner + 0x100);
        w_u32(model + 0x6C, value);
    }
    return command + 4;
}

uint32 sub_80059CA8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, message;
    FUNCTION_MARKER(0x80059CA8, "LEVEL2P.BIN");
    operand = r_u16(command);
    message = sub_8005A984(1, flags, operand, owner);
    sub_80061410(message, owner, 0, 0);
    return command + 4;
}

uint32 sub_80059D00(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, x, z, angle, operand, field;
    FUNCTION_MARKER(0x80059D00, "LEVEL2P.BIN");
    mode = r_u8(command + 1);
    if (mode < 2) {
        x = r_s16(owner + 0x3A4);
        z = r_s16(owner + 0x3A8);
        w_u32(owner + 0x20C, x << 16);
        w_u32(owner + 0x214, z << 16);
    }
    if (!mode || mode == 2) {
        angle = r_s16(owner + 0x3AE);
        w_u32(owner + 0x22C, angle << 16);
        operand = r_u8(command);
        field = sub_8005A984(1, flags, operand, owner);
        angle = r_u32(owner + 0x22C);
        sub_8005A1B8(owner, field, angle);
    }
    return command + 4;
}

uint32 sub_80059D98(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, model, field, destination, index, table, value;
    FUNCTION_MARKER(0x80059D98, "LEVEL2P.BIN");
    operand = r_u32(command + 4);
    model = r_u32(owner + 0x100);
    field = sub_8005A984(1, flags, operand, owner);
    destination = sub_8005A974(field, owner);
    operand = r_u32(command + 8);
    index = sub_8005A984(2, flags, operand, owner);
    table = r_u32(model + 0x78);
    value = r_u32(table + (index << 2));
    w_u32(destination, value != 0);
    return command + 12;
}

uint32 sub_80059E30(uint32 owner, uint32 command, uint32 flags)
{
    SVECTOR direction, offset;
    uint32 operand, distance, target, packed, lateral, field, mode, value, product;
    uint32 first, second, third, x, y, z;
    sint32 target_component, owner_component;
    FUNCTION_MARKER(0x80059E30, "LEVEL2P.BIN");
    operand = r_u16(command);
    distance = sub_8005A984(2, flags, operand, owner);
    operand = r_u32(command + 4);
    target = sub_8005A984(1, flags, operand, owner);
    packed = r_u32(command + 8);
    lateral = sub_8005A984(3, flags, packed & 0xFFFF, owner);
    field = sub_8005A984(4, flags, (packed >> 16) & 0xFFF, owner);
    mode = sub_8005A984(5, flags, packed >> 28, owner);
    offset.vx = 0; offset.vy = 0; offset.vz = 0; offset.pad = 0;
    if (!mode) {
        target_component = r_s16(target + 0x20E);
        owner_component = r_s16(owner + 0x20E);
        direction.vy = 0;
        direction.vx = target_component - owner_component;
        target_component = r_s16(target + 0x216);
        owner_component = r_s16(owner + 0x216);
        direction.vz = target_component - owner_component;
        attachment_normalize_native(&direction);
        value = ratan2(direction.vx, direction.vz);
        value <<= 16;
        sub_8005A1B8(owner, field, value);
        w_u32(owner + 0x22C, value);
    } else if (mode & 1) {
        value = r_u16(target + 0x344);
        direction.vy = 0;
        direction.vx = value;
        value = r_u16(target + 0x350);
        direction.vz = value;
        value = r_u32(target + 0x22C);
        sub_8005A1B8(owner, field, value);
        value = r_u32(target + 0x22C);
        w_u32(owner + 0x22C, value);
    } else {
        return command + 12;
    }
    if ((uint16)lateral) {
        offset.vx = lateral;
        first = r_u32(target + 0x340);
        second = r_u32(target + 0x344);
        xport_gte_write_control(0, first);
        xport_gte_write_control(1, second);
        first = r_u32(target + 0x348);
        second = r_u32(target + 0x34C);
        third = r_u32(target + 0x350);
        xport_gte_write_control(2, first);
        xport_gte_write_control(3, second);
        xport_gte_write_control(4, third);
        first = r_u32(target + 0x354);
        second = r_u32(target + 0x358);
        xport_gte_write_control(5, first);
        third = r_u32(target + 0x35C);
        xport_gte_write_control(6, second);
        xport_gte_write_control(7, third);
        xport_gte_write_data(0, (uint16)offset.vx);
        xport_gte_write_data(1, 0);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        offset.vx = x; offset.vy = y; offset.vz = z;
        xport_gte_read_control(31);
        value = direction.vx;
        product = (0 - value) * distance;
        value = offset.vx;
        w_u32(owner + 0x20C, ((product >> 12) + value) << 16);
        value = direction.vz;
        product = (0 - value) * distance;
        value = offset.vz;
        w_u32(owner + 0x214, ((product >> 12) + value) << 16);
    } else {
        value = direction.vx;
        product = (0 - value) * distance;
        value = r_u32(target + 0x20C);
        w_u32(owner + 0x20C, value + ((product >> 12) << 16));
        value = direction.vz;
        product = (0 - value) * distance;
        value = r_u32(target + 0x214);
        w_u32(owner + 0x214, value + ((product >> 12) << 16));
    }
    return command + 12;
}

uint32 sub_8005A130(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, target, event;
    FUNCTION_MARKER(0x8005A130, "LEVEL2P.BIN");
    operand = r_u32(command + 4);
    target = sub_8005A984(2, flags, operand, owner);
    operand = r_u16(command);
    event = sub_8005A984(1, flags, operand, owner);
    level2p_sub_800615E4(target, 0, event);
    return command + 8;
}

void sub_8005ABD0(void)
{
    uint32 address = 0x80096834, remaining = 50;
    FUNCTION_MARKER(0x8005ABD0, "LEVEL2P.BIN");
    do { w_u32(address, 0); --remaining; address -= 0x20; } while (remaining);
    w_u32(0x80096198, 0);
}

uint32 sub_8005AD58(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 kind, uint32 size, uint32 identifier, uint32 mask, uint32 tag, uint32 duration, uint32 red_step, uint32 green_step, uint32 blue_step, uint32 output)
{
    uint32 index, magnitude, record;
    sint32 blue_duration, green_duration, red_duration;
    FUNCTION_MARKER(0x8005AD58, "LEVEL2P.BIN");
    red &= 255;
    green &= 255;
    blue &= 255;
    kind &= 255;
    identifier &= 255;
    red_step &= 255;
    green_step &= 255;
    blue_step &= 255;
    index = sub_8005ABFC(text, x, y, red, green, blue, kind, size, identifier, mask, output) & 255;
    /* original byte truncation makes the word sentinel check unreachable */
    if ((sint32)duration < 0)
    {
        magnitude = 0 - duration;
        if (!blue_step)
        {
            draft_fail_fast("original division BREAK 0x1c00", 0x8005AE0C);
            return index;
        }
        blue_duration = (sint32)(magnitude - blue) / (sint32)blue_step;
        if (!green_step)
        {
            draft_fail_fast("original division BREAK 0x1c00", 0x8005AE40);
            return index;
        }
        green_duration = (sint32)(magnitude - green) / (sint32)green_step;
        if (!red_step)
        {
            draft_fail_fast("original division BREAK 0x1c00", 0x8005AE74);
            return index;
        }
        red_duration = (sint32)(magnitude - red) / (sint32)red_step;
        if (green_duration < blue_duration) blue_duration = green_duration;
        if (red_duration < blue_duration) blue_duration = red_duration;
        duration = blue_duration;
    }
    record = 0x80096214 + (index << 5);
    w_u32(record + 0x14, duration);
    w_u8(record + 0x1C, red_step);
    w_u8(record + 0x1D, green_step);
    w_u8(record + 0x1E, blue_step);
    w_u32(record + 0x10, tag);
    return index;
}

void sub_8005B00C(void)
{
    uint32 index = 0, record, timer, hold, first, second;
    sint32 red, green, blue;
    FUNCTION_MARKER(0x8005B00C, "LEVEL2P.BIN");
    if (r_s32(0x80096198) > 0)
    {
        do
        {
            record = 0x80096214 + (index << 5);
            timer = r_u32(record + 12);
            if (timer == 0xFFFFFFFF) index++;
            else
            {
                timer--;
                w_u32(record + 12, timer);
                if ((sint32)timer > 0) index++;
                else sub_8005AF10(index);
            }
        } while ((sint32)index < r_s32(0x80096198));
    }
    index = 0;
    record = 0x80096214;
    while ((sint32)index < r_s32(0x80096198))
    {
        timer = r_u32(record + 16);
        if ((sint32)timer < 0) goto next_record;
        if ((sint32)timer > 0)
        {
            hold = r_u32(record + 20);
            w_u32(record + 16, timer - 1);
            if ((sint32)hold <= 0) goto next_record;
            if (hold != 0x7FFF) w_u32(record + 20, hold - 1);
            first = r_u8(record + 8);
            second = r_u8(record + 28);
            red = first + second;
            if (red > 255) red = 255;
            first = r_u8(record + 9);
            second = r_u8(record + 29);
            w_u8(record + 8, red);
            green = first + second;
            if (green > 255) green = 255;
            first = r_u8(record + 10);
            second = r_u8(record + 30);
            blue = first + second;
            w_u8(record + 9, green);
            if (blue > 255) blue = 255;
        }
        else
        {
            first = r_u8(record + 8);
            second = r_u8(record + 28);
            red = (sint32)first - (sint32)second;
            if (red <= 0) red = 0;
            first = r_u8(record + 9);
            second = r_u8(record + 29);
            w_u8(record + 8, red);
            green = (sint32)first - (sint32)second;
            if (green <= 0) green = 0;
            first = r_u8(record + 10);
            second = r_u8(record + 30);
            blue = (sint32)first - (sint32)second;
            w_u8(record + 9, green);
            if (blue <= 0) blue = 0;
        }
        w_u8(record + 10, blue);
next_record:
        record += 32;
        index++;
    }
}

void level2p_sub_8005BE40(uint32 buffer_index)
{
    uint32 group, index, packet, first, second;
    FUNCTION_MARKER(0x8005BE40, "LEVEL2P.BIN");
    /* retain the original wrapping buffer offset */
    for (group = 0; group < 2; ++group) {
        packet = 0x800AB9F8 + (buffer_index << 7) + group * 0x40;
        for (index = 0; index < 2; ++index, packet += 16) {
            sub_8001DB40(packet);
            w_u8(packet + 4, 0x40); w_u8(packet + 5, 0x40); w_u8(packet + 6, 0xDC);
            w_u16(packet + 8, 60); w_u16(packet + 10, 44); w_u16(packet + 12, 60); w_u16(packet + 14, 44);
            if (!index) {
                first = r_u16(packet + 8); second = r_u16(packet + 12); w_u16(packet + 8, first - 1); w_u16(packet + 12, second + 1);
            } else { w_u16(packet + 10, 43); w_u16(packet + 14, 45); }
        }
        for (; index < 4; ++index, packet += 16) {
            sub_8001DB40(packet); w_u8(packet + 4, 255); w_u8(packet + 5, 32); w_u8(packet + 6, 32);
        }
    }
}

void level2p_sub_8005BF8C(uint32 buffer_index)
{
    uint32 packet_first, packet_second, angle, toggle = 0;
    sint32 sine, cosine, next_sine, next_cosine, value;
    FUNCTION_MARKER(0x8005BF8C, "LEVEL2P.BIN");
    /* retain the original wrapping buffer offset */
    packet_first = 0x800AADF8 + buffer_index * 0x600; packet_second = packet_first + 0x300;
    for (angle = 0; angle < 0x1000; angle += 0x80, packet_first += 24, packet_second += 24) {
        cosine = rcos(angle); sine = rsin(angle);
        next_cosine = rcos(angle + 0x80); next_sine = rsin(angle + 0x80);
        if (!toggle) { w_u8(packet_first + 3, 11); w_u8(packet_second + 3, 11); }
        else { w_u32(packet_first, 0); w_u32(packet_second, 0); }
        toggle ^= 1; w_u8(packet_first + 7, 0x28); w_u8(packet_second + 7, 0x28);
        value = ((sine * 16 + 0x800) >> 12) * 2 + 60; w_u16(packet_second + 8, value); w_u16(packet_first + 8, value);
        value = 44 - ((cosine * 16 + 0x800) >> 12); w_u16(packet_second + 10, value); w_u16(packet_first + 10, value);
        value = ((sine * 12 + 0x800) >> 12) * 2 + 60; w_u16(packet_second + 12, value); w_u16(packet_first + 12, value);
        value = 44 - ((cosine * 12 + 0x800) >> 12); w_u16(packet_second + 14, value); w_u16(packet_first + 14, value);
        value = ((next_sine * 16 + 0x800) >> 12) * 2 + 60; w_u16(packet_second + 16, value); w_u16(packet_first + 16, value);
        value = 44 - ((next_cosine * 16 + 0x800) >> 12); w_u16(packet_second + 18, value); w_u16(packet_first + 18, value);
        value = ((next_sine * 12 + 0x800) >> 12) * 2 + 60; w_u16(packet_second + 20, value); w_u16(packet_first + 20, value);
        value = 44 - ((next_cosine * 12 + 0x800) >> 12); w_u16(packet_second + 22, value); w_u16(packet_first + 22, value);
    }
    level2p_sub_8005BE40(buffer_index);
}

void level2p_sub_8005C7F0(void)
{
    uint32 player;
    FUNCTION_MARKER(0x8005C7F0, "LEVEL2P.BIN");
    player = r_u32(0x8009943C); level2p_sub_80046C6C(player);
    player = r_u32(0x80099440); level2p_sub_80046C6C(player);
}

uint32 sub_8005C838(uint32 kind, uint32 parameter)
{
    uint32 value = 0;
    FUNCTION_MARKER(0x8005C838, "LEVEL2P.BIN");
    if (parameter) value = r_u32(parameter + 4);
    if (kind == 1) return level2p_sub_8007863C();
    if (kind == 0x4C) return sub_8005C968(parameter, value);
    return 0;
}

void sub_8005C8A0(uint32 owner)
{
    uint32 player, state, player_state, distance, limit, height, index;
    FUNCTION_MARKER(0x8005C8A0, "LEVEL2P.BIN");
    /* original player and state pointers are used without null checks */
    for (index = 0; index < 2; ++index) {
        player = r_u32(0x8009943C + index * 4); state = r_u32(owner + 0x388); player_state = r_u32(player + 0x388);
        distance = sub_800517E8(owner, player); limit = r_u32(state);
        if ((sint32)distance <= (sint32)limit) {
            height = r_u32(player + 0x210); limit = r_u32(state + 4);
            if ((sint32)limit <= (sint32)height) w_u32(player_state + 0x70, limit);
        }
    }
}

uint32 sub_8005C968(uint32 instance, uint32 parameter)
{
    uint32 previous, owner, flags, state, value, height;
    FUNCTION_MARKER(0x8005C968, "LEVEL2P.BIN");
    previous = r_u32(0x80096878);
    if (previous == instance) w_u32(0x80096878, 0);
    else level2p_sub_8005CAB8();
    owner = level2p_sub_80066934(0, 8, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner) { if (parameter) sub_80036E44(parameter); return 0; }
    w_u32(owner + 8, 0x4C); w_u32(owner + 0x10, 0x203);
    w_u32(owner + 0x36C, 0x8005C8A0); w_u32(owner + 0x384, 0x800653D8);
    flags = r_u32(owner + 12); state = r_u32(owner + 0x388);
    w_u32(owner + 0x14, 0); w_u32(owner + 0x370, 0); w_u32(owner + 0x374, 0); w_u32(owner + 0x378, 0); w_u32(owner + 12, flags | 0x20000);
    level2p_sub_8006EE70(owner, instance);
    /* original successful path dereferences parameter without a guard */
    value = (uint32)(sint32)r_s16(parameter + 0x2A); w_u32(state, value);
    value = (uint32)(sint32)r_s16(parameter + 0x2C); height = r_u32(owner + 0x210); w_u32(state + 4, height - (value << 16));
    sub_8006591C(owner); level2p_sub_8004DFBC(owner);
    return owner;
}

void level2p_sub_8005CAB8(void)
{
    uint32 instance, flags, current, value;
    FUNCTION_MARKER(0x8005CAB8, "LEVEL2P.BIN");
    instance = r_u32(0x80096878);
    if (!instance) return;
    flags = r_u32(instance); w_u32(0x80096878, 0);
    if (!(flags & 1)) return;
    current = r_u32(0x80099434);
    /* the original object list assumes no cycles */
    while (current) {
        value = r_u32(current + 0x1C);
        if (value == instance) { level2p_sub_80066C64(current); return; }
        current = r_u32(current + 4);
    }
}

void level2p_sub_800782D4(uint32 owner)
{
    FUNCTION_MARKER(0x800782D4, "LEVEL2P.BIN");
    w_u32(owner + 0x36C, 0x800767D8); w_u32(owner + 0x370, 0x80077D70); w_u32(owner + 0x374, 0x80078D50);
    w_u32(owner + 0x378, 0x8007774C); w_u32(owner + 0x37C, 0x80078958); w_u32(owner + 0x384, 0x80077F84);
}

uint32 level2p_sub_8007863C(void)
{
    uint32 index, resource_id, owner;
    FUNCTION_MARKER(0x8007863C, "LEVEL2P.BIN");
    index = r_u8(0x8009AB8C);
    resource_id = r_u32(0x8008F920 + index * 68);
    owner = level2p_sub_80066934(3, 0x994, resource_id, 0x147, 0, 20, 0, 0);
    if (!owner) return 0;
    w_u32(owner + 8, 1);
    w_u32(owner + 12, 1);
    w_u32(owner + 0x14, 0x88204651);
    w_u8(owner + 0x35, 0);
    w_u32(owner + 0x204, 0x240000);
    level2p_sub_800782D4(owner);
    if (level2p_sub_800784E4(owner)) return owner;
    sub_80036E44(owner);
    return 0;
}

uint32 level2p_sub_80078320(uint32 owner, uint32 state, uint32 reset)
{
    uint32 index, value, first, second;
    FUNCTION_MARKER(0x80078320, "LEVEL2P.BIN");
    /* original state and byte-selected table index are unchecked */
    if (reset) level2p_sub_800665BC(state + 0x288, 0, 2);
    index = r_u8(state + 0x55); value = r_u32(0x8009A668 + index * 16);
    level2p_sub_8006654C(state + 0x288, value, 0x57, 0); level2p_sub_80068A04(state + 0x2DC, owner);
    w_u32(state + 0x2E0, state + 0xA4);
    value = r_u32(owner + 0x270); w_u32(state + 0x218, value);
    value = r_u32(owner + 0x274); w_u32(state + 0x21C, value);
    value = r_u32(owner + 0x278); w_u32(state + 0x220, value);
    index = r_u8(state + 0x55); w_u32(state + 0x1F4, 1); value = r_u32(0x8009A66C + index * 16); w_u32(state + 0x1FC, value);
    index = r_u8(state + 0x55);
    first = resource_lwl_lwr(0x8009A670 + index * 16);
    second = resource_lwl_lwr(0x8009A674 + index * 16);
    resource_swl_swr(state + 0x208, first);
    resource_swl_swr(state + 0x20C, second);
    return 1;
}

void level2p_sub_80078428(uint32 owner, uint32 state)
{
    uint32 value;
    FUNCTION_MARKER(0x80078428, "LEVEL2P.BIN");
    level2p_sub_80068A04(state + 0x5D8, owner); w_u32(state + 0x5DC, state + 0xA4);
    value = r_u32(owner + 0x270); w_u32(state + 0x514, value);
    value = r_u32(owner + 0x274); w_u32(state + 0x518, value);
    value = r_u32(owner + 0x278); w_u32(state + 0x4F8, 13);
    w_u16(state + 0x504, 0); w_u16(state + 0x506, 0); w_u16(state + 0x508, 0); w_u32(state + 0x51C, value);
}

void level2p_sub_800784A8(uint32 owner, uint32 state)
{
    FUNCTION_MARKER(0x800784A8, "LEVEL2P.BIN");

    w_u32(state + 0x634, 13); w_u16(state + 0x638, 0xFF38); w_u16(state + 0x63C, 55);
    w_u16(state + 0x640, 30); w_u16(state + 0x642, 200); w_u16(state + 0x63A, 0); w_u16(state + 0x644, 25);
}

uint32 level2p_sub_800784E4(uint32 owner)
{
    uint32 parity, state, id, resource, value, index, table, pointer, first, second, source, bytes;
    FUNCTION_MARKER(0x800784E4, "LEVEL2P.BIN");
    parity = r_u32(0x8009AB88); state = r_u32(owner + 0x388); id = (parity & 1) ? 0x96FE167F : 0xB94537A4;
    resource = level2p_sub_80065BF8(id); parity = r_u32(0x8009AB88); w_u32(0x8009AB88, parity + 1);
    resource = level2p_sub_80065BB8(resource); value = level2p_sub_80065C9C(state + 0xA4, resource, 0x85, 0);
    if (!value) return 0;
    /* original state and sequence spans are unchecked */
    w_u16(state + 0x100, 0); w_u16(state + 0x102, 0); w_u16(state + 0x104, 3);
    index = r_s16(state + 0x100); table = r_u32(state + 0x11C); pointer = r_u32(table + index * 4);
    value = r_u8(pointer); w_u16(state + 0x660, value - 1);
    first = resource_lwl_lwr(state + 0x13C);
    second = resource_lwl_lwr(state + 0x140);
    resource_swl_swr(state + 0x144, first);
    resource_swl_swr(state + 0x148, second);
    source = r_u32(state + 0x12C);
    if (source) {
        bytes = r_u16(state + 0x116); pointer = r_u32(state + 0x130);
        /* todo: bind the exact guest memcpy SDK boundary during integration */
        memcpy_guest(pointer, source, bytes << 3);
    }
    w_u16(state + 0xE2, 4); w_u16(state + 0xE4, 0xFFFF);
    if (!level2p_sub_80078320(owner, state, 0)) return 0;
    level2p_sub_80078428(owner, state); level2p_sub_800784A8(owner, state);
    return 1;
}

void level2p_sub_8005CB34(uint32 instance)
{
    uint32 previous;
    FUNCTION_MARKER(0x8005CB34, "LEVEL2P.BIN");
    previous = r_u32(0x80096878);
    if (previous == instance) return;
    if (previous) { level2p_sub_8005CAB8(); w_u32(0x80096878, 0); }
    w_u32(0x80096878, instance);
}

void sub_8005CB80(void)
{
    FUNCTION_MARKER(0x8005CB80, "LEVEL2P.BIN");
    ResetGraph(3);
    SetGraphDebug(0);
}

void sub_8004EB7C(void)
{
    FUNCTION_MARKER(0x8004EB7C, "LEVEL2P.BIN");
    /* TODO: guest printf boundary remains permitted fail-fast */
    draft_missing_call(0x80015B28, 0x8003A374);
    PadStopCom();
}

void sub_8005CC20(void)
{
    uint32 handle;
    FUNCTION_MARKER(0x8005CC20, "LEVEL2P.BIN");
    printf("Stopping root counter...\n");
    psx_root_counter_stop(0xF2000002u);
    printf("Disabling debug counter event...\n");
    handle = r_u32(0x8008FCEC);
    DisableEventPSX(handle);
    printf("Resetting GPU...\n");
    ResetGraph(3);
    printf("Stopping callbacks...\n");
    StopCallback();
    printf("Closing resource files...\n");
    libds_reset_native();
    sub_8004EB7C();
    SpuQuit();
    VSync(0);
    VSync(0);
    printf("Done shutting down.\n");
}

void sub_80089004(void)
{
    uint32 remaining = 0x113, address = 0x8009F45C;
    FUNCTION_MARKER(0x80089004, "LEVEL2P.BIN");
    do { w_u32(address, 0); --remaining; address -= 8; } while (remaining);
    w_u32(0x8009EBC8, 0);
}

void sub_8004EB18(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8004EB18, "LEVEL2P.BIN");
    PadInitDirect((uint8 *)psx_addr(0x8008FE80, 0x22), (uint8 *)psx_addr(0x8008FEA4, 0x22));
    PadStartCom();
    w_u32(0x8008FE64, 0);
    w_u32(0x8008FE68, 0);
    for (index = 0; index < 10; ++index) {
        w_u32(0x8008FEE4 + index * 4, 0);
        w_u32(0x8008FF0C + index * 4, 0);
    }
}

void level2p_sub_80077BFC(void)
{
    uint32 first, second, text, inverted;
    FUNCTION_MARKER(0x80077BFC, "LEVEL2P.BIN");
    first = r_u32(0x800386D4); second = r_u32(0x800386D8);
    switch (first) {
    case 1: text = 0x8003CFA8; break;
    case 2: text = 0x8003CFC4; break;
    case 3: text = 0x8003CFE0; break;
    case 4: text = 0x8003CFFC; break;
    default: text = 0x8003D018; break;
    }
    draft_missing_call(0x80015B28, text); inverted = r_u32(0x800386A8);
    draft_missing_call(0x80015B28, inverted ? 0x8003D034 : 0x8003D048);
    switch (second) {
    case 1: text = 0x8003D058; break;
    case 2: text = 0x8003D074; break;
    case 3: text = 0x8003D090; break;
    case 4: text = 0x8003D0AC; break;
    default: text = 0x8003D0C8; break;
    }
    draft_missing_call(0x80015B28, text); inverted = r_u32(0x800386BC);
    draft_missing_call(0x80015B28, inverted ? 0x8003D034 : 0x8003D048);
}

void level2p_sub_8005CBB8(void)
{
    FUNCTION_MARKER(0x8005CBB8, "LEVEL2P.BIN");
    sub_80089004(); sub_8004EB18(); level2p_sub_8005CBA8(); sub_8005CB80();
    level2p_sub_80049DF8(); level2p_sub_80041628(); sub_8005ABD0();
    level2p_sub_8005BF8C(0); level2p_sub_8005BF8C(1); level2p_sub_80077BFC();
}

void level2p_sub_80089030(void)
{
    uint32 count, index = 0, entry = 0x8009EBCC, value, pointer, tail;
    FUNCTION_MARKER(0x80089030, "LEVEL2P.BIN");
    count = r_u32(0x8009EBC8);
    while ((sint32)index < (sint32)count) {
        value = r_u32(entry + 4); --value; w_u32(entry + 4, value);
        if ((sint32)value <= 0) {
            pointer = r_u32(entry); sub_80036E44(pointer); count = r_u32(0x8009EBC8); --count; tail = 0x8009EBCC + count * 8;
            value = r_u32(tail); w_u32(entry, value); value = r_u32(tail + 4); w_u32(0x8009EBC8, count); w_u32(entry + 4, value);
        }
        count = r_u32(0x8009EBC8); ++index; entry += 8;
    }
}

void level2p_sub_8008ACFC(uint32 index)
{
    uint32 material;
    sint32 id, frame;
    FUNCTION_MARKER(0x8008ACFC, "LEVEL2P.BIN");
    id = r_s32(0x80094C50 + index * 4);
    frame = r_s32(0x800968E0);
    printf_integer_pair_guest(0x8003D944, 45, id, frame);
    material = 0x80094C6C + index * 256;
    if (!level2p_sub_8008AA78(material, index))
        printf_no_arguments_guest(0x8003D974, 19);
    level2p_sub_80065C9C(0x8009506C + index * 176, material, 22, 0);
    w_u32(0x800A94C8, 0xFFFFFFFF);
}

void level2p_sub_8005CCF4(void)
{
    uint32 frame, gate, value, pointer, count, player, mode, timer;
    FUNCTION_MARKER(0x8005CCF4, "LEVEL2P.BIN");
    frame = r_u32(0x800968E0); gate = r_u32(0x80099058); w_u32(0x800968E0, frame + 1);
    if (!gate) {
        value = (uint32)(sint32)r_s8(0x8008FE10);
        if (!value) { value = r_u32(0x800A94C8); if (value != 0xFFFFFFFF) level2p_sub_8008ACFC(value); }
        value = r_u32(0x8009F468);
        if (value) {
            value = r_u8(0x8009F490);
            if (!value) {
                value = r_u32(0x8009F46C); pointer = r_u32(0x8009F488);
                /* the original cursor subtraction wraps even before the buffer base */
                w_u8(pointer + ((sint32)value < 0x5000 ? value - 15 : 0x4FF1), 3);
            }
            pointer = r_u32(0x8009F488); sub_8001575C(pointer, 0x5000); w_u32(0x8009F468, 0);
        }
    }
    level2p_sub_80089030(); level2p_sub_8004EBA8(); mode = r_u32(0x800968E8);
    if (mode) {
        count = r_u32(0x800968D8); w_u32(0x80096880, 0);
        if ((sint32)count > 3) count = 3;
        w_u32(0x800968D8, count); w_u32(0x800968DC, count);
        do { level2p_sub_8004294C(); if ((sint32)count > 0) level2p_sub_8004EBA8(); --count; } while ((sint32)count >= 0);
    } else {
        count = r_u32(0x800968D8); if ((sint32)count > 3) count = 3;
        w_u32(0x800968D8, count); w_u32(0x800968DC, count);
        do {
            level2p_sub_8004294C(); frame = r_u32(0x800968E4); player = r_u32(0x80099434); w_u32(0x800968E4, frame + 1);
            level2p_sub_80066D94(player); player = r_u32(0x80099434); level2p_sub_80067404(player); sub_8005B00C();
            count = r_u32(0x800968D8); if ((sint32)count > 0) level2p_sub_8004EBA8();
            value = r_u32(0x80096880);
            if ((sint32)value >= 10) { w_u32(0x80096880, value - 20); sub_80061410(0x59, 0, 0, 0); }
            count = r_u32(0x800968D8); --count; w_u32(0x800968D8, count);
        } while ((sint32)count >= 0);
        mode = r_u32(0x800968CC); w_u32(0x800968D8, 0);
        if (mode) {
            value = r_u32(0x8008FE5C);
            if (value & 0x100) level2p_sub_8005F984();
            else { value = r_u8(0x8008FE61); if (value & 1) level2p_sub_8005F984(); }
        } else {
            timer = r_u32(0x800968C4);
            if (timer != 0xFFFFFFFF) { frame = r_u32(0x800968E4); if (frame >= timer) level2p_sub_8005F760(); }
        }
    }
    sub_8005134C(); level2p_sub_80041744(); level2p_sub_80066C08();
}

void sub_8004E66C(void)
{
    uint32 index, offset, packet, kind, status, analog, buttons, value, state;
    uint32 timer, vibration, high, low, pending;
    sint32 port;
    FUNCTION_MARKER(0x8004E66C, "LEVEL2P.BIN");
    for (index = 0; index < 2; ++index) {
        offset = index * 4;
        port = index * 16;
        packet = 0x8008FE80 + index * 36;
        status = r_u8(packet);
        analog = r_u32(0x8008FE50 + offset);
        buttons = r_u32(0x8008FE5C + offset);
        kind = status ? 0 : r_u8(packet + 1) >> 4;
        w_u32(0x8008FE64 + offset, buttons);
        w_u32(0x8008FE78 + offset, analog);
        w_u8(0x8008FE74 + index, kind);
        w_u8(0x8008FE58 + index, 0);
        if (!r_u32(0x8008FE48 + offset)) {
            w_u32(0x8008FE48 + offset, 1);
            value = PadSetMainMode(port, 1, 0);
            /* TODO: guest printf boundary remains permitted fail-fast */
            draft_missing_call(0x80015B28, value ? 0x8003A310 : 0x8003A344, index + 1);
        }
        if (kind == 2 || kind == 7) {
            value = r_u32(packet + 4);
            w_u32(0x8008FE50 + offset, value);
            w_u8(0x8008FE58 + index, 1);
            value = PadInfoMode(port, 2, 0);
            w_u32(0x8008FECC + offset, value);
            value = r_u32(index && value ? 0x800386C4 : 0x800386B0);
            w_u32(0x8008FECC + offset, value);
            state = PadGetState(port);
            if (state == 1) {
                w_u32(0x8008FE50 + offset, 0x80808080);
                w_u32(0x8008FE40 + offset, 1);
            }
            if (r_u32(0x8008FE40 + offset)) {
                vibration = 0x8008FEC8 + index * 2;
                PadSetAct(port, (uint8 *)psx_addr(vibration, 2), 2);
                if (state == 2) {
                    w_u32(0x8008FE40 + offset, 0);
                    w_u32(0x8008FECC + offset, 0);
                } else if (state == 6 && r_u32(index ? 0x800386C4 : 0x800386B0)) {
                    if (PadSetActAlign(port, (uint8 *)psx_addr(0x8008FE38, 6))) {
                        w_u32(0x8008FE40 + offset, 0);
                        w_u32(0x8008FECC + offset, 1);
                    }
                }
            }
        }
        if (kind == 2 || kind == 4 || kind == 7) {
            pending = index ? 0x80096908 : 0x80096910;
            if (r_u32(pending)) {
                w_u32(pending, 0);
                value = PadSetMainMode(port, 1, 0);
                draft_missing_call(0x80015B28, value ? 0x8003A310 : 0x8003A344, index + 1);
            }
            high = r_u8(packet + 2);
            low = r_u8(packet + 3);
            buttons = ~((high << 8) | low);
            w_u32(0x8008FE6C + offset, buttons);
            w_u32(0x8008FE5C + offset, buttons);
        } else if (!kind) {
            w_u32(index ? 0x80096908 : 0x80096910, 1);
            w_u32(0x8008FE6C + offset, 0);
            w_u32(0x8008FE5C + offset, 0);
        }
        timer = r_u32(0x8008FEDC + offset);
        vibration = 0x8008FEC8 + index * 2;
        if (!timer) {
            w_u8(vibration, 0);
            w_u8(vibration + 1, 0);
        } else {
            --timer;
            w_u32(0x8008FEDC + offset, timer);
            value = r_u32(0x8008FED4 + offset);
            if (timer & value) {
                value = r_u8(vibration + 1);
                w_u8(vibration + 1, value >> 1);
            }
        }
    }
}

void sub_8004E4D4(uint32 player, uint32 buttons)
{
    uint32 base, index = 9, first, second, third, fourth;
    FUNCTION_MARKER(0x8004E4D4, "LEVEL2P.BIN");
    /* the original history player index is unchecked */
    base = 0x8008FEE4 + player * 40;
    do {
        first = r_u32(base + (index - 1) * 4); second = r_u32(base + (index - 2) * 4);
        third = r_u32(base + (index - 3) * 4); fourth = r_u32(base + (index - 4) * 4);
        w_u32(base + index * 4, first); w_u32(base + (index - 1) * 4, second);
        w_u32(base + (index - 2) * 4, third); w_u32(base + (index - 3) * 4, fourth); index -= 4;
    } while ((sint32)index >= 4);
    while ((sint32)index > 0) { first = r_u32(base + (index - 1) * 4); w_u32(base + index * 4, first); --index; }
    w_u32(base, buttons);
}

void level2p_sub_8004EBA8(void)
{
    uint32 buttons;
    FUNCTION_MARKER(0x8004EBA8, "LEVEL2P.BIN");
    sub_8004E66C(); buttons = r_u32(0x8008FE5C); sub_8004E4D4(0, buttons);
    buttons = r_u32(0x8008FE60); sub_8004E4D4(1, buttons);
}

void level2p_sub_80065A20(uint32 owner)
{
    SVECTOR angles = {0};
    VECTOR translation = {0}, scale;
    MATRIX *matrix;
    PsxGteContext context;
    uint32 state;
    FUNCTION_MARKER(0x80065A20, "LEVEL2P.BIN");
    scale.vx = r_s32(0x8003CD48);
    scale.vy = r_s32(0x8003CD4C);
    scale.vz = r_s32(0x8003CD50);
    scale.pad = r_s32(0x8003CD54);
    state = r_u32(owner + 0x388);
    angles.vy = r_s16(owner + 0x22E);
    angles.vz = r_s16(owner + 0x232);
    matrix = (MATRIX *)psx_addr(state + 0x154, sizeof(MATRIX));
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, matrix);
    psx_gte_restore_context(&context);
    translation.vx = r_s16(state + 0x4E2);
    translation.vy = r_s16(state + 0x4E6);
    translation.vz = r_s16(state + 0x4EA);
    TransMatrix(matrix, &translation);
    scale.vx = r_s32(owner + 0x270) >> 4;
    scale.vy = r_s32(owner + 0x274) >> 4;
    scale.vz = r_s32(owner + 0x278) >> 4;
    /* TODO: bind packed column scaling through the existing SDK */
    attachment_scale_native(matrix, &scale);
}

void level2p_sub_8004E178(uint32 owner)
{
    uint32 handle, pointer = 0, value, tick, stamp, bone, x, old_x, y, old_y, old_z, delta_x, delta_y, delta_z;
    FUNCTION_MARKER(0x8004E178, "LEVEL2P.BIN");
    handle = r_u32(owner + 0x30);
    if (handle) pointer = r_u32(0x80099460 + (handle & 0xFFFF) * 4);
    if (pointer) return;
    value = r_u32(owner + 12); if (value & 0x20000) return;
    tick = r_u32(0x800993FC); stamp = r_u32(owner + 0x3BC);
    if (tick - stamp >= 30) { level2p_sub_8004DFBC(owner); return; }
    bone = (uint32)(sint32)r_s16(owner + 0x2EA);
    if (bone != 0xFFFFFFFF) { level2p_sub_8008C5E4(owner, bone, owner + 0x2E0, 0, 0); return; }
    x = r_u32(owner + 0x20C); old_x = r_u32(owner + 0x258); y = r_u32(owner + 0x210); old_y = r_u32(owner + 0x25C);
    delta_x = (uint32)((sint32)(x - old_x) >> 16); delta_y = (uint32)((sint32)(y - old_y) >> 16);
    value = r_u16(owner + 0x2E0); old_z = r_u32(owner + 0x260); w_u16(owner + 0x2E0, value + delta_x);
    value = r_u16(owner + 0x2E2); x = r_u32(owner + 0x214); delta_z = x - old_z; w_u16(owner + 0x2E2, value + delta_y);
    value = r_u16(owner + 0x2E4); w_u16(owner + 0x2E4, value + (uint32)((sint32)delta_z >> 16));
}

static uint32 update_handle_native(uint32 handle)
{
    return handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
}

/* original sha256: 98a236f6994c9b3c645f241fd38324adfb91a4432d0d1e0deca29b65c854d25a */
void level2p_sub_80066D94(uint32 head)
{
    uint32 object = head;
    uint32 pending[16], depth = 0, next, parent, check, flags, callback, result, attachment, material;
    uint32 axis, rotation[3], transformed[3], packed, delta, x, y, z;
    MATRIX matrix;
    uint32 matrix_words[8];
    SVECTOR angles, point = {0};
    sint32 bone;
    sint32 relative[3];
    FUNCTION_MARKER(0x80066D94, "LEVEL2P.BIN");
    w_u32(0x800993FC, r_u32(0x800993FC) + 1);
    while (object) {
        check = r_u32(0x800993FC); next = r_u32(object + 4); flags = r_u32(object + 40);
        if (flags != check) {
            for (;;) {
                parent = update_handle_native(r_u32(object + 44));
                check = update_handle_native(r_u32(object + 44));
                if (!check) { check = r_u32(0x800993FC); break; }
                flags = r_u32(parent + 40); check = r_u32(0x800993FC);
                if (flags == check) break;
                /* reject unsupported depth or cycles before the original sixteen-word area overflows */
                if (depth >= 16) draft_fail_fast("Object parent dependency overflow", 0x80066D94);
                pending[depth++] = object; object = parent;
            }
            w_u32(object + 40, check);
            level2p_sub_8004B180(object);
            parent = update_handle_native(r_u32(object + 44));
            if (parent) {
                parent = update_handle_native(r_u32(object + 44)); flags = r_u32(object + 24);
                if (!(flags & 1) || (r_u32(parent + 12) & 0x80000)) {
                    w_u32(object + 24, 0); level2p_sub_80068A04(object + 44, 0);
                } else if (!(flags & 32)) {
                    parent = update_handle_native(r_u32(object + 44));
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
                level2p_object_update_native(callback, object);
                check = r_u32(object + 48);
                w_u32(object + 56, 0); w_u32(object + 60, 0); w_u32(object + 64, 0);
                attachment = update_handle_native(check);
                if (attachment) {
                    attachment = update_handle_native(r_u32(object + 48));
                    if (sub_80068A64(object + 48) || (r_u32(attachment + 12) & 0x80000))
                        level2p_sub_80068A04(object + 48, 0);
                    else {
                        attachment = update_handle_native(r_u32(object + 48));
                        parent = update_handle_native(r_u32(object + 48));
                        bone = r_s8(object + 52); material = r_u32(attachment + 0x100);
                        /* a null model leaves the original point output unwritten */
                        if (!material) abort();
                        level2p_attachment_point_native(parent, material, bone, xport_host_ref(&point), xport_guest_ref(0), xport_guest_ref(0));
                        w_u32(object + 0x20C, (uint32)point.vx << 16);
                        w_u32(object + 0x210, (uint32)point.vy << 16);
                        w_u32(object + 0x214, (uint32)point.vz << 16);
                    }
                }
                attachment = update_handle_native(r_u32(object + 48));
                if (!attachment && !(r_u32(object + 12) & 0x20000)) {
                    result = level2p_sub_80067924(object);
                    if (r_u32(object + 12) & 5) level2p_sub_80083550(object);
                    if (result && (callback = r_u32(object + 0x378)) != 0) level2p_object_events_native(callback, object, result);
                }
                if (!(r_u32(object + 12) & 0x80000) && r_u32(object + 0x38C)) level2p_sub_80041104(object);
            }
            flags = r_u32(object + 24);
            if (!(flags & 2)) w_u32(object + 24, flags & 0xFFFFFFFE);
            sub_8006591C(object);
            if (r_u32(object + 12) & 1) { level2p_sub_80065A20(object); level2p_sub_800775E4(object); }
            level2p_sub_8004E178(object);
        }
        if (r_u32(object + 8) == 2) level2p_sub_80049B20(object);
        object = depth ? pending[--depth] : next;
    }
}

void level2p_sub_800775E4(uint32 owner)
{
    uint32 flags, state, kind, value, index, first, second, parameter, magnitude;
    FUNCTION_MARKER(0x800775E4, "LEVEL2P.BIN");
    flags = r_u32(owner + 0x38); state = r_u32(owner + 0x388);
    /* unchecked guest pointers and signed indices follow the original */
    if (!(flags & 0x4000)) {
        kind = r_u8(state + 0x55);
        if (kind == 3 || kind == 10) {
            value = level2p_sub_8005A3E4(1, owner); index = r_u8(state + 0x55) * 68;
            first = r_s16(0x8008F92C + index); second = r_s16(0x8008F92E + index); parameter = r_u32(state + 0x6F0);
            level2p_sub_80079AC0(owner, first, second, value & 0xFF, parameter);
        } else if (kind == 7) {
            value = level2p_sub_8005A3E4(1, owner);
            if (value) { value = r_u32(state + 0x40); magnitude = (sint32)value < 0 ? 0 - value : value; w_u32(state + 0x44, value); w_u32(state + 0x48, magnitude); }
        } else {
            index = r_s8(state + 0x54); index = r_u8(0x8009AB8C + index); flags = r_u16(0x8008F94A + index * 68);
            if (!(flags & 1)) {
                value = level2p_sub_8005A3E4(1, owner); index = r_u8(state + 0x55) * 68;
                first = r_s16(0x8008F92C + index); second = r_s16(0x8008F92E + index);
                level2p_sub_8007A150(owner, first, second, value & 0xFF);
            }
        }
    }
    sub_8005A1B8(owner, 1, 0);
}

void level2p_sub_80083550(uint32 owner)
{
    uint32 flags;
    FUNCTION_MARKER(0x80083550, "LEVEL2P.BIN");
    flags = r_u32(owner + 12); if (flags & 0x51) level2p_sub_800833A8(owner);
}

void level2p_sub_800833A8(uint32 owner)
{
    sint16 point[3], first_coordinate;
    uint32 value, index, flags, pointer, state, table, entry, end, count, bit, result = 0, descriptor, data, check;
    FUNCTION_MARKER(0x800833A8, "LEVEL2P.BIN");
    /* the original table/list pointers and signed indices are unchecked */
    first_coordinate = r_s16(owner + 0x20E); index = r_u32(owner + 0x390); flags = r_u32(owner + 12);
    point[0] = first_coordinate; point[1] = r_s16(owner + 0x212); point[2] = r_s16(owner + 0x216);
    pointer = r_u32(0x80099430); state = r_u32(pointer + 0x388); table = r_u32(state + 0x14);
    if (index != 0xFFFF) {
        pointer = r_u32(0x8009DF9C); pointer = r_u32(pointer + index * 4); entry = pointer + 2; count = r_u8(pointer); count = 255 - count; end = entry + count * 2;
        if (entry != end) {
            bit = 1u << (count & 31);
            do {
                value = (uint32)(sint32)r_s16(entry); descriptor = table + value * 8; data = r_u32(descriptor + 4); value = r_u32(data + 12); check = 0;
                if (flags & 1) {
                    if (!value) check = 1;
                    else {
                        value = r_u32(data + 0x38);
                        if (value) check = 1;
                        else { value = r_u32(data + 0x3C); if (value) check = 1; else { value = r_u32(data + 0x4C); check = value != 0; } }
                    }
                } else if (value) {
                    value = r_u32(data + 0x40); if (value) check = 1; else { value = r_u32(data + 0x44); check = value != 0; }
                }
                if (check) {
                    if (level_region_contains_refs_native(xport_host_ref(point), 0, descriptor)) result |= bit;
                }
                entry += 2; result >>= 1;
            } while (entry != end);
        }
    }
    w_u32(owner + 0x394, result); level2p_sub_80083088(owner);
    index = r_u32(owner + 0x390); value = r_u32(owner + 0x394); w_u32(owner + 0x398, index); w_u32(owner + 0x39C, value);
}

void level2p_sub_80083088(uint32 owner)
{
    uint32 current, previous, pointers, new_list, old_list, current_list, pointer, state, table, new_end, old_end, new_mask, old_mask, changed, entering, leaving, first, second, value, old_value;
    FUNCTION_MARKER(0x80083088, "LEVEL2P.BIN");
    /* sentinel indices are dereferenced before checks; list reads precede end checks */
    current = r_u32(owner + 0x390); pointers = r_u32(0x8009DF9C); previous = r_u32(owner + 0x398);
    new_list = r_u32(pointers + current * 4); pointer = r_u32(0x80099430); old_list = r_u32(pointers + previous * 4);
    state = r_u32(pointer + 0x388); table = r_u32(state + 0x14); current_list = new_list + 2;
    if (current == 0xFFFF) {
        if (previous == current) return;
        leaving = r_u32(owner + 0x39C); old_list += 2;
        while (leaving) { if (leaving & 1) { value = (uint32)r_s16(old_list); level2p_sub_80083014(owner, table + value * 8); } leaving >>= 1; old_list += 2; }
        return;
    }
    if (previous == 0xFFFF) {
        entering = r_u32(owner + 0x394);
        while (entering) { if (entering & 1) { value = (uint32)r_s16(current_list); level2p_sub_80082E98(owner, table + value * 8); } entering >>= 1; current_list += 2; }
        return;
    }
    if (current == previous) {
        first = r_u32(owner + 0x394); second = r_u32(owner + 0x39C); changed = first ^ second; leaving = second & changed; entering = first & changed; old_list = current_list;
        while (leaving) { if (leaving & 1) { value = (uint32)r_s16(old_list); level2p_sub_80083014(owner, table + value * 8); } leaving >>= 1; old_list += 2; }
        while (entering) { if (entering & 1) { value = (uint32)r_s16(current_list); level2p_sub_80082E98(owner, table + value * 8); } entering >>= 1; current_list += 2; }
        return;
    }
    new_mask = 1; old_mask = 1; pointer = old_list + 2;
    first = r_u8(new_list); second = r_u8(old_list); new_end = current_list + (255 - first) * 2; old_end = pointer + (255 - second) * 2;
    for (;;) {
        value = (uint32)r_s16(current_list); old_value = (uint32)r_s16(pointer);
        if (current_list == new_end || pointer == old_end) break;
        if (value == old_value) {
            first = r_u32(owner + 0x394); second = r_u32(owner + 0x39C);
            if (((first & new_mask) != 0) != ((second & old_mask) != 0)) {
                if (second & old_mask) level2p_sub_80083014(owner, table + value * 8);
                else level2p_sub_80082E98(owner, table + value * 8);
            }
        }
        if (value <= old_value) { current_list += 2; new_mask <<= 1; }
        if (old_value <= value) { pointer += 2; old_mask <<= 1; }
    }
    if (current_list == new_end) {
        while (pointer != old_end) {
            second = r_u32(owner + 0x39C);
            if (second & old_mask) { value = (uint32)r_s16(pointer); level2p_sub_80083014(owner, table + value * 8); }
            pointer += 2; old_mask <<= 1;
        }
    }
    while (current_list != new_end) {
        first = r_u32(owner + 0x394);
        if (first & new_mask) { value = (uint32)r_s16(current_list); level2p_sub_80082E98(owner, table + value * 8); }
        current_list += 2; new_mask <<= 1;
    }
}

uint32 level2p_sub_80082930(uint32 point, uint32 radius, uint32 center, uint32 shape_radius)
{
    sint32 first, second, y, z, center_y, center_z;
    uint32 mac_x, mac_y, mac_z, square;
    FUNCTION_MARKER(0x80082930, "LEVEL2P.BIN");
    first = r_s16(point); second = r_s16(center);
    y = r_s16(point + 2); z = r_s16(point + 4);
    center_y = r_s16(center + 2); center_z = r_s16(center + 4);
    xport_gte_write_data(9, (uint32)(first - second));
    xport_gte_write_data(10, (uint32)(y - center_y));
    xport_gte_write_data(11, (uint32)(z - center_z)); xport_gte_execute(0xA00428);
    radius += shape_radius; square = radius * radius;
    mac_x = xport_gte_read_data(25); mac_y = xport_gte_read_data(26); mac_z = xport_gte_read_data(27);
    return (sint32)(square - (mac_x + mac_y + mac_z)) > 0;
}

uint32 level2p_sub_80082998(uint32 point, uint32 center, uint32 radius, uint32 first_height, uint32 second_height)
{
    uint32 lower, upper, temporary, x, z;
    sint32 first, second, point_z, center_z, dy;
    FUNCTION_MARKER(0x80082998, "LEVEL2P.BIN");
    lower = 0 - first_height; upper = 0 - second_height;
    if ((sint32)upper < (sint32)lower) { temporary = lower; lower = upper; upper = temporary; }
    first = r_s16(point + 2); second = r_s16(center + 2); dy = first - second;
    if (dy < (sint32)lower || dy > (sint32)upper) return 0;
    first = r_s16(point); second = r_s16(center);
    point_z = r_s16(point + 4); center_z = r_s16(center + 4);
    x = (uint32)(first - second); z = (uint32)(point_z - center_z);
    if ((sint32)(0 - x) > (sint32)radius || (sint32)x > (sint32)radius || (sint32)(0 - z) > (sint32)radius || (sint32)z > (sint32)radius) return 0;
    return (sint32)(radius * radius - (x * x + z * z)) > 0;
}

uint32 level2p_sub_80082A60(uint32 point, uint32 descriptor)
{
    SVECTOR angles = {0};
    MATRIX matrix = {0};
    PsxGteContext context;
    uint32 data, first, second, third;
    uint16 center_x, center_y, center_z, angle_x, angle_y, angle_z, x_word, y_word, z_word;
    sint32 extent_x, extent_y, extent_z, point_x, point_y, point_z, x, y, z;
    FUNCTION_MARKER(0x80082A60, "LEVEL2P.BIN");
    data = r_u32(descriptor + 4);
    extent_x = r_s16(data + 0x2A); extent_y = r_s16(data + 0x2C); extent_z = r_s16(data + 0x2E);
    center_x = r_u16(data + 0x10);
    data = r_u32(descriptor + 4); center_y = r_u16(data + 0x12);
    data = r_u32(descriptor + 4); center_z = r_u16(data + 0x14);
    point_y = r_s16(point + 2); point_z = r_s16(point + 4); point_x = r_s16(point);
    x = abs(point_x - (sint16)center_x);
    y = abs(point_y - (sint16)center_y); z = abs(point_z - (sint16)center_z);
    extent_x = abs(extent_x) >> 1; extent_y = abs(extent_y) >> 1; extent_z = abs(extent_z) >> 1;
    if (x > extent_x || y > extent_y || z > extent_z) return 0;
    data = r_u32(descriptor + 4); angle_x = (uint16)(0 - r_u16(data + 0x18));
    data = r_u32(descriptor + 4); angle_y = (uint16)(0 - r_u16(data + 0x1A));
    data = r_u32(descriptor + 4); angle_z = (uint16)(0 - r_u16(data + 0x1C));
    if (!(angle_x || angle_y || angle_z)) return 1;
    angles.vx = (sint16)angle_x; angles.vy = (sint16)angle_y; angles.vz = (sint16)angle_z;
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&context);
    SetRotMatrix(&matrix);
    x_word = (uint16)(center_x - r_u16(point));
    y_word = (uint16)(center_y - r_u16(point + 2));
    z_word = (uint16)(center_z - r_u16(point + 4));
    xport_gte_write_data(0, (uint32)x_word | ((uint32)y_word << 16));
    xport_gte_write_data(1, z_word);
    xport_gte_execute(0x486012);
    first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
    /* sf12 bounds these MACs to786432, so abs cannot receive INT_MIN */
    x = abs((sint32)first); y = abs((sint32)second); z = abs((sint32)third);
    return x <= extent_x && y <= extent_y && z <= extent_z;
}

uint32 level2p_sub_80082CD8(uint32 point, uint32 parameter, uint32 descriptor)
{
    uint32 data, value;
    sint32 kind, first, second, third;
    FUNCTION_MARKER(0x80082CD8, "LEVEL2P.BIN");
    /* the original descriptor and shape pointers are unchecked */
    data = r_u32(descriptor + 4); kind = r_s16(data + 0x28);
    if (!kind) { first = r_s16(data + 0x2A); value = level2p_sub_80082930(point, parameter, data + 0x10, first); }
    else if (kind == 1) {
        first = r_s16(data + 0x2A); second = r_s16(data + 0x2C); third = r_s16(data + 0x2E);
        value = level2p_sub_80082998(point, data + 0x10, first, second, third);
    } else if (kind == 2) value = level2p_sub_80082A60(point, descriptor);
    else return 0;
    return value != 0;
}

void level2p_sub_80082D90(uint32 owner, uint32 descriptor)
{
    uint32 data, pointer, count, message;
    FUNCTION_MARKER(0x80082D90, "LEVEL2P.BIN");
    data = r_u32(descriptor + 4); pointer = r_u32(data + 0x38); if (!pointer) return;
    /* the original count and message list span are unchecked */
    count = r_u32(pointer); pointer += 4;
    while (count) { --count; message = r_u32(pointer); pointer += 4; sub_80061410(message, 0, descriptor, owner); }
}

void level2p_sub_80082E14(uint32 owner, uint32 descriptor)
{
    uint32 data, pointer, count, message;
    FUNCTION_MARKER(0x80082E14, "LEVEL2P.BIN");
    data = r_u32(descriptor + 4); pointer = r_u32(data + 0x40); if (!pointer) return;
    /* the original count and message list span are unchecked */
    count = r_u32(pointer); pointer += 4;
    while (count) { --count; message = r_u32(pointer); pointer += 4; sub_80061410(message, 0, descriptor, owner); }
}

void level2p_sub_80082F0C(uint32 owner, uint32 descriptor)
{
    uint32 data, pointer, count, message;
    FUNCTION_MARKER(0x80082F0C, "LEVEL2P.BIN");
    data = r_u32(descriptor + 4); pointer = r_u32(data + 0x3C); if (!pointer) return;
    /* the original count and message list span are unchecked */
    count = r_u32(pointer); pointer += 4;
    while (count) { --count; message = r_u32(pointer); pointer += 4; sub_80061410(message, 0, descriptor, owner); }
}

void level2p_sub_80082F90(uint32 owner, uint32 descriptor)
{
    uint32 data, pointer, count, message;
    FUNCTION_MARKER(0x80082F90, "LEVEL2P.BIN");
    data = r_u32(descriptor + 4); pointer = r_u32(data + 0x44); if (!pointer) return;
    /* the original count and message list span are unchecked */
    count = r_u32(pointer); pointer += 4;
    while (count) { --count; message = r_u32(pointer); pointer += 4; sub_80061410(message, 0, descriptor, owner); }
}

void level2p_sub_8006F0F8(uint32 descriptor)
{
    uint32 data, kind;
    FUNCTION_MARKER(0x8006F0F8, "LEVEL2P.BIN");
    data = r_u32(descriptor + 4); kind = r_u32(data);
    if (kind != 0x8877B646 && kind < 0x8877B646 && kind == 0x3011B913) level2p_sub_8005CB34(descriptor);
}

void level2p_sub_8006F144(uint32 descriptor)
{
    uint32 data, kind, flags;
    FUNCTION_MARKER(0x8006F144, "LEVEL2P.BIN");
    data = r_u32(descriptor + 4); kind = r_u32(data);
    if (kind == 0x4D078F23) level2p_sub_80053DD0(data);
    else if (kind < 0x4D078F23) { if (kind != 0x271BD574 && kind == 0x3011B913) level2p_sub_8006EF50(0x4C, descriptor); }
    else if (kind == 0xD1BA7D1E) { flags = r_u32(0x80098B8C); w_u32(0x80098B8C, flags | 0x24); }
}

void level2p_sub_80082E98(uint32 owner, uint32 descriptor)
{
    uint32 flags, data, value;
    FUNCTION_MARKER(0x80082E98, "LEVEL2P.BIN");
    flags = r_u32(owner + 12);
    if (flags & 1) {
        data = r_u32(descriptor + 4); value = r_u32(data + 12);
        if (!value) level2p_sub_8006F144(descriptor); else level2p_sub_80082D90(owner, descriptor);
    } else if (flags & 0x50) level2p_sub_80082E14(owner, descriptor);
}

void level2p_sub_80083014(uint32 owner, uint32 descriptor)
{
    uint32 data, value, flags;
    FUNCTION_MARKER(0x80083014, "LEVEL2P.BIN");
    data = r_u32(descriptor + 4); value = r_u32(data + 12);
    if (!value) level2p_sub_8006F0F8(descriptor);
    else { flags = r_u32(owner + 12); if (flags & 1) level2p_sub_80082F0C(owner, descriptor); else if (flags & 0x50) level2p_sub_80082F90(owner, descriptor); }
}

uint32 level2p_sub_8006EF50(uint32 kind, uint32 descriptor)
{
    uint32 flags, owner, data, value;
    FUNCTION_MARKER(0x8006EF50, "LEVEL2P.BIN");
    /* TODO: Original descriptor and resource pointers are unchecked */
    flags = r_u32(descriptor); if (flags & 1) return 0;
    owner = level2p_sub_80068740(kind, descriptor); if (!owner) return 0;
    level2p_sub_80066BA8(owner); flags = r_u32(descriptor); w_u32(descriptor, flags | 1); w_u32(owner + 0x1C, descriptor);
    data = r_u32(descriptor + 4); value = r_u32(data + 12);
    if (value) sub_80061700(owner, 0);
    level2p_sub_8006EE70(owner, descriptor);
    return owner;
}

uint32 level2p_sub_8006FDCC(uint32 group, uint32 index)
{
    uint32 offset, required, current, forbidden;
    FUNCTION_MARKER(0x8006FDCC, "LEVEL2P.BIN");
    offset = (group * 9 + index) * 4; required = r_u32(0x800B6028 + offset);
    current = r_u32(0x8008FE5C + group * 4); forbidden = r_u32(0x800B6078 + offset);
    return (current & required) == required && (!forbidden || (current & forbidden) != forbidden);
}

uint32 sub_8005A3E4(uint32 property, uint32 object)
{
    uint32 player, pointer, value, bit, node, count, result, voice, record;
    uint32 first, second, forward_x, forward_z, endpoints[2][3], ignored[2], fraction;
    sint16 vector[3];
    sint32 delta, angle, initial_angle;
    FUNCTION_MARKER(0x8005A3E4, "LEVEL2P.BIN");
    if (property - 0x60 > 0x1F) {
        if (!(property & 0x1C0)) return r_u32(object + property * 4 + 0x4C);
        if (property & 0x100) {
            bit = property ^ 0x100;
            value = r_u32(object + ((uint32)((sint32)bit >> 5) << 2) + 0xEC);
        } else if (property & 0x40) { bit = property - 0x40; value = r_u32(object + 12); }
        else if (property & 0x80) { bit = property - 0x80; value = r_u32(object + 16); }
        else return 0;
        return (value & (1u << (bit & 31))) != 0;
    }
    switch (property) {
    case 0x60:
        player = r_u32(0x8009943C);
        pointer = r_u32(player + 0x100);
        pointer = r_u32(pointer + 8);
        return r_u16(pointer + 0xC8);
    case 0x61:
        player = r_u32(0x8009943C);
        return r_u32(player + 16) & 0x400;
    case 0x62: return object + 0x3A4;
    case 0x63:
        player = r_u32(0x8009943C);
        first = (uint32)r_s16(object + 0x20E);
        second = (uint32)r_s16(player + 0x20E);
        vector[0] = (sint16)(second - first);
        vector[1] = 0;
        first = (uint32)r_s16(player + 0x216);
        second = (uint32)r_s16(object + 0x216);
        vector[2] = (sint16)(first - second);
        forward_x = r_u16(object + 0x344);
        forward_z = r_u16(object + 0x350);
        xport_gte_write_control(0, (uint16)vector[0]);
        /* approved legacy repair: private R21 is zero, own result uses only MAC1 */
        xport_gte_write_control(1, (uint16)vector[2]);
        xport_gte_write_data(9, forward_x);
        xport_gte_write_data(10, 0);
        xport_gte_write_data(11, forward_z);
        xport_gte_execute(0x41E012);
        return xport_gte_read_data(25) >> 31;
    case 0x64: return r_u32(object + 0x29C);
    case 0x65:
        player = r_u32(0x8009943C);
        pointer = r_u32(player + 0x388);
        return r_u8(pointer + 0x55);
    case 0x66:
        player = r_u32(0x8009943C);
        return (uint32)r_s16(player + 0x11E);
    case 0x67: return level2p_sub_8006FDCC(0, 0);
    case 0x68:
        voice = r_u32(object + 0xFC);
        if (voice - 1 >= 23) return 0;
        record = 0x8008D440 + voice * 52;
        if (r_u8(record + 14)) return 0;
        if (!(r_u8(0x8008D3B4 + voice) & 1)) return 0;
        if (r_u16(record + 40) >= 120) return 0;
        return (r_u32(record) & 1) == 0;
    case 0x69: return r_u32(0x800942C0);
    case 0x6B:
        player = r_u32(0x8009943C);
        return r_u32(player + 16) & 0x800;
    case 0x6C:
        player = r_u32(0x8009943C);
        pointer = r_u32(player + 0x388);
        return (r_u32(pointer) >> 1) & 1;
    case 0x6D:
        node = r_u32(0x80099434);
        count = 0;
        while (node) {
            if (r_u32(node + 8) == 0x1402 && node != object && !(r_u32(node + 12) & 0x20080000)) {
                first = r_u32(object + 0x20C); second = r_u32(node + 0x20C);
                vector[0] = (sint16)((sint32)(first - second) >> 16);
                first = r_u32(object + 0x210); second = r_u32(node + 0x210);
                vector[1] = (sint16)((sint32)(first - second) >> 16);
                first = r_u32(object + 0x214); second = r_u32(node + 0x214);
                vector[2] = (sint16)((sint32)(first - second) >> 16);
                result = vector_magnitude_native(xport_host_ref(vector));
                if ((uint16)result < 3000) {
                    delta = vector[1];
                    if (delta < 0) delta = -delta;
                    if (delta < 1000) ++count;
                }
            }
            node = r_u32(node + 4);
        }
        return count;
    case 0x6E: return 0x8009445C;
    case 0x6F:
        player = r_u32(0x8009943C);
        first = (uint32)r_s16(object + 0x212);
        second = (uint32)r_s16(player + 0x212);
        return first - second;
    case 0x70:
        pointer = r_u32(object + 0x100);
        pointer = r_u32(pointer + 8);
        return r_u32(pointer);
    case 0x71:
        player = r_u32(0x8009943C);
        initial_angle = (sint16)level2p_sub_8003FB68(player, object);
        player = r_u32(0x8009943C);
        angle = (sint16)level2p_sub_8003FB68(player, object);
        if (initial_angle < 0) angle = -angle;
        if (angle >= 600) return 0;
        player = r_u32(0x8009943C);
        endpoints[0][0] = r_u32(player + 0x20C);
        first = r_u32(player + 0x210); second = r_u32(player + 0x2D4);
        endpoints[0][1] = first - second;
        endpoints[0][2] = r_u32(player + 0x214);
        endpoints[1][0] = r_u32(object + 0x20C);
        first = r_u32(object + 0x210); second = r_u32(object + 0x2D4);
        endpoints[1][1] = first - second;
        endpoints[1][2] = r_u32(object + 0x214);
        result = level2p_ray_query_native(xport_host_ref(endpoints[0]), xport_host_ref(endpoints[1]),
            xport_host_ref(ignored), xport_host_ref(ignored), xport_host_ref(&fraction),
            xport_guest_ref(object + 0x318), 0);
        return result >> 31;
    case 0x72: return r_u32(0x8008FCD4);
    case 0x73: return r_u32(0x8008FCD8);
    case 0x74:
        player = r_u32(0x8009943C);
        first = r_u16(object + 0x3A4); second = (uint32)r_s16(player + 0x20E);
        vector[0] = (sint16)(second - first);
        first = (uint32)r_s16(player + 0x212); second = r_u16(object + 0x3A6);
        vector[1] = (sint16)(first - second);
        first = (uint32)r_s16(player + 0x216); second = r_u16(object + 0x3A8);
        vector[2] = (sint16)(first - second);
        return vector_magnitude_native(xport_host_ref(vector));
    default: return 0;
    }
}

uint32 sub_800576C4(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, first, second, mode, state, yes, no, base, pointer, selected;
    sint32 depth;
    FUNCTION_MARKER(0x800576C4, "LEVEL2P.BIN");
    operand = r_u32(command + 4); first = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8); mode = r_u16(command); second = sub_8005A984(3, flags, operand, owner);
    state = r_u32(0x8009618C); yes = r_u16(command + 12); depth = r_s16(state + 0x1E); no = r_u16(command + 14);
    /* original branch depth and command offsets are unchecked */
    if (depth) base = r_u32(state + ((uint32)(depth - 1) << 4) + 0x2C);
    else { pointer = r_u32(state + 0x10); base = r_u32(pointer + 12); }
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

uint32 sub_8005A984(uint32 position, uint32 flags, uint32 value, uint32 owner)
{
    FUNCTION_MARKER(0x8005A984, "LEVEL2P.BIN");
    if (flags & (1U << ((position - 1) & 31))) return level2p_sub_8005A3E4(value, owner);
    return value;
}

void sub_8005A2E8(uint32 owner, uint32 field, uint32 value)
{
    uint32 current;
    FUNCTION_MARKER(0x8005A2E8, "LEVEL2P.BIN");
    current = level2p_sub_8005A3E4(field, owner);
    sub_8005A1B8(owner, field, value ^ current);
}

void sub_8005A33C(uint32 owner, uint32 field, uint32 value)
{
    uint32 current;
    FUNCTION_MARKER(0x8005A33C, "LEVEL2P.BIN");
    current = level2p_sub_8005A3E4(field, owner);
    sub_8005A1B8(owner, field, value | current);
}

void sub_8005A390(uint32 owner, uint32 field, uint32 value)
{
    uint32 current;
    FUNCTION_MARKER(0x8005A390, "LEVEL2P.BIN");
    current = level2p_sub_8005A3E4(field, owner);
    sub_8005A1B8(owner, field, value & current);
}

uint32 sub_80057804(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, value;
    FUNCTION_MARKER(0x80057804, "LEVEL2P.BIN");
    operand = r_u32(command + 4); field = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8); value = sub_8005A984(2, flags, operand, owner); sub_8005A2E8(owner, field, value);
    return command + 12;
}

uint32 sub_8005787C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, value;
    FUNCTION_MARKER(0x8005787C, "LEVEL2P.BIN");
    operand = r_u32(command + 4); field = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8); value = sub_8005A984(2, flags, operand, owner); sub_8005A33C(owner, field, value);
    return command + 12;
}

uint32 sub_800578F4(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, value;
    FUNCTION_MARKER(0x800578F4, "LEVEL2P.BIN");
    operand = r_u32(command + 4); field = sub_8005A984(1, flags, operand, owner);
    operand = r_u32(command + 8); value = sub_8005A984(2, flags, operand, owner); sub_8005A390(owner, field, value);
    return command + 12;
}

uint32 sub_80057974(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, destination, value, current;
    FUNCTION_MARKER(0x80057974, "LEVEL2P.BIN");
    operand = r_u32(command + 4); field = sub_8005A984(1, flags, operand, owner); destination = sub_8005A974(field, owner);
    operand = r_u32(command + 8); value = sub_8005A984(2, flags, operand, owner); current = r_u32(destination); w_u32(destination, current + value);
    return command + 12;
}

uint32 sub_800579F8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, destination, value, current;
    FUNCTION_MARKER(0x800579F8, "LEVEL2P.BIN");
    operand = r_u32(command + 4); field = sub_8005A984(1, flags, operand, owner); destination = sub_8005A974(field, owner);
    operand = r_u32(command + 8); value = sub_8005A984(2, flags, operand, owner); current = r_u32(destination); w_u32(destination, current - value);
    return command + 12;
}

uint32 sub_80057A7C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, destination, value, current;
    FUNCTION_MARKER(0x80057A7C, "LEVEL2P.BIN");
    operand = r_u32(command + 4); field = sub_8005A984(1, flags, operand, owner); destination = sub_8005A974(field, owner);
    operand = r_u32(command + 8); value = sub_8005A984(2, flags, operand, owner); current = r_u32(destination); w_u32(destination, current * value);
    return command + 12;
}
