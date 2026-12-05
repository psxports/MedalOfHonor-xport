#include "game_shell_signatures.h"
#include "game_level_signatures.h"
#include "psx.h"
#include "xport_trace.h"
#include "batch.h"

void sub_8005CB00(uint32 owner, uint32 field, uint32 value)
{
    uint32 current;
    FUNCTION_MARKER(0x8005CB00, "LEVEL.BIN");
    current = level_sub_8005CBA8(field, owner);
    sub_8005C97C(owner, field, value | current);
}

uint32 sub_80059E40(uint32 object, uint32 data, uint32 flags)
{
    uint32 property, bits;
    FUNCTION_MARKER(0x80059E40u, "LEVEL.BIN");
    property = sub_8005D148(1u, flags, r_u32(data + 4u), object);
    bits = sub_8005D148(2u, flags, r_u32(data + 8u), object);
    sub_8005CB00(object, property, bits);
    return data + 12u;
}

uint32 sub_8005B23C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, range, excluded_index, mask, result, field;
    FUNCTION_MARKER(0x8005B23C, "LEVEL.BIN");
    operand = r_u32(command + 8); range = sub_8005D148(2, flags, operand, owner);
    operand = r_u32(command + 12); excluded_index = sub_8005D148(3, flags, operand, owner);
    operand = r_u32(command + 16); mask = sub_8005D148(4, flags, operand, owner);
    operand = r_u32(command + 20); (void)sub_8005D148(5, flags, operand, owner);
    result = sub_80040F48(owner, range, excluded_index, mask);
    operand = r_u32(command + 4); field = sub_8005D148(1, flags, operand, owner);
    sub_8005C97C(owner, field, result);
    return command + 24;
}

static sint32 first2_actor_distance(sint32 x, sint32 y, sint32 z)
{
    sint32 temporary;
    if (x < 0) x = -x;
    if (y < 0) y = -y;
    if (z < 0) z = -z;
    if (x < y) { temporary = x; x = y; y = temporary; }
    if (x < z) { temporary = x; x = z; z = temporary; }
    return x + ((y + z) >> 2);
}

uint32 sub_80040F48(uint32 object, uint32 radius, uint32 excluded, uint32 mask)
{
    uint32 scene, candidate, count, index = 0u, selected = 0xFFFFFFFFu;
    sint32 best_radius = (sint32)radius;
    FUNCTION_MARKER(0x80040F48u, "LEVEL.BIN");
    scene = r_u32(0x8009D648u);
    if (best_radius < 0) best_radius = (sint32)(0u - (uint32)best_radius);
    scene = r_u32(scene + 0x388u);
    candidate = r_u32(scene + 8u);
    count = r_u32(scene + 12u);
    while ((sint32)index < (sint32)count) {
        if (index != excluded) {
            uint32 invalid = sub_8006D8AC(candidate + 0x30);
            if (invalid || excluded == 0xFFFFFFFFu) {
                uint32 first, second;
                sint32 dx, dy, dz;
                first = (uint32)r_s16(object + 0x20E);
                second = r_u16(candidate + 0x14);
                dx = (sint16)(first - second);
                first = (uint32)r_s16(object + 0x212);
                second = r_u16(candidate + 0x16);
                dy = (sint16)(first - second);
                first = (uint32)r_s16(object + 0x216);
                second = r_u16(candidate + 0x18);
                dz = (sint16)(first - second);
                sint32 distance = first2_actor_distance(dx, dy, dz);
                if (distance <= best_radius && ((r_u32(candidate + 12u) & mask) || mask == 0xFFFFFFFFu)) {
                    uint32 player = r_u32(0x8009D654u);
                    sint32 player_distance;
                    second = r_u16(candidate + 0x14);
                    first = (uint32)r_s16(player + 0x20E);
                    dx = (sint16)(first - second);
                    first = (uint32)r_s16(player + 0x212);
                    second = r_u16(candidate + 0x16);
                    dy = (sint16)(first - second);
                    first = (uint32)r_s16(player + 0x216);
                    second = r_u16(candidate + 0x18);
                    dz = (sint16)(first - second);
                    player_distance = first2_actor_distance(dx, dy, dz);
                    if ((distance < player_distance || mask == 8u) && player_distance < 10000) {
                        uint32 vector_xy = resource_lwl_lwr(candidate + 0x24);
                        uint32 vector_zpad = resource_lwl_lwr(candidate + 0x28);
                        sint32 dot;
                        /* approved legacy repair: private R21 is zero, own dot consumes only MAC1 */
                        xport_gte_write_control(0u, (uint16)dx);
                        xport_gte_write_control(1u, (uint16)dz);
                        xport_gte_write_data(9u, vector_xy & 0xFFFFu);
                        xport_gte_write_data(10u, 0u);
                        xport_gte_write_data(11u, vector_zpad & 0xFFFFu);
                        xport_gte_execute(0x41E012u);
                        dot = (sint32)xport_gte_read_data(25u);
                        if ((dot >> 12) > 100 || mask == 8u) {
                            selected = index;
                            best_radius = distance;
                        }
                    }
                }
            }
        }
        index += 1u;
        candidate += 0x34u;
    }
    return selected;
}
