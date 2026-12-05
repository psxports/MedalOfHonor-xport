#include "batch.h"

uint32 sub_8005B7F0(uint32 owner, uint32 command, uint32 flags)
{
    uint32 pointer, state, records, operand, index, value, count, mode;
    FUNCTION_MARKER(0x8005B7F0, "LEVEL.BIN");
    pointer = r_u32(0x8009D648);
    state = r_u32(pointer + 0x388);
    operand = r_u32(command + 4);
    records = r_u32(state + 8);
    index = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    value = sub_8005D148(2, flags, operand, owner);
    count = r_u32(state + 12);
    if (index < count) {
        mode = r_u8(command);
        if (mode == 1) w_u32(records + index * 0x34, value);
        else if (mode == 6) level_sub_8006D84C(records + index * 0x34 + 0x30, value);
    }
    return command + 12;
}

uint32 sub_8005B8EC(uint32 owner, uint32 command, uint32 flags)
{
    uint32 pointer, state, records, operand, index, field, mode, value, resource, next_resource;
    sint32 half, x, z;
    FUNCTION_MARKER(0x8005B8EC, "LEVEL.BIN");
    pointer = r_u32(0x8009D648);
    state = r_u32(pointer + 0x388);
    operand = r_u32(command + 4);
    records = r_u32(state + 8);
    index = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    field = sub_8005D148(2, flags, operand, owner);
    operand = r_u32(command + 12);
    mode = sub_8005D148(3, flags, operand, owner);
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
        w_u16(owner + 0x3C8, half >> 1);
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
        sub_8005C97C(owner, field, value);
    } else if (mode & 4) {
        pointer = records + index * 0x34;
        x = r_s16(pointer + 0x24);
        z = r_s16(pointer + 0x28);
        value = ratan2(x, z);
        value <<= 16;
        w_u32(owner + 0x22C, value);
        sub_8005C97C(owner, field, value);
    }
    value = r_u32(owner + 0x10);
    w_u32(owner + 0x10, value | 0x80);
    return command + 16;
}

uint32 sub_8005BAC4(uint32 owner, uint32 command, uint32 flags)
{
    SVECTOR point = {0};
    uint32 angle, operand, kind, identifier, field, angle_field, target, value;
    sint32 signed_identifier;
    FUNCTION_MARKER(0x8005BAC4, "LEVEL.BIN");
    operand = r_u32(command + 4);
    kind = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    identifier = sub_8005D148(2, flags, operand, owner);
    operand = r_u32(command + 16);
    field = sub_8005D148(4, flags, operand, owner);
    operand = r_u32(command + 20);
    angle_field = sub_8005D148(5, flags, operand, owner);
    if (kind == 0xFFFFFFFF) {
        operand = r_u32(command + 12);
        target = sub_8005D148(3, flags, operand, owner);
    } else {
        signed_identifier = (sint8)identifier;
        target = level_sub_8006D600(kind, signed_identifier == -1 ? 0 : signed_identifier);
    }
    if (!target) {
        sub_8005C97C(owner, field, 0);
        value = 0;
    } else {
        point.vx = r_s16(target + 0x20E);
        point.vy = r_s16(target + 0x212);
        point.vz = r_s16(target + 0x216);
        value = relative_bearing_refs_native(owner, xport_host_ref(&point), xport_host_ref(&angle));
        sub_8005C97C(owner, field, value);
        value = angle;
    }
    sub_8005C97C(owner, angle_field, value);
    return command + 24;
}
