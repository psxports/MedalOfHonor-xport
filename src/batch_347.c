#include "batch.h"

void sub_80040618(uint32 owner, uint32 index, uint32 property, uint32 threshold)
{
    uint16 target[3], direction[4], forward[3];
    uint32 active, data, state, mode, table, record, address, high, low, shift, row0, row1, flags;
    sint32 origin, x, z, distance;
    FUNCTION_MARKER(0x80040618, "LEVEL.BIN");
    active = r_u32(0x8009D648);
    data = r_u32(owner + 0x38C);
    state = r_u32(active + 0x388);
    mode = r_u32(data + 0x8C);
    table = r_u32(state + 8);
    if (mode) {
        target[0] = r_u16(data + 0xAC);
        target[1] = r_u16(table + index * 0x34 + 0x16);
        target[2] = r_u16(data + 0xAE);
    } else {
        target[0] = r_u16(data + 0xA0);
        target[1] = r_u16(data + 0xA2);
        target[2] = r_u16(data + 0xA4);
    }
    origin = r_s16(owner + 0x20E);
    direction[0] = (uint16)((sint32)target[0] - origin);
    direction[1] = 0;
    origin = r_s16(owner + 0x216);
    direction[2] = (uint16)((sint32)target[2] - origin);
    forward[0] = r_u16(owner + 0x344);
    forward[1] = 0;
    forward[2] = r_u16(owner + 0x350);
    /* approved legacy repair: private steering direction R21 is zero; copied record R21 remains intact */
    direction[3] = 0;
    x = (sint16)direction[0];
    z = (sint16)direction[2];
    if (x < 0) x = -x;
    if (z < 0) z = -z;
    distance = x < z ? z + (x >> 2) : x + (z >> 2);
    sub_8005C97C(owner, property, (uint32)distance);
    record = table + index * 0x34;
    address = record + 0x24;
    high = r_u32((address + 3) & 0xFFFFFFFC);
    low = r_u32(address & 0xFFFFFFFC);
    shift = (address & 3) * 8;
    row0 = shift ? (low >> shift) | (high << (32 - shift)) : low;
    address = record + 0x28;
    high = r_u32((address + 3) & 0xFFFFFFFC);
    low = r_u32(address & 0xFFFFFFFC);
    shift = (address & 3) * 8;
    row1 = shift ? (low >> shift) | (high << (32 - shift)) : low;
    row0 &= 0xFFFF;
    if (r_u32(data + 0x8C)) {
        if (distance < (sint16)threshold) {
            w_u32(data + 0x8C, 0);
        } else {
            xport_gte_write_control(0, row0);
            xport_gte_write_control(1, row1);
            xport_gte_write_data(9, (uint16)(0 - direction[0]));
            xport_gte_write_data(10, 0);
            xport_gte_write_data(11, (uint16)(0 - direction[2]));
            xport_gte_execute(0x41E012);
            if ((sint32)xport_gte_read_data(25) < 0)
                w_u32(data + 0x8C, 0);
        }
    } else if (distance < (sint16)threshold) {
        sub_8005C97C(owner, property, 0);
        flags = r_u32(owner + 0x38);
        w_u32(owner + 0x38, flags | 0x400000);
    }
    steer_vectors_native(owner, xport_host_ref(forward), xport_host_ref(direction),
        0x100, (uint32)distance, 0x3C8, level_sub_8003FFA4);
}
