#include "batch.h"

uint32 sub_8005B32C(uint32 object, uint32 instruction, uint32 flags)
{
    uint32 active, state, records, operand, index, field, record, value, opcode;
    uint32 handle, link, flag_table, auxiliary, position, position_xy, position_zw, player;
    uint32 axis_x, axis_y, axis_z, angular_distance;
    uint16 position_x, position_y, position_z;
    sint16 delta[3];
    sint32 coordinate, vertical, distance, player_distance, first_angle, second_angle, angle, normalized, threshold;
    FUNCTION_MARKER(0x8005B32C, "LEVEL.BIN");
    active = r_u32(0x8009D648);
    state = r_u32(active + 0x388);
    operand = r_u32(instruction + 4);
    records = r_u32(state + 8);
    index = sub_8005D148(1, flags, operand, object);
    operand = r_u32(instruction + 8);
    field = sub_8005D148(2, flags, operand, object);
    if (index >= r_u32(state + 0xC)) {
        value = 0xFFFFFFFF;
        goto store_value;
    }
    opcode = r_u8(instruction);
    if (opcode < 1 || opcode > 7)
        return instruction + 0xC;
    record = records + index * 0x34;
    if (opcode <= 5) {
        value = r_u32(record + (opcode - 1) * 4);
        goto store_value;
    }
    if (opcode == 6) {
        handle = r_u32(record + 0x30);
        value = handle ? r_u32(0x8009D678 + (handle & 0xFFFF) * 4) : 0;
        goto store_value;
    }
    if (r_u32(record + 4)) {
        link = r_u32(record + 0x2C);
        if ((sint32)link >= 0) {
            active = r_u32(0x8009D648);
            state = r_u32(active + 0x388);
            flag_table = r_u32(state + 0x14);
            if (r_u32(flag_table + link * 8) & 2) {
                value = 0x7FFF;
                goto store_value;
            }
        }
    }
    auxiliary = r_u32(object + 0x38C);
    if (r_s16(auxiliary + 0xB6) == (sint16)index)
        position = auxiliary + 0xA0;
    else
        position = record + 0x14;
    position_xy = r_u32(position);
    position_zw = r_u32(position + 4);
    position_x = (uint16)position_xy;
    position_y = (uint16)(position_xy >> 16);
    position_z = (uint16)position_zw;
    coordinate = r_s16(object + 0x20E);
    delta[0] = (sint16)(coordinate - position_x);
    coordinate = r_s16(object + 0x212);
    delta[1] = (sint16)(coordinate - position_y);
    coordinate = r_s16(object + 0x216);
    delta[2] = (sint16)(coordinate - position_z);
    if (r_s32(record + 4) >= 500) {
        vertical = delta[1];
        if (vertical < 0)
            vertical = -vertical;
        if (vertical >= 201) {
            value = 0x7FFE;
            goto store_value;
        }
        xport_gte_write_control(0, (uint32)(uint16)delta[0] | ((uint32)(uint16)delta[1] << 16));
        /* approved legacy repair: unproduced R21 is zero; later GTE observers remain unverified */
        xport_gte_write_control(1, (uint16)delta[2]);
        axis_x = r_u16(record + 0x24);
        axis_y = r_u16(record + 0x26);
        axis_z = r_u16(record + 0x28);
        xport_gte_write_data(9, axis_x);
        xport_gte_write_data(10, axis_y);
        xport_gte_write_data(11, axis_z);
        xport_gte_execute(0x41E012);
        if (((sint32)xport_gte_read_data(25) >> 12) >= 101) {
            value = 0x7FFE;
            goto store_value;
        }
    }
    distance = vector_magnitude_native(xport_host_ref(delta));
    player = r_u32(0x8009D654);
    coordinate = r_s16(player + 0x20E);
    delta[0] = (sint16)(coordinate - position_x);
    coordinate = r_s16(player + 0x212);
    delta[1] = (sint16)(coordinate - position_y);
    coordinate = r_s16(player + 0x216);
    delta[2] = (sint16)(coordinate - position_z);
    player_distance = vector_magnitude_native(xport_host_ref(delta));
    if (player_distance < 600) {
        value = 0x7FFE;
        goto store_value;
    }
    first_angle = r_s16(record + 0x24);
    second_angle = r_s16(record + 0x28);
    first_angle = ratan2(first_angle, second_angle);
    second_angle = ratan2(delta[0], delta[2]);
    angle = (sint16)((uint32)second_angle - (uint32)first_angle);
    normalized = sub_80056E40((uint32)angle);
    if ((sint16)normalized < 0)
        angular_distance = 0 - (uint32)sub_80056E40((uint32)angle);
    else
        angular_distance = (uint32)sub_80056E40((uint32)angle);
    threshold = r_u32(record + 0xC) == 0x10 ? 7000 : 3500;
    if (player_distance < threshold && distance < player_distance && (sint16)angular_distance < 1024)
        value = (uint32)(sint32)(sint16)angular_distance;
    else
        value = 0x7FFD;
store_value:
    sub_8005C97C(object, field, value);
    return instruction + 0xC;
}
