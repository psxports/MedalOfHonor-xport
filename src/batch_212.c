#include "batch.h"

/* original LEVEL.BIN, full Ghidra baseline and 13 MIPS instructions reviewed */
uint32 sub_8008034C(uint32 owner)
{
    uint32 flags, state, total, count;
    FUNCTION_MARKER(0x8008034Cu, "LEVEL.BIN");
    flags = r_u32(owner + 0xCu);
    w_u32(owner + 0xCu, flags | 0x10000000u);
    state = r_u32(owner + 0x388u);
    total = mission_stats.scripted_actions;
    count = r_u32(state + 0x14Cu);
    total += 1u;
    mission_stats.scripted_actions = total;
    w_u32(state + 0x14Cu, count + 1u);
    return total;
}

/* original LEVEL.BIN, full Ghidra baseline and 62 MIPS instructions reviewed */
void level_sub_80080380(uint32 owner, uint32 state)
{
    uint32 flags, weapon, row, sound_flags, model;
    sint32 sample, bank;
    FUNCTION_MARKER(0x80080380u, "LEVEL.BIN");
    if ((uint8)level_sub_8007A290(owner) == 0xFFu) return;
    flags = r_u32(state);
    weapon = r_u8(state + 0x55u);
    w_u32(state, flags | 0x800u);
    row = 0x80093640u + weapon * 68u;
    sample = r_s16(row + 0x1Cu);
    if (sample >= 0) {
        sound_flags = (r_u16(row + 0x2Au) >> 3) & 2u;
        bank = r_s16(row + 0x1Eu);
        if (bank < 0) {
            model = r_u32(owner + 0x100u);
            model = r_u32(model + 8u);
            bank = r_s16(model + 0xC8u);
        }
        level_play_voice((uint32)bank, sample, owner, 0x10000u, 0u,
            0x8000u, 0x3334u, 0u, 0u, 0u, sound_flags);
    }
    level_sub_8003F454(owner, 10, 0u, 0u);
    w_u32(state + 0x13Cu, 1u);
}

/* original LEVEL.BIN, full Ghidra baseline and 114 MIPS instructions reviewed */
uint32 level_sub_80082E90(uint32 object, uint32 other)
{
    uint32 other_state, state, health, amount, kind, text = 0u, mask;
    sint32 sample = -1;
    FUNCTION_MARKER(0x80082E90u, "LEVEL.BIN");
    if (r_u32(other + 0xCu) & 0x20180000u) return 0u;
    if (r_u32(other + 0xF4u) == 0x800000u) return 0u;
    other_state = r_u32(other + 0x388u);
    state = r_u32(object + 0x388u);
    sub_8005F60C(2u);
    health = r_u32(other + 0xF4u);
    amount = r_u32(state + 0x14u);
    health += amount;
    if ((sint32)health > 0x800000) health = 0x800000u;
    w_u32(other + 0xF4u, health);
    kind = r_u32(state);
    if (kind == 0u) {
        text = r_u32(0x8009E864u);
        sample = 31;
    } else if (kind == 1u) {
        text = r_u32(0x8009E868u);
        sample = 30;
    } else if (kind == 2u) {
        text = r_u32(0x8009E86Cu);
        sample = 30;
    }
    if (text) {
        mask = 1u << (r_u8(other_state + 0x152u) & 31u);
        sub_8005F3E8(text, 10u, 0x46u, 0u, 0u, 0u, 1u, 0x28u, 2u,
            mask, 0x28u, 11u, 10u, 8u, 4u, 0u);
    }
    if (sample != -1) level_play_voice(0u, sample, other, 0x20000u, 0u,
        0x10000u, 0x3333u, 0u, 0u, 0u, 0u);
    level_sub_8006B8F0(object);
    return 1u;
}
