#include "batch.h"
#include "game_draft_signatures.h"

uint32 sub_8004C1B4(uint32 owner, sint32 index, uint32 target, sint32 target_index)
{
    uint32 first, second = 0, kind, damage, owner_kind, target_kind;
    uint32 owner_height, target_height, forward;
    sint32 height_delta;
    sint16 first_point[3], second_point[3];
    FUNCTION_MARKER(0x8004C1B4, "LEVEL.BIN");
    if (index < 0) return 0;
    first = r_u32(owner + 0x304) + (uint32)index * 72u;
    if (target_index < 0) {
        damage = r_u32(target + 0xF8);
    } else {
        second = r_u32(target + 0x304) + (uint32)target_index * 72u;
        kind = r_u32(second + 8);
        damage = 0;
        if (kind == 9 || kind == 5 || kind == 6) damage = r_u32(second + 0x10);
    }
    kind = r_u32(first + 8);
    switch (kind) {
    case 2: damage = (uint32)((sint32)damage >> 1) + (uint32)((sint32)damage >> 2); break;
    case 3: damage = (uint32)((sint32)damage >> 1); break;
    case 4: damage = (uint32)((sint32)damage >> 2); break;
    case 10: damage <<= 1; break;
    case 11: damage <<= 2; break;
    case 12: damage = 0x7FFFFFFF; break;
    default: break;
    }
    if (target_index < 0) {
        second_point[0] = r_s16(target + 0x25A);
        second_point[1] = r_s16(target + 0x25E);
        second_point[2] = r_s16(target + 0x262);
        first_point[0] = (sint16)r_u16(first + 0x20);
        first_point[1] = (sint16)r_u16(first + 0x24);
        first_point[2] = (sint16)r_u16(first + 0x28);
        forward = direction_predicate_native(owner, xport_host_ref(first_point), xport_host_ref(second_point));
        if (forward) w_u32(owner + 0x38, r_u32(owner + 0x38) | 0x40);
        else w_u32(owner + 0x38, r_u32(owner + 0x38) | 0x20);
        level_apply_damage(owner, damage, target);
        return 1;
    }
    if (r_u32(second + 8) == 8 || r_u32(first + 8) == 8) {
        owner_kind = r_u32(owner + 8);
        target_kind = r_u32(target + 8);
        if (owner_kind != 0x1B && target_kind != 0x1B) return 0;
    }
    second_point[0] = (sint16)r_u16(second + 0x20);
    owner_height = r_u32(owner + 0x210);
    target_height = r_u32(target + 0x210);
    second_point[1] = (sint16)r_u16(second + 0x24);
    second_point[2] = (sint16)r_u16(second + 0x28);
    first_point[0] = (sint16)r_u16(first + 0x20);
    first_point[1] = (sint16)r_u16(first + 0x24);
    first_point[2] = (sint16)r_u16(first + 0x28);
    height_delta = (sint32)(owner_height - target_height) >> 16;
    forward = direction_predicate_native(owner, xport_host_ref(first_point), xport_host_ref(second_point));
    kind = r_u32(second + 8);
    if (kind == 9 || kind == 5 || kind == 6) {
        w_u32(target + 0x38, r_u32(target + 0x38) | 0x200000);
        kind = r_u32(second + 8);
        if (kind == 6) {
            w_u32(owner + 0x38, r_u32(owner + 0x38) | 0x100000 | (forward ? 0x40 : 0x20));
        } else if ((sint32)kind < 7) {
            if (kind == 5) w_u32(owner + 0x38, r_u32(owner + 0x38) | (forward ? 0x40 : 0x20));
        } else if (kind == 9) {
            w_u32(owner + 0x38, r_u32(owner + 0x38) | 0x80000 | (forward ? 0x40 : 0x20));
        }
        sub_8004A868(target);
    } else {
        kind = r_u32(first + 8);
        if (kind != 9 && kind != 5 && kind != 6) {
            w_u32(owner + 0x38, r_u32(owner + 0x38) | (forward ? 0x400 : 0x200));
        }
    }
    if (height_delta > 0) {
        kind = r_u32(second + 8);
        if (kind == 9 || kind == 5 || kind == 6) w_u32(owner + 0x38, r_u32(owner + 0x38) | 0x80);
    }
    if (height_delta < 0) {
        kind = r_u32(second + 8);
        if (kind == 9 || kind == 5 || kind == 6) w_u32(owner + 0x38, r_u32(owner + 0x38) | 0x100);
    }
    if (damage) level_apply_damage(owner, damage, target);
    return 1;
}

uint32 sub_8004C968(uint32 owner, uint32 direction, uint32 squared_length, uint32 target, uint32 shape_output)
{
    FUNCTION_MARKER(0x8004C968, "LEVEL.BIN");
    return sub_8004C76C(owner + 0x258, direction, squared_length, target, shape_output);
}
