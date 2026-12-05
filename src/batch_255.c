#include "batch.h"

static void peer_effect_record(uint32 state, uint32 record, uint32 entry, uint32 flag, uint32 parameter, uint32 label)
{
    uint32 value;
    if (flag) {
        value = r_u32(state + 0x72C);
        w_u32(state + 0x72C, value | flag);
    }
    value = r_u16(record + 0x24);
    w_u16(entry + 0x734, value);
    if (parameter) {
        value = r_u16(record + 0x26);
        w_u16(state + parameter, value);
    }
    strcpy_guest(entry + 0x738, label);
}

uint32 level2p_sub_80081C10(uint32 unused_target, uint32 record, uint32 mode)
{
    uint32 owner, handle, value, state, index = 0, entry, port, layout, inverted, raw_count, other, flags, timer;
    sint32 count;
    FUNCTION_MARKER(0x80081C10, "LEVEL2P.BIN");

    switch (mode) {
    case 7: case 10: case 11: case 12: case 13: case 14:
        value = level2p_sub_80068988(record + 0x20, 0x8009943C);
        owner = value ? r_u32(0x80099440) : r_u32(0x8009943C);
        break;
    default:
        handle = r_u32(record + 0x20);
        owner = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
        break;
    }
    state = r_u32(owner + 0x388);
    count = r_s16(state + 0x760);
    for (; (sint32)index < count; ++index) {
        value = r_u32(state + index * 12 + 0x730);
        if (value == mode) break;
    }
    /* the cached signed16 count bounds the nonnegative search index */
    if (index >= 4) return 0;
    entry = state + index * 12;
    w_u32(entry + 0x730, mode);
    switch (mode) {
    case 3:
        peer_effect_record(state, record, entry, 8, 0x762, 0x8003D288);
        break;
    case 4:
        peer_effect_record(state, record, entry, 0x10, 0, 0x8003D28C);
        break;
    case 5:
        peer_effect_record(state, record, entry, 0x20, 0, 0x8003D290);
        break;
    case 6:
        peer_effect_record(state, record, entry, 0x40, 0x764, 0x8003D294);
        break;
    case 7:
        peer_effect_record(state, record, entry, 0x80, 0x766, 0x8003D298);
        break;
    case 8:
        peer_effect_record(state, record, entry, 0x100, 0x768, 0x8003D29C);
        break;
    case 10:
        peer_effect_record(state, record, entry, 0x400, 0, 0x8003D2A0);
        break;
    case 11:
        peer_effect_record(state, record, entry, 0x800, 0x76A, 0x8003D2A4);
        break;
    case 12: case 13:
        port = r_u8(state + 0x726);
        layout = r_s16(state + 0x76C); inverted = r_s16(state + 0x76E);
        level2p_sub_800717E4(port, layout, inverted, mode == 12 ? 1 : 2);
        peer_effect_record(state, record, entry, 0, 0, mode == 12 ? 0x8003D2A8 : 0x8003D2AC);
        break;
    case 14:
        value = r_u16(record + 0x24); w_u16(entry + 0x734, value);
        flags = r_u32(state + 0x72C); w_u32(state + 0x72C, flags | 0x4000);
        value = sub_8001552C();
        level2p_sub_80068974((value & 3) + 2);
        strcpy_guest(entry + 0x738, 0x8003D2B0);
        break;
    case 15:
        peer_effect_record(state, record, entry, 0x8000, 0, 0x8003D2B4);
        break;
    }
    count = r_s16(state + 0x760);
    raw_count = r_u16(state + 0x760);
    if ((sint32)index == count) w_u16(state + 0x760, raw_count + 1);
    other = r_u32(0x8009943C);
    if (owner == other) other = r_u32(0x80099440);
    flags = r_u32(owner + 0xC);
    if ((flags & 0x20100000) || (r_u32(other + 0xC) & 0x20100000)) {
        timer = r_u16(entry + 0x734);
        w_u16(entry + 0x734, 0 - timer);
    }
    level2p_sub_80081A70(owner);
    return owner;
}
