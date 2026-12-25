#include "batch.h"

static void peer_pickup_swap_larger_half(uint32 left, uint32 right)
{
    sint32 signed_left, signed_right;
    uint32 bits_left, bits_right;
    signed_left = r_s16(left); signed_right = r_s16(right);
    bits_left = r_u16(left); bits_right = r_u16(right);
    if (signed_left < signed_right) {
        w_u16(left, bits_right);
        w_u16(right, bits_left);
    }
}

uint32 level2p_sub_80080CC8(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x80080CC8, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 6);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_80080D60(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x80080D60, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 7);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_80080DF8(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x80080DF8, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 8);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_80080E90(uint32 pickup, uint32 target)
{
    uint32 flags, data, selected, handle, other, selected_data, other_data, index, offset, slot;
    sint32 count, value;
    FUNCTION_MARKER(0x80080E90, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    flags = player_progress.active_cheats;
    data = r_u32(pickup + 0x388);
    selected = target;
    if (flags & 1) {
        handle = r_u32(data + 0x20);
        selected = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    }
    flags = r_u32(selected + 0xC);
    if (flags & 0x20100000) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    other = r_u32(0x8009943C);
    if (selected == other) other = r_u32(0x80099440);
    selected_data = r_u32(selected + 0x388);
    count = r_s32(0x8009A664);
    other_data = r_u32(other + 0x388);
    offset = 0;
    for (index = 0; (sint32)index < count; ++index) {
        peer_pickup_swap_larger_half(selected_data + offset + 0x66, other_data + offset + 0x66);
        peer_pickup_swap_larger_half(selected_data + offset + 0x56, other_data + offset + 0x56);
        offset += 2;
    }
    slot = r_s8(selected_data + 0x54);
    value = r_s16(selected_data + slot * 2 + 0x56);
    if (value == -1) level2p_sub_8007D430(target, selected_data);
    else level2p_sub_80046BE4(target);
    slot = r_s8(other_data + 0x54);
    value = r_s16(other_data + slot * 2 + 0x56);
    if (value == -1) level2p_sub_8007D430(other, other_data);
    else level2p_sub_80046BE4(other);
    level2p_sub_800806A8(pickup, selected, data, 0);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_8008109C(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x8008109C, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 10);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}
