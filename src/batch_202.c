#include "batch.h"

void level_sub_8007A32C(uint32 owner)
{
    uint32 state;
    uint32 source;
    uint32 source_state;
    uint32 port;
    sint32 old_mode;
    sint32 new_mode;
    uint32 flags;
    uint32 second_flags;
    uint32 handle;
    uint32 attached;
    uint32 value;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 delta;
    sint32 normal_x;
    sint32 normal_y;
    sint32 normal_z;

    FUNCTION_MARKER(0x8007A32C, "LEVEL.BIN");
    state = r_u32(owner + 0x388);
    source = r_u32(0x8009D638);
    port = r_u8(state + 0x152);
    old_mode = r_s8(state + 0x153);
    new_mode = r_s8(0x80093B78 + port);
    source_state = r_u32(source + 0x388);
    if (old_mode != new_mode)
        level_sub_8007A050(owner, state, port);
    if (r_s32(owner + 0x210) > 0x13880000) {
        level_apply_damage(owner, 0x27100000, 0);
        draft_missing_call(0x80015B28u, 0x8003D03Cu);
    }
    if ((r_u32(owner + 0x38) & 0x4000) != 0) {
        value = r_u32(state + 0x1C0);
        level_sub_80079D10(owner, port, value);
        goto finish;
    }
    if (sub_8006D8AC(state + 0x1B0) != 0) {
        flags = r_u32(state);
        w_u32(state, flags & 0xFFFFBFFF);
        w_u32(owner + 0x36C, 0x8007A6B0);
        level_sub_8004760C(source_state);
    } else {
        if (level_sub_80075778(port, 5) == 0) {
            handle = r_u32(state + 0x1B0);
            attached = 0;
            if (handle != 0)
                attached = r_u32(0x8009D678 + (handle & 0xFFFF) * 4);
            flags = r_u32(attached + 0x3C);
            w_u32(attached + 0x3C, flags | 0x4000);
            flags = r_u32(owner + 0xC);
            second_flags = r_u32(owner + 0x10);
            w_u32(owner + 0xC, (flags | 0x20000) & 0xFFFFFFDF);
            w_u32(owner + 0x10, second_flags | 0x11);
            normal_x = r_s16(attached + 0x344);
            normal_y = r_s16(attached + 0x34A);
            normal_z = r_s16(attached + 0x350);
            value = r_u32(attached + 0x22C);
            w_u32(owner + 0x22C, value);
            value = r_u32(attached + 0x22C);
            w_u32(state + 0x184, value);
            delta = (uint32)((normal_x * -75) >> 11) << 16;
            value = r_u32(attached + 0x20C);
            w_u32(owner + 0x20C, value + delta);
            delta = (uint32)((normal_y * -155) >> 12) << 16;
            value = r_u32(owner + 0x208);
            w_u32(owner + 0x210, value + delta);
            delta = (uint32)((normal_z * -75) >> 11) << 16;
            value = r_u32(attached + 0x214);
            w_u32(owner + 0x214, value + delta);
            goto finish;
        }
        if (sub_8006D8AC(state + 0x1B0) == 0) {
            handle = r_u32(state + 0x1B0);
            attached = 0;
            if (handle != 0)
                attached = r_u32(0x8009D678 + (handle & 0xFFFF) * 4);
            flags = r_u32(attached + 0x3C);
            w_u32(attached + 0x3C, flags | 0x400);
        }
        level_sub_8006D84C(state + 0x1B0, 0);
    }
    value = r_u32(owner + 0x28);
    w_u32(state + 0x1C4, value);
    flags = r_u32(owner + 0xC);
    w_u32(owner + 0xC, (flags & 0xFFFDFFFF) | 0x20);
    flags = r_u32(owner + 0x10);
    w_u32(owner + 0x10, flags & 0xFFFFFFEE);
    first = r_u32(state + 0x1B4);
    second = r_u32(state + 0x1B8);
    third = r_u32(state + 0x1BC);
    w_u32(owner + 0x20C, first);
    w_u32(owner + 0x210, second);
    w_u32(owner + 0x214, third);
finish:
    level_sub_8003FBFC(owner);
    if (r_s32(owner + 0x288) < 0) {
        w_u32(owner + 0x288, 1);
        w_u32(owner + 0x28C, 1);
        value = r_u32(owner + 0x22C);
        w_u32(owner + 0x22C, value + 0x08000000);
    }
    level_sub_8003F8F0(owner);
    flags = r_u32(state);
    value = r_u32(state + 0x70);
    w_u32(state + 4, flags);
    if (value != 0) {
        w_u32(state + 0x74, value);
        w_u32(state + 0x70, 0);
    } else if (r_u32(state + 0x74) != 0) {
        w_u32(owner + 0x21C, 0);
        w_u32(state + 0x74, 0);
    }
    value = r_u32(owner + 0x284);
    w_u32(state + 0x8C, value);
    flags = r_u32(state);
    w_u32(state, flags & 0xFFFFF1FF);
}

void level2p_sub_800751BC(uint32 unused, uint32 state, uint32 changed, uint32 model, uint32 animation)
{
    uint32 value;
    uint32 step;
    uint32 flags;
    uint32 table;
    uint32 resource;
    uint32 packed;
    uint32 index;
    uint32 word;
    uint32 address;
    uint32 high;
    uint32 low;
    uint32 shift;
    uint32 previous;
    uint32 words[2];
    uint32 copy_source;
    uint32 destination;
    uint32 bytes;
    sint32 frame;
    sint32 limit;
    sint32 old_frame;
    sint32 signed_value;
    uint16 raw;

    FUNCTION_MARKER(0x800751BC, "LEVEL2P.BIN");

    value = r_u32(state + 0x174);
    step = r_u32(state + 0x178);
    value += step;
    frame = (sint32)value >> 16;
    w_u32(state + 0x174, value);
    limit = r_s16(state + 0x660);
    if (frame < limit && changed == 0) {
        old_frame = r_s16(animation + 2);
        if (old_frame < frame) {
            w_u16(animation + 2, frame);
            signed_value = r_s16(model + 0x3E);
            raw = r_u16(model + 0x3E);
            if (signed_value > 0)
                w_u16(model + 0x3E, raw - 1);
        }
        goto decode;
    }
    if (frame >= limit && changed == 0) {
        flags = r_u32(state + 0x4A8);
        w_u32(state + 0x4A8, flags & 0xFFFFFFFB);
        if ((flags & 1) != 0) {
            limit = r_s16(state + 0x660);
            raw = r_u16(state + 0x660);
            w_u32(state + 0x174, (uint32)limit << 16);
            w_u16(animation + 2, raw);
            flags = r_u32(state + 0x4A8);
            w_u32(state + 0x178, 0);
            w_u32(state + 0x4A8, flags | 2);
        } else {
            old_frame = r_s16(animation + 2);
            value = r_u32(state + 0x174);
            value -= (uint32)old_frame << 16;
            frame = (sint32)value >> 16;
            limit = r_s16(state + 0x660);
            w_u32(state + 0x174, value);
            raw = r_u16(state + 0x660);
            w_u16(animation + 2, limit < frame ? raw : frame);
            w_u16(animation + 4, 3);
        }
        goto decode;
    }
    flags = r_u32(state + 0x4A8);
    if ((flags & 8) == 0) {
        w_u32(state + 0x174, 0);
        w_u16(animation + 2, 0);
        w_u16(animation + 4, 3);
    }
    signed_value = r_s16(animation);
    table = r_u32(model + 0x78);
    resource = r_u32(table + (uint32)signed_value * 4);
    value = r_u8(resource);
    w_u16(state + 0x660, value - 1);
    if (r_u32(model + 0x74) != 0) {
        for (word = 0; word < 2; ++word) {
            address = model + 0x98 + word * 4;
            high = r_u32((address + 3) & 0xFFFFFFFC);
            low = r_u32(address & 0xFFFFFFFC);
            shift = (address & 3) * 8;
            words[word] = shift != 0 ? (low >> shift) | (high << (32 - shift)) : low;
        }
        for (word = 0; word < 2; ++word) {
            address = model + 0xA0 + word * 4;
            shift = (address & 3) * 8;
            if (shift == 0) {
                w_u32(address, words[word]);
                w_u32(address, words[word]);
            } else {
                high = (address + 3) & 0xFFFFFFFC;
                previous = r_u32(high);
                w_u32(high, (previous & (0xFFFFFFFFu << shift)) | (words[word] >> (32 - shift)));
                low = address & 0xFFFFFFFC;
                previous = r_u32(low);
                w_u32(low, (previous & (0xFFFFFFFFu >> (32 - shift))) | (words[word] << shift));
            }
        }
        copy_source = r_u32(model + 0x88);
        if (copy_source != 0) {
            bytes = r_u16(model + 0x72);
            destination = r_u32(model + 0x8C);
            draft_missing_call(0x800154ECu, destination, copy_source, bytes << 3);
        }
    }
    w_u16(model + 0x3E, 4);
    w_u16(model + 0x40, 0xFFFF);
decode:
    for (index = 0; index < 3; ++index) {
        signed_value = r_s16(animation);
        table = r_u32(model + 0x78);
        frame = r_s16(animation + 2);
        resource = r_u32(table + (uint32)signed_value * 4);
        table = r_u32(resource + 4);
        packed = r_u32(table + (uint32)frame * 20 + 4);
        if (index == 0)
            signed_value = (sint32)(packed << 22) >> 22;
        else if (index == 1)
            signed_value = (sint32)(packed << 11) >> 21;
        else
            signed_value = (sint32)(packed << 1) >> 22;
        w_u16(model + 0x98 + index * 2, signed_value);
    }
}
