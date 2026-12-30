#include "level2p_weapons.h"

#include "actors.h"
#include "controls.h"
#include "game_main.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_body.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_effects.h"
#include "level2p_explosions.h"
#include "level2p_hud.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "level2p_world.h"
#include "shell_progress.h"
#include "surfaces.h"
#include "triangles.h"

static void multiplayer_update_grenade_throw(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger, uint32 charge_ticks);
static void multiplayer_fire_player_weapon(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger);

sint32 multiplayer_next_weapon_slot(uint32 owner)
{
    uint32 active_slot;
    uint32 candidate;
    sint32 limit;
    sint32 idx;

    FUNCTION_MARKER(0x80076378, "LEVEL2P.BIN");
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

void multiplayer_begin_weapon_change(uint32 owner, uint32 state_owner)
{
    LEVEL_WEAPON *row;
    uint32 flags, weapon, sound, bank, sound_flags;
    FUNCTION_MARKER(0x8007D430, "LEVEL2P.BIN");
    if ((sint8)((uint32)multiplayer_next_weapon_slot(owner)) == -1)
        return;

    flags = registered_actor_slot(state_owner)->player.flags;
    weapon = registered_actor_slot(state_owner)->inventory.selection.active.kind;
    registered_actor_slot(state_owner)->player.flags = flags | 0x800;
    row = &level_weapons[weapon];
    sound = row->holster.sample;
    if ((sint32)sound >= 0)
    {
        bank = row->holster.bank;
        sound_flags = (uint32)row->flags >> 3 & 2;
        if ((sint32)bank < 0)
        {
            bank = registered_actor_slot(owner)->playback.material->sound_bank;
        }
        multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, 0x10000, 0, 0x8000, 0x3334, 0, 0, 0, sound_flags);
    }
    multiplayer_start_anim_stream(owner, 10, 0, 0);
    registered_actor_slot(state_owner)->player.switching_weapon = 1;
}

uint32 multiplayer_reload_weapon(uint32 owner)
{
    LEVEL_WEAPON *weapon_desc;
    uint32 cheat, kind, capacity, loaded, difference, reserve_word, sound_flags;
    sint32 slot, needed, reserve, sample, bank;
    FUNCTION_MARKER(0x80046500, "LEVEL2P.BIN");
    cheat = player_progress.active_cheats & 0x40;
    kind = registered_actor_slot(owner)->inventory.selection.active.kind;
    slot = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
    capacity = level_weapons[kind].capacity;
    loaded = *weapon_magazine(&registered_actor_slot(owner)->inventory, slot);
    difference = capacity - loaded;
    needed = (sint16)difference;
    if (needed <= 0)
        return 1;
    if (cheat)
    {
        *weapon_magazine(&registered_actor_slot(owner)->inventory, slot) = (uint16)capacity;
    }
    else
    {
        reserve = (sint16)*weapon_reserve(&registered_actor_slot(owner)->inventory, slot);
        reserve_word = *weapon_reserve(&registered_actor_slot(owner)->inventory, slot);
        if (needed < reserve)
        {
            *weapon_magazine(&registered_actor_slot(owner)->inventory, slot) = (uint16)capacity;
            slot = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
            *weapon_reserve(&registered_actor_slot(owner)->inventory, slot) = (uint16)(*weapon_reserve(&registered_actor_slot(owner)->inventory, slot) - difference);
        }
        else
        {
            if (reserve <= 0)
                return (sint16)loaded > 0;
            *weapon_magazine(&registered_actor_slot(owner)->inventory, slot) = (uint16)(loaded + reserve_word);
            slot = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
            *weapon_reserve(&registered_actor_slot(owner)->inventory, slot) = (uint16)0;
        }
    }
    kind = registered_actor_slot(owner)->inventory.selection.active.kind;
    if (kind == 3 || kind == 10)
    {
        slot = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
        if ((sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, slot))
            multiplayer_set_actor_property(owner, 0x10, 0);
    }
    else if (!registered_actor_slot(owner)->player.switching_weapon)
    {
        multiplayer_start_anim_stream(owner, 9, 1, 0);
        kind = registered_actor_slot(owner)->inventory.selection.active.kind;
        weapon_desc = &level_weapons[kind];
        sample = weapon_desc->reload.sample;
        if (sample >= 0)
        {
            sound_flags = weapon_desc->flags >> 3 & 2;
            bank = weapon_desc->reload.bank;
            if (bank < 0)
                bank = (sint16)registered_actor_slot(owner)->playback.material->sound_bank;
            multiplayer_play_voice(bank, sample, owner, 0x20000, 0, 0x7FFF, 0, 0, 0, 0, sound_flags);
        }
    }
    multiplayer_update_ammo_text(owner);
    return 1;
}

void multiplayer_dispatch_player_fire(uint32 owner)
{
    uint32 flags, kind, trigger, fire_interval, idx, first_bone, second_bone, charge_ticks, mag;
    FUNCTION_MARKER(0x800775E4, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->frame_flags;
    /* unchecked guest pointers and signed indices follow the original */
    if (!(flags & 0x4000))
    {
        kind = registered_actor_slot(owner)->inventory.selection.active.kind;
        if (kind == 3 || kind == 10)
        {
            trigger = modern_throw(owner, multiplayer_actor_property(1, owner));
            idx = registered_actor_slot(owner)->inventory.selection.active.kind;
            first_bone = level_weapons[idx].first_bone;
            second_bone = level_weapons[idx].second_bone;
            charge_ticks = registered_actor_slot(owner)->player.charge_ticks;
            multiplayer_update_grenade_throw(owner, first_bone, second_bone, trigger & 0xFF, charge_ticks);
        }
        else if (kind == 7)
        {
            if (multiplayer_actor_property(1, owner))
            {
                fire_interval = registered_actor_slot(owner)->player.fire_interval;
                mag = (sint32)fire_interval < 0 ? 0 - fire_interval : fire_interval;
                registered_actor_slot(owner)->player.trigger_interval = fire_interval;
                registered_actor_slot(owner)->player.fire_delay = mag;
            }
        }
        else
        {
            idx = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
            idx = equipped_weapon_kind((sint32)idx);
            if (!(level_weapons[idx].flags & 1))
            {
                trigger = multiplayer_actor_property(1, owner);
                idx = registered_actor_slot(owner)->inventory.selection.active.kind;

                multiplayer_fire_player_weapon(owner, level_weapons[idx].first_bone, level_weapons[idx].second_bone, trigger & 0xFF);
            }
        }
    }
    multiplayer_set_actor_property(owner, 1, 0);
}

void multiplayer_equip_weapon(uint32 owner)
{
    const LEVEL_WEAPON *binding;
    uint32 flags, proj, can_zoom, recoil, loaded, idx, weapon, model_id, unavailable, sound, bank, sound_flags;
    FUNCTION_MARKER(0x8007A898, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->player.flags;
    if (flags & 0x200040)
    {
        proj = registered_actor_slot(owner)->player.proj;
        proj >>= 2;
        registered_actor_slot(owner)->player.proj = proj;
        if (proj < 400)
            registered_actor_slot(owner)->player.proj = 400;
        terrain.near_depth = 250;
        terrain.subdiv_depth = 1;
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = flags & 0xFFDFFFBF;
    }
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = flags & 0xFFFFFFDF;
    /* TODO: Original signed slot index, weapon tables and model pointers are unchecked */
    idx = (sint32)(sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
    weapon = equipped_weapon_kind((sint32)idx);
    registered_actor_slot(owner)->inventory.selection.active.kind = (uint8)weapon;
    multiplayer_release_model(&registered_actor_slot(owner)->playback, owner, 0);
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    binding = &level_weapons[weapon];
    can_zoom = binding->can_zoom;
    registered_actor_slot(owner)->player.can_zoom = (uint16)can_zoom;
    recoil = binding->recoil;
    registered_actor_slot(owner)->player.fire_interval = recoil;
    model_id = binding->model_id;
    multiplayer_bind_model(&registered_actor_slot(owner)->playback, model_id, 0x147, owner);
    multiplayer_start_anim_stream(owner, 2, 1, 0);
    multiplayer_update_anim_streams(owner);
    multiplayer_update_ammo_icon(owner);
    multiplayer_attach_weapon(owner, 1);
    idx = (sint32)(sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
    loaded = (sint32)(sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)idx);
    unavailable = 0;
    if (!loaded)
    {
        weapon = equipped_weapon_kind((sint32)idx);
        if (!(level_weapons[weapon].flags & 1))
            unavailable = 1;
    }
    multiplayer_set_actor_property(owner, 0x10, unavailable);
    multiplayer_fade_object_voices(owner, 10);
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    binding = &level_weapons[weapon];
    sound = binding->equip.sample;
    sound_flags = (uint32)binding->flags >> 3 & 2;
    if ((sint32)sound >= 0)
    {
        bank = binding->equip.bank;
        if ((sint32)bank < 0)
        {
            bank = registered_actor_slot(owner)->playback.material->sound_bank;
        }
        multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, 0x10000, 0, 0x8000, 0x3334, 0, 0, 0, sound_flags);
    }
    multiplayer_set_actor_property(owner, 0x11, 0);
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.switching_weapon = 0;
    if (flags & 2)
        registered_actor_slot(owner)->col_height = 0x960000;
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    binding = &level_weapons[weapon];
    multiplayer_init_muzzle_flash(actor_muzzle_flash(owner), owner, 0, binding->muzzle_bone, &binding->muzzle_offset);
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    if (weapon == 3 || weapon == 10)
    {
        registered_actor_slot(owner)->player.throw_frame = (uint16)0;
        registered_actor_slot(owner)->player.throw_end = (uint16)0;
    }
    registered_actor_slot(owner)->shapes[0].damage = 0x80000;
    registered_actor_slot(owner)->shapes[0].default_damage = 0x80000;
}

static void multiplayer_update_grenade_throw(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger, uint32 charge_ticks)
{
    const SVECTOR *first_anchor = NULL, *second_anchor = NULL;
    LEVEL_WEAPON *row;
    SVECTOR impact, dir;
    SVECTOR n;
    ACTOR_IMPACT hit;
    uint32 end[3], distance;
    uint32 weapon_slot, loaded, throw_end, vel_y, player_x, player_z, abs_dz, offset_x, offset_y, frame_x, frame_y, frame_z, candidate_roles, col_mask, end_x, end_y, end_z, counter, limit, weapon, projectile_flags, candidate_flags, fire_interval, mag, projectile;
    uint32 grenade_model, floor, height;
    uint32 axis_x, axis_y, axis_z, x, y, z, dx, dz, largest, smaller, product;
    uint32 candidate_actor, candidate, nearest, sound, bank;
    FUNCTION_MARKER(0x80079AC0, "LEVEL2P.BIN");

    /* original player, model and resource indices are unchecked */
    if (trigger & 0xFF)
    {
        weapon_slot = (sint32)(sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
        loaded = (sint32)(sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)weapon_slot);
        if (loaded)
        {
            counter = registered_actor_slot(owner)->player.throw_ticks;
            if (counter)
                goto advance_throw;
            multiplayer_set_actor_property(owner, 0x10, 1);
            if ((sint32)charge_ticks < 12)
            {
                multiplayer_start_anim_stream(owner, 12, 1, 0);
                weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
                registered_actor_slot(owner)->player.throw_delay = weapon == 10 ? 18 : 8;
                registered_actor_slot(owner)->player.throw_frame = (uint16)30;
                registered_actor_slot(owner)->player.throw_end = (uint16)48;
            }
            else
            {
                multiplayer_start_anim_stream(owner, 14, 1, 0);
                weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
                registered_actor_slot(owner)->player.throw_delay = weapon == 10 ? 15 : 8;
                throw_end = registered_actor_slot(owner)->player.throw_end;
                registered_actor_slot(owner)->player.throw_end = (uint16)48;
                registered_actor_slot(owner)->player.throw_frame = (uint16)throw_end;
            }
            fire_interval = registered_actor_slot(owner)->player.fire_interval;
            registered_actor_slot(owner)->player.throw_ticks = 1;
            mag = (sint32)fire_interval < 0 ? 0 - fire_interval : fire_interval;
            registered_actor_slot(owner)->player.trigger_interval = fire_interval;
            registered_actor_slot(owner)->player.fire_delay = mag;
            multiplayer_update_ammo_text(owner);
        }
    }
    counter = registered_actor_slot(owner)->player.throw_ticks;
    if (!counter)
        return;
advance_throw:
    limit = registered_actor_slot(owner)->player.throw_delay;
    registered_actor_slot(owner)->player.throw_ticks = counter + 1;
    if ((sint32)counter < (sint32)limit)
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
    projectile = multiplayer_create_grenade(owner, grenade_model, first_bone, second_bone, 90, charge_ticks * 2 + 55, 0, first_anchor, second_anchor);
    if (projectile)
    {
        weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
        registered_actor_slot(projectile)->kind = 0x13F3;
        projectile_flags = registered_actor_slot(projectile)->flags;
        registered_actor_slot(projectile)->col_mask = 0x08000451;
        registered_actor_slot(projectile)->score_weapon = (sint16)weapon;
        registered_actor_slot(projectile)->flags = projectile_flags | 0x80000000;
        floor = registered_actor_slot(owner)->motion.floor_y;
        height = registered_actor_slot(projectile)->motion.pos.wrap.y;
        if ((sint32)floor < (sint32)height)
        {
            registered_actor_slot(projectile)->motion.pos.wrap.y = floor - 0x200000;
            vel_y = registered_actor_slot(projectile)->motion.vel.wrap.y;
            if ((sint32)vel_y > 0x370000)
                registered_actor_slot(projectile)->motion.vel.wrap.y = 0x370000;
        }
        axis_x = (uint16)registered_actor_slot(projectile)->matrix.m[0][2];
        axis_y = (uint16)registered_actor_slot(projectile)->matrix.m[1][2];
        axis_z = (uint16)registered_actor_slot(projectile)->matrix.m[2][2];
        /* query output padding is not consumed by this owner */
        x = (sint32)(sint16)(registered_actor_slot(projectile)->motion.pos.wrap.x >> 16);
        player_x = (sint32)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        impact.vy = 0;
        dx = x - player_x;
        impact.vx = (sint16)dx;
        dx = (sint32)(sint16)dx;
        z = (sint32)(sint16)(registered_actor_slot(projectile)->motion.pos.wrap.z >> 16);
        player_z = (sint32)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        if ((sint32)dx < 0)
            dx = 0 - dx;
        dz = z - player_z;
        abs_dz = (sint32)(sint16)dz;
        if ((sint32)abs_dz < 0)
            abs_dz = 0 - abs_dz;
        largest = dx;
        impact.vz = (sint16)dz;
        smaller = abs_dz;
        if (largest < abs_dz)
        {
            smaller = largest;
            largest = abs_dz;
        }
        largest += smaller >> 2;
        distance = largest;
        offset_x = (sint32)((0 - (uint32)(sint32)(sint16)axis_x) * largest) >> 12;
        x = registered_actor_slot(projectile)->motion.pos.wrap.x;
        end[0] = x + (offset_x << 16);
        offset_y = (sint32)((0 - (uint32)(sint32)(sint16)axis_y) * largest) >> 12;
        y = registered_actor_slot(projectile)->motion.pos.wrap.y;
        end[1] = y + (offset_y << 16);
        z = registered_actor_slot(projectile)->motion.pos.wrap.z;
        end[2] = z + (((uint32)((sint32)((0 - (uint32)(sint32)(sint16)axis_z) * largest) >> 12)) << 16);
        if ((sint32)multiplayer_trace_world(registered_actor_slot(projectile)->motion.pos.axis, end, &n, &impact, &distance, &hit, 0) >= 0)
        {
            product = (0 - (uint32)(sint32)(sint16)axis_x) * 5;
            x = impact.vx;
            registered_actor_slot(projectile)->motion.pos.wrap.x = (x + ((sint32)product >> 10)) << 16;
            product = (0 - (uint32)(sint32)(sint16)axis_y) * 5;
            y = impact.vy;
            registered_actor_slot(projectile)->motion.pos.wrap.y = (y + ((sint32)product >> 10)) << 16;
            product = (0 - (uint32)(sint32)(sint16)axis_z) * 5;
            z = impact.vz;
            registered_actor_slot(projectile)->motion.pos.wrap.z = (z + ((sint32)product >> 10)) << 16;
            floor = registered_actor_slot(owner)->motion.floor_y;
            height = registered_actor_slot(projectile)->motion.pos.wrap.y;
            if ((sint32)floor < (sint32)height)
                registered_actor_slot(projectile)->motion.pos.wrap.y = floor - 0x200000;
        }
        x = end[0];
        y = end[1];
        z = end[2];
        registered_actor_slot(projectile)->motion.frame_pos.wrap.x = x;
        registered_actor_slot(projectile)->motion.frame_pos.wrap.y = y;
        registered_actor_slot(projectile)->motion.frame_pos.wrap.z = z;
        x = registered_actor_slot(projectile)->motion.pos.wrap.x;
        frame_x = registered_actor_slot(projectile)->motion.frame_pos.wrap.x;
        x -= frame_x;
        dir.vx = (sint16)((sint32)x >> 16);
        y = registered_actor_slot(projectile)->motion.pos.wrap.y;
        frame_y = registered_actor_slot(projectile)->motion.frame_pos.wrap.y;
        y -= frame_y;
        dir.vy = (sint16)((sint32)y >> 16);
        z = registered_actor_slot(projectile)->motion.pos.wrap.z;
        frame_z = registered_actor_slot(projectile)->motion.frame_pos.wrap.z;
        z -= frame_z;
        dir.vz = (sint16)((sint32)z >> 16);
        y = (uint16)dir.vy;
        z = (uint16)dir.vz;
        xport_gte_write_data(9, ((uint16)dir.vx));
        xport_gte_write_data(10, y);
        xport_gte_write_data(11, z);
        xport_gte_execute(0xA00428);
        xport_gte_read_data(25);
        xport_gte_read_data(26);
        xport_gte_read_data(27);
        dir.pad = 0;
        game_bind_normalization();
        VectorNormalSS(&dir, &dir);
        nearest = 999999999;
        candidate = 0;
        candidate_actor = actor_id(actors.head);
        /* TODO: original actor list assumes no cycles */
        while (candidate_actor)
        {
            candidate_flags = registered_actor_slot(candidate_actor)->flags;
            if (!(candidate_flags & 0x20080000))
            {
                candidate_roles = registered_actor_slot(candidate_actor)->roles;
                if (!(candidate_roles & 6))
                {
                    col_mask = registered_actor_slot(projectile)->col_mask;
                    if (col_mask & candidate_flags && candidate_actor != projectile && candidate_actor != owner && !(candidate_flags & 0x08000000))
                    {
                        if (multiplayer_query_motion_sphere(projectile, candidate_actor, &dir, &distance))
                        {
                            if ((sint32)distance < (sint32)nearest)
                            {
                                nearest = distance;
                                candidate = candidate_actor;
                            }
                        }
                    }
                }
            }
            candidate_actor = actor_id(registered_actor_slot(candidate_actor)->next);
        }
        if (candidate)
        {
            end_x = end[0];
            registered_actor_slot(projectile)->motion.pos.wrap.x = end_x;
            end_y = end[1];
            registered_actor_slot(projectile)->motion.pos.wrap.y = end_y;
            end_z = end[2];
            registered_actor_slot(projectile)->motion.pos.wrap.z = end_z;
            multiplayer_build_actor_matrix(projectile);
            multiplayer_refresh_col_bounds(projectile);
        }
    }
    if (!(player_progress.active_cheats & 0x40))
    {
        weapon_slot = (sint32)(sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
        loaded = *weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)weapon_slot);
        *weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)weapon_slot) = (uint16)(loaded - 1);
    }
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    row = &level_weapons[weapon];
    sound = row->fire.sample;
    if ((sint32)sound >= 0)
    {
        bank = row->fire.bank;
        if ((sint32)bank < 0)
        {
            bank = registered_actor_slot(owner)->playback.material->sound_bank;
        }
        multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, 0x20000, 0, 0x10000, 0x1800, 0, 0, 0, 0);
    }
    registered_actor_slot(owner)->player.throw_ticks = 0;
}

static void multiplayer_fire_player_weapon(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger)
{
    const SVECTOR *anchor_offset_a = NULL, *anchor_offset_b = NULL;
    LEVEL_WEAPON *row;
    uint32 mode, weapon_slot, volume, player_flags, effect_flags, weapon, damage;
    uint32 timed = 0, projectile = 0;
    uint32 loaded, kick_step, active_kind, random, remaining, port, sound, bank, sound_flags, fire_interval, mag, shift;
    uint16 *ammunition;
    FUNCTION_MARKER(0x8007A150, "LEVEL2P.BIN");

    if (!(trigger & 0xFF))
        return;
    /* TODO: Original model, player and weapon table indices are unchecked */
    if (registered_actor_slot(owner)->playback.skeleton)
    {
        anchor_offset_a = &registered_actor_slot(owner)->playback.material->anchor_offsets[0];
        anchor_offset_b = &registered_actor_slot(owner)->playback.material->anchor_offsets[1];
        first_bone = registered_actor_slot(owner)->playback.material->anchor_bones[0];
        second_bone = registered_actor_slot(owner)->playback.material->anchor_bones[1];
    }
    weapon_slot = (sint32)(sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
    loaded = (sint32)(sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)weapon_slot);
    if ((sint32)loaded <= 0)
        return;
    mode = registered_actor_slot(owner)->player.sight.mode;
    volume = 0x17FFF;
    switch (mode)
    {
        case 0:
        case 1:
        case 7:
        case 8:
            timed = !modern_active;
            break;
        default:
            break;
    }
    player_flags = registered_actor_slot(owner)->player.flags;
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    registered_actor_slot(owner)->player.flags = player_flags | 0x40000;
    damage = level_weapons[weapon].damage;
    switch (weapon)
    {
        case 0:
        case 5:
        case 8:
        case 9:
            projectile = multiplayer_create_bullet(owner, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, damage, 0, timed, 0x13F6, 0x2000, 0x20, 0x08000451);
            port = registered_actor_slot(owner)->player.port;
            multiplayer_set_vibration(port, 0, 100, 3, 0);
            break;
        case 12:
            projectile = multiplayer_create_bullet(owner, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, 0x28000, 0, timed, 0x13F6, 0x2000, 0x20, 0x08000451);
            port = registered_actor_slot(owner)->player.port;
            multiplayer_set_vibration(port, 0, 100, 3, 0);
            break;
        case 1:
        case 6:
        case 11:
            projectile = multiplayer_create_bullet(owner, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, damage, 11, timed, 0x13F7, 0x2000, 0x20, 0x08000451);
            kick_step = registered_actor_slot(owner)->player.kick_step;
            kick_step += 0x10000;
            registered_actor_slot(owner)->player.kick_step = kick_step;
            if ((sint32)kick_step > 0x10000)
                registered_actor_slot(owner)->player.kick_step = 0x10000;
            port = registered_actor_slot(owner)->player.port;
            multiplayer_set_vibration(port, 0, 100, 3, 0);
            break;
        case 2:
            projectile = multiplayer_create_rocket(owner, first_bone, second_bone, 0, anchor_offset_a, anchor_offset_b, timed, 0x13F1, 0x2000, 0, 0x08000451);
            port = registered_actor_slot(owner)->player.port;
            multiplayer_set_vibration(port, 0, 100, 7, 0);
            break;
        case 4:
            /* TODO: Original first five pellet results are stored through without null checks */
            projectile = multiplayer_create_spread_bullet(owner, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, timed, 0x13F7, 0x2000, 0, 0x08000451);
            active_kind = registered_actor_slot(owner)->inventory.selection.active.kind;
            volume = 0x20000;
            if (projectile)
                registered_actor_slot(projectile)->score_weapon = (sint16)active_kind;
            projectile = multiplayer_create_spread_bullet(owner, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, timed, 0x13F7, 0x2000, 0, 0x08000451);
            active_kind = registered_actor_slot(owner)->inventory.selection.active.kind;
            if (projectile)
                registered_actor_slot(projectile)->score_weapon = (sint16)active_kind;
            projectile = multiplayer_create_spread_bullet(owner, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, timed, 0x13F7, 0x2000, 0, 0x08000451);
            active_kind = registered_actor_slot(owner)->inventory.selection.active.kind;
            if (projectile)
                registered_actor_slot(projectile)->score_weapon = (sint16)active_kind;
            projectile = multiplayer_create_spread_bullet(owner, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, timed, 0x13F7, 0x2000, 0, 0x08000451);
            active_kind = registered_actor_slot(owner)->inventory.selection.active.kind;
            if (projectile)
                registered_actor_slot(projectile)->score_weapon = (sint16)active_kind;
            projectile = multiplayer_create_spread_bullet(owner, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, timed, 0x13F7, 0x2000, 0, 0x08000451);
            active_kind = registered_actor_slot(owner)->inventory.selection.active.kind;
            if (projectile)
                registered_actor_slot(projectile)->score_weapon = (sint16)active_kind;
            projectile = multiplayer_create_spread_bullet(owner, first_bone, second_bone, 0, 0, anchor_offset_a, anchor_offset_b, timed, 0x13F7, 0x2000, 0, 0x08000451);
            port = registered_actor_slot(owner)->player.port;
            multiplayer_set_vibration(port, 0, 100, 7, 0);
            break;
        default:
            break;
    }
    if (projectile)
    {
        active_kind = registered_actor_slot(owner)->inventory.selection.active.kind;
        registered_actor_slot(projectile)->score_weapon = (sint16)active_kind;
    }
    player_flags = registered_actor_slot(owner)->player.flags;
    if (!(player_flags & 0x200040))
        multiplayer_trigger_muzzle_flash(actor_muzzle_flash(owner));
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    row = &level_weapons[weapon];
    sound = row->fire.sample;
    if ((sint32)sound >= 0)
    {
        bank = row->fire.bank;
        sound_flags = (uint32)row->flags >> 3 & 2;
        if ((sint32)bank < 0)
        {
            bank = registered_actor_slot(owner)->playback.material->sound_bank;
        }
        if (weapon == 5 || weapon == 11)
            volume = 0x20000;
        multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, volume, 0, 0x10000, 0x1800, 0, 0, 0, sound_flags);
    }
    weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
    if (weapon != 7)
    {
        weapon = registered_actor_slot(owner)->inventory.selection.active.kind;
        if (!(level_weapons[weapon].flags & 0x10))
        {
            random = random_next();
            random *= 100;
            if ((sint32)random >> 15 >= 51)
                multiplayer_create_delayed_sound(owner, registered_actor_slot(owner)->motion.pos.axis, 0x14000);
        }
    }
    weapon_slot = (sint32)(sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
    ammunition = weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)weapon_slot);
    remaining = *ammunition;
    remaining -= 1;
    *ammunition = (uint16)remaining;
    if (!(remaining & 0xFFFF))
        multiplayer_set_actor_property(owner, 0x10, 1);
    effect_flags = registered_actor_slot(owner)->player.effect_flags;
    if (effect_flags & 8)
    {
        fire_interval = registered_actor_slot(owner)->player.fire_interval;
        shift = registered_actor_slot(owner)->player.fire_shift;
        mag = (sint32)fire_interval < 0 ? 0 - fire_interval : fire_interval;
        /* Unsigned shift permits bit31 before the original signed comparison */
        if ((sint32)mag > (sint32)(1u << (shift & 31)))
        {
            registered_actor_slot(owner)->player.trigger_interval = (sint32)fire_interval >> (shift & 31);
            mag = (sint32)fire_interval < 0 ? 0 - fire_interval : fire_interval;
            registered_actor_slot(owner)->player.fire_delay = (sint32)mag >> (shift & 31);
        }
        else
        {
            registered_actor_slot(owner)->player.trigger_interval = (sint32)fire_interval > 0 ? 1 : 0xFFFFFFFF;
            registered_actor_slot(owner)->player.fire_delay = 1;
        }
    }
    else
    {
        fire_interval = registered_actor_slot(owner)->player.fire_interval;
        mag = (sint32)fire_interval < 0 ? 0 - fire_interval : fire_interval;
        registered_actor_slot(owner)->player.trigger_interval = fire_interval;
        registered_actor_slot(owner)->player.fire_delay = mag;
    }
    multiplayer_update_ammo_text(owner);
}
