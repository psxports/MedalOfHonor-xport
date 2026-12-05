#include <string.h>
#include "batch.h"

uint32 sub_8005BDC4(uint32 owner, uint32 command, uint32 flags)
{
    uint8 state[0xB8];
    SVECTOR point = {0};
    XportMemoryRef selected_point;
    uint32 angle, pointer, records, operand, index, field, angle_field, value, first;
    FUNCTION_MARKER(0x8005BDC4, "LEVEL.BIN");
    pointer = r_u32(0x8009D648);
    pointer = r_u32(pointer + 0x388);
    operand = r_u32(command + 4);
    records = r_u32(pointer + 8);
    index = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    field = sub_8005D148(2, flags, operand, owner);
    operand = r_u32(command + 12);
    angle_field = sub_8005D148(3, flags, operand, owner);
    value = record_bearing_state_refs_native(0, owner, xport_host_ref(state), index);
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
    sub_8005C97C(owner, field, value);
    value = angle;
    sub_8005C97C(owner, angle_field, value);
    return command + 16;
}

uint32 sub_8005BFAC(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, value;
    FUNCTION_MARKER(0x8005BFAC, "LEVEL.BIN");
    operand = r_u16(command);
    field = sub_8005D148(1, flags, operand, owner);
    value = r_s16(owner + 0x192);
    sub_8005C97C(owner, field, value);
    return command + 4;
}

uint32 sub_8005C000(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, raw_mode, mode, step, value;
    FUNCTION_MARKER(0x8005C000, "LEVEL.BIN");
    operand = r_u8(command);
    field = sub_8005D148(1, flags, operand, owner);
    operand = r_u8(command + 1);
    raw_mode = sub_8005D148(2, flags, operand, owner);
    mode = (sint16)raw_mode;
    operand = r_u32(command + 4);
    step = sub_8005D148(3, flags, operand, owner);
    value = sub_800579F4(owner, mode, step);
    sub_8005C97C(owner, field, value);
    return command + 8;
}

uint32 sub_8005C0AC(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, target, value, current;
    FUNCTION_MARKER(0x8005C0AC, "LEVEL.BIN");
    operand = r_u32(command + 4);
    target = sub_8005D148(1, flags, operand, owner);
    if (target) {
        operand = r_u32(command + 8);
        value = sub_8005D148(2, flags, operand, owner);
        current = r_u32(target + 0x3C);
        w_u32(target + 0x3C, current | value);
    }
    return command + 12;
}

uint32 sub_8005C130(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, target, value, current;
    FUNCTION_MARKER(0x8005C130, "LEVEL.BIN");
    operand = r_u32(command + 4);
    target = sub_8005D148(1, flags, operand, owner);
    if (target) {
        operand = r_u32(command + 8);
        value = sub_8005D148(2, flags, operand, owner);
        current = r_u32(target + 0x38);
        w_u32(target + 0x38, current | value);
    }
    return command + 12;
}

uint32 sub_8005C1B4(uint32 owner, uint32 command, uint32 flags)
{
    uint32 model, operand, value;
    FUNCTION_MARKER(0x8005C1B4, "LEVEL.BIN");
    model = r_u32(owner + 0x100);
    if (model) {
        operand = r_u8(command);
        value = sub_8005D148(1, flags, operand, owner);
        model = r_u32(owner + 0x100);
        w_u32(model + 0x6C, value);
    }
    return command + 4;
}
