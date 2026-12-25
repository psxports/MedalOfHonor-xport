#include <string.h>
#include <stdlib.h>
#include "batch.h"
#include "game_level2p_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdio.h>

uint32 sub_8004C134(uint32 moving, uint32 owner, uint32 normal_output, uint32 force)
{
    FUNCTION_MARKER(0x8004C134, "LEVEL2P.BIN");
    return convex_contact_refs_native(moving, owner, xport_guest_ref(normal_output), force, 1);
}

uint32 contact_native_normal(uint32 moving, uint32 owner, SVECTOR *normal_output, uint32 force)
{
    return convex_contact_refs_native(moving, owner, xport_host_ref(normal_output), force, 1);
}

uint32 contact_response_native(uint32 moving, uint32 other, uint32 peer_overlay)
{
    SVECTOR point, normal;
    uint32 data, flags, best, hit_flags, hit, result = 0, query_moving, normal_valid;
    uint32 value, effect, callback, word0, word1;
    sint32 count, smoke_count, sample;
    data = r_u32(moving + 0x388);
    if (object_handle_equals_refs_native(data + 0x54, xport_host_ref(&other), peer_overlay)) return 0;
    value = r_u32(other + 8);
    if (value - 0x13F0 < 10) return 0;
    flags = r_u32(moving + 0x10);
    best = 0x7FFF;
    query_moving = (flags & 4) != 0;
    if (query_moving) {
        hit = moving_contact_refs_native(moving, other, xport_host_ref(&best), xport_host_ref(&point),
            xport_host_ref(&normal), xport_host_ref(&hit_flags), peer_overlay ? 0x8004BB48 : 0x8004B0F0);
    } else hit = convex_contact_refs_native(moving, other, xport_host_ref(&normal), 0, peer_overlay);
    if (!hit) return 0;
    normal_valid = query_moving || (hit & 2);
    value = r_u32(other + 8);
    if (value != 0x1777) {
        result = 1;
        flags = r_u32(moving + 0x10);
        if (flags & 4) {
            /* legacy repair: preserve position when the selected query produced no point */
            if (query_moving) {
                value = point.vx; w_u32(moving + 0x20C, value << 16);
                value = point.vy; w_u32(moving + 0x210, value << 16);
                value = point.vz; w_u32(moving + 0x214, value << 16);
            }
            if (normal_valid) {
                value = (uint16)normal.vx; w_u16(moving + 0x364, 0 - value);
                value = (uint16)normal.vy; w_u16(moving + 0x366, 0 - value);
                value = (uint16)normal.vz; w_u16(moving + 0x368, 0 - value);
            }
        } else if (normal_valid) {
            word0 = (uint16)normal.vx | ((uint32)(uint16)normal.vy << 16);
            if (query_moving) {
                word1 = (uint16)normal.vz | ((uint32)(uint16)normal.pad << 16);
                resource_swl_swr(moving + 0x364, word0);
                resource_swl_swr(moving + 0x368, word1);
            } else {
                /* legacy repair: preserve only the unproduced normal padding */
                value = (uint16)normal.vz;
                resource_swl_swr(moving + 0x364, word0);
                w_u16(moving + 0x368, value);
            }
        }
        value = r_u16(data + 0x38);
        if (value & 0x100) {
            w_u16(moving + 0x368, 0); w_u16(moving + 0x366, 0); w_u16(moving + 0x364, 0);
            if (peer_overlay) effect = level2p_sub_8006CD4C(moving, 6, 6, 0x4B, 0x10000, 0x1000, 0x40000, 5, 0);
            else effect = sub_800719C0(moving, 6, 6, 0x4B, 0x10000, 0x1000, 0x40000, 5, 0);
            if (effect) {
                value = r_u32(other + 0xC);
                if (value & 0x10000000) {
                    flags = r_u32(effect + 0x10); w_u32(effect + 0x10, flags | 0x100000);
                }
            }
            if (peer_overlay) {
                level2p_sub_800431A0(moving);
                level2p_sub_80066C64(moving);
            } else {
                sub_80042DF8(moving);
                level_sub_8006B8F0(moving);
            }
            return result;
        }
        value = r_u32(other + 0x10);
        if (value & 0x4000) {
            if (peer_overlay) level2p_sub_800434E8(moving);
            else level_sub_80043140(moving);
            value = random_next();
            count = ((sint32)(value * 3) >> 15) + 2;
            value = random_next();
            smoke_count = ((sint32)(value << 2) >> 15) + 6;
            if (peer_overlay) level2p_sub_8006DF10(moving + 0x20C, 1, count, 0x1E, 0x19, 15, 100, 0x3F4, 0xE0, 0x3E0, 0xFE, 15, 0x10000, 1, smoke_count);
            else level_sub_80073BA8(moving + 0x20C, 1, count, 0x1E, 0x19, 15, 100, 0x3F4, 0xE0, 0x3E0, 0xFE, 15, 0x10000, 1, smoke_count);
        }
        value = r_u32(other + 8);
        if (value == 0x1402) {
            value = random_next();
            sample = ((sint32)value >> 15) + 12;
            if (peer_overlay) multiplayer_play_voice(0, sample, moving, 0x20000, 0, 0x10000, 0x4CCD, 0, 0, 0, 0);
            else level_play_voice(0, sample, moving, 0x20000, 0, 0x10000, 0x4CCD, 0, 0, 0, 0);
        }
        if (peer_overlay) level2p_sub_80066C64(moving);
        else level_sub_8006B8F0(moving);
    }
    flags = r_u32(moving + 0x10);
    if (flags & 4) {
        callback = r_u32(other + 0x37C);
        if (callback) {
            if (peer_overlay) level2p_object_touch_native(callback, other, moving);
            else level_object_touch_native(callback, other, moving);
        }
    }
    return result;
}

uint32 sub_80043E7C(uint32 moving, uint32 other)
{
    FUNCTION_MARKER(0x80043E7C, "LEVEL2P.BIN");
    return contact_response_native(moving, other, 1);
}


uint32 sub_8004F37C(uint32 vector)
{
    uint32 index, slot, flags, alignment, left_first, right_first, left_second, right_second, first, second;
    sint32 center, coordinate;
    FUNCTION_MARKER(0x8004F37C, "LEVEL2P.BIN");
    index = r_u32(0x8008FF38);
    center = r_s16(0x800AAD78);
    coordinate = r_s16(vector);
    if (center - 16 < coordinate && coordinate < center + 16) {
        center = r_s16(0x800AAD78 + 2);
        coordinate = r_s16(vector + 2);
        if (center - 16 < coordinate && coordinate < center + 16) {
            center = r_s16(0x800AAD78 + 4);
            coordinate = r_s16(vector + 4);
            if (center - 16 < coordinate && coordinate < center + 16) return 0;
        }
    }
    if (!r_s16(vector + 8) && !r_s16(vector + 10) && !r_s16(vector + 12)) return 0;
    ++index;
    if ((sint32)index >= 100) index = 0;
    slot = 0x8008FF3C + (index << 7);
    sub_8004F0BC(vector, slot);
    w_u16(slot + 0x26, 0xC0);
    w_u16(slot + 0x28, 7);
    w_u16(slot + 0x2A, 0x1F);
    w_u16(slot + 0x2E, 0xFC);
    flags = r_u32(slot);
    w_u16(slot + 0x24, 0x3E0);
    w_u16(slot + 0x2C, 0x3E0);
    w_u32(0x8008FF38, index);
    w_u32(slot, flags | 7);
    alignment = vector & 3;
    left_first = r_masked_u32((vector + 3) & ~3u, (1u << (((vector + 3) & 3) + 1)) - 1);
    right_first = r_masked_u32(vector & ~3u, (15u << alignment) & 15);
    left_second = r_masked_u32((vector + 7) & ~3u, (1u << (((vector + 7) & 3) + 1)) - 1);
    right_second = r_masked_u32((vector + 4) & ~3u, (15u << alignment) & 15);
    first = alignment ? (right_first >> (alignment * 8)) | (left_first << ((4 - alignment) * 8)) : right_first;
    second = alignment ? (right_second >> (alignment * 8)) | (left_second << ((4 - alignment) * 8)) : right_second;
    w_masked_u32(0x800AAD78, first, 15);
    w_masked_u32(0x800AAD78, first, 15);
    w_masked_u32(0x800AAD78 + 4, second, 15);
    w_masked_u32(0x800AAD78 + 4, second, 15);
    return 1;
}

uint32 actor_reaction_native(uint32 owner, uint32 events, uint32 peer_overlay)
{
    sint16 axis[3];
    uint32 flags, data, value, first, second, third, x, y, z, kind, candidate, nearest, best, matches;
    uint32 distance, projected[3];
    sint32 speed, count, smoke_count, sample;
    flags = r_u32(owner + 0x10);
    data = r_u32(owner + 0x388);
    if (flags & 4) {
        if (!(flags & 8)) {
            w_u32(owner + 0x10, flags | 8);
            w_u32(data + 0x5C, events);
            return 1;
        }
        w_u32(owner + 0x10, flags & 0xFFFFFFF7);
        events = r_u32(data + 0x5C);
        if (flags & 0x20) {
            if (peer_overlay) value = sub_8004F37C(owner + 0x318);
            else value = sub_8004E614(owner + 0x318);
            if (value) {
                x = r_s16(owner + 0x318); z = r_s16(owner + 0x31C);
                w_u32(owner + 0x20C, x << 16);
                y = r_s16(owner + 0x31A);
                w_u32(owner + 0x214, z << 16); w_u32(owner + 0x210, y << 16);
            }
            if (!(r_u16(data + 0x38) & 0x200)) {
                value = random_next(); count = ((sint32)(value * 3) >> 15) + 2;
                value = random_next(); smoke_count = ((sint32)(value << 2) >> 15) + 6;
                if (peer_overlay) level2p_sub_8006DF10(owner + 0x20C, 1, count, 0x1E, 0x19, 15, 100, 0x3F4, 0xE0, 0x3E0, 0xFE, 15, 0x10000, 1, smoke_count);
                else level_sub_80073BA8(owner + 0x20C, 1, count, 0x1E, 0x19, 15, 100, 0x3F4, 0xE0, 0x3E0, 0xFE, 15, 0x10000, 1, smoke_count);
            }
        }
    }
    if (!(events & 3) && !(r_u16(data + 0x38) & 0x200)) goto finish;
    flags = r_u16(data + 0x38);
    flags |= 2;
    w_u16(data + 0x38, flags);
    if ((flags & 4) && (events & 1)) {
        value = r_u32(owner + 0xC);
        w_u32(owner + 0xC, value & 0xFFFFFF7F);
    } else if ((r_u32(data + 0x38) & 0x208) && !((flags = r_u16(data + 0x38)) & 0x400)) {
        if (!(flags & 0x800)) {
            speed = r_s32(owner + 0x200);
            speed -= speed / 3;
            w_u32(owner + 0x200, speed);
            if (speed < 0) w_u32(owner + 0x200, 0);
            if (events & 1) {
                first = r_u32(owner + 0x210); second = r_u32(owner + 0x21C); third = r_u32(data + 0x34);
                value = first + second + third;
                first = r_u32(owner + 0x1F4); second = r_u32(owner + 0x208);
                value += first;
                if ((sint32)second < (sint32)value) {
                    flags = r_u16(data + 0x38);
                    w_u16(data + 0x38, (flags & 0xFFF6) | 0x400);
                    w_u32(owner + 0x284, 1);
                    flags = r_u32(owner + 0xC);
                    w_u32(owner + 0x21C, 0); w_u32(owner + 0x228, 0);
                    w_u32(owner + 0xC, (flags & 0xFFFFFF7F) | 0x28);
                    w_u32(data + 0x74, 0);
                    if (r_s32(owner + 0x200) < 0x1E0000) {
                        w_u32(data + 0x80, 0x1E0000); w_u32(owner + 0x200, 0x1E0000);
                    }
                }
            }
        }
        kind = r_u32(owner + 8);
        value = random_next();
        if (kind == 0x13F3) {
            sample = ((sint32)(value << 1) >> 15) + 7;
            if (peer_overlay) multiplayer_play_voice(1, sample, owner, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 0, 0);
            else level_play_voice(1, sample, owner, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 0, 0);
        } else {
            sample = (sint32)(value * 7) >> 15;
            if (peer_overlay) multiplayer_play_voice(0, sample, owner, 0x30000, 0, 0x10000, 0x7FFF, 0, 0, 3, 0);
            else level_play_voice(0, sample, owner, 0x30000, 0, 0x10000, 0x7FFF, 0, 0, 3, 0);
        }
        if (!(r_u16(data + 0x38) & 0x800)) {
            w_u32(data + 0x34, 0xA0000);
            value = r_u32(owner + 0x21C);
            w_u32(owner + 0x21C, (sint32)value >> 2);
        }
    }
    if ((r_u16(data + 0x38) & 0x10) && (events & 1)) {
        value = r_u32(data); w_u16(value + 0x4A4, 0);
        value = r_u32(data); w_u16(value + 0x4A6, 0xFF9C);
        value = r_u32(data); w_u16(value + 0x4A8, 0);
    }
    if (!(r_u16(data + 0x38) & 0x200)) goto finish;
    if (!(r_u32(owner + 0xC) & 0x80)) {
        value = r_u32(data + 0x80);
        w_u32(owner + 0x200, value);
    }
    flags = r_u16(data + 0x38);
    if (!(flags & 0x800)) {
        if (flags & 0x400) {
            speed = r_s32(owner + 0x200);
            speed -= speed >> 1;
            w_u32(owner + 0x200, speed);
            if (speed < 0) w_u32(owner + 0x200, 0);
            if (r_u16(data + 0x38) & 0x4000) {
                candidate = r_u32(peer_overlay ? 0x80099434 : 0x8009D64C);
                nearest = 0; best = 0x7FFFFFFF; matches = 0;
                while (candidate) {
                    kind = r_u32(candidate + 8);
                    if ((kind == 0x1402 || kind == 0x1405) && !(r_u32(candidate + 0xC) & 0x20080000)) {
                        if (peer_overlay) distance = sub_800517E8(owner, candidate);
                        else distance = sub_80050658(owner, candidate);
                        if (distance < 0x4B0) {
                            flags = r_u32(candidate + 0x3C);
                            ++matches;
                            w_u32(candidate + 0x3C, flags | 0x40);
                            if (!nearest || distance < best) { nearest = candidate; best = distance; }
                        }
                    }
                    candidate = r_u32(candidate + 4);
                }
                if (nearest) {
                    kind = r_u32(nearest + 8);
                    if (kind == 0x1405 || (matches & 0xFF) >= 3 || best < 1000) {
                        value = (kind != 0x1405 && (matches & 0xFF) >= 3) ? 0x20 : 0x80;
                        flags = r_u32(nearest + 0x3C);
                        w_u32(nearest + 0x3C, flags | value);
                        if (peer_overlay) sub_8004D148(owner, 0xFFFF, 7, -1, -1);
                        else sub_8004C64C(owner, 0xFFFF, 7, -1, -1);
                    }
                }
                flags = r_u16(data + 0x38);
                w_u16(data + 0x38, flags & 0xBFFF);
            }
        } else if (events & 2) {
            speed = r_s32(owner + 0x200);
            speed -= speed / 3;
            w_u32(owner + 0x200, speed);
            if (speed < 0) w_u32(owner + 0x200, 0);
        }
        first = r_u32(data + 0x74); second = r_u32(data + 0x78);
        w_u32(data + 0x74, (sint32)first >> 1); w_u32(data + 0x78, (sint32)second >> 1);
    }
    x = r_u16(owner + 0x344);
    axis[1] = 0; axis[0] = (sint16)x;
    z = r_u16(owner + 0x350); axis[2] = (sint16)z;
    xport_gte_write_control(0, x);
    /* approved legacy repair: define only the private matrix row R21 */
    xport_gte_write_control(1, z);
    x = r_u16(owner + 0x364); y = r_u16(owner + 0x366); z = r_u16(owner + 0x368);
    xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
    xport_gte_execute(0x41E012);
    value = xport_gte_read_data(25);
    xport_gte_write_data(8, 0 - (uint32)((sint32)value >> 17));
    x = r_u16(owner + 0x364); y = r_u16(owner + 0x366); z = r_u16(owner + 0x368);
    xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
    xport_gte_execute(0x198003D);
    projected[0] = xport_gte_read_data(9); projected[1] = xport_gte_read_data(10); projected[2] = xport_gte_read_data(11);
    first = (uint16)axis[0]; second = (uint16)projected[0]; third = (uint16)axis[2]; value = (uint16)projected[2];
    axis[0] = (sint16)(first + second); axis[2] = (sint16)(third + value);
    vector_angles_refs_native(xport_host_ref(axis), owner + 0x228, owner + 0x22C);
    first = r_u32(owner + 0x228);
    w_u32(owner + 0x230, 0);
    second = r_u32(data + 0x68);
    if ((sint32)(first ^ second) >= 0) {
        value = r_u32(data + 0x74); w_u32(data + 0x74, 0 - value);
    }
    first = r_u32(owner + 0x22C); second = r_u32(data + 0x6C);
    if ((sint32)(first ^ second) >= 0) {
        value = r_u32(data + 0x78); w_u32(data + 0x78, 0 - value);
    }
    first = r_u32(data + 0x74);
    if (!first && !r_u32(data + 0x78)) {
        first = r_u32(owner + 0x228); second = r_u32(owner + 0x22C); third = r_u32(owner + 0x230);
        w_u32(data + 0x68, first); w_u32(data + 0x6C, second); w_u32(data + 0x70, third);
    }
    if (r_s32(owner + 0x228) > 0) {
        value = r_u32(owner + 0x21C);
        if ((sint32)value < 0) value = 0 - value;
        w_u32(owner + 0x21C, value);
    }
finish:
    flags = r_u16(data + 0x38);
    if (flags & 0x40) return 1;
    if (flags & 0x100) {
        if (peer_overlay) level2p_sub_8006CD4C(owner, 10, 12, 0x82, 0x10000, 0x1000, 0x40000, 5, 0);
        else sub_800719C0(owner, 10, 12, 0x82, 0x10000, 0x1000, 0x40000, 5, 0);
        value = random_next(); count = ((sint32)(value * 5) >> 15) + 15;
        if (peer_overlay) level2p_sub_8006DF10(owner + 0x20C, 5, count, 0x28, 0x19, 0x50, 0x1E, 0x3FF, 0x3F, 0x3E0, 0xFF, 1, 0x17FFF, 0, 0);
        else level_sub_80073BA8(owner + 0x20C, 5, count, 0x28, 0x19, 0x50, 0x1E, 0x3FF, 0x3F, 0x3E0, 0xFF, 1, 0x17FFF, 0, 0);
        if (peer_overlay) level2p_sub_800431A0(owner);
        else sub_80042DF8(owner);
    } else {
        if (peer_overlay) level2p_sub_800434E8(owner);
        else level_sub_80043140(owner);
    }
    value = random_next();
    value = (((value & 0x3FF) - 0x200) << 16) + 0x8000000;
    first = r_u32(owner + 0x22C);
    value += first;
    w_u32(owner + 0x22C, value);
    if ((sint32)value > 0x10000000) w_u32(owner + 0x22C, value - 0x10000000);
    if (peer_overlay) level2p_sub_80066C64(owner);
    else level_sub_8006B8F0(owner);
    return 1;
}

uint32 sub_8004362C(uint32 owner, uint32 events)
{
    FUNCTION_MARKER(0x8004362C, "LEVEL2P.BIN");
    return actor_reaction_native(owner, events, 1);
}

void sub_8004EBE8(uint32 first_radius, uint32 second_radius, uint32 vector)
{
    sint32 a, b, c, min_a, max_a, min_b, max_b, span_a, span_b;
    uint32 first_center, second_center, first_high, first_low, second_high, second_low, radius, value;
    FUNCTION_MARKER(0x8004EBE8, "LEVEL2P.BIN");
    a = r_s16(vector + 0x18);
    b = r_s16(vector + 0x10);
    c = r_s16(vector + 0x20);
    min_a = b < a ? b : a;
    if (c < min_a) min_a = c;
    max_a = b < a ? a : b;
    if (max_a < c) max_a = c;
    a = r_s16(vector + 0x1c);
    b = r_s16(vector + 0x14);
    c = r_s16(vector + 0x24);
    min_b = b < a ? b : a;
    if (c < min_b) min_b = c;
    max_b = b < a ? a : b;
    if (max_b < c) max_b = c;
    span_a = max_a - min_a;
    if (span_a < 0) span_a = -span_a;
    span_b = max_b - min_b;
    if (span_b < 0) span_b = -span_b;
    second_center = (uint32)(sint32)r_s16(vector + 0x4);
    first_center = (uint32)(sint32)r_s16(vector + 0x0);
    second_high = second_center + second_radius;
    first_high = first_center + first_radius;
    first_low = first_center - first_radius;
    second_low = second_center - second_radius;
    if (span_a < (sint32)(first_radius << 1)) first_radius = (uint32)(span_a >> 1);
    if (span_b < (sint32)(second_radius << 1)) second_radius = (uint32)(span_b >> 1);
    radius = (sint32)second_radius < (sint32)first_radius ? second_radius : first_radius;
    if (max_b < (sint32)second_high) {
        if ((sint32)second_low < min_b) value = (uint32)min_b + radius;
        else value = r_u16(vector + 0x4) - (second_high - (uint32)max_b);
        w_u16(vector + 0x4, value);
    } else if ((sint32)second_low < min_b) {
        value = r_u16(vector + 0x4) - (second_low - (uint32)min_b);
        w_u16(vector + 0x4, value);
    }
    if (max_a < (sint32)first_high) {
        if ((sint32)first_low < min_a) value = (uint32)min_a + radius;
        else value = r_u16(vector + 0x0) - (first_high - (uint32)max_a);
        w_u16(vector + 0x0, value);
    } else if ((sint32)first_low < min_a) {
        value = r_u16(vector + 0x0) - (first_low - (uint32)min_a);
        w_u16(vector + 0x0, value);
    }
}

void sub_8004ED84(uint32 first_radius, uint32 second_radius, uint32 vector)
{
    sint32 a, b, c, min_a, max_a, min_b, max_b, span_a, span_b;
    uint32 first_center, second_center, first_high, first_low, second_high, second_low, radius, value;
    FUNCTION_MARKER(0x8004ED84, "LEVEL2P.BIN");
    a = r_s16(vector + 0x1a);
    b = r_s16(vector + 0x12);
    c = r_s16(vector + 0x22);
    min_a = b < a ? b : a;
    if (c < min_a) min_a = c;
    max_a = b < a ? a : b;
    if (max_a < c) max_a = c;
    a = r_s16(vector + 0x1c);
    b = r_s16(vector + 0x14);
    c = r_s16(vector + 0x24);
    min_b = b < a ? b : a;
    if (c < min_b) min_b = c;
    max_b = b < a ? a : b;
    if (max_b < c) max_b = c;
    span_a = max_a - min_a;
    if (span_a < 0) span_a = -span_a;
    span_b = max_b - min_b;
    if (span_b < 0) span_b = -span_b;
    second_center = (uint32)(sint32)r_s16(vector + 0x2);
    first_center = (uint32)(sint32)r_s16(vector + 0x4);
    second_high = second_center + second_radius;
    first_high = first_center + first_radius;
    first_low = first_center - first_radius;
    second_low = second_center - second_radius;
    if (span_b < (sint32)(first_radius << 1)) first_radius = (uint32)(span_b >> 1);
    if (span_a < (sint32)(second_radius << 1)) second_radius = (uint32)(span_a >> 1);
    radius = (sint32)second_radius < (sint32)first_radius ? second_radius : first_radius;
    if (max_a < (sint32)second_high) {
        if ((sint32)second_low < min_a) value = (uint32)min_a + radius;
        else value = r_u16(vector + 0x2) - (second_high - (uint32)max_a);
        w_u16(vector + 0x2, value);
    } else if ((sint32)second_low < min_a) {
        value = r_u16(vector + 0x2) - (second_low - (uint32)min_a);
        w_u16(vector + 0x2, value);
    }
    if (max_b < (sint32)first_high) {
        if ((sint32)first_low < min_b) value = (uint32)min_b + radius;
        else value = r_u16(vector + 0x4) - (first_high - (uint32)max_b);
        w_u16(vector + 0x4, value);
    } else if ((sint32)first_low < min_b) {
        value = r_u16(vector + 0x4) - (first_low - (uint32)min_b);
        w_u16(vector + 0x4, value);
    }
}

void sub_8004EF20(uint32 first_radius, uint32 second_radius, uint32 vector)
{
    sint32 a, b, c, min_a, max_a, min_b, max_b, span_a, span_b;
    uint32 first_center, second_center, first_high, first_low, second_high, second_low, radius, value;
    FUNCTION_MARKER(0x8004EF20, "LEVEL2P.BIN");
    a = r_s16(vector + 0x18);
    b = r_s16(vector + 0x10);
    c = r_s16(vector + 0x20);
    min_a = b < a ? b : a;
    if (c < min_a) min_a = c;
    max_a = b < a ? a : b;
    if (max_a < c) max_a = c;
    a = r_s16(vector + 0x1a);
    b = r_s16(vector + 0x12);
    c = r_s16(vector + 0x22);
    min_b = b < a ? b : a;
    if (c < min_b) min_b = c;
    max_b = b < a ? a : b;
    if (max_b < c) max_b = c;
    span_a = max_a - min_a;
    if (span_a < 0) span_a = -span_a;
    span_b = max_b - min_b;
    if (span_b < 0) span_b = -span_b;
    second_center = (uint32)(sint32)r_s16(vector + 0x2);
    first_center = (uint32)(sint32)r_s16(vector + 0x0);
    second_high = second_center + second_radius;
    first_high = first_center + first_radius;
    first_low = first_center - first_radius;
    second_low = second_center - second_radius;
    if (span_a < (sint32)(first_radius << 1)) first_radius = (uint32)(span_a >> 1);
    if (span_b < (sint32)(second_radius << 1)) second_radius = (uint32)(span_b >> 1);
    radius = (sint32)second_radius < (sint32)first_radius ? second_radius : first_radius;
    if (max_b < (sint32)second_high) {
        if ((sint32)second_low < min_b) value = (uint32)min_b + radius;
        else value = r_u16(vector + 0x2) - (second_high - (uint32)max_b);
        w_u16(vector + 0x2, value);
    } else if ((sint32)second_low < min_b) {
        value = r_u16(vector + 0x2) - (second_low - (uint32)min_b);
        w_u16(vector + 0x2, value);
    }
    if (max_a < (sint32)first_high) {
        if ((sint32)first_low < min_a) value = (uint32)min_a + radius;
        else value = r_u16(vector + 0x0) - (first_high - (uint32)max_a);
        w_u16(vector + 0x0, value);
    } else if ((sint32)first_low < min_a) {
        value = r_u16(vector + 0x0) - (first_low - (uint32)min_a);
        w_u16(vector + 0x0, value);
    }
}

uint32 sub_8004F0BC(uint32 vector, uint32 output)
{
    SVECTOR angles = {0};
    VECTOR translation = {0};
    MATRIX matrix = {0};
    PsxGteContext context;
    uint32 radius, value, length, square_x, square_z, vertex, offset;
    uint32 vertex_x, vertex_y, vertex_z;
    sint32 x, y, z, maximum;
    FUNCTION_MARKER(0x8004F0BC, "LEVEL2P.BIN");
    value = random_next();
    radius = (uint32)((sint32)(value << 2) >> 15) + 5;
    z = r_s16(vector + 12);
    y = r_s16(vector + 10);
    if (z < 0) z = -z;
    x = r_s16(vector + 8);
    if (y < 0) y = -y;
    if (x < 0) x = -x;
    maximum = x < z ? z : x;
    if (maximum < y) sub_8004EBE8(radius, radius, vector);
    else if (z < x) sub_8004ED84(radius, radius, vector);
    else sub_8004EF20(radius, radius, vector);
    value = 0u - radius;
    w_u16(output + 0x14, value);
    w_u16(output + 4, value);
    w_u16(output + 0xE, value);
    w_u16(output + 6, value);
    w_u16(output + 0x1C, radius);
    w_u16(output + 0xC, radius);
    w_u16(output + 0x1E, radius);
    w_u16(output + 0x16, radius);
    w_u16(output + 0x20, 0);
    w_u16(output + 0x18, 0);
    w_u16(output + 0x10, 0);
    w_u16(output + 8, 0);
    x = r_s16(vector + 8);
    z = r_s16(vector + 12);
    angles.vy = (sint16)((uint32)ratan2(x, z) + 0x800);
    z = r_s16(vector + 12);
    x = r_s16(vector + 8);
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, x);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);
    y = r_s16(vector + 10);
    square_x = xport_gte_read_data(25);
    (void)xport_gte_read_data(26);
    square_z = xport_gte_read_data(27);
    length = SquareRoot0PSX(square_x + square_z, 0x8003440C);
    angles.vx = (sint16)((uint32)ratan2(y, (sint32)length) + 0x1000);
    translation.vx = r_s16(vector);
    translation.vy = r_s16(vector + 2);
    translation.vz = r_s16(vector + 4);
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&context);
    TransMatrix(&matrix, &translation);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    for (offset = 4; offset < 0x24; offset += 8) {
        vertex = output + offset;
        xport_gte_write_data(0, r_u32(vertex));
        xport_gte_write_data(1, r_u32(vertex + 4));
        xport_gte_execute(0x480012);
        vertex_x = xport_gte_read_data(9);
        vertex_y = xport_gte_read_data(10);
        vertex_z = xport_gte_read_data(11);
        w_u16(vertex, vertex_x);
        w_u16(vertex + 2, vertex_y);
        w_u16(vertex + 4, vertex_z);
    }
    return 1;
}

uint32 sub_8004F500(uint32 x, uint32 y, uint32 width, uint32 height, uint32 border, uint32 red, uint32 green, uint32 blue, uint32 count, uint32 blend, uint32 mask)
{
    uint32 index = 0, base = 0x80093140, row, buffer, packet;
    FUNCTION_MARKER(0x8004F500, "LEVEL2P.BIN");
    blend &= 0xFF;
    while (r_u8(base + 0x1E3)) { base += 0x1EC; ++index; }
    w_u16(base + 0x1E0, count);
    w_u8(base + 0x1E2, border);
    for (row = 0; row < 10; ++row) {
        for (buffer = 0; buffer < 2; ++buffer) {
            packet = base + row * 0x30 + buffer * 0x18;
            w_u8(packet + 3, 5);
            w_u8(packet + 7, 0x2A);
        }
    }
    sub_8004F928(index, x, y);
    sub_8004FB74(index, width, height);
    sub_8004FF84(index, red, green, blue);
    w_u8(base + 0x1E4, blend);
    w_u32(base + 0x1E8, mask);
    w_u8(base + 0x1E3, 1);
    return index;
}

void sub_8004F664(uint32 owner, uint32 channel)
{
    uint32 limit, cursor, kind, buffer_offset, base, packet, index, multiplier, count;
    uint32 pointer, header, tag, old_cursor;
    uint16 page;
    DR_MODE *draw_mode;
    FUNCTION_MARKER(0x8004F664, "LEVEL2P.BIN");
    kind = r_u32(owner + 0x221C);
    cursor = sub_8005365C(kind, &limit);
    buffer_offset = kind * 24;
    limit -= 12;
    for (base = 0x80093140; base < 0x80093140 + 0x114C; base += 0x1EC) {
        if (!r_u8(base + 0x1E3)) continue;
        if (!(r_u32(base + 0x1E8) & (1u << (channel & 31)))) continue;
        if (limit < cursor) { sub_8005367C(limit); break; }
        multiplier = r_u8(base + 0x1E2) ? 5 : 1;
        count = r_u16(base + 0x1E0) * multiplier;
        for (index = 0; index < count; ++index) {
            packet = base + buffer_offset + index * 0x30;
            pointer = r_u32(owner + 0x2218);
            header = r_u32(packet);
            tag = r_u32(pointer);
            w_u32(packet, (header & 0xFF000000) | (tag & 0xFFFFFF));
            pointer = r_u32(owner + 0x2218);
            tag = r_u32(pointer);
            w_u32(pointer, (tag & 0xFF000000) | (packet & 0xFFFFFF));
            count = r_u16(base + 0x1E0) * multiplier;
        }
        page = GetTPage(0, r_u8(base + 0x1E4), 0, 0);
        draw_mode = (DR_MODE *)psx_addr(cursor, sizeof(*draw_mode));
        SetDrawMode(draw_mode, 1, 0, page, 0);
        pointer = r_u32(owner + 0x2218);
        header = r_u32(cursor);
        tag = r_u32(pointer);
        w_u32(cursor, (header & 0xFF000000) | (tag & 0xFFFFFF));
        pointer = r_u32(owner + 0x2218);
        tag = r_u32(pointer);
        old_cursor = cursor;
        cursor += 12;
        w_u32(pointer, (tag & 0xFF000000) | (old_cursor & 0xFFFFFF));
    }
    sub_8005367C(cursor);
}

void sub_8004F900(uint32 index)
{
    FUNCTION_MARKER(0x8004F900, "LEVEL2P.BIN");
    w_u8(0x80093140 + index * 0x1EC + 0x1E3, 0);
}

void sub_8004F928(uint32 index, uint32 x, uint32 y)
{
    uint32 base, buffer, packet, count, item, expanded, delta_x, delta_y, value;
    FUNCTION_MARKER(0x8004F928, "LEVEL2P.BIN");
    base = 0x80093140 + index * 0x1EC;
    for (buffer = 0; buffer < 2; ++buffer)
    {
        packet = base + buffer * 0x18;
        delta_x = x - (uint32)r_s16(packet + 8);
        delta_y = y - (uint32)r_s16(packet + 10);
        expanded = r_u8(base + 0x1E2) != 0;
        count = r_u16(base + 0x1E0) * (expanded ? 5 : 1);
        item = 0;
        if (!count) continue;
        do
        {
            packet = base + buffer * 0x18 + item * 0x30;
            value = r_u16(packet + 8); w_u16(packet + 8, value + delta_x);
            value = r_u16(packet + 10); w_u16(packet + 10, value + delta_y);
            value = r_u16(packet + 12); w_u16(packet + 12, value + delta_x);
            value = r_u16(packet + 14); w_u16(packet + 14, value + delta_y);
            value = r_u16(packet + 16); w_u16(packet + 16, value + delta_x);
            value = r_u16(packet + 18); w_u16(packet + 18, value + delta_y);
            value = r_u16(packet + 20); w_u16(packet + 20, value + delta_x);
            value = r_u16(packet + 22); w_u16(packet + 22, value + delta_y);
            count = r_u16(base + 0x1E0) * (expanded ? 5 : 1); ++item;
        } while ((sint32)item < (sint32)count);
    }
}

void sub_8004FB74(uint32 index, uint32 width, uint32 height)
{
    uint32 base, border, buffer, item, count, packet, origin, value, stage;
    uint32 x, y, right, bottom, left_outer, top_outer, right_outer, bottom_outer;
    FUNCTION_MARKER(0x8004FB74, "LEVEL2P.BIN");
    base = 0x80093140 + index * 0x1EC; border = r_u8(base + 0x1E2);
    if (!border)
    {
        for (buffer = 0; buffer < 2; ++buffer)
        {
            origin = base + buffer * 0x18; item = 0; count = r_u16(base + 0x1E0);
            if (!count) continue;
            do
            {
                packet = origin + item * 0x30;
                value = r_u16(origin + 8); w_u16(packet + 8, value);
                value = r_u16(origin + 10); w_u16(packet + 10, value);
                value = r_u16(origin + 8); w_u16(packet + 12, value + width);
                value = r_u16(origin + 10); w_u16(packet + 14, value);
                value = r_u16(origin + 8); w_u16(packet + 16, value);
                value = r_u16(origin + 10); w_u16(packet + 18, value + height);
                value = r_u16(origin + 8); w_u16(packet + 20, value + width);
                value = r_u16(origin + 10); w_u16(packet + 22, value + height);
                count = r_u16(base + 0x1E0); ++item;
            } while ((sint32)item < (sint32)count);
        }
        return;
    }
    x = (uint32)r_s16(base + 8); y = (uint32)r_s16(base + 10);
    left_outer = x - border * 2; top_outer = y - border;
    right = x + width; right_outer = right + border * 2;
    bottom = y + height; bottom_outer = bottom + border;
    for (buffer = 0; buffer < 2; ++buffer)
    {
        item = 0; count = r_u16(base + 0x1E0);
        for (stage = 0; stage < 5; ++stage)
        {
            /* reload before the second group only after a nonempty first group */
            if (stage >= 2 || (stage == 1 && item != 0)) count = r_u16(base + 0x1E0);
            if ((sint32)item >= (sint32)(count * (stage + 1))) continue;
            do
            {
                packet = base + buffer * 0x18 + item * 0x30;
                if (stage == 0)
                {
                    w_u16(packet + 8, x); w_u16(packet + 10, y); w_u16(packet + 12, right); w_u16(packet + 14, y);
                    w_u16(packet + 16, x); w_u16(packet + 18, bottom); w_u16(packet + 20, right); w_u16(packet + 22, bottom);
                }
                else if (stage == 1)
                {
                    w_u16(packet + 8, left_outer); w_u16(packet + 10, top_outer); w_u16(packet + 12, right_outer); w_u16(packet + 14, top_outer);
                    w_u16(packet + 16, x); w_u16(packet + 18, y); w_u16(packet + 20, right); w_u16(packet + 22, y);
                }
                else if (stage == 2)
                {
                    w_u16(packet + 8, left_outer); w_u16(packet + 10, top_outer); w_u16(packet + 12, x); w_u16(packet + 14, y);
                    w_u16(packet + 16, left_outer); w_u16(packet + 18, bottom_outer); w_u16(packet + 20, x); w_u16(packet + 22, bottom);
                }
                else if (stage == 3)
                {
                    w_u16(packet + 8, right); w_u16(packet + 10, y); w_u16(packet + 12, right_outer); w_u16(packet + 14, top_outer);
                    w_u16(packet + 16, right); w_u16(packet + 18, bottom); w_u16(packet + 20, right_outer); w_u16(packet + 22, bottom_outer);
                }
                else
                {
                    w_u16(packet + 8, x); w_u16(packet + 10, bottom); w_u16(packet + 12, right); w_u16(packet + 14, bottom);
                    w_u16(packet + 16, left_outer); w_u16(packet + 18, bottom_outer); w_u16(packet + 20, right_outer); w_u16(packet + 22, bottom_outer);
                }
                count = r_u16(base + 0x1E0); ++item;
            } while ((sint32)item < (sint32)(count * (stage + 1)));
        }
    }
}

void sub_8004FF84(uint32 index, uint32 red, uint32 green, uint32 blue)
{
    uint32 base, border, count, item = 0, buffer, stage, packet, r, g, b;
    FUNCTION_MARKER(0x8004FF84, "LEVEL2P.BIN");
    base = 0x80093140 + index * 0x1EC; border = r_u8(base + 0x1E2);
    w_u8(base + 0x1E5, red); w_u8(base + 0x1E6, green); w_u8(base + 0x1E7, blue);
    count = r_u16(base + 0x1E0);
    if (count)
    {
        do
        {
            for (buffer = 0; buffer < 2; ++buffer)
            {
                packet = base + item * 0x30 + buffer * 0x18;
                w_u8(packet + 4, red); w_u8(packet + 5, green); w_u8(packet + 6, blue);
            }
            count = r_u16(base + 0x1E0); ++item;
        } while ((sint32)item < (sint32)count);
    }
    if (!border) return;
    for (stage = 0; stage < 2; ++stage)
    {
        r = (uint32)((sint32)red >> 1); g = (uint32)((sint32)green >> 1); b = (uint32)((sint32)blue >> 1);
        if (!stage) { r += red; g += green; b += blue; }
        count = r_u16(base + 0x1E0) * (stage ? 5 : 3);
        if ((sint32)item >= (sint32)count) continue;
        do
        {
            for (buffer = 0; buffer < 2; ++buffer)
            {
                packet = base + item * 0x30 + buffer * 0x18;
                w_u8(packet + 4, r); w_u8(packet + 5, g); w_u8(packet + 6, b);
            }
            count = r_u16(base + 0x1E0) * (stage ? 5 : 3); ++item;
        } while ((sint32)item < (sint32)count);
    }
}

static void fade_step_rgb(uint32 data)
{
    uint32 red, green, blue, red_step, green_step, blue_step;
    red = r_u8(data + 0x18); red_step = r_u8(data + 0x10);
    green_step = r_u8(data + 0x12); blue_step = r_u8(data + 0x14);
    w_u8(data + 0x18, red + red_step);
    green = r_u8(data + 0x19); blue = r_u8(data + 0x1A);
    w_u8(data + 0x19, green + green_step); w_u8(data + 0x1A, blue + blue_step);
}

static void fade_copy_rgb(uint32 data, uint32 stride, uint32 start, uint32 buffers)
{
    uint32 buffer, channel, index, value;
    for (buffer = 0; buffer < buffers; ++buffer)
        for (channel = 0; channel < 3; ++channel)
        {
            index = r_u32(0x80098B88);
            if (buffer) index = 1 - index;
            value = r_u8(data + 0x18 + channel);
            w_u8(data + index * stride + start + channel, value);
        }
}

void sub_800501F0(uint32 owner)
{
    uint32 data, value, decrement;
    FUNCTION_MARKER(0x800501F0, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388); value = r_u32(data + 4); decrement = value - 1;
    if ((sint32)value > 0)
    {
        w_u32(data + 4, decrement);
        if (!decrement && (r_u32(data) & 1)) w_u32(owner + 0x370, 0x800503D8);
        return;
    }
    if (r_s32(data + 8) > 0)
    {
        if (r_u32(data) & 1) fade_step_rgb(data);
        if (r_u32(data) & 4)
        {
            value = r_u32(data + 0x6C); decrement = r_u32(data + 0x70); value -= decrement;
            w_u32(data + 0x6C, value);
            if ((sint32)value < 0) value = 0;
            w_u32(data + 0x6C, value);
        }
        w_u32(data + 8, r_u32(data + 8) - 1);
        return;
    }
    fade_copy_rgb(data, 40, 0x20, 2);
    value = r_u32(data + 12);
    if ((sint32)value > 0) w_u32(data + 12, value - 1);
    else level2p_sub_80066C64(owner);
}

uint32 sub_800504E0(void)
{
    uint32 candidate;
    FUNCTION_MARKER(0x800504E0, "LEVEL2P.BIN");
    candidate = r_u32(0x80099434);
    while (candidate)
    {
        if (r_u32(candidate + 8) == 0x32) return candidate;
        candidate = r_u32(candidate + 4);
    }
    return 0;
}

uint32 sub_80050528(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 red, uint32 green, uint32 blue, uint32 target_red, uint32 target_green, uint32 target_blue, uint32 rectangle)
{
    uint32 owner, data, first, second, value, offset;
    POLY_FT4 *first_packet, *second_packet;
    sint32 divisor, red_step, green_step, blue_step;
    FUNCTION_MARKER(0x80050528, "LEVEL2P.BIN");
    red = (uint8)red; green = (uint8)green; blue = (uint8)blue;
    target_red = (uint8)target_red; target_green = (uint8)target_green; target_blue = (uint8)target_blue;
    owner = level2p_sub_80066934(0, 0x74, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner) return 0;
    w_u32(owner + 8, 0x32); w_u32(owner + 12, 0x20000); w_u32(owner + 16, 0x203);
    w_u32(owner + 20, 0); w_u32(owner + 0x36C, 0x800501F0);
    data = r_u32(owner + 0x388);
    if (delay) w_u32(owner + 0x370, 0);
    else if (flags & 1) w_u32(owner + 0x370, 0x800503D8);
    w_u32(owner + 0x384, 0x800653D8); w_u32(owner + 0x374, 0); w_u32(owner + 0x378, 0);
    if (!(flags & 0x18)) flags |= 0x18;
    divisor = (sint16)duration;
    if (!divisor)
    {
        draft_fail_fast("Original fade division BREAK 0x1C00", 0x80050648);
    }
    /* byte differences cannot reach the original INT_MIN divided by -1 trap */
    red_step = ((sint32)target_red - (sint32)red) / divisor;
    green_step = ((sint32)target_green - (sint32)green) / divisor;
    blue_step = ((sint32)target_blue - (sint32)blue) / divisor;
    w_u32(data, flags); w_u32(data + 4, delay); w_u32(data + 8, duration); w_u32(data + 12, hold);
    w_u8(data + 0x18, red); w_u8(data + 0x19, green); w_u8(data + 0x1A, blue);
    w_u16(data + 0x10, red_step); w_u16(data + 0x12, green_step); w_u16(data + 0x14, blue_step);
    if (flags & 4)
    {
        w_u32(data + 0x6C, 0x300000); w_u32(data + 0x70, 0x300000 / duration);
    }
    else { w_u32(data + 0x6C, 0); w_u32(data + 0x70, 0); }
    first_packet = psx_addr(data + 0x1C, sizeof(*first_packet));
    SetPolyFT4(first_packet);
    second_packet = psx_addr(data + 0x44, sizeof(*second_packet));
    SetPolyFT4(second_packet);
    w_u8(data + 0x20, red); w_u8(data + 0x21, green); w_u8(data + 0x22, blue);
    w_u8(data + 0x48, red); w_u8(data + 0x49, green); w_u8(data + 0x4A, blue);
    w_u8(data + 0x28, 0xFC); w_u8(data + 0x29, 0); w_u8(data + 0x30, 0xFF); w_u8(data + 0x31, 0);
    w_u8(data + 0x38, 0xFC); w_u8(data + 0x39, 3); w_u8(data + 0x40, 0xFF); w_u8(data + 0x41, 3);
    w_u8(data + 0x50, 0xFC); w_u8(data + 0x51, 0); w_u8(data + 0x58, 0xFF); w_u8(data + 0x59, 0);
    w_u8(data + 0x60, 0xFC); w_u8(data + 0x61, 3); w_u8(data + 0x68, 0xFF); w_u8(data + 0x69, 3);
    value = GetTPage(0, 1, 0x3C0, 0); w_u16(data + 0x32, value);
    value = GetTPage(0, 1, 0x3C0, 0); w_u16(data + 0x5A, value);
    /* the alternate zero-blend block is unreachable after the original constant 3 */
    SetSemiTrans(first_packet, 1);
    SetSemiTrans(second_packet, 1);
    first = r_u16(data + 0x32); second = r_u16(data + 0x5A);
    w_u16(data + 0x32, (first & 0xFF9F) | 0x40); w_u16(data + 0x5A, (second & 0xFF9F) | 0x40);
    value = GetClut(0x3E0, 0xFD); w_u16(data + 0x2A, value);
    value = GetClut(0x3E0, 0xFD); w_u16(data + 0x52, value);
    for (offset = 0; offset < 0x50; offset += 0x28)
    {
        if (rectangle)
        {
            value = r_u16(rectangle); w_u16(data + offset + 0x24, value);
            value = r_u16(rectangle + 2); w_u16(data + offset + 0x26, value);
            first = r_u16(rectangle); second = r_u16(rectangle + 4); w_u16(data + offset + 0x2C, first + second);
            value = r_u16(rectangle + 2); w_u16(data + offset + 0x2E, value);
            value = r_u16(rectangle); w_u16(data + offset + 0x34, value);
            first = r_u16(rectangle + 2); second = r_u16(rectangle + 6); w_u16(data + offset + 0x36, first + second);
            first = r_u16(rectangle); second = r_u16(rectangle + 4); w_u16(data + offset + 0x3C, first + second);
            first = r_u16(rectangle + 2); second = r_u16(rectangle + 6); w_u16(data + offset + 0x3E, first + second);
        }
        else
        {
            w_u16(data + offset + 0x24, 0); w_u16(data + offset + 0x26, 0);
            w_u16(data + offset + 0x2C, 0); w_u16(data + offset + 0x2E, 0xF0);
            w_u16(data + offset + 0x34, 0x200); w_u16(data + offset + 0x36, 0);
            w_u16(data + offset + 0x3C, 0x200); w_u16(data + offset + 0x3E, 0xF0);
        }
    }
    level2p_sub_80066BA8(owner);
    return owner;
}

void sub_80050A08(uint32 owner)
{
    uint32 data, value;
    FUNCTION_MARKER(0x80050A08, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388); value = r_u32(data + 4);
    if ((sint32)value > 0) { w_u32(data + 4, value - 1); return; }
    if (r_s32(data + 8) > 0)
    {
        if (r_u32(data) & 1)
        {
            fade_step_rgb(data);
            fade_copy_rgb(data, 24, 0x30, 1);
        }
        w_u32(data + 8, r_u32(data + 8) - 1);
        return;
    }
    fade_copy_rgb(data, 24, 0x30, 1);
    value = r_u32(data + 12);
    if ((sint32)value > 0) w_u32(data + 12, value - 1);
    else level2p_sub_80066C64(owner);
}

static void fade_link_packet(uint32 data, uint32 view, uint32 stride, uint32 offset)
{
    uint32 index, packet, pointer, first, second;
    index = r_u32(view + 0x221C); packet = data + index * stride;
    pointer = r_u32(view + 0x2218); first = r_u32(packet + offset); second = r_u32(pointer);
    w_u32(packet + offset, (first & 0xFF000000) | (second & 0xFFFFFF));
    index = r_u32(view + 0x221C); pointer = r_u32(view + 0x2218);
    packet = data + index * stride + offset; first = r_u32(pointer);
    w_u32(pointer, (first & 0xFF000000) | (packet & 0xFFFFFF));
}

void sub_800503D8(uint32 owner, uint32 view)
{
    uint32 player, player_data, data, channel, flags;
    FUNCTION_MARKER(0x800503D8, "LEVEL2P.BIN");
    player = r_u32(0x8009942C); player_data = r_u32(player + 0x388);
    data = r_u32(owner + 0x388); channel = r_u8(player_data + 0x726); flags = r_u32(data);
    if (!(flags & (8u << (channel & 31))) || !(flags & 1)) return;
    fade_copy_rgb(data, 40, 0x20, 1);
    fade_link_packet(data, view, 40, 0x1C);
}

void sub_80050B9C(uint32 owner, uint32 view)
{
    uint32 data;
    FUNCTION_MARKER(0x80050B9C, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    if (r_u32(data + 4)) return;
    fade_link_packet(data, view, 24, 0x2C);
    fade_link_packet(data, view, 8, 0x1C);
}

void sub_80050FA8(uint32 display, uint32 unused, uint32 height_value)
{
    uint32 value;
    FUNCTION_MARKER(0x80050FA8, "LEVEL2P.BIN");

    w_u32(display + 0x2208, 0x21C); w_u32(display + 0x220C, 0x78);
    value = r_u32(height_value); w_u32(height_value, value << 1);
}

void sub_80050FCC(uint32 display, uint32 x, uint32 y)
{
    sint32 width, height;
    uint32 value;
    DRAWENV *draw;
    DISPENV *disp;
    FUNCTION_MARKER(0x80050FCC, "LEVEL2P.BIN");
    height = r_s32(display + 4); width = r_s32(display);
    draw = psx_addr(display + 0x10, sizeof(*draw));
    SetDefDrawEnv(draw, 0, 0, width, height);
    height = r_s32(display + 4); width = r_s32(display);
    draw = psx_addr(display + 0xC8, sizeof(*draw));
    SetDefDrawEnv(draw, (sint32)x, (sint32)y, width, height);
    height = r_s32(display + 4); width = r_s32(display);
    draw = psx_addr(display + 0x6C, sizeof(*draw));
    SetDefDrawEnv(draw, 0, 0x78, width, height);
    height = r_s32(display + 4); width = r_s32(display);
    draw = psx_addr(display + 0x124, sizeof(*draw));
    SetDefDrawEnv(draw, (sint32)x, (sint32)(y + 0x78), width, height);
    w_u8(display + 0x26, 0); w_u8(display + 0xDE, 0); w_u8(display + 0x82, 0); w_u8(display + 0x13A, 0);
    value = r_u32(0x800942B4) ? 0 : 1;
    w_u8(display + 0x27, value); w_u8(display + 0xDF, value); w_u8(display + 0x83, value); w_u8(display + 0x13B, value);
    height = r_s32(display + 4); width = r_s32(display);
    disp = psx_addr(display + 0x180, sizeof(*disp));
    SetDefDispEnv(disp, (sint32)x, (sint32)y, width, height);
    height = r_s32(display + 4); width = r_s32(display);
    disp = psx_addr(display + 0x194, sizeof(*disp));
    SetDefDispEnv(disp, 0, 0, width, height);
    DrawSync(0);
    SetDispMask(1);
    EnterCriticalSectionPSX();
    DrawSyncCallback(sub_8005173C);
    ExitCriticalSection();
}

void sub_80051120(uint32 display, uint32 width, uint32 height, uint32 distance)
{
    uint32 first, screen_x = 0, screen_y = 0;
    sint32 geom_x, geom_y;
    FUNCTION_MARKER(0x80051120, "LEVEL2P.BIN");
    printf("%s", (const char *)psx_addr(0x8003A390, 22));
    printf("%s", (const char *)psx_addr(0x8003A3A8, 20));
    w_u32(display + 8, distance); w_u32(display, width); w_u32(display + 4, height);
    w_u32(display + 0x2208, 0x21C); w_u32(display + 0x220C, 0x78);
    printf("%s", (const char *)psx_addr(0x8003A3BC, 11));
    InitGeom();
    geom_x = r_s32(display); geom_y = r_s32(display + 4);
    SetGeomOffset(geom_x / 2, geom_y / 2);
    SetGeomScreen(r_s32(display + 8));
    if (r_u32(display + 4) == 0x1E0)
    {
        first = r_u32(display);
        if ((sint32)first < 0x141 && !r_u32(0x800942B4)) screen_x = first;
    }
    else screen_y = 0xF0;
    sub_80050FCC(display, screen_x, screen_y);
    w_u32(0x80098B88, 0); w_u32(0x80098B70, 0);
    first = VSync(-1);
    w_u32(0x800942AC, first);
}

void sub_80051240(uint32 display, uint32 edge)
{
    uint32 packet, index, pointer, first, second, bottom;
    FUNCTION_MARKER(0x80051240, "LEVEL2P.BIN");
    if (r_u32(0x800968E8)) return;
    index = r_u32(display + 0x221C); packet = 0x800AAD80 + index * 24;
    w_u8(packet + 3, 5); w_u8(packet + 7, 0x28);
    w_u8(packet + 4, 0x1E); w_u8(packet + 5, 0x1E); w_u8(packet + 6, 0x22);
    if (!edge)
    {
        bottom = 0x78;
        w_u16(packet + 8, 0); w_u16(packet + 10, 0x76); w_u16(packet + 12, 0x200); w_u16(packet + 14, 0x76);
        w_u16(packet + 16, 0); w_u16(packet + 18, bottom); w_u16(packet + 20, 0x200);
    }
    else
    {
        if (edge != 1) return;
        bottom = 2;
        w_u16(packet + 8, 0); w_u16(packet + 10, 0); w_u16(packet + 12, 0x200); w_u16(packet + 14, 0);
        w_u16(packet + 16, 0); w_u16(packet + 18, bottom); w_u16(packet + 20, 0x200);
    }
    w_u16(packet + 22, bottom);
    pointer = r_u32(display + 0x2218); first = r_u32(packet); second = r_u32(pointer);
    w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
    pointer = r_u32(display + 0x2218); first = r_u32(pointer);
    w_u32(pointer, (first & 0xFF000000) | (packet & 0xFFFFFF));
}

void sub_8005154C(void)
{
    uint32 value;
    FUNCTION_MARKER(0x8005154C, "LEVEL2P.BIN");
    if (r_u32(0x800942B0))
    {
        while (DrawSync(1))
        {
            value = r_u32(0x800942BC); w_u32(0x800942BC, value + 1);
        }
    }
    level2p_sub_8008CE50();
}

void sub_800515A4(void)
{
    uint32 table;
    FUNCTION_MARKER(0x800515A4, "LEVEL2P.BIN");
    sub_8005154C();
    table = r_u32(0x80098B70) ? 0x80097310 : 0x80098310;
    DrawOTag(psx_addr(table, 4));
}

void sub_800515F0(uint32 owner, uint32 buffer)
{
    uint32 data, handle, player = 0, screen, offset, first, second, third, fourth, table, cursor, previous, maximum, used;
    FUNCTION_MARKER(0x800515F0, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388); handle = r_u32(data + 12);
    w_u32(0x80099428, owner);
    if (handle) player = r_u32(0x80099460 + ((handle & 0xFFFF) << 2));
    /* a zero handle preserves the original low guest-memory reads */
    data = r_u32(player + 0x388); screen = r_u32(data + 0x678);
    w_u32(0x8009942C, player); w_u32(0x80096974, screen);
    SetGeomScreen((sint32)screen);
    data = r_u32(owner + 0x388);
    for (offset = 0; offset < 0x30; offset += 16)
    {
        first = r_u32(data + 0xE4 + offset); second = r_u32(data + 0xE8 + offset);
        third = r_u32(data + 0xEC + offset); fourth = r_u32(data + 0xF0 + offset);
        w_u32(0x80098B34 + offset, first); w_u32(0x80098B38 + offset, second);
        w_u32(0x80098B3C + offset, third); w_u32(0x80098B40 + offset, fourth);
    }
    first = r_u32(data + 0x114); second = r_u32(data + 0x118); third = r_u32(data + 0x11C);
    w_u32(0x80098B64, first); w_u32(0x80098B68, second); w_u32(0x80098B6C, third);
    table = 0x80096B14 + (buffer << 11); first = r_u32(0x80098B70); table += first << 12;
    w_u32(0x80098B84, table); ClearOTagRNativePSX(psx_addr(table, 0x800), 0x200, 0x8002DFD8, 0x8002DFC4);
    cursor = r_u32(0x80094C38); previous = r_u32(0x800942A4); maximum = r_u32(0x800942B8);
    used = cursor - previous;
    if ((sint32)maximum < (sint32)used) w_u32(0x800942B8, used);
    w_u32(0x80098B88, buffer); sub_80053614(buffer);
    w_u32(0x800942A4, r_u32(0x80094C38));
}

void sub_8005173C(void)
{
    uint32 buffer, environment, table;
    FUNCTION_MARKER(0x8005173C, "LEVEL2P.BIN");
    if (!r_u32(0x80094294)) return;
    w_u32(0x80094294, 0);
    buffer = r_u32(0x80098B70); environment = 0x800969D8 + buffer * 0xB8;
    PutDrawEnv(psx_addr(environment, sizeof(DRAWENV)));
    buffer = r_u32(0x80098B70); table = 0x80097B10 + (buffer << 12);
    DrawOTag(psx_addr(table, 4));
    w_u32(0x80094298, 1);
}

void sub_80053614(uint32 buffer)
{
    uint32 resource, size, base, cursor;
    FUNCTION_MARKER(0x80053614, "LEVEL2P.BIN");
    resource = r_u32(0x80098FB0); size = r_u32(resource + 0x98);
    base = r_u32(0x80094C60); cursor = base + size * buffer;
    w_u32(0x80094C38, cursor);
    size = r_u32(resource + 0x98); w_u32(0x80094C3C, cursor + size - 1);
}

void level2p_sub_8008CD00(void)
{
    uint32 phase;
    FUNCTION_MARKER(0x8008CD00, "LEVEL2P.BIN");
    phase = r_u32(0x800AAC28);
    if (phase == 0) sub_8006145C();
    else if (phase == 1)
    {
        sub_8006145C(); level2p_sub_8006F2D0();
    }
    else
    {
        if (phase == 2)
        {
            sub_8006145C(); level2p_sub_80068C40();
        }
        if (phase == 2 || phase == 3)
        {
            sub_8006145C(); multiplayer_update_compartments();
        }
        w_u32(0x800AAC28, 0xFFFFFFFF);
    }
    phase = r_u32(0x800AAC28); w_u32(0x800AAC28, phase + 1);
}

void level2p_sub_8008CDBC(void)
{
    uint32 phase;
    FUNCTION_MARKER(0x8008CDBC, "LEVEL2P.BIN");
    phase = r_u32(0x800AAC2C);
    if (phase == 0) sub_800614FC();
    else if (phase == 1) level2p_sub_8006F368();
    else if (phase == 2) level2p_sub_8008CD00();
    else w_u32(0x800AAC2C, 0xFFFFFFFF);
    phase = r_u32(0x800AAC2C); w_u32(0x800AAC2C, phase + 1);
}

void level2p_sub_8008CE50(void)
{
    uint32 tick, previous, phase, elapsed, buffer;
    FUNCTION_MARKER(0x8008CE50, "LEVEL2P.BIN");
    w_u32(0x800AAC24, 0); w_u32(0x800AAC20, 1);
    level2p_sub_8008CD00();
    tick = VSync(-1); previous = r_u32(0x800942AC);
    if (previous == tick)
    {
        do
        {
            level2p_sub_8008CDBC(); tick = VSync(-1);
            previous = r_u32(0x800942AC);
        } while (previous == tick);
        previous = r_u32(0x800942AC);
    }
    if (previous == tick - 1)
    {
        do
        {
            level2p_sub_8008CD00(); tick = VSync(-1);
            previous = r_u32(0x800942AC);
        } while (previous == tick - 1);
    }
    phase = r_u32(0x800AAC30); previous = r_u32(0x800942AC); phase = 1 - phase;
    elapsed = (uint32)((sint32)(tick - previous + phase) >> 1);
    w_u32(0x800AAC30, phase);
    w_u32(0x800968D8, (sint32)elapsed > 0 ? elapsed - 1 : 0);
    w_u32(0x800AAC20, 0);
    if (!r_u32(0x800AAC24))
    {
        buffer = r_u32(0x80098B70); w_u32(0x800AAC24, 1); buffer = buffer == 0;
        w_u32(0x80098B70, buffer);
        native_put_scanout_disp_env(0x80096AEC + buffer * 20);
    }
    buffer = r_u32(0x80098B70);
    native_put_draw_env(0x8009697C + buffer * 0xB8);
    w_u32(0x800942AC, tick);
}

uint32 level2p_sub_8006F2D0(void)
{
    uint32 count, head, next, slot, instance;
    FUNCTION_MARKER(0x8006F2D0, "LEVEL2P.BIN");
    count = r_u32(0x8009A078);
    if (!count) return 0;
    head = r_u32(0x8009A070); slot = 0x8009A084 + (head << 2); instance = r_u32(slot);
    next = head + 1; w_u32(0x8009A070, next); w_u32(slot, 0);
    if (next >= 64) w_u32(0x8009A070, head - 63);
    w_u32(0x8009A078, count - 1);
    if (count == 1) { w_u32(0x8009A070, 0); w_u32(0x8009A074, 0); }
    level2p_sub_8006F390(instance);
    return r_u32(0x8009A078) < count;
}

void level2p_sub_8006F368(void)
{
    FUNCTION_MARKER(0x8006F368, "LEVEL2P.BIN");
    while (level2p_sub_8006F2D0()) { }
}

void level2p_sub_80068C40(void)
{
    uint32 count, index, offset, object, first, address, last;
    FUNCTION_MARKER(0x80068C40, "LEVEL2P.BIN");
    count = r_u32(0x8009945C);
    for (index = 0; index < count; ++index)
    {
        offset = index << 2;
        if (!r_u32(0x80099C60 + offset)) continue;
        object = r_u32(0x80099460 + offset);
        if (!object) continue;
        first = r_u32(0x80099408);
        w_u32(0x80099460 + offset, 0); w_u32(0x80099860 + offset, 0); w_u32(0x80099C60 + offset, 0);
        if (object == first) w_u32(0x80099408, 0);
        for (address = 0x8009940C; address <= 0x80099424; address += 4)
            if (object == r_u32(address)) w_u32(address, 0);
        for (address = 0x80099430; address <= 0x80099440; address += 4)
            if (object == r_u32(address)) w_u32(address, 0);
        for (address = 0x80099448; address < 0x80099458; address += 4)
            if (object == r_u32(address)) w_u32(address, 0);
    }
    if (!r_u32(0x8009945C)) return;
    do
    {
        last = r_u32(0x8009945C) - 1;
        if (r_u32(0x80099460 + (last << 2))) return;
        w_u32(0x8009945C, last);
    } while (last);
}

uint32 multiplayer_has_compartment(uint32 texture)
{
    uint32 index;
    FUNCTION_MARKER(0x80053B20, "LEVEL2P.BIN");
    for (index = 0; index < 4; ++index) {
        if (compartments.loaded[index] == texture) return 1;
    }
    return 0;
}

void multiplayer_find_missing_compartments(void)
{
    uint32 index, count = 0, resource, texture;
    FUNCTION_MARKER(0x80053B58, "LEVEL2P.BIN");
    for (index = 4; index; --index) {
        compartments.missing[index - 1] = 0xFFFFFFFFu;
    }
    resource = r_u32(0x80095350);
    if (!resource) return;
    for (index = 0; index < 4; ++index)
    {
        if (index) resource = r_u32(0x80095350);
        texture = (uint32)r_s16(resource + 0x30 + (index << 1));
        if (!multiplayer_has_compartment(texture))
        {
            resource = r_u32(0x80095350);
            texture = (uint32)r_s16(resource + 0x30 + (index << 1));
            compartments.missing[count] = texture; ++count;
        }
    }
    compartments.missing_count = count;
}

uint32 multiplayer_compartment_not_requested(uint32 texture)
{
    uint32 current, index;
    FUNCTION_MARKER(0x80053C90, "LEVEL2P.BIN");
    current = r_u32(0x80095350);
    for (index = 0; index < 4; ++index)
        if ((uint32)r_s16(current + 0x30 + (index << 1)) == texture) return 0;
    return 1;
}

void multiplayer_find_replaceable_compartments(void)
{
    uint32 index, resource, count;
    FUNCTION_MARKER(0x80053CF0, "LEVEL2P.BIN");
    compartments.replaceable_count = 0;
    for (index = 4; index; --index) {
        compartments.replaceable[index - 1] = 0xFFFFFFFFu;
    }
    if (!r_u32(0x80095350)) return;
    for (index = 0; index < 4; ++index)
    {
        resource = compartments.loaded[index];
        if (resource != 0xFFFFFFFF && multiplayer_compartment_not_requested(resource))
        {
            count = compartments.replaceable_count;
            compartments.replaceable[count] = index; compartments.replaceable_count = count + 1;
        }
    }
}

void level2p_sub_8008AE58(uint32 index)
{
    uint32 slot;
    FUNCTION_MARKER(0x8008AE58, "LEVEL2P.BIN");
    slot = 0x8009506C + index * 0xB0;
    if (r_u32(slot)) sub_80088FA8(r_u32(slot), 0);
    w_u32(slot, 0);
}

void level2p_sub_8008AC7C(uint32 filename, uint32 index)
{
    FUNCTION_MARKER(0x8008AC7C, "LEVEL2P.BIN");
    tsp_stream_load_refs_native(1, xport_guest_ref(filename), 0, index);
}

void multiplayer_update_compartments(void)
{
    char *filename;
    uint32 index, resource, count, available, identifier;
    FUNCTION_MARKER(0x80053DF4, "LEVEL2P.BIN");
    index = compartments.reading;
    if (index != 0xFFFFFFFF)
    {
        resource = compartments.loaded[index];
        if (!multiplayer_compartment_not_requested(resource)) return;
        printf("I am about to interrupt a compartment load \n");
    }
    resource = r_u32(0x80095350); w_u32(0x80094C4C, resource);
    multiplayer_find_missing_compartments(); multiplayer_find_replaceable_compartments();
    count = compartments.missing_count;
    if (!count) return;
    available = compartments.replaceable_count;
    if (count != available) level2p_sub_800885B8(5, 0x20);
    index = compartments.replaceable[0]; level2p_sub_8008AE58(index);
    resource = r_u32(0x80098FB0); identifier = compartments.missing[0];
    filename = tsp_filename_native(resource, (sint32)identifier);
    tsp_stream_load_refs_native(1, xport_host_ref(filename), (uint32)strlen(filename) + 1, index);
    free(filename);
    identifier = compartments.missing[0];
    compartments.loaded[index] = identifier;
}

void sub_8005134C(void)
{
    uint32 result, first, second, source_data, destination_data, value;
    FUNCTION_MARKER(0x8005134C, "LEVEL2P.BIN");
    if (!r_u32(0x80094298))
    {
        if (r_u32(0x80094294))
        {
            result = DrawSync(1);
            if (result)
            {
                w_u32(0x80094294, 0); w_u32(0x80094298, 1);
                while (DrawSync(1)) { }
                w_u32(0x80094294, 1); w_u32(0x80094298, 0);
            }
            sub_8005173C();
        }
        while (DrawSync(1)) { }
    }
    sub_800515F0(r_u32(0x80099418), 0);
    sub_80051240(0x8009696C, 0);
    level2p_sub_8005C624(r_u32(0x8009943C)); sub_8005F45C();
    first = r_u32(0x80098B84); second = r_u32(0x80098B88); sub_8005B1DC(first, second, 0);
    level2p_sub_800677FC(0x8009696C, r_u32(0x80099434));
    level2p_sub_8007CE34(r_u32(0x8009943C), 0x8009696C); sub_800515A4();
    w_u32(0x80094290, 1);
    first = r_u32(0x80099418); second = r_u32(0x8009941C);
    source_data = r_u32(first + 0x388); destination_data = r_u32(second + 0x388);
    value = r_u32(source_data + 0xC4); w_u32(destination_data + 0xC4, value);
    sub_800515F0(second, 1); sub_80051240(0x8009696C, 1);
    level2p_sub_8005C624(r_u32(0x80099440)); sub_8005F45C();
    first = r_u32(0x80098B84); second = r_u32(0x80098B88); sub_8005B1DC(first, second, 1);
    level2p_sub_800677FC(0x8009696C, r_u32(0x80099434));
    level2p_sub_8007CE34(r_u32(0x80099440), 0x8009696C);
    SetGeomScreen(400); result = DrawSync(1);
    w_u32(0x80094298, 0); w_u32(0x80094294, 1);
    if (!result) sub_8005173C();
}

void sub_8005F45C(void)
{
    uint32 index, item, bank, ordering, packet, slot, first, second;
    sint32 depth;
    FUNCTION_MARKER(0x8005F45C, "LEVEL2P.BIN");
    for (index = 0; index < 12; ++index) {
        item = 0x80098B90 + index * 88;
        if (!r_u8(item + 4) || (r_u32(item) & 8))
            continue;
        bank = r_u32(0x80098B88);
        ordering = r_u32(0x80098B84);
        depth = r_s8(item + 7);
        packet = item + 8 + bank * 40;
        slot = ordering + (uint32)depth * 4;
        first = r_u32(packet);
        second = r_u32(slot);
        w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
        depth = r_s8(item + 7);
        ordering = r_u32(0x80098B84);
        bank = r_u32(0x80098B88);
        slot = ordering + (uint32)depth * 4;
        packet = item + 8 + bank * 40;
        first = r_u32(slot);
        w_u32(slot, (first & 0xFF000000) | (packet & 0xFFFFFF));
    }
}

void level2p_sub_800677FC(uint32 view, uint32 object)
{
    uint32 callback, next, attachment, flags, instance, resource;
    FUNCTION_MARKER(0x800677FC, "LEVEL2P.BIN");
    while (object)
    {
        callback = r_u32(object + 0x370); next = r_u32(object + 4);
        if (callback) level2p_object_draw_native(callback, object, view);
        attachment = r_u32(object + 0x100);
        if (attachment)
        {
            flags = r_u32(attachment + 4);
            if (!(flags & 0x10)) w_u32(attachment + 4, flags & 0xFFFFFFDF);
        }
        if ((r_u32(object + 12) & 0x8000) && r_s32(object + 0x290) <= 0 && r_u32(object + 0x298))
        {
            instance = r_u32(object + 0x1C);
            if (instance)
            {
                resource = r_u32(instance + 4);
                if (r_u32(resource + 12)) level2p_sub_800615E4(0, instance, 2);
            }
            level2p_sub_80066C64(object);
        }
        object = next;
    }
}

void level2p_sub_8007CE34(uint32 owner, uint32 view)
{
    uint32 data, channel;
    FUNCTION_MARKER(0x8007CE34, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388); channel = r_u8(data + 0x726);
    sub_8004F664(view, channel);
    fade_link_packet(data, view, 40, 0x68C);
}

uint32 sub_8005B1DC(uint32 ordering_table, uint32 buffer, uint32 channel)
{
    uint32 limit, reserved, cursor, clut, page, count = 0, row = 0;
    uint32 record, mask, text, offset, character, value, first, second;
    SPRT *sprite;
    DR_MODE *draw_mode;
    FUNCTION_MARKER(0x8005B1DC, "LEVEL2P.BIN");
    clut = GetClut(0x3F0, 0xFA);
    reserved = text_buffer_begin_native(1, buffer, &limit);
    cursor = reserved + 12;
    first = r_u32(0x80096198);
    limit -= 20;
    if ((sint32)first > 0)
    {
        mask = 1u << (channel & 31);
        record = 0x80096214;
        do
        {
            value = r_u32(record + 24);
            if (value & mask)
            {
                text = r_u32(record);
                character = r_u8(text);
                offset = 0;
                if (character)
                {
                    do
                    {
                        if (limit < cursor)
                        {
                            sub_8005367C(limit);
                            return 0xFFFFFFFF;
                        }
                        character = r_u8(text);
                        if (character != 0x20)
                        {
                            sprite = psx_addr(cursor, sizeof(*sprite));
                            SetSprt(sprite);
                            value = r_u8(record + 11);
                            if (value)
                            {
                                value = r_u8(cursor + 7);
                                w_u8(cursor + 7, value + 2);
                            }
                            value = r_u16(record + 4);
                            w_u16(cursor + 8, value + offset);
                            value = r_u16(record + 6);
                            w_u16(cursor + 16, 10);
                            w_u16(cursor + 18, 7);
                            w_u16(cursor + 10, value);
                            character = r_u8(text);
                            value = r_u8(0x8009617B + character);
                            w_u8(cursor + 12, value);
                            character = r_u8(text);
                            value = r_u8(0x800961B7 + character);
                            w_u8(cursor + 13, value);
                            value = r_u8(record + 8);
                            w_u8(cursor + 4, value);
                            value = r_u8(record + 9);
                            count++;
                            w_u8(cursor + 5, value);
                            value = r_u8(record + 10);
                            w_u16(cursor + 14, clut);
                            w_u8(cursor + 6, value);
                            first = r_u32(cursor);
                            second = r_u32(ordering_table);
                            w_u32(cursor, (first & 0xFF000000) | (second & 0xFFFFFF));
                            first = r_u32(ordering_table);
                            value = cursor & 0xFFFFFF;
                            cursor += 20;
                            w_u32(ordering_table, (first & 0xFF000000) | value);
                        }
                        text++;
                        character = r_u8(text);
                        offset += 12;
                    } while (character);
                }
            }
            first = r_u32(0x80096198);
            row++;
            record += 32;
        } while ((sint32)row < (sint32)first);
    }
    page = GetTPage(0, 1, 0x3F8, 0);
    draw_mode = psx_addr(reserved, sizeof(*draw_mode));
    SetDrawMode(draw_mode, 0, 1, page, 0);
    first = r_u32(ordering_table);
    second = r_u32(reserved);
    w_u32(reserved, (second & 0xFF000000) | (first & 0xFFFFFF));
    first = r_u32(ordering_table);
    w_u32(ordering_table, (first & 0xFF000000) | (reserved & 0xFFFFFF));
    sub_8005367C(cursor);
    return count;
}

uint32 level2p_sub_8006888C(uint32 owner, uint32 other)
{
    uint32 x, z, first, second, minimum;
    FUNCTION_MARKER(0x8006888C, "LEVEL2P.BIN");
    first = r_u32(other + 0x20C); second = r_u32(owner + 0x20C);
    z = r_u32(other + 0x214); x = first - second; second = r_u32(owner + 0x214);
    if ((sint32)x < 0) x = 0 - x;
    z -= second; if ((sint32)z < 0) z = 0 - z;
    minimum = (sint32)z < (sint32)x ? z : x;
    return x + z - ((sint32)minimum >> 1);
}

uint32 level2p_sub_8005C1A8(uint32 owner, uint32 channel, uint32 ordering_table, uint32 buffer)
{
    uint32 saved_transform[8];
    VECTOR translation = {0};
    MATRIX matrix = {0};
    SVECTOR point;
    uint32 index, packet, other, value, first, second;
    uint32 delta, mac_x, mac_z, screen_x, screen_y, color;
    sint32 distance, scaled, height;
    FUNCTION_MARKER(0x8005C1A8, "LEVEL2P.BIN");
    for (index = 0; index < 8; index += 2)
    {
        first = xport_gte_read_control(index); second = xport_gte_read_control(index + 1);
        saved_transform[index] = first; saved_transform[index + 1] = second;
    }
    packet = 0x800AB9F8 + (channel << 7) + (buffer << 6);
    for (index = 0; index < 2; ++index)
    {
        first = r_u32(packet); second = r_u32(ordering_table);
        w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
        first = r_u32(ordering_table); w_u32(ordering_table, (first & 0xFF000000) | (packet & 0xFFFFFF));
        packet += 16;
    }
    other = r_u32(0x8009943C); if (owner == other) other = r_u32(0x80099440);
    distance = (sint32)level2p_sub_8006888C(owner, other) >> 16;
    first = r_u32(other + 0x20C); second = r_u32(owner + 0x20C); delta = first - second;
    point.vy = 0;
    if (distance >= 0x1401)
    {
        scaled = ((sint32)delta >> 16) * 0x1400;
        point.vx = (sint16)(scaled / distance);
        first = r_u32(other + 0x214); second = r_u32(owner + 0x214); delta = first - second;
        scaled = ((sint32)delta >> 16) * 0x1400;
        point.vz = (sint16)(scaled / distance);
    }
    else
    {
        point.vx = (sint16)((sint32)delta >> 16);
        first = r_u32(other + 0x214); second = r_u32(owner + 0x214);
        point.vz = (sint16)((sint32)(first - second) >> 16);
    }
    matrix.m[2][2] = 0x1000; matrix.m[1][1] = 0x1000; matrix.m[0][0] = 0x1000;
    value = 0 - r_u32(owner + 0x22C);
    RotMatrixY((sint32)value >> 16, &matrix);
    TransMatrix(&matrix, &translation);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    xport_gte_write_data(0, (uint32)(uint16)point.vx | ((uint32)(uint16)point.vy << 16));
    xport_gte_write_data(1, (uint32)(sint32)point.vz);
    xport_gte_execute(0x486012);
    mac_x = xport_gte_read_data(25);
    (void)xport_gte_read_data(26);
    mac_z = xport_gte_read_data(27);
    first = r_u32(other + 0x210); second = r_u32(owner + 0x210);
    height = (sint32)(second - first) >> 18;
    if (height > 100) height = 100; else if (height < -100) height = -100;
    screen_x = (mac_x >> 8) + 60; screen_y = ((0 - mac_z) >> 9) + 44; color = 100 - (uint32)height;
    for (index = 2; index < 4; ++index)
    {
        w_u16(packet + 8, screen_x); w_u16(packet + 10, screen_y);
        w_u16(packet + 12, screen_x); w_u16(packet + 14, screen_y);
        if (index & 1) { w_u16(packet + 10, screen_y - 1); w_u16(packet + 14, screen_y + 1); }
        else
        {
            first = r_u16(packet + 8); second = r_u16(packet + 12);
            w_u16(packet + 8, first - 1); w_u16(packet + 12, second + 1);
        }
        w_u8(packet + 4, ~color); w_u8(packet + 5, color + 32);
        first = r_u32(packet); second = r_u32(ordering_table);
        w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
        first = r_u32(ordering_table); w_u32(ordering_table, (first & 0xFF000000) | (packet & 0xFFFFFF));
        packet += 16;
    }
    second = saved_transform[1];  first = saved_transform[0];
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    for (index = 2; index < 8; index += 2)
    {
        second = saved_transform[index + 1]; first = saved_transform[index];
        xport_gte_write_control(index, first); xport_gte_write_control(index + 1, second);
    }
    return first;
}

void level2p_sub_8005C624(uint32 owner)
{
    uint32 data, disabled, channel, table, buffer, packet, index = 0, red = 0, green = 64, first, second;
    sint32 empty;
    FUNCTION_MARKER(0x8005C624, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388); disabled = r_u32(0x800968E8); channel = r_u8(data + 0x726);
    if (disabled) return;
    table = r_u32(0x80098B84); buffer = r_u32(0x80098B88); empty = 32 - r_s16(owner + 0xF6);
    level2p_sub_8005C1A8(owner, channel, table, buffer);
    packet = 0x800AADF8 + channel * 0x600 + buffer * 0x300;
    /* negative health retains the original writes beyond 32 primitives */
    while ((sint32)index < empty)
    {
        w_u8(packet + 4, 1); w_u8(packet + 5, 1); w_u8(packet + 6, 1);
        if (index < 16) { ++green; red += 5; } else { green -= 5; --red; }
        if (!(index & 1))
        {
            first = r_u32(packet); second = r_u32(table);
            w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
            first = r_u32(table); w_u32(table, (first & 0xFF000000) | (packet & 0xFFFFFF));
        }
        ++index; packet += 24;
    }
    while (index < 32)
    {
        w_u8(packet + 4, red); w_u8(packet + 5, green); w_u8(packet + 6, 0);
        if (index < 16) { ++green; red += 5; } else { green -= 5; --red; }
        if (!(index & 1))
        {
            first = r_u32(packet); second = r_u32(table);
            w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
            first = r_u32(table); w_u32(table, (first & 0xFF000000) | (packet & 0xFFFFFF));
        }
        ++index; packet += 24;
    }
}

void sub_80051E2C(uint32 owner, uint32 other)
{
    sint32 direction[3], first, second, x, z, minimum, maximum, distance, product;
    uint32 data, value, axis;
    FUNCTION_MARKER(0x80051E2C, "LEVEL2P.BIN");
    direction[0] = r_s16(owner + 0x344); data = r_u32(owner + 0x388);
    direction[1] = r_s16(owner + 0x34A); direction[2] = r_s16(owner + 0x350);
    first = r_s16(owner + 0x20E); second = r_s16(other + 0x20E);
    x = (sint16)(first - second);
    first = r_s16(owner + 0x216); second = r_s16(other + 0x216);
    if (x < 0) x = -x;
    z = (sint16)(first - second); if (z < 0) z = -z;
    maximum = x < z ? z : x; minimum = x < z ? x : z;
    distance = maximum + (minimum >> 2);
    distance -= distance >> 2;
    for (axis = 0; axis < 3; ++axis)
    {
        product = -direction[axis] * distance;
        value = r_u32(owner + 0x20C + axis * 4);
        w_u32(owner + 0x20C + axis * 4, value + ((uint32)(product >> 12) << 16));
    }
    w_u16(data + 0x38, r_u16(data + 0x38) | 0x2000);
}
