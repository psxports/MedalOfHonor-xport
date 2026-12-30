#include "level_weapons.h"

#include "actors.h"
#include "controls.h"
#include "game_main.h"
#include "heap.h"
#include "hud.h"
#include "level_actors.h"
#include "level_collision.h"
#include "level_contacts.h"
#include "level_controls.h"
#include "level_effects.h"
#include "level_explosions.h"
#include "level_hud.h"
#include "level_models.h"
#include "level_music.h"
#include "level_world.h"
#include "shell_progress.h"
#include "surfaces.h"
#include "triangles.h"

sint32 level_next_weapon_slot(uint32 owner)
{
    uint32 active_slot;
    uint32 candidate;
    sint32 limit;
    sint32 idx;

    FUNCTION_MARKER(0x8007A290, "LEVEL.BIN");
    active_slot = registered_actor_slot(owner)->inventory.selection.active.slot;
    limit = level_loadout.count;
    candidate = active_slot + 1;
    idx = (sint8)candidate;
    if (idx >= limit)
    {
        candidate = 0;
        idx = 0;
    }
    while (idx != ((sint8)active_slot))
    {
        if ((sint16)registered_actor_slot(owner)->inventory.reserve[idx] != -1)
            return idx;
        candidate += 1;
        idx = (sint8)candidate;
        if (idx >= limit)
        {
            candidate = 0;
            idx = 0;
        }
    }
    return -1;
}

static void level_update_grenade_throw(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger, uint32 charge_ticks)
{
    const SVECTOR *first_anchor = NULL, *second_anchor = NULL;
    LEVEL_WEAPON *weapon_desc;
    uint32 counter, threshold, weapon, throw_delay, fire_interval, vel_y, projectile_coord, col_mask, loaded, mag, grenade_model;
    uint32 projectile, projectile_flags, candidate_flags, floor_y, hit_x, pos_x, pos_y, pos_z, projectile_y, hit_y, frame_x, frame_y, frame_z, hit_z;
    uint32 endpoint[3], distance;
    SVECTOR hit_point;
    uint32 x_distance, z_distance, metric, idx, product, candidate, nearest_object;
    uint32 slot;
    sint32 dx, dz, nearest_distance, sample, bank;
    uint16 orientation[3];
    SVECTOR n;
    ACTOR_IMPACT material;
    SVECTOR dir;

    FUNCTION_MARKER(0x8007CF4C, "LEVEL.BIN");

    if (trigger & 0xFF)
    {
        slot = (sint32)(sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
        if ((sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)slot))
        {
            counter = registered_actor_slot(owner)->player.throw_ticks;
            if (counter)
                goto advance;
            level_set_actor_property(owner, 0x10, 1);
            if ((sint32)charge_ticks < 12)
            {
                level_start_anim_stream(owner, 12, 1, 0);
                weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
                throw_delay = weapon == 10 ? 18 : 8;
            }
            else
            {
                level_start_anim_stream(owner, 14, 1, 0);
                weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
                throw_delay = weapon == 10 ? 15 : 8;
            }
            registered_actor_slot(owner)->player.throw_delay = throw_delay;
            fire_interval = registered_actor_slot(owner)->player.fire_interval;
            registered_actor_slot(owner)->player.throw_ticks = 1;
            mag = (sint32)fire_interval < 0 ? 0 - fire_interval : fire_interval;
            registered_actor_slot(owner)->player.trigger_interval = fire_interval;
            registered_actor_slot(owner)->player.fire_delay = mag;
            level_update_ammo_text(owner);
        }
    }
    counter = registered_actor_slot(owner)->player.throw_ticks;
    if (!counter)
        return;
advance:
    threshold = registered_actor_slot(owner)->player.throw_delay;
    registered_actor_slot(owner)->player.throw_ticks = counter + 1;
    if ((sint32)counter < (sint32)threshold)
        return;

    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    grenade_model = weapon == 10 ? 0x61282777 : 0x55A51DAB;
    if (registered_actor_slot(owner)->playback.skeleton)
    {
        first_anchor = &registered_actor_slot(owner)->playback.material->anchor_offsets[0];
        second_anchor = &registered_actor_slot(owner)->playback.material->anchor_offsets[1];
        first_bone = registered_actor_slot(owner)->playback.material->anchor_bones[0];
        second_bone = registered_actor_slot(owner)->playback.material->anchor_bones[1];
    }
    mission_stats.shots += 1;
    projectile = level_create_grenade(owner, grenade_model, first_bone, second_bone, 90, charge_ticks * 2 + 55, 0, first_anchor, second_anchor);
    if (projectile)
    {
        weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
        registered_actor_slot(projectile)->kind = 0x13F3;
        projectile_flags = registered_actor_slot(projectile)->flags;
        registered_actor_slot(projectile)->col_mask = 0x08000451;
        registered_actor_slot(projectile)->score_weapon = (sint16)((uint16)weapon);
        registered_actor_slot(projectile)->flags = projectile_flags | 0x80000000;
        floor_y = registered_actor_slot(owner)->motion.floor_y;
        projectile_y = registered_actor_slot(projectile)->motion.pos.wrap.y;
        if ((sint32)floor_y < (sint32)projectile_y)
        {
            registered_actor_slot(projectile)->motion.pos.wrap.y = floor_y - 0x200000;
            vel_y = registered_actor_slot(projectile)->motion.vel.wrap.y;
            if ((sint32)vel_y > 0x370000)
                registered_actor_slot(projectile)->motion.vel.wrap.y = 0x370000;
        }
        orientation[0] = registered_actor_slot(projectile)->matrix.m[0][2];
        orientation[1] = registered_actor_slot(projectile)->matrix.m[1][2];
        orientation[2] = registered_actor_slot(projectile)->matrix.m[2][2];
        dx = (sint16)(registered_actor_slot(projectile)->motion.pos.wrap.x >> 16);
        dx -= (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        dz = (sint16)(registered_actor_slot(projectile)->motion.pos.wrap.z >> 16);
        dz -= (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        dx = (sint16)dx;
        dz = (sint16)dz;
        hit_point.vx = (sint16)dx;
        hit_point.vy = 0;
        hit_point.vz = (sint16)dz;
        hit_point.pad = 0;
        x_distance = (dx < 0 ? -dx : dx);
        z_distance = (dz < 0 ? -dz : dz);
        metric = x_distance >= z_distance ? x_distance + (z_distance >> 2) : z_distance + (x_distance >> 2);
        distance = metric;
        for (idx = 0; idx < 3; ++idx)
        {
            product = (0u - ((sint16)orientation[idx])) * metric;
            projectile_coord = registered_actor_slot(projectile)->motion.pos.axis[idx];
            endpoint[idx] = projectile_coord + ((uint32)((sint32)product >> 12) << 16);
        }

        if ((sint32)level_trace_world(registered_actor_slot(projectile)->motion.pos.axis, endpoint, &n, &hit_point, &distance, &material, 0) >= 0)
        {
            hit_x = (uint16)hit_point.vx;
            hit_y = (uint16)hit_point.vy;
            hit_z = (uint16)hit_point.vz;
            registered_actor_slot(projectile)->motion.pos.wrap.x = (uint32)((sint16)hit_x + (((sint16)orientation[0] * -5) >> 10)) << 16;
            registered_actor_slot(projectile)->motion.pos.wrap.y = (uint32)((sint16)hit_y + (((sint16)orientation[1] * -5) >> 10)) << 16;
            registered_actor_slot(projectile)->motion.pos.wrap.z = (uint32)((sint16)hit_z + (((sint16)orientation[2] * -5) >> 10)) << 16;
            floor_y = registered_actor_slot(owner)->motion.floor_y;
            projectile_y = registered_actor_slot(projectile)->motion.pos.wrap.y;
            if ((sint32)floor_y < (sint32)projectile_y)
                registered_actor_slot(projectile)->motion.pos.wrap.y = floor_y - 0x200000;
        }
        registered_actor_slot(projectile)->motion.frame_pos.wrap.x = endpoint[0];
        registered_actor_slot(projectile)->motion.frame_pos.wrap.y = endpoint[1];
        registered_actor_slot(projectile)->motion.frame_pos.wrap.z = endpoint[2];
        pos_x = registered_actor_slot(projectile)->motion.pos.wrap.x;
        frame_x = registered_actor_slot(projectile)->motion.frame_pos.wrap.x;
        dir.vx = (sint16)((pos_x - frame_x) >> 16);
        pos_y = registered_actor_slot(projectile)->motion.pos.wrap.y;
        frame_y = registered_actor_slot(projectile)->motion.frame_pos.wrap.y;
        dir.vy = (sint16)((pos_y - frame_y) >> 16);
        pos_z = registered_actor_slot(projectile)->motion.pos.wrap.z;
        frame_z = registered_actor_slot(projectile)->motion.frame_pos.wrap.z;
        dir.vz = (sint16)((pos_z - frame_z) >> 16);
        xport_gte_write_data(9, (uint16)dir.vx);
        xport_gte_write_data(10, (uint16)dir.vy);
        xport_gte_write_data(11, (uint16)dir.vz);
        xport_gte_execute(0xA00428);
        xport_gte_read_data(25);
        xport_gte_read_data(26);
        xport_gte_read_data(27);
        VectorNormalSS(&dir, &dir);
        nearest_distance = 999999999;
        nearest_object = 0;
        candidate = actor_id(actors.head);
        while (candidate)
        {
            candidate_flags = registered_actor_slot(candidate)->flags;
            if (!(candidate_flags & 0x20080000) && !(registered_actor_slot(candidate)->roles & 6))
            {
                col_mask = registered_actor_slot(projectile)->col_mask;
                if (col_mask & candidate_flags && candidate != projectile && candidate != owner && !(candidate_flags & 0x08000000))
                {
                    if (level_query_motion_sphere(projectile, candidate, &dir, &distance) && (sint32)distance < nearest_distance)
                    {
                        nearest_distance = distance;
                        nearest_object = candidate;
                    }
                }
            }
            candidate = actor_id(registered_actor_slot(candidate)->next);
        }
        if (nearest_object)
        {
            registered_actor_slot(projectile)->motion.pos.wrap.x = endpoint[0];
            registered_actor_slot(projectile)->motion.pos.wrap.y = endpoint[1];
            registered_actor_slot(projectile)->motion.pos.wrap.z = endpoint[2];
            level_build_actor_matrix(projectile);
            level_refresh_col_bounds(projectile);
        }
    }
    if (!(player_progress.active_cheats & 0x40))
    {
        slot = (sint32)(sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
        loaded = *weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)slot);
        *weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)slot) = ((uint16)(loaded - 1));
    }
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    weapon_desc = &level_weapons[weapon];
    sample = weapon_desc->fire.sample;
    if (sample >= 0)
    {
        bank = weapon_desc->fire.bank;
        if (bank < 0)
        {
            bank = (sint16)registered_actor_slot(owner)->playback.material->sound_bank;
        }
        level_play_voice(bank, sample, owner, 0x20000, 0, 0x10000, 0x1800, 0, 0, 0, 0);
    }
    registered_actor_slot(owner)->player.throw_ticks = 0;
}

void level_begin_weapon_change(uint32 owner)
{
    LEVEL_WEAPON *row;
    uint32 flags, weapon, sound_flags;
    sint32 sample, bank;
    FUNCTION_MARKER(0x80080380, "LEVEL.BIN");
    if ((uint8)level_next_weapon_slot(owner) == 0xFF)
        return;
    flags = registered_actor_slot(owner)->player.flags;
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    registered_actor_slot(owner)->player.flags = flags | 0x800;
    row = &level_weapons[weapon];
    sample = row->holster.sample;
    if (sample >= 0)
    {
        sound_flags = row->flags >> 3 & 2;
        bank = row->holster.bank;
        if (bank < 0)
        {
            bank = (sint16)registered_actor_slot(owner)->playback.material->sound_bank;
        }
        level_play_voice(bank, sample, owner, 0x10000, 0, 0x8000, 0x3334, 0, 0, 0, sound_flags);
    }
    level_start_anim_stream(owner, 10, 0, 0);
    registered_actor_slot(owner)->player.switching_weapon = 1;
}

void level_equip_weapon(uint32 player)
{
    const LEVEL_WEAPON *binding;
    uint32 proj, player_flags, weapon, enabled, sound_flags, model_id;
    sint32 slot, bank, sample;
    FUNCTION_MARKER(0x8007DD4C, "LEVEL.BIN");

    if (registered_actor_slot(player)->player.flags & 0x200040)
    {
        proj = registered_actor_slot(player)->player.proj >> 2;
        registered_actor_slot(player)->player.proj = proj;
        if (proj < 400)
            registered_actor_slot(player)->player.proj = 400;
        if (terrain.near_depth != 250)
            terrain.near_depth = 250;
        registered_actor_slot(player)->player.flags = registered_actor_slot(player)->player.flags & 0xFFDFFFBF;
    }
    registered_actor_slot(player)->player.flags = registered_actor_slot(player)->player.flags & 0xFFFFFFDF;
    slot = (sint8)registered_actor_slot(player)->inventory.selection.active.slot;
    registered_actor_slot(player)->inventory.selection.active.kind = equipped_weapon_kind(slot);
    level_release_model(&registered_actor_slot(player)->playback, player, 0);
    weapon = registered_actor_slot(player)->inventory.selection.active.kind;
    binding = &level_weapons[weapon];
    registered_actor_slot(player)->player.can_zoom = binding->can_zoom;
    registered_actor_slot(player)->player.fire_interval = binding->recoil;
    model_id = binding->model_id;
    level_bind_model(&registered_actor_slot(player)->playback, model_id, 0x147, player);
    level_start_anim_stream(player, 2, 1, 0);
    level_update_anim_streams(player);
    level_update_ammo_icon(player);
    slot = (sint8)registered_actor_slot(player)->inventory.selection.active.slot;
    enabled = 0;
    if (!*weapon_magazine(&registered_actor_slot(player)->inventory, slot))
    {
        weapon = equipped_weapon_kind(slot);
        enabled = (level_weapons[weapon].flags & 1u) == 0;
    }
    level_set_actor_property(player, 16, enabled);
    level_fade_object_voices(player, 10);
    binding = &level_weapons[registered_actor_slot(player)->inventory.selection.active.kind];
    sound_flags = binding->flags >> 3 & 2;
    sample = binding->equip.sample;
    if (sample >= 0)
    {
        bank = binding->equip.bank;
        if (bank < 0)
            bank = (sint16)registered_actor_slot(player)->playback.material->sound_bank;
        level_play_voice(bank, sample, player, 0x10000, 0, 0x8000, 0x3334, 0, 0, 0, sound_flags);
    }
    level_set_actor_property(player, 17, 0);
    player_flags = registered_actor_slot(player)->player.flags;
    registered_actor_slot(player)->player.switching_weapon = 0;
    if (player_flags & 2)
        registered_actor_slot(player)->col_height = 0x500000;
    binding = &level_weapons[registered_actor_slot(player)->inventory.selection.active.kind];
    level_init_muzzle_flash(actor_muzzle_flash(player), player, 0, binding->muzzle_bone, &binding->muzzle_offset);
    registered_actor_slot(player)->shapes[0].damage = 0x50000;
    registered_actor_slot(player)->shapes[0].default_damage = 0x50000;
}

uint32 level_reload_weapon(uint32 object)
{
    LEVEL_WEAPON *weapon_desc;
    uint32 cheat, kind, capacity, loaded, difference, reserve_word, sound_flags;
    sint32 slot, needed, reserve, sample, bank;
    FUNCTION_MARKER(0x800460F4, "LEVEL.BIN");

    cheat = player_progress.active_cheats & 0x40;
    kind = registered_actor_slot(object)->inventory.selection.active.kind;
    slot = (sint8)registered_actor_slot(object)->inventory.selection.active.slot;
    capacity = level_weapons[kind].capacity;
    loaded = *weapon_magazine(&registered_actor_slot(object)->inventory, slot);
    difference = capacity - loaded;
    needed = (sint16)difference;
    if (needed <= 0)
        return 1;
    if (cheat)
    {
        *weapon_magazine(&registered_actor_slot(object)->inventory, slot) = (uint16)capacity;
    }
    else
    {
        reserve = (sint16)*weapon_reserve(&registered_actor_slot(object)->inventory, slot);
        reserve_word = *weapon_reserve(&registered_actor_slot(object)->inventory, slot);
        if (needed < reserve)
        {
            *weapon_magazine(&registered_actor_slot(object)->inventory, slot) = (uint16)capacity;
            slot = (sint8)registered_actor_slot(object)->inventory.selection.active.slot;
            *weapon_reserve(&registered_actor_slot(object)->inventory, slot) = (uint16)(*weapon_reserve(&registered_actor_slot(object)->inventory, slot) - difference);
        }
        else
        {
            if (reserve <= 0)
                return (sint16)loaded > 0;
            *weapon_magazine(&registered_actor_slot(object)->inventory, slot) = (uint16)(loaded + reserve_word);
            slot = (sint8)registered_actor_slot(object)->inventory.selection.active.slot;
            *weapon_reserve(&registered_actor_slot(object)->inventory, slot) = (uint16)0;
        }
    }
    mission_stats.reloads += 1;
    kind = registered_actor_slot(object)->inventory.selection.active.kind;
    if (kind == 3 || kind == 10)
    {
        slot = (sint8)registered_actor_slot(object)->inventory.selection.active.slot;
        if ((sint16)*weapon_magazine(&registered_actor_slot(object)->inventory, slot))
            level_set_actor_property(object, 0x10, 0);
    }
    else if (!registered_actor_slot(object)->player.switching_weapon)
    {
        level_start_anim_stream(object, 9, 1, 0);
        kind = registered_actor_slot(object)->inventory.selection.active.kind;
        weapon_desc = &level_weapons[kind];
        sample = weapon_desc->reload.sample;
        if (sample >= 0)
        {
            sound_flags = weapon_desc->flags >> 3 & 2;
            bank = weapon_desc->reload.bank;
            if (bank < 0)
                bank = (sint16)registered_actor_slot(object)->playback.material->sound_bank;
            level_play_voice(bank, sample, object, 0x20000, 0, 0x7FFF, 0, 0, 0, 0, sound_flags);
        }
    }
    level_update_ammo_text(object);
    return 1;
}

static void level_fire_player_weapon(uint32 object, uint32 first_bone, uint32 second_bone, uint32 enabled)
{
    const SVECTOR *anchor_offset_a = NULL, *anchor_offset_b = NULL;
    LEVEL_WEAPON *row;
    uint32 mode = 0, spawned = 0;
    uint32 kind, damage, volume = 0x17FFF, sight_mode, kick_step, voice_flags, remaining, trigger_interval, count, amount, mag, shift;
    sint32 sample, bank, rate;
    uint16 *ammunition;
    FUNCTION_MARKER(0x8007D5C8, "LEVEL.BIN");

    if (!(enabled & 0xFF))
        return;
    if (registered_actor_slot(object)->playback.skeleton)
    {
        anchor_offset_a = &registered_actor_slot(object)->playback.material->anchor_offsets[0];
        anchor_offset_b = &registered_actor_slot(object)->playback.material->anchor_offsets[1];
        first_bone = registered_actor_slot(object)->playback.material->anchor_bones[0];
        second_bone = registered_actor_slot(object)->playback.material->anchor_bones[1];
    }
    ammunition = weapon_magazine(&registered_actor_slot(object)->inventory, (sint8)registered_actor_slot(object)->inventory.selection.active.slot);
    if ((sint16)*ammunition <= 0)
        return;
    sight_mode = registered_actor_slot(object)->player.sight.mode;
    if (!modern_active && (sight_mode == 0 || sight_mode == 1 || sight_mode == 7 || sight_mode == 8))
        mode = 1;
    mission_stats.shots += 1;
    kind = registered_actor_slot(object)->inventory.selection.active.kind;
    row = &level_weapons[kind];
    damage = row->damage;
    switch (kind)
    {
        case 0u:
        case 5u:
        case 8u:
        case 9u:
        case 12u:
            spawned = level_create_bullet(object, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, kind == 12 ? 0x28000 : damage, 0, mode, 0x13F6, 0x2000, 0x20, 0x08000450);
            level_set_vibration(registered_actor_slot(object)->player.port, 0, 100, 3, 0);
            break;
        case 1u:
        case 6u:
        case 11u:
            spawned = level_create_bullet(object, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, damage, 11, mode, 0x13F7, 0x2000, 0x20, 0x08000450);
            kick_step = registered_actor_slot(object)->player.kick_step + 0x10000;
            registered_actor_slot(object)->player.kick_step = kick_step;
            if ((sint32)kick_step > 0x10000)
                registered_actor_slot(object)->player.kick_step = 0x10000;
            level_set_vibration(registered_actor_slot(object)->player.port, 0, 100, 3, 0);
            break;
        case 2u:
            spawned = level_create_rocket(object, first_bone, second_bone, 0, anchor_offset_a, anchor_offset_b, mode, 0x13F1, 0x2000, 0, 0x08000450);
            level_set_vibration(registered_actor_slot(object)->player.port, 0, 100, 7, 0);
            break;
        case 4u:
            spawned = level_create_spread_bullet(object, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, mode, 0x13F7, 0x2000, 0, 0x08000450);
            volume = 0x20000;
            if (spawned)
                registered_actor_slot(spawned)->score_weapon = registered_actor_slot(object)->inventory.selection.active.kind;
            for (count = 1; count < 6; ++count)
            {
                spawned = level_create_spread_bullet(object, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, mode, 0x13F7, 0x2000, 0, 0x08000450);
                if (count < 5 && spawned)
                    registered_actor_slot(spawned)->score_weapon = registered_actor_slot(object)->inventory.selection.active.kind;
            }
            level_set_vibration(registered_actor_slot(object)->player.port, 0, 100, 7, 0);
            break;
        default:
            break;
    }
    if (spawned)
        registered_actor_slot(spawned)->score_weapon = registered_actor_slot(object)->inventory.selection.active.kind;
    if (!(registered_actor_slot(object)->player.flags & 0x200040))
        level_trigger_muzzle_flash(actor_muzzle_flash(object));
    kind = registered_actor_slot(object)->inventory.selection.active.kind;
    row = &level_weapons[kind];
    sample = row->fire.sample;
    if (sample >= 0)
    {
        voice_flags = row->flags >> 3 & 2;
        bank = row->fire.bank;
        if (bank < 0)
            bank = (sint16)registered_actor_slot(object)->playback.material->sound_bank;
        if (kind == 5 || kind == 11)
            volume = 0x20000;
        level_play_voice(bank, sample, object, volume, 0, 0x10000, 0x1800, 0, 0, 0, voice_flags);
    }
    if (registered_actor_slot(object)->inventory.selection.active.kind != 7)
    {
        row = &level_weapons[registered_actor_slot(object)->inventory.selection.active.kind];
        if (!(row->flags & 0x10))
        {
            if ((sint32)(random_next() * 100u) >> 15 > 50)
                level_create_delayed_sound(object, registered_actor_slot(object)->motion.pos.axis, 0x14000);
        }
    }
    ammunition = weapon_magazine(&registered_actor_slot(object)->inventory, (sint8)registered_actor_slot(object)->inventory.selection.active.slot);
    remaining = (uint16)(*ammunition - 1u);
    *ammunition = ((uint16)remaining);
    if (!remaining)
        level_set_actor_property(object, 0x10, 1);
    if (!(player_progress.active_cheats & 0x10))
    {
        amount = registered_actor_slot(object)->player.fire_interval;
        mag = (sint32)amount < 0 ? 0 - amount : amount;
        registered_actor_slot(object)->player.trigger_interval = amount;
        registered_actor_slot(object)->player.fire_delay = mag;
    }
    else
    {
        rate = (sint32)game_heap.free_units >> 6;
        if (rate < 20)
            trigger_interval = registered_actor_slot(object)->player.fire_interval << 2;
        else
        {
            shift = rate < 30 ? 0 : rate < 35 ? 1 : 2;
            amount = registered_actor_slot(object)->player.fire_interval;
            trigger_interval = (sint32)amount >> shift;
            if ((sint32)((sint32)amount < 0 ? 0u - amount : amount) <= (sint32)(1u << shift))
                trigger_interval = (sint32)amount > 0 ? 1 : 0xFFFFFFFF;
        }
        registered_actor_slot(object)->player.trigger_interval = trigger_interval;
        trigger_interval = registered_actor_slot(object)->player.trigger_interval;
        registered_actor_slot(object)->player.fire_delay = (sint32)trigger_interval < 0 ? 0 - trigger_interval : trigger_interval;
    }
    level_update_ammo_text(object);
}

void level_dispatch_player_fire(uint32 object)
{
    LEVEL_WEAPON *row;
    uint32 kind, trigger, fire_interval, flags, first_bone, second_bone, charge_ticks;
    FUNCTION_MARKER(0x8007B350, "LEVEL.BIN");
    flags = registered_actor_slot(object)->frame_flags;

    if (!(flags & 0x4000))
    {
        kind = registered_actor_slot(object)->inventory.selection.active.kind;
        if (kind == 3 || kind == 10)
        {
            trigger = modern_throw(object, level_actor_property(1, object));
            row = &level_weapons[registered_actor_slot(object)->inventory.selection.active.kind];
            first_bone = row->first_bone;
            second_bone = row->second_bone;
            charge_ticks = registered_actor_slot(object)->player.charge_ticks;
            level_update_grenade_throw(object, first_bone, second_bone, trigger & 0xFF, charge_ticks);
        }
        else if (kind == 7)
        {
            if (level_actor_property(1, object))
            {
                fire_interval = registered_actor_slot(object)->player.fire_interval;
                registered_actor_slot(object)->player.trigger_interval = fire_interval;
                registered_actor_slot(object)->player.fire_delay = (sint32)fire_interval < 0 ? 0 - fire_interval : fire_interval;
            }
        }
        else
        {
            row = &level_weapons[equipped_weapon_kind((sint32)(sint8)registered_actor_slot(object)->inventory.selection.active.slot)];
            if (!(row->flags & 1))
            {
                trigger = level_actor_property(1, object);
                row = &level_weapons[registered_actor_slot(object)->inventory.selection.active.kind];

                level_fire_player_weapon(object, row->first_bone, row->second_bone, trigger & 0xFF);
            }
        }
    }
    level_set_actor_property(object, 1, 0);
}
