#include "batch.h"

/* original LEVEL2P.BIN, full Ghidra baseline and 336 MIPS instructions reviewed */
uint32 level2p_sub_80078D50(uint32 owner, uint32 damage, uint32 other, uint32 descriptor_index)
{
    uint32 kind, state, flags, port, result = 1u;
    uint32 count, index, cursor, reference, previous_health, other_state;
    uint32 saved_parameter, first, second, third;
    uint32 choice, variation, distance;
    uint16 other_position[3], owner_position[3];

    FUNCTION_MARKER(0x80078D50u, "LEVEL2P.BIN");
    kind = r_u32(other + 8u);
    state = r_u32(owner + 0x388u);
    if (kind == 0x1772u) {
        flags = r_u32(state);
        port = r_u8(state + 0x726u);
        if (flags & 0x4020u) goto tail;
        if (r_u32(state + 0x710u)) goto tail;
        if (r_u32(state + 0x6F8u)) goto tail;
        first = r_u32(state + 0x840u);
        second = r_u32(owner + 0x28u);
        if (first == second) goto tail;
        if (!level2p_sub_8006FE38(port, 5u)) goto tail;

        other_position[0] = r_u16(other + 0x20Eu);
        other_position[1] = r_u16(other + 0x212u);
        other_position[2] = r_u16(other + 0x216u);
        owner_position[0] = r_u16(owner + 0x20Eu);
        owner_position[1] = r_u16(owner + 0x212u);
        owner_position[2] = r_u16(owner + 0x216u);
        if (!direction_predicate_native(other, xport_host_ref(owner_position), xport_host_ref(other_position))) goto tail;

        level2p_sub_80083618(owner);
        flags = r_u32(state);
        w_u32(state, flags | 0x4000u);
        w_u32(owner + 0x36Cu, 0x80076414u);
        level2p_sub_80068A04(state + 0x82Cu, other);
        first = r_u32(owner + 0x20Cu);
        second = r_u32(owner + 0x210u);
        third = r_u32(owner + 0x214u);
        w_u32(state + 0x830u, first);
        w_u32(state + 0x834u, second);
        w_u32(state + 0x838u, third);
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
        
        if (object_handle_equals_refs_native(other_state + 0x54u, xport_host_ref(&owner), 1)) {
            result = 0u;
            goto tail;
        }
    }

    kind = r_u32(other + 8u);
    previous_health = r_u32(owner + 0xF4u);
    if (kind == 0x31u) {
        distance = sub_800517E8(owner, other);
        cursor = r_u32(other + 0x304u) + descriptor_index * 72u;
        saved_parameter = r_u32(cursor + 0x10u);
        w_u32(cursor + 0x10u,
            (uint32)((sint32)saved_parameter >> ((distance >> 7) & 31u)));
        if (!damage) damage = 1u;
        level2p_sub_8004CC0C(owner, damage, other, descriptor_index);
        cursor = r_u32(other + 0x304u) + descriptor_index * 72u;
        w_u32(cursor + 0x10u, saved_parameter);
    } else {
        level2p_sub_8004CC0C(owner, damage, other, descriptor_index);
    }
    if (previous_health == r_u32(owner + 0xF4u)) return result;

    w_u16(owner + 0x2E8u, 200u);
    kind = r_u32(other + 8u);
    w_u32(state + 0x83Cu, kind);
    first = r_u32(other + 0x258u);
    second = r_u32(other + 0x25Cu);
    third = r_u32(other + 0x260u);
    w_u32(state + 0x668u, first);
    w_u32(state + 0x66Cu, second);
    w_u32(state + 0x670u, third);
    first = r_u16(other + 0x344u);
    second = r_u16(other + 0x34Au);
    third = r_u16(other + 0x350u);
    w_u32(state + 0x80u, (uint32)((sint16)first * 96));
    reference = r_u32(state + 0xA0u);
    w_u32(state + 0x84u, (uint32)((sint16)second * 96));
    w_u16(state + 0x728u, 8u);
    w_u32(state + 0x88u, (uint32)((sint16)third * 96));
    cursor = reference ? r_u32(0x80099460u + (reference & 0xFFFFu) * 4u) : 0u;
    level2p_sub_80046E98(cursor, 20u, 10u);

    first = random_next() * 100u;
    if (((sint32)first >> 15) < 30) {
        second = random_next() * 3u;
        choice = (uint32)((sint32)second >> 15);
        port = r_u8(state + 0x726u);
        multiplayer_play_voice(port + 4u, choice, owner, 0x10000u, 0u,
            0x8000u, 0x1999u, 0u, 0u, 0u, 0u);
    }
    flags = r_u32(other + 0xCu);
    if (flags & 1u) {
        cursor = r_u32(other + 0x304u) + descriptor_index * 72u;
        w_u32(cursor + 8u, 1u);
        choice = 34u;
        variation = 0x3333u;
    } else {
        first = random_next() * 100u;
        choice = ((sint32)first >> 15) < 50 ? 12u : 13u;
        variation = 0x7FFFu;
    }
    multiplayer_play_voice(0u, choice, owner, 0x20000u, 0u,
        0x10000u, variation, 0u, 0u, 0u, 0u);
    port = r_u8(state + 0x726u);
    sub_8004E5D4(port, 1u, 0xFFu, 2u, 0u);
    first = r_u32(owner + 0xF4u);
    second = r_u32(state + 0x674u);
    third = second + (previous_health - first);
    w_u32(state + 0x674u, third);
    flags = r_u32(state);
    w_u32(state, flags | ((sint32)third > 0x5FFFF ? 0x400u : 0x200u));
    return result;

tail:
    kind = r_u32(other + 8u);
    w_u32(state + 0x83Cu, kind);
    cursor = r_u32(owner + 0x304u);
    w_u32(cursor + 0x50u, 7u);
    return result;
}
