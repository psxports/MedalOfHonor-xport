#include "batch.h"

void level_apply_damage(uint32 victim, uint32 damage, uint32 attacker)
{
    uint32 flags, state, health, value, player;
    FUNCTION_MARKER(0x8004AC58, "LEVEL.BIN");
    if (r_s32(victim + 0x48) > 0)
        return;
    flags = r_u32(attacker + 0xC);
    if (flags & 1)
    {
        state = r_u32(attacker + 0x388);
        if (r_u32(state) & 0x20000000)
            damage <<= 2;
    }
    health = r_u32(victim + 0xF4) - damage;
    w_u32(victim + 0xF4, health);
    if ((sint32)health <= 0)
    {
        flags = r_u32(victim + 0xC);
        if ((flags & 0x20000001) != 0x20000000)
        {
            if (!(flags & 1) && (r_u32(victim + 0x10) & 0x8000))
                level_sub_80080240(attacker, 1);
            value = r_u32(victim + 0x38);
            w_u32(victim + 0x38, value | 0x4000);
            value = r_u32(victim + 0xC);
            w_u32(victim + 0xC, value | 0x20000000);
        }
        w_u32(victim + 0xF4, 0);
    }
    flags = r_u32(victim + 0xC);
    if (flags & 1)
    {
        sub_80060FC4(victim, attacker);
        level_count_hit_taken(victim);
        return;
    }
    if (!(flags & 0x4440))
        return;
    if (r_u32(attacker + 0xC) & 1)
        return;
    if (r_u32(attacker + 0x10) & 0x100000)
        return;
    if (r_s16(attacker + 0x3CA) == -1)
        return;
    player = r_u32(0x8009D654);
    level_count_hit_landed(player);
    value = r_u32(attacker + 0x10);
    w_u32(attacker + 0x10, value | 0x100000);
}

void level_count_hit_taken(uint32 object)
{
    uint32 state, global, count;
    FUNCTION_MARKER(0x80080304, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    global = mission_stats.hits_taken;
    count = r_u32(state + 0x144);
    mission_stats.hits_taken = global + 1;
    w_u32(state + 0x144, count + 1);
}

void level_count_hit_landed(uint32 object)
{
    uint32 state, global, count;
    FUNCTION_MARKER(0x80080328, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    global = mission_stats.hits;
    count = r_u32(state + 0x148);
    mission_stats.hits = global + 1;
    w_u32(state + 0x148, count + 1);
}
