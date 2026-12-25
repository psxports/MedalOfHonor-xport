#include "game_draft_signatures.h"
#include "batch.h"
#include "game_level_signatures.h"
#include "xport_trace.h"
#include "psx.h"

uint32 sub_8005CBA8(uint32 property, uint32 object)
{
    LEVEL_VOICE *record;
    uint32 player, pointer, value, bit, node, count, result, voice;
    uint32 first, second, forward_x, forward_z, endpoints[2][3], ignored[2], fraction;
    sint16 vector[3];
    sint32 delta, angle, initial_angle;
    FUNCTION_MARKER(0x8005CBA8, "LEVEL.BIN");
    if (property - 0x60 > 0x1F) {
        if (!(property & 0x1C0)) return r_u32(object + property * 4 + 0x4C);
        if (property & 0x100) {
            bit = property ^ 0x100;
            value = r_u32(object + ((uint32)((sint32)bit >> 5) << 2) + 0xEC);
        } else if (property & 0x40) { bit = property - 0x40; value = r_u32(object + 12); }
        else if (property & 0x80) { bit = property - 0x80; value = r_u32(object + 16); }
        else return 0;
        return (value & (1u << (bit & 31))) != 0;
    }
    switch (property) {
    case 0x60:
        player = r_u32(0x8009D654);
        pointer = r_u32(player + 0x100);
        pointer = r_u32(pointer + 8);
        return r_u16(pointer + 0xC8);
    case 0x61:
        player = r_u32(0x8009D654);
        return r_u32(player + 16) & 0x400;
    case 0x62: return object + 0x3A4;
    case 0x63:
        player = r_u32(0x8009D654);
        first = (uint32)r_s16(object + 0x20E);
        second = (uint32)r_s16(player + 0x20E);
        vector[0] = (sint16)(second - first);
        vector[1] = 0;
        first = (uint32)r_s16(player + 0x216);
        second = (uint32)r_s16(object + 0x216);
        vector[2] = (sint16)(first - second);
        forward_x = r_u16(object + 0x344);
        forward_z = r_u16(object + 0x350);
        xport_gte_write_control(0, (uint16)vector[0]);
        /* approved legacy repair: private R21 is zero, own result uses only MAC1 */
        xport_gte_write_control(1, (uint16)vector[2]);
        xport_gte_write_data(9, forward_x);
        xport_gte_write_data(10, 0);
        xport_gte_write_data(11, forward_z);
        xport_gte_execute(0x41E012);
        return xport_gte_read_data(25) >> 31;
    case 0x64: return r_u32(object + 0x29C);
    case 0x65:
        player = r_u32(0x8009D654);
        pointer = r_u32(player + 0x388);
        return r_u8(pointer + 0x55);
    case 0x66:
        player = r_u32(0x8009D654);
        return (uint32)r_s16(player + 0x11E);
    case 0x67: return level_sub_8007570C(0, 0);
    case 0x68:
        voice = r_u32(object + 0xFC);
        if (voice - 1 >= 23) return 0;
        record = &level_audio.voices[voice];
        if (record->repeat) return 0;
        if (!(level_audio.key_status[voice] & 1)) return 0;
        if (record->age >= 120) return 0;
        return (record->flags & 1) == 0;
    case 0x69: return r_u32(0x80097FE0);
    case 0x6B:
        player = r_u32(0x8009D654);
        return r_u32(player + 16) & 0x800;
    case 0x6C:
        player = r_u32(0x8009D654);
        pointer = r_u32(player + 0x388);
        return (r_u32(pointer) >> 1) & 1;
    case 0x6D:
        node = r_u32(0x8009D64C);
        count = 0;
        while (node) {
            if (r_u32(node + 8) == 0x1402 && node != object && !(r_u32(node + 12) & 0x20080000)) {
                first = r_u32(object + 0x20C); second = r_u32(node + 0x20C);
                vector[0] = (sint16)((sint32)(first - second) >> 16);
                first = r_u32(object + 0x210); second = r_u32(node + 0x210);
                vector[1] = (sint16)((sint32)(first - second) >> 16);
                first = r_u32(object + 0x214); second = r_u32(node + 0x214);
                vector[2] = (sint16)((sint32)(first - second) >> 16);
                result = vector_magnitude_native(xport_host_ref(vector));
                if ((uint16)result < 3000) {
                    delta = vector[1];
                    if (delta < 0) delta = -delta;
                    if (delta < 1000) ++count;
                }
            }
            node = r_u32(node + 4);
        }
        return count;
    case 0x6E: return 0x8009817C;
    case 0x6F:
        player = r_u32(0x8009D654);
        first = (uint32)r_s16(object + 0x212);
        second = (uint32)r_s16(player + 0x212);
        return first - second;
    case 0x70:
        pointer = r_u32(object + 0x100);
        pointer = r_u32(pointer + 8);
        return r_u32(pointer);
    case 0x71:
        player = r_u32(0x8009D654);
        initial_angle = (sint16)sub_8003F858(player, object);
        player = r_u32(0x8009D654);
        angle = (sint16)sub_8003F858(player, object);
        if (initial_angle < 0) angle = -angle;
        if (angle >= 600) return 0;
        player = r_u32(0x8009D654);
        endpoints[0][0] = r_u32(player + 0x20C);
        first = r_u32(player + 0x210); second = r_u32(player + 0x2D4);
        endpoints[0][1] = first - second;
        endpoints[0][2] = r_u32(player + 0x214);
        endpoints[1][0] = r_u32(object + 0x20C);
        first = r_u32(object + 0x210); second = r_u32(object + 0x2D4);
        endpoints[1][1] = first - second;
        endpoints[1][2] = r_u32(object + 0x214);
        result = level_ray_query_native(xport_host_ref(endpoints[0]), xport_host_ref(endpoints[1]),
            xport_host_ref(ignored), xport_host_ref(ignored), xport_host_ref(&fraction),
            xport_guest_ref(object + 0x318), 0);
        return result >> 31;
    case 0x72: return r_u32(0x800939F4);
    case 0x73: return r_u32(0x800939F8);
    case 0x74:
        player = r_u32(0x8009D654);
        first = r_u16(object + 0x3A4); second = (uint32)r_s16(player + 0x20E);
        vector[0] = (sint16)(second - first);
        first = (uint32)r_s16(player + 0x212); second = r_u16(object + 0x3A6);
        vector[1] = (sint16)(first - second);
        first = (uint32)r_s16(player + 0x216); second = r_u16(object + 0x3A8);
        vector[2] = (sint16)(first - second);
        return vector_magnitude_native(xport_host_ref(vector));
    default: return 0;
    }
}
