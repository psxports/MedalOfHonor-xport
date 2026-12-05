#include "batch.h"

uint32 sub_8005C710(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, record_index, kind, parameter3, parameter4, parameter5, parameter6, identifier;
    uint32 geometry, created, current, value, root, state, records, link_index, links, selected_link;
    sint32 signed_identifier;
    FUNCTION_MARKER(0x8005C710, "LEVEL.BIN");
    operand = r_u32(command + 4);
    record_index = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    kind = sub_8005D148(2, flags, operand, owner);
    operand = r_u32(command + 12);
    parameter3 = sub_8005D148(3, flags, operand, owner);
    operand = r_u32(command + 16);
    parameter4 = sub_8005D148(4, flags, operand, owner);
    operand = r_u32(command + 20);
    parameter5 = sub_8005D148(5, flags, operand, owner);
    operand = r_u32(command + 24);
    parameter6 = sub_8005D148(6, flags, operand, owner);
    operand = r_u32(command + 28);
    identifier = sub_8005D148(7, flags, operand, owner);
    if (r_s32(0x80097FE0) >= 0) return command + 32;
    if (identifier == 0xFFFFFFFF) {
        geometry = r_u32(owner + 0x100);
        geometry = r_u32(geometry + 8);
        identifier = geometry ? r_u16(geometry + 0xC8) : 0;
    }
    signed_identifier = (sint8)identifier;
    created = sub_8005EA54(kind, signed_identifier, 10, 0, parameter5, parameter6,
        parameter3, parameter4, record_index);
    if (!created) return command + 32;
    w_u32(0x80097FE0, record_index);
    level_sub_8006B834(created);
    current = r_u32(0x8009D64C);
    w_u32(0x80097FE4, created);
    while (current) {
        if (r_u32(current + 8) == 0x1402 && !(r_u32(current + 12) & 0x20080000) && current != owner) {
            value = r_u32(current + 0x3C);
            w_u32(current + 0x3C, value | 0x100);
        }
        current = r_u32(current + 4);
    }
    current = r_u32(0x8009D64C);
    root = r_u32(0x8009D648);
    state = r_u32(root + 0x388);
    records = r_u32(state + 8);
    link_index = r_u32(records + record_index * 0x34 + 0x2C);
    links = r_u32(state + 0x14);
    selected_link = links + (link_index << 3);
    while (current) {
        value = r_u32(current + 0x1C);
        if (value == selected_link) sub_800662CC(0x2B, current, 0, 0);
        current = r_u32(current + 4);
    }
    return command + 32;
}
