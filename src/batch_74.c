#include "batch.h"

uint32 sub_8005C268(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, x, z, angle, operand, field;
    FUNCTION_MARKER(0x8005C268, "LEVEL.BIN");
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
        field = sub_8005D148(1, flags, operand, owner);
        angle = r_u32(owner + 0x22C);
        sub_8005C97C(owner, field, angle);
    }
    return command + 4;
}

uint32 sub_8005C300(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, model, field, destination, index, table, value;
    FUNCTION_MARKER(0x8005C300, "LEVEL.BIN");
    operand = r_u32(command + 4);
    model = r_u32(owner + 0x100);
    field = sub_8005D148(1, flags, operand, owner);
    destination = sub_8005D138(field, owner);
    operand = r_u32(command + 8);
    index = sub_8005D148(2, flags, operand, owner);
    table = r_u32(model + 0x78);
    value = r_u32(table + (index << 2));
    w_u32(destination, value != 0);
    return command + 12;
}

uint32 sub_8005C398(uint32 owner, uint32 command, uint32 flags)
{
    SVECTOR direction, offset;
    uint32 operand, distance, target, packed, lateral, field, mode, value, product;
    uint32 first, second, third, x, y, z;
    sint32 target_component, owner_component;
    FUNCTION_MARKER(0x8005C398, "LEVEL.BIN");
    operand = r_u16(command);
    distance = sub_8005D148(2, flags, operand, owner);
    operand = r_u32(command + 4);
    target = sub_8005D148(1, flags, operand, owner);
    packed = r_u32(command + 8);
    lateral = sub_8005D148(3, flags, packed & 0xFFFF, owner);
    field = sub_8005D148(4, flags, (packed >> 16) & 0xFFF, owner);
    mode = sub_8005D148(5, flags, packed >> 28, owner);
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
        sub_8005C97C(owner, field, value);
        w_u32(owner + 0x22C, value);
    } else if (mode & 1) {
        value = r_u16(target + 0x344);
        direction.vy = 0;
        direction.vx = value;
        value = r_u16(target + 0x350);
        direction.vz = value;
        value = r_u32(target + 0x22C);
        sub_8005C97C(owner, field, value);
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

uint32 sub_8005C698(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, target, event;
    FUNCTION_MARKER(0x8005C698, "LEVEL.BIN");
    operand = r_u32(command + 4);
    target = sub_8005D148(2, flags, operand, owner);
    operand = r_u16(command);
    event = sub_8005D148(1, flags, operand, owner);
    level_sub_800664A0(target, 0, event);
    return command + 8;
}
