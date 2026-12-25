#include "batch.h"

/* original LEVEL.BIN, full Ghidra baseline and 339 MIPS instructions reviewed */
uint32 level_sub_8007C1D0(uint32 owner, uint32 damage, uint32 other, uint32 descriptor_index)
{
    uint32 kind, state, flags, port, result = 1u;
    uint32 count, index, cursor, reference, previous_health, other_state;
    uint32 saved_parameter, first, second, third;
    uint32 choice, variation;
    sint32 distance;
    uint16 other_position[3], owner_position[3];

    FUNCTION_MARKER(0x8007C1D0u, "LEVEL.BIN");
    kind = r_u32(other + 8u);
    state = r_u32(owner + 0x388u);
    if (kind == 0x1772u) {
        flags = r_u32(state);
        port = r_u8(state + 0x152u);
        if (flags & 0x4020u) goto tail;
        if (r_u32(state + 0x13Cu)) goto tail;
        if (r_u32(state + 0x124u)) goto tail;
        first = r_u32(state + 0x1C4u);
        second = r_u32(owner + 0x28u);
        if (first == second) goto tail;
        if (!level_sub_80075778(port, 5u)) goto tail;

        other_position[0] = r_u16(other + 0x20Eu);
        other_position[1] = r_u16(other + 0x212u);
        other_position[2] = r_u16(other + 0x216u);
        owner_position[0] = r_u16(owner + 0x20Eu);
        owner_position[1] = r_u16(owner + 0x212u);
        owner_position[2] = r_u16(owner + 0x216u);
        if (!direction_predicate_native(other, xport_host_ref(owner_position), xport_host_ref(other_position))) goto tail;

        level_sub_80084670(owner);
        flags = r_u32(state);
        w_u32(state, flags | 0x4000u);
        w_u32(owner + 0x36Cu, 0x8007A32Cu);
        level_sub_8006D84C(state + 0x1B0u, other);
        first = r_u32(owner + 0x20Cu);
        second = r_u32(owner + 0x210u);
        third = r_u32(owner + 0x214u);
        w_u32(state + 0x1B4u, first);
        w_u32(state + 0x1B8u, second);
        w_u32(state + 0x1BCu, third);
        goto tail;
    }

    if (kind == 0x1405u || kind == 0x1402u) {
        count = r_u16(other + 0x36u);
        if (count) {
            cursor = r_u32(other + 0x304u);
            for (index = 0u; index < count; ++index, cursor += 72u) {
                if (r_u32(cursor + 8u) == 5u && r_u32(cursor)) {
                    descriptor_index = index;
                    break;
                }
            }
        }
    }
    kind = r_u32(other + 8u);
    if (kind - 0x13F0u < 10u) {
        other_state = r_u32(other + 0x388u);
        
        if (object_handle_equals_refs_native(other_state + 0x54u, xport_host_ref(&owner), 0)) {
            result = 0u;
            goto tail;
        }
    }

    kind = r_u32(other + 8u);
    previous_health = r_u32(owner + 0xF4u);
    if (kind == 0x31u) {
        other_state = r_u32(other + 0x388u) + 0xCu;
        distance = (sint32)sub_80050658(owner, other);
        cursor = r_u32(other + 0x304u) + descriptor_index * 72u;
        saved_parameter = r_u32(cursor + 0x10u);
        if (distance < 300 && r_s16(other_state + 6u) > 0)
            w_u32(cursor + 0x10u, 0x03E80000u);
        if (!damage) damage = 1u;
        if (!(player_progress.active_cheats & 0x80u))
            sub_8004C1B4(owner, (sint32)damage, other, (sint32)descriptor_index);
        cursor = r_u32(other + 0x304u) + descriptor_index * 72u;
        w_u32(cursor + 0x10u, saved_parameter);
    } else if (!(player_progress.active_cheats & 0x80u)) {
        sub_8004C1B4(owner, (sint32)damage, other, (sint32)descriptor_index);
    }
    if (previous_health == r_u32(owner + 0xF4u)) return result;

    w_u16(owner + 0x2E8u, 200u);
    kind = r_u32(other + 8u);
    w_u32(state + 0x1C0u, kind);
    first = r_u16(other + 0x344u);
    second = r_u16(other + 0x34Au);
    third = r_u16(other + 0x350u);
    w_u32(state + 0x80u, (uint32)((sint16)first * 96));
    reference = r_u32(state + 0xA0u);
    w_u32(state + 0x84u, (uint32)((sint16)second * 96));
    w_u16(state + 0x154u, 8u);
    w_u32(state + 0x88u, (uint32)((sint16)third * 96));
    cursor = reference ? r_u32(0x8009D678u + (reference & 0xFFFFu) * 4u) : 0u;
    sub_80046C50(cursor, 20u, 10u);

    first = random_next() * 100u;
    if (((sint32)first >> 15) < 30) {
        second = random_next() * 100u;
        choice = ((sint32)second >> 15) < 51 ? 28u : 27u;
        level_play_voice(0u, (sint32)choice, owner, 0x20000u, 0u,
            0x8000u, 0x1000u, 0u, 0u, 0u, 0u);
    }
    kind = r_u32(other + 8u);
    if (kind == 0x1402u) {
        cursor = r_u32(other + 0x304u) + descriptor_index * 72u;
        w_u32(cursor + 8u, 1u);
        choice = 34u;
        variation = 0x3333u;
    } else {
        first = random_next() * 100u;
        choice = ((sint32)first >> 15) < 50 ? 12u : 13u;
        variation = 0x7FFFu;
    }
    level_play_voice(0u, (sint32)choice, owner, 0x20000u, 0u,
        0x10000u, variation, 0u, 0u, 0u, 0u);
    port = r_u8(state + 0x152u);
    sub_8004D8DC(port, 1u, 0xFFu, 2u, 0u);
    return result;

tail:
    kind = r_u32(other + 8u);
    w_u32(state + 0x1C0u, kind);
    cursor = r_u32(owner + 0x304u);
    w_u32(cursor + 0x50u, 7u);
    return result;
}
