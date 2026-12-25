#include "batch.h"
#include "game_draft_signatures.h"
#include "xport_trace.h"

uint32 level_handle_part_hit(uint32 owner, uint32 part, uint32 target, uint32 target_index)
{
    uint32 state, base, type, old_health, previous, flags, value, pointer;
    uint32 *primary, *secondary;
    uint32 first, second, table, block, resource, random, spawned, sample;
    uint32 player, lifetime, friction, unused, gravity, bounces, spin, vertical, health;
    sint32 speed, numerator, divisor;
    FUNCTION_MARKER(0x80055864, "LEVEL.BIN");
    state = r_u32(owner + 0x388);
    type = r_u32(target + 8);
    old_health = r_u32(owner + 0xF4);
    base = state + 0x18;
    if (type - 0x13F0 < 10)
    {
        pointer = r_u32(target + 0x388);

        if (object_handle_equals_refs_native(pointer + 0x54, xport_host_ref(&owner), 0))
            return 0;
    }
    type = r_u32(target + 8);
    value = r_u32(owner + 8);
    if (type == value || (type - 0x13F0 < 10 && (r_u32(target + 0xC) & 4)))
    {
        sub_8004C1B4(owner, (sint32)part, target, (sint32)target_index);
        value = r_u32(target + 8);
        sub_8005C97C(owner, 0x18, value);
        sub_8005C97C(owner, 0xC, part);
        flags = r_u32(owner + 0xC);
        if (!(flags & 0x20000000) && r_s32(owner + 0xF4) >= 0)
            return 1;
        sub_8005C97C(owner, 0xD, 0);
        w_u32(owner + 0xF4, 0);
        return 1;
    }
    table = r_u32(target + 0x304);
    previous = r_u32(table + target_index * 0x48 + 8);
    sub_8004C1B4(owner, (sint32)part, target, (sint32)target_index);
    value = r_u32(target + 8);
    sub_8005C97C(owner, 0x18, value);
    sub_8005C97C(owner, 0xC, part);
    if (old_health != r_u32(owner + 0xF4))
    {
        if (!(r_u32(target + 0x10) & 0x100000) && !(r_u32(target + 0xC) & 1) && r_s16(target + 0x3CA) != -1)
        {
            value = mission_stats.hits;
            flags = r_u32(target + 0x10);
            mission_stats.hits = value + 1;
            w_u32(target + 0x10, flags | 0x100000);
        }
        primary = 0;
        secondary = 0;
        switch (part)
        {
            case 0:
                block = base + 0x144;
                flags = r_u32(block + 4);
                spawned = 0;
                if ((flags & 1) && !(flags & 0x1E))
                {
                    random = random_next();
                    if ((random * 100 >> 15) < 50)
                        spawned = 1;
                }
                if (spawned)
                {
                    pointer = r_u32(block + 0xA0);
                    value = r_u32(pointer);
                    resource = r_u32(0x8009810C);
                    if (value != resource && resource)
                    {
                        sub_8006B234(base + 0x1DC, 0, 0);
                        resource = r_u32(0x8009810C);
                        level_sub_8006B1C4(base + 0x1DC, resource, 0x156, 0);
                    }
                    player = r_u32(0x8009D654);
                    lifetime = r_u32(0x800980EC);
                    friction = r_u32(0x800980F4);
                    unused = r_u32(0x80098104);
                    gravity = r_u32(0x800980F8);
                    bounces = r_u32(0x800980F0);
                    spin = r_u32(0x80098108);
                    speed = r_s32(0x800980FC);
                    vertical = r_u32(0x80098100);
                    sub_80051200(base + 0x148, player, speed, vertical, lifetime, friction, unused, gravity, bounces, spin, 0x40000000);
                    level_sub_8006D84C(base + 0x230, 0);
                    flags = r_u32(block + 4);
                    w_u32(block + 0xF0, 0);
                    w_u32(block + 0xC, 0);
                    w_u32(block + 4, flags | 2);
                    value = r_u32(owner + 0x210);
                    sub_80050E34(base + 0x148, (sint32)value);
                    pointer = r_u32(block + 0xA0);
                    value = r_u32(pointer);
                    sample = 0x25;
                    if (value == 0x8A522920 || value == 0xAA1714FE)
                        sample = 0x23;
                    else
                    {
                        health = r_u32(owner + 0xF4);
                        level_apply_damage(owner, health, target);
                    }
                    if (r_u32(target + 8) == 0x31)
                    {
                        primary = &mission_stats.hit_groups[1];
                        secondary = &mission_stats.part_hits[6];
                        break;
                    }
                    level_play_voice(0, sample, owner, 0x20000, 0, 0x10000, 0x1800, 0, 0, 0, 0);
                }
                else
                {
                    health = r_u32(owner + 0xF4);
                    level_apply_damage(owner, health, target);
                }
                if (r_u32(target + 8) == 0x31)
                {
                    primary = &mission_stats.hit_groups[1];
                    secondary = &mission_stats.part_hits[6];
                }
                else
                    primary = &mission_stats.hit_groups[0];
                break;
            case 1:
            case 2:
                if (r_u32(target + 8) == 0x31)
                {
                    primary = &mission_stats.hit_groups[1];
                    secondary = &mission_stats.part_hits[6];
                }
                else
                {
                    primary = &mission_stats.hit_groups[2];
                    secondary = &mission_stats.part_hits[part - 1];
                }
                break;
            case 3:
            case 4:
                primary = &mission_stats.hit_groups[1];
                secondary = &mission_stats.part_hits[part - 1];
                break;
            case 5:
            case 6:
                primary = &mission_stats.hit_groups[2];
                secondary = &mission_stats.part_hits[part - 1];
                break;
            case 7:
                primary = &mission_stats.hit_groups[1];
                secondary = &mission_stats.part_hits[6];
                break;
            case 8:
                primary = &mission_stats.hit_groups[1];
                secondary = &mission_stats.part_hits[7];
                break;
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
            case 16:
                primary = &mission_stats.hit_groups[3];
                secondary = &mission_stats.part_hits[part - 1];
                break;
        }
        if (primary)
        {
            first = *primary;
            if (secondary)
            {
                second = *secondary;
                *primary = first + 1;
                *secondary = second + 1;
            }
            else
                *primary = first + 1;
        }
        type = r_u32(target + 8);
        if (type == 1 && previous == 5)
        {
            table = r_u32(target + 0x304);
            w_u32(table + target_index * 0x48 + 8, type);
            level_play_voice(0, 0x22, owner, 0x20000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
        }
    }
    value = level_sub_8005CBA8(0xD, owner);
    if (value != 0xFFFFFFFF)
    {
        flags = r_u32(owner + 0xC);
        if (!(flags & 0x20000000) && (sint32)(health = r_u32(owner + 0xF4)) > 0)
        {
            numerator = (sint32)(health * 100);
            divisor = r_s32(owner + 0xF0);
            if (!divisor)
            {
                /* TODO: permitted native boundary for the original guest BREAK */
                draft_fail_fast("Original enemy contact division BREAK 0x1C00", 0x80055FB4);
                return 0;
            }
            if (divisor == -1 && numerator == (-2147483647 - 1))
            {
                draft_fail_fast("Original enemy contact division BREAK 0x1800", 0x80055FCC);
                return 0;
            }
            sub_8005C97C(owner, 0xD, numerator / divisor);
            if (!(r_u32(owner + 0xC) & 0x20000000))
            {
                value = level_sub_8005CBA8(0xD, owner);
                if ((sint32)value < 10)
                {
                    health = r_u32(owner + 0xF4);
                    level_apply_damage(owner, health, target);
                }
            }
        }
        else
        {
            sub_8005C97C(owner, 0xD, 0);
            flags = r_u32(owner + 0xC);
            w_u32(owner + 0xF4, 0);
            w_u32(owner + 0xC, flags | 0x20000000);
        }
    }
    type = r_u32(target + 8);
    if (type - 0x13F0 < 10 && !(r_u32(target + 0xC) & 4))
        level_sub_800664A0(owner, 0, 1);
    return 1;
}
