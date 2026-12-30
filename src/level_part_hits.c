#include "level_part_hits.h"
#include "hd.h"

#include "actors.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "heap.h"
#include "level_actors.h"
#include "level_body.h"
#include "level_collision.h"
#include "level_combat.h"
#include "level_contacts.h"
#include "level_effects.h"
#include "level_messages.h"
#include "level_models.h"
#include "level_music.h"
#include "level_parts.h"
#include "level_scene.h"
#include "level_steering.h"
#include "models.h"
#include "render.h"
#include "shell_progress.h"

static uint32 level_part_hit_events(uint32 owner, uint32 flags);
static void level_draw_part_hit_actor(uint32 owner);

static uint32 level_handle_part_hit(uint32 owner, uint32 part, uint32 target, uint32 target_idx)
{
    ACTOR_PART *detachable_part;
    uint32 target_kind, old_health, prev_shape_kind = 0, actor_flags, target_roles, owner_kind, hit_kind, hits, floor_limit;
    uint32 *grp_hits, *part_hits;
    uint32 prev_grp_hits, prev_part_hits, spawned, sample;
    uint32 health;
    sint32 numerator, divisor;
    FUNCTION_MARKER(0x80055864, "LEVEL.BIN");
    target_kind = registered_actor_slot(target)->kind;
    old_health = registered_actor_slot(owner)->health;
    if (target_kind - 0x13F0 < 10)
    {
        if (projectile_shooter(actor_projectile(target)) == owner)
            return 0;
    }
    target_kind = registered_actor_slot(target)->kind;
    owner_kind = registered_actor_slot(owner)->kind;
    if (target_kind == owner_kind || target_kind - 0x13F0 < 10 && registered_actor_slot(target)->flags & 4)
    {
        level_apply_part_damage(owner, (sint32)part, target, (sint32)target_idx);
        hit_kind = registered_actor_slot(target)->kind;
        level_set_actor_property(owner, 0x18, hit_kind);
        level_set_actor_property(owner, 0xC, part);
        actor_flags = registered_actor_slot(owner)->flags;
        if (!(actor_flags & 0x20000000) && (sint32)registered_actor_slot(owner)->health >= 0)
            return 1;
        level_set_actor_property(owner, 0xD, 0);
        registered_actor_slot(owner)->health = 0;
        return 1;
    }
    if (target_idx != 0xFFFFFFFF)
    {
        if (target_idx >= ACTOR_SHAPE_LIMIT)
            runtime_error("Contact shape", target_idx);
        prev_shape_kind = registered_actor_slot(target)->shapes[target_idx].kind;
    }
    level_apply_part_damage(owner, (sint32)part, target, (sint32)target_idx);
    hit_kind = registered_actor_slot(target)->kind;
    level_set_actor_property(owner, 0x18, hit_kind);
    level_set_actor_property(owner, 0xC, part);
    if (old_health != registered_actor_slot(owner)->health)
    {
        if (!(registered_actor_slot(target)->roles & 0x100000) && !(registered_actor_slot(target)->flags & 1) && registered_actor_slot(target)->score_weapon != -1)
        {
            hits = mission_stats.hits;
            target_roles = registered_actor_slot(target)->roles;
            mission_stats.hits = hits + 1;
            registered_actor_slot(target)->roles = target_roles | 0x100000;
        }
        grp_hits = 0;
        part_hits = 0;
        switch (part)
        {
            case 0:
                detachable_part = &registered_actor_slot(owner)->parts[1];
                spawned = 0;
                if (detachable_part->flags & 1 && !(detachable_part->flags & 0x1E))
                {
                    if ((random_next() * 100) >> 15 < 50)
                        spawned = 1;
                }
                if (spawned)
                {
                    if (detachable_part->playback.material->identity != actors.part_profiles[1].replacement && actors.part_profiles[1].replacement)
                    {
                        level_release_model(&detachable_part->playback, 0, 0);
                        level_bind_model(&detachable_part->playback, actors.part_profiles[1].replacement, 0x156, 0);
                    }
                    level_launch_detached_part(detachable_part, actors.players[0], actors.part_profiles[1].speed, actors.part_profiles[1].vertical, actors.part_profiles[1].lifetime, actors.part_profiles[1].friction, actors.part_profiles[1].unused, actors.part_profiles[1].gravity, actors.part_profiles[1].bounces, actors.part_profiles[1].spin, 0x40000000);
                    detachable_part->playback.owner_handle = 0;
                    detachable_part->playback.parent = NULL;
                    detachable_part->bone = 0;
                    detachable_part->flags |= 2;
                    floor_limit = registered_actor_slot(owner)->motion.pos.wrap.y;
                    level_step_detached_part(detachable_part, (sint32)floor_limit);
                    sample = 0x25;
                    if (detachable_part->playback.material->identity == 0x8A522920 || detachable_part->playback.material->identity == 0xAA1714FE)
                        sample = 0x23;
                    else
                    {
                        health = registered_actor_slot(owner)->health;
                        level_apply_damage(owner, health, target);
                    }
                    if (registered_actor_slot(target)->kind == 0x31)
                    {
                        grp_hits = &mission_stats.hit_grps[1];
                        part_hits = &mission_stats.part_hits[6];
                        break;
                    }
                    level_play_voice(0, sample, owner, 0x20000, 0, 0x10000, 0x1800, 0, 0, 0, 0);
                }
                else
                {
                    health = registered_actor_slot(owner)->health;
                    level_apply_damage(owner, health, target);
                }
                if (registered_actor_slot(target)->kind == 0x31)
                {
                    grp_hits = &mission_stats.hit_grps[1];
                    part_hits = &mission_stats.part_hits[6];
                }
                else
                    grp_hits = &mission_stats.hit_grps[0];
                break;
            case 1:
            case 2:
                if (registered_actor_slot(target)->kind == 0x31)
                {
                    grp_hits = &mission_stats.hit_grps[1];
                    part_hits = &mission_stats.part_hits[6];
                }
                else
                {
                    grp_hits = &mission_stats.hit_grps[2];
                    part_hits = &mission_stats.part_hits[part - 1];
                }
                break;
            case 3:
            case 4:
                grp_hits = &mission_stats.hit_grps[1];
                part_hits = &mission_stats.part_hits[part - 1];
                break;
            case 5:
            case 6:
                grp_hits = &mission_stats.hit_grps[2];
                part_hits = &mission_stats.part_hits[part - 1];
                break;
            case 7:
                grp_hits = &mission_stats.hit_grps[1];
                part_hits = &mission_stats.part_hits[6];
                break;
            case 8:
                grp_hits = &mission_stats.hit_grps[1];
                part_hits = &mission_stats.part_hits[7];
                break;
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
            case 16:
                grp_hits = &mission_stats.hit_grps[3];
                part_hits = &mission_stats.part_hits[part - 1];
                break;
        }
        if (grp_hits)
        {
            prev_grp_hits = *grp_hits;
            if (part_hits)
            {
                prev_part_hits = *part_hits;
                *grp_hits = prev_grp_hits + 1;
                *part_hits = prev_part_hits + 1;
            }
            else
                *grp_hits = prev_grp_hits + 1;
        }
        target_kind = registered_actor_slot(target)->kind;
        if (target_kind == 1 && target_idx != 0xFFFFFFFF && prev_shape_kind == 5)
        {
            registered_actor_slot(target)->shapes[target_idx].kind = target_kind;
            level_play_voice(0, 0x22, owner, 0x20000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
        }
    }
    if (level_actor_property(0xD, owner) != 0xFFFFFFFF)
    {
        actor_flags = registered_actor_slot(owner)->flags;
        if (!(actor_flags & 0x20000000) && (sint32)(health = registered_actor_slot(owner)->health) > 0)
        {
            numerator = health * 100;
            divisor = registered_actor_slot(owner)->initial_health;
            if (!divisor)
            {
                /* TODO: permitted native boundary for the original guest BREAK */
                runtime_error("Original enemy contact division BREAK 0x1C00", 0x80055FB4);
                return 0;
            }
            if (divisor == -1 && numerator == -2147483647 - 1)
            {
                runtime_error("Original enemy contact division BREAK 0x1800", 0x80055FCC);
                return 0;
            }
            level_set_actor_property(owner, 0xD, numerator / divisor);
            if (!(registered_actor_slot(owner)->flags & 0x20000000))
            {
                if ((sint32)level_actor_property(0xD, owner) < 10)
                {
                    health = registered_actor_slot(owner)->health;
                    level_apply_damage(owner, health, target);
                }
            }
        }
        else
        {
            level_set_actor_property(owner, 0xD, 0);
            actor_flags = registered_actor_slot(owner)->flags;
            registered_actor_slot(owner)->health = 0;
            registered_actor_slot(owner)->flags = actor_flags | 0x20000000;
        }
    }
    target_kind = registered_actor_slot(target)->kind;
    if (target_kind - 0x13F0 < 10 && !(registered_actor_slot(target)->flags & 4))
        level_send_direct_message(owner, 0, 1);
    return 1;
}

static void level_release_part_hit_actor(uint32 owner)
{
    uint32 live_count, slot_handle, parent, steering_reservation;
    FUNCTION_MARKER(0x80056288, "LEVEL.BIN");
    live_count = level_actor_pools.live_count - 1;
    level_actor_pools.live_count = live_count;
    if ((sint32)live_count < 0)
        level_actor_pools.live_count = 0;
    slot_handle = registered_actor_slot(owner)->slot_handle;
    parent = resolve_actor_handle(slot_handle);
    slot_handle = registered_actor_slot(owner)->slot_handle;
    if (resolve_actor_handle(slot_handle))
    {
        if (actor_handle_resolves_to(registered_actor_slot(parent)->slot_handle, owner))
            registered_actor_slot(parent)->slot_handle = 0;
    }
    level_release_attached_models(owner);
    if (registered_actor_slot(owner)->flags & 0x20000000)
    {
        registered_actor_slot(owner)->desc->flags |= 2;
    }
    level_release_model(&registered_actor_slot(owner)->playback, owner, 2);
    level_detach_handlers(owner, 0);
    steering_reservation = registered_actor_slot(owner)->steering.allocation;
    if (steering_reservation)
        game_heap_release(steering_reservation);
    level_release_actor_storage(registered_actor_slot(owner)->pool_slot, 2);
    level_actor_pools.part_hit_active = 0;
}

static void level_after_impact_trails(void)
{
    FUNCTION_MARKER(0x800563E8, "LEVEL.BIN");
}

static void level_update_range_properties(uint32 owner, uint32 player)
{
    sint32 long_range, medium_range, short_range;
    uint32 flags;
    FUNCTION_MARKER(0x80055528, "LEVEL.BIN");
    if (!actors.range_cached)
    {
        long_range = registered_actor_slot(owner)->steering.range;
        actors.range_cached = 1;
        actors.first_range_third = (sint16)(long_range / 3);
    }
    flags = registered_actor_slot(player)->player.flags;
    long_range = registered_actor_slot(owner)->steering.range;
    if (flags & 2)
    {
        short_range = long_range >> 2;
        medium_range = (long_range >> 1) - (long_range >> 3);
        long_range -= short_range;
    }
    else
    {
        medium_range = long_range >> 1;
        short_range = actors.first_range_third;
    }
    level_set_actor_property(owner, 5, long_range);
    level_set_actor_property(owner, 6, medium_range);
    level_set_actor_property(owner, 7, short_range);
}

static void level_update_part_hit_actor(uint32 owner)
{
    uint32 player, kind, slot_handle, parent, fire_mode, detach_flags, yaw, impact_bone;
    FUNCTION_MARKER(0x80055628, "LEVEL.BIN");
    HIT_PARTICLES *particles = &registered_actor_slot(owner)->hit_particles;
    player = level_closest_player(owner);
    kind = level_actor_property(0xF, owner);
    if ((sint16)(registered_actor_slot(owner)->health >> 16) <= 0)
    {
        slot_handle = registered_actor_slot(owner)->slot_handle;
        registered_actor_slot(owner)->health = 0;
        parent = resolve_actor_handle(slot_handle);
        slot_handle = registered_actor_slot(owner)->slot_handle;
        if (resolve_actor_handle(slot_handle))
        {
            if (actor_handle_resolves_to(registered_actor_slot(parent)->slot_handle, owner))
                registered_actor_slot(parent)->slot_handle = 0;
        }
    }
    level_update_range_properties(owner, player);
    fire_mode = level_actor_property(0x16, owner);
    registered_actor_slot(owner)->fire.mode = (uint8)fire_mode;
    level_fire_actor_weapon(owner, player, kind & 0xFF, &registered_actor_slot(owner)->parts[0]);
    fire_mode = registered_actor_slot(owner)->fire.mode;
    level_set_actor_property(owner, 0x16, fire_mode);
    level_update_detached_parts(owner);
    detach_flags = level_actor_property(0x1A, owner);
    if (detach_flags)
    {
        detach_flags = level_actor_property(0x1A, owner);
        level_detach_actor_parts(owner, detach_flags, level_actor_property(0x1B, owner));
    }
    level_queue_alert_checks(owner);
    level_check_anim_conditions(owner);
    yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
    level_set_actor_property(owner, 0x13, yaw);
    level_update_anim_streams(owner);
    yaw = level_actor_property(0x13, owner);
    registered_actor_slot(owner)->motion.rot.wrap.y = yaw;
    if (level_actor_property(0x1C, owner))
    {
        impact_bone = level_actor_property(0xC, owner);
        level_apply_impact_effect(owner, &registered_actor_slot(owner)->properties[28], impact_bone);
    }
    particles->quads_active = level_update_rotating_quads(particles->quads);
    particles->trails_active = level_update_impact_trails(owner, particles->trails);
    level_after_impact_trails();
}

uint32 level_create_part_hit_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *material)
{
    uint32 limit, defaults[4] = {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}, owner, extra, kind, mode;
    uint32 primary_range, range, script_attribute, spread, col_radius, bounds_radius, contact_threshold, muzzle_bone, health, actor_serial;
    sint32 duration, steering_range, angle_degrees, numerator, divisor;
    FUNCTION_MARKER(0x800563F0, "LEVEL.BIN");
    limit = level_actor_pools.limit;
    if ((sint32)limit > 0)
    {
        if (!trigger || (sint32)level_actor_pools.live_count >= (sint32)limit)
            return 0;
    }
    if ((sint32)level_actor_pools.occupancy >= 4 || !level_actor_pools.limit)
        return 0;
    /* reserve auxiliary state before publishing an actor or handle */
    extra = level_allocate_steering_state();
    if (!extra)
        return 0;
    owner = level_allocate_actor(3, 0xBF0, material->identity, (level_parameters.auto_aim ? 0x285 : 0x85), 0, 0x28, 0, material);
    if (!owner)
    {
        game_heap_release(extra);
        return 0;
    }
    level_set_actor_property(owner, 0x101, 0);
    if (trigger->model_count >= 2)
    {
        defaults[0] = trigger->models[1];
        if (trigger->model_count >= 3)
        {
            if (trigger->models[2] != 0x4CBF0BA5)
                defaults[1] = trigger->models[2];
        }
        if (trigger->model_count >= 4)
        {
            defaults[2] = 0x61282777;
            level_set_actor_property(owner, 0x101, 1);
        }
    }
    mode = defaults[1] == 0xFFFFFFFF ? 0x20 : 1;
    for (kind = 0; kind < 4; ++kind)
    {
        if (actor_weapons[kind].model == defaults[0])
            break;
    }
    registered_actor_slot(owner)->steering.allocation = extra;
    registered_actor_slot(owner)->flags = 0x1300903C;
    registered_actor_slot(owner)->col_mask = 0x88204401;
    registered_actor_slot(owner)->kind = 0x1402;
    registered_actor_slot(owner)->roles = 0x68000;
    duration = trigger->placement.duration;
    actor_serial = actors.serials.part_hit;
    registered_actor_slot(owner)->visibility.duration = duration;
    registered_actor_slot(owner)->visibility.remaining = duration;
    health = trigger->placement.initial_health;
    registered_actor_slot(owner)->centers.local.y = (sint16)0xFF88;
    registered_actor_slot(owner)->bounds_radius = (uint16)0x96;
    registered_actor_slot(owner)->col_radius = (uint16)0x3C;
    registered_actor_slot(owner)->motion.contact_threshold = (uint16)0x3C;
    actors.serials.part_hit = (uint8)(actor_serial + 1);
    registered_actor_slot(owner)->identifier = (uint8)actor_serial;
    health <<= 16;
    registered_actor_slot(owner)->health = health;
    registered_actor_slot(owner)->initial_health = health;
    registered_actor_slot(owner)->part_count = 0;
    registered_actor_slot(owner)->slot_handle = 0;
    registered_actor_slot(owner)->bounds_bone = 0;
    level_set_actor_property(owner, 0xF, kind);
    health = registered_actor_slot(owner)->health;
    divisor = registered_actor_slot(owner)->initial_health;
    numerator = health * 100;
    if (!divisor)
    {
        /* TODO: permitted native boundary for the original guest BREAK */
        runtime_error("Original enemy constructor division BREAK 0x1C00", 0x800566C0);
        return 0;
    }
    if (divisor == -1 && numerator == -2147483647 - 1)
    {
        runtime_error("Original enemy constructor division BREAK 0x1800", 0x800566D8);
        return 0;
    }
    level_set_actor_property(owner, 0xD, numerator / divisor);
    level_set_actor_property(owner, 0x22, trigger->combat.script_link);
    level_set_actor_property(owner, 0x23, 0);
    level_set_actor_property(owner, 0x10, trigger->combat.behavior_class);
    level_set_actor_property(owner, 0x24, ((uint32)trigger->combat.threshold_class == 0 ? 10 : (uint32)trigger->combat.threshold_class == 1 ? 20 : (uint32)trigger->combat.threshold_class == 2 ? 1000 : 100));
    level_set_actor_property(owner, 8, ((uint32)trigger->combat.percent_class == 0 ? 33 : (uint32)trigger->combat.percent_class == 2 ? 100 : 67));
    registered_actor_slot(owner)->update = level_update_part_hit_actor;
    registered_actor_slot(owner)->draw = level_draw_part_hit_actor;
    registered_actor_slot(owner)->hit = level_handle_part_hit;
    registered_actor_slot(owner)->events = level_part_hit_events;
    registered_actor_slot(owner)->destroy = level_release_part_hit_actor;
    registered_actor_slot(owner)->touch = level_update_contact_flags;
    registered_actor_slot(owner)->steering.sight_bone = (sint16)0xD;
    primary_range = (uint16)trigger->combat.primary_range;
    registered_actor_slot(owner)->steering.primary_range = (sint16)primary_range;
    range = (uint16)trigger->combat.range;
    registered_actor_slot(owner)->steering.range = (sint16)range;
    if ((sint16)range < 10)
        registered_actor_slot(owner)->steering.range = (sint16)0xAF0;
    steering_range = registered_actor_slot(owner)->steering.range;
    level_set_actor_property(owner, 5, steering_range);
    steering_range = registered_actor_slot(owner)->steering.range;
    level_set_actor_property(owner, 6, steering_range >> 1);
    steering_range = registered_actor_slot(owner)->steering.range;
    level_set_actor_property(owner, 7, steering_range / 3);
    level_set_actor_property(owner, 0x26, trigger->combat.script_attribute_38);
    script_attribute = trigger->combat.script_attribute_11;
    script_attribute = script_attribute == 30 ? 1 : script_attribute;
    level_set_actor_property(owner, 0xB, script_attribute);
    spread = trigger->combat.spread;
    registered_actor_slot(owner)->steering.spread = (uint16)spread;
    angle_degrees = trigger->combat.angle_degrees;
    registered_actor_slot(owner)->steering.bearing.idx = -1;
    registered_actor_slot(owner)->steering.route_step = (sint16)1;
    registered_actor_slot(owner)->steering.route_mode = (sint16)2;
    registered_actor_slot(owner)->steering.limit_idx = (sint16)0;
    registered_actor_slot(owner)->steering.slow_distance = (sint16)0;
    registered_actor_slot(owner)->steering.reverse_facing = 0;
    registered_actor_slot(owner)->steering.view_angle = (sint16)(angle_degrees * 11);
    col_radius = registered_actor_slot(owner)->col_radius;
    registered_actor_slot(owner)->steering.col_radius = (sint16)col_radius;
    bounds_radius = registered_actor_slot(owner)->bounds_radius;
    registered_actor_slot(owner)->steering.bounds_radius = (sint16)bounds_radius;
    contact_threshold = registered_actor_slot(owner)->motion.contact_threshold;
    registered_actor_slot(owner)->steering.default_ratio = 0x10000;
    registered_actor_slot(owner)->steering.default_limit[0] = (sint16)100;
    registered_actor_slot(owner)->steering.limit[0] = (sint16)100;
    registered_actor_slot(owner)->steering.default_limit[1] = (sint16)100;
    registered_actor_slot(owner)->steering.limit[1] = (sint16)100;
    registered_actor_slot(owner)->steering.contact_threshold = (sint16)contact_threshold;
    level_attach_models(owner, defaults);
    registered_actor_slot(owner)->fire.mode = (uint8)0;
    registered_actor_slot(owner)->fire.prev_mode = (uint8)0;
    registered_actor_slot(owner)->fire.shot_delay = (uint8)0;
    registered_actor_slot(owner)->fire.burst_delay = (uint8)0;
    registered_actor_slot(owner)->parts[0].flags = 0x41;
    registered_actor_slot(owner)->parts[0].bone = 0x15;
    if (kind < 4)
    {
        registered_actor_slot(owner)->parts[0].offset.wrap.x = (uint16)(kind == 0 ? 15 : kind == 2 ? 0 : 5);
        registered_actor_slot(owner)->parts[0].offset.wrap.y = (uint16)0;
        registered_actor_slot(owner)->parts[0].offset.wrap.z = (uint16)(kind == 0 ? 15 : kind == 2 ? 50 : 25);
    }
    registered_actor_slot(owner)->parts[1].bone = 0xD;
    registered_actor_slot(owner)->parts[1].offset.wrap.x = (uint16)0xFFF9;
    registered_actor_slot(owner)->parts[1].offset.wrap.y = (uint16)1;
    registered_actor_slot(owner)->parts[1].flags = mode;
    registered_actor_slot(owner)->parts[1].offset.wrap.z = (uint16)0x24;
    actors.part_profiles[1].replacement = defaults[1] == 0x8A522920 ? 0xAA1714FE : 0;
    registered_actor_slot(owner)->parts[2].bone = 0x11;
    muzzle_bone = (uint16)actor_weapons[kind].pitch;
    level_init_muzzle_flash(actor_muzzle_flash(owner), owner, &registered_actor_slot(owner)->parts[0], muzzle_bone, 0);
    level_actor_pools.live_count += 1;
    return owner;
}

static uint32 level_part_hit_events(uint32 owner, uint32 flags)
{
    uint32 frame_flags, action_flags;
    FUNCTION_MARKER(0x80056250, "LEVEL.BIN");
    if (flags & 1)
    {
        frame_flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->motion.speed = 0;
        registered_actor_slot(owner)->frame_flags = frame_flags | 2;
    }
    else
    {
        action_flags = registered_actor_slot(owner)->action_flags;
        registered_actor_slot(owner)->action_flags = action_flags | 2;
    }
    return 0;
}

static void level_draw_part_hit_actor(uint32 owner)
{
    ACTOR_PART *part;
    uint32 idx, visible, *ordering_table, packet_idx;
    FUNCTION_MARKER(0x8005608C, "LEVEL.BIN");
    HIT_PARTICLES *particles = &registered_actor_slot(owner)->hit_particles;
    registered_actor_slot(owner)->visibility.draw_result = 0;
    if (level_actor_property(0xD, owner) != 0xFFFFFFFF)
    {
        registered_actor_slot(owner)->playback.max_depth_flags |= 0x8000;
        level_draw_model_actor(owner);
        for (idx = 0; idx < 3; ++idx)
        {
            part = &registered_actor_slot(owner)->parts[idx];
            if ((part->flags & 0x27) == 1)
            {
                level_pose_actor_part(owner, part, part->bone);
            }
        }
    }
    else
        hd_keep_body(owner);
    visible = registered_actor_slot(owner)->visibility.draw_result;
    if (!visible)
    {
        if (level_actor_property(0xD, owner) != 0xFFFFFFFF)
            return;
    }
    level_draw_model_parts(owner);
    if (registered_actor_slot(owner)->visibility.draw_result)
    {
        (void)registered_actor_slot(owner)->roles;
        ordering_table = level_disp.ordering;
        packet_idx = level_disp.packet_idx;
        level_draw_cached_model(&registered_actor_slot(owner)->playback, ordering_table, packet_idx, actor_model_ordering(owner));
    }
    if (particles->quads_active)
        level_draw_rotating_quads(particles->quads);
    if (particles->trails_active)
        level_draw_impact_trails(particles->trails);
    level_draw_muzzle_flash(actor_muzzle_flash(owner));
}

static void level_update_scaled_hit_actor(uint32 owner)
{
    uint32 yaw, bone;
    FUNCTION_MARKER(0x80054AB8, "LEVEL.BIN");
    HIT_PARTICLES *particles = &registered_actor_slot(owner)->hit_particles;
    level_queue_alert_checks(owner);
    level_check_anim_conditions(owner);
    yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
    level_set_actor_property(owner, 0xE, yaw);
    level_update_anim_streams(owner);
    yaw = level_actor_property(0xE, owner);
    registered_actor_slot(owner)->motion.rot.wrap.y = yaw;
    if (level_actor_property(0x13, owner))
    {
        bone = level_actor_property(0xC, owner);
        level_apply_impact_effect(owner, &registered_actor_slot(owner)->properties[19], bone);
    }
    particles->quads_active = level_update_rotating_quads(particles->quads);
    particles->trails_active = level_update_impact_trails(owner, particles->trails);
}

static void level_draw_scaled_hit_actor(uint32 owner)
{
    uint32 draw_result;
    FUNCTION_MARKER(0x80054B80, "LEVEL.BIN");
    HIT_PARTICLES *particles = &registered_actor_slot(owner)->hit_particles;
    level_draw_model_actor(owner);
    draw_result = registered_actor_slot(owner)->visibility.draw_result;
    if (!draw_result)
    {
        if (level_actor_property(0xD, owner) != 0xFFFFFFFF)
            return;
    }
    if (particles->quads_active)
        level_draw_rotating_quads(particles->quads);
    if (particles->trails_active)
        level_draw_impact_trails(particles->trails);
}

static uint32 level_handle_scaled_hit(uint32 owner, uint32 part_idx, uint32 target, uint32 target_idx)
{
    uint32 prev = 0, target_kind, scaled;
    sint32 divisor, numerator;
    FUNCTION_MARKER(0x80054C24, "LEVEL.BIN");
    if (target_idx != 0xFFFFFFFF)
    {
        if (target_idx >= ACTOR_SHAPE_LIMIT)
            runtime_error("Contact shape", target_idx);
        prev = registered_actor_slot(target)->shapes[target_idx].kind;
    }
    level_apply_part_damage(owner, (sint32)part_idx, target, (sint32)target_idx);
    if (level_actor_property(0xD, owner) != 0xFFFFFFFF)
    {
        scaled = registered_actor_slot(owner)->health * 100;
        divisor = registered_actor_slot(owner)->initial_health;
        numerator = scaled;
        if (!divisor)
        {
            /* TODO: permitted native boundary for the original guest BREAK */
            runtime_error("Original contact division BREAK 0x1C00", 0x80054CAC);
            return 0;
        }
        if (divisor == -1 && numerator == -2147483647 - 1)
        {
            runtime_error("Original contact division BREAK 0x1800", 0x80054CC4);
            return 0;
        }
        level_set_actor_property(owner, 0xD, numerator / divisor);
    }
    target_kind = registered_actor_slot(target)->kind;
    level_set_actor_property(owner, 0x18, target_kind);
    level_set_actor_property(owner, 0xC, part_idx);
    target_kind = registered_actor_slot(target)->kind;
    if (target_kind == 1 && target_idx != 0xFFFFFFFF && prev == 5)
    {
        registered_actor_slot(target)->shapes[target_idx].kind = target_kind;
        level_play_voice(0, 0x22, owner, 0x20000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
    }
    return 1;
}

static void level_release_scaled_hit_actor(uint32 owner)
{
    uint32 live_count, scaled_hit_count, allocation;
    FUNCTION_MARKER(0x80054D70, "LEVEL.BIN");
    live_count = level_actor_pools.live_count - 1;
    level_actor_pools.live_count = live_count;
    if ((sint32)live_count < 0)
        level_actor_pools.live_count = 0;
    scaled_hit_count = actors.scaled_hit_count - 1;
    actors.scaled_hit_count = scaled_hit_count;
    if ((sint32)scaled_hit_count < 0)
        actors.scaled_hit_count = 0;
    level_release_attached_models(owner);
    level_release_model(&registered_actor_slot(owner)->playback, owner, 2);
    level_detach_handlers(owner, 0);
    allocation = registered_actor_slot(owner)->steering.allocation;
    if (allocation)
        game_heap_release(allocation);
    level_release_actor_storage(registered_actor_slot(owner)->pool_slot, 2);
}

static uint32 level_scaled_hit_events(uint32 owner, uint32 flags)
{
    uint32 frame_flags, action_flags;
    FUNCTION_MARKER(0x80054E14, "LEVEL.BIN");
    if (flags & 1)
    {
        frame_flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->motion.speed = 0;
        registered_actor_slot(owner)->frame_flags = frame_flags | 2;
    }
    else
    {
        action_flags = registered_actor_slot(owner)->action_flags;
        registered_actor_slot(owner)->action_flags = action_flags | 2;
    }
    return 0;
}

uint32 level_create_scaled_hit_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *definition)
{
    uint32 owner, extra, initial_health, serial, pos_x, pos_y, pos_z, primary_range, combat_range, col_radius, bounds_radius, contact_threshold, health, percent, counter;
    sint32 duration, selector, steering_range, angle_degrees;
    FUNCTION_MARKER(0x80054E4C, "LEVEL.BIN");
    if (!level_actor_pools.limit || !trigger || (sint32)level_actor_pools.live_count >= (sint32)level_actor_pools.limit)
        return 0;
    owner = level_allocate_actor(3, 0xBF0, definition->identity, (level_parameters.auto_aim ? 0x205 : 5), 0, 0x14, 0, definition);
    if (!owner)
        return 0;
    extra = level_allocate_steering_state();
    if (!extra)
    {
        registered_actor_slot(owner)->kind = 0x1405;
        level_defer_actor_removal(owner);
        level_release_model(&registered_actor_slot(owner)->playback, owner, 2);
        level_release_actor_storage(registered_actor_slot(owner)->pool_slot, 2);
        return 0;
    }
    actors.last_special_actor = owner;
    registered_actor_slot(owner)->steering.allocation = extra;
    level_place_actor(owner, trigger);
    level_build_actor_matrix(owner);
    registered_actor_slot(owner)->kind = 0x1405;
    registered_actor_slot(owner)->col_mask = 0x88204401;
    registered_actor_slot(owner)->flags = 0x1300906C;
    registered_actor_slot(owner)->roles = 0x68000;
    duration = trigger->placement.duration;
    registered_actor_slot(owner)->visibility.duration = duration;
    registered_actor_slot(owner)->visibility.remaining = duration;
    initial_health = trigger->placement.initial_health;
    registered_actor_slot(owner)->col_radius = (uint16)0x50;
    registered_actor_slot(owner)->centers.local.y = (sint16)0xFFCE;
    registered_actor_slot(owner)->motion.contact_threshold = (uint16)0x50;
    health = initial_health << 16;
    registered_actor_slot(owner)->health = health;
    registered_actor_slot(owner)->initial_health = health;
    if (!health)
    {
        /* TODO: permitted native boundary for the original guest BREAK */
        runtime_error("Original constructor division BREAK 0x1C00", 0x80054F8C);
        return 0;
    }
    percent = health * 100 / health;
    registered_actor_slot(owner)->bounds_radius = (uint16)0x7D;
    registered_actor_slot(owner)->update = level_update_scaled_hit_actor;
    registered_actor_slot(owner)->draw = level_draw_scaled_hit_actor;
    registered_actor_slot(owner)->hit = level_handle_scaled_hit;
    registered_actor_slot(owner)->events = level_scaled_hit_events;
    registered_actor_slot(owner)->destroy = level_release_scaled_hit_actor;
    serial = actors.serials.scaled_hit;
    registered_actor_slot(owner)->touch = level_update_contact_flags;
    registered_actor_slot(owner)->identifier = (uint8)serial;
    pos_x = (uint16)trigger->placement.pos.x;
    registered_actor_slot(owner)->script_pos.x = (sint16)pos_x;
    pos_y = (uint16)trigger->placement.pos.y;
    registered_actor_slot(owner)->script_pos.y = (sint16)pos_y;
    pos_z = (uint16)trigger->placement.pos.z;
    registered_actor_slot(owner)->script_pos.z = (sint16)pos_z;
    selector = trigger->placement.selector;
    registered_actor_slot(owner)->properties[31] = selector;
    level_set_actor_property(owner, 0xD, percent);
    level_set_actor_property(owner, 0x1C, trigger->combat.script_link);
    level_set_actor_property(owner, 0x1D, trigger->combat.behavior_class);
    registered_actor_slot(owner)->steering.sight_bone = (sint16)0xD;
    primary_range = (uint16)trigger->combat.primary_range;
    registered_actor_slot(owner)->steering.primary_range = (sint16)primary_range;
    combat_range = (uint16)trigger->combat.range;
    registered_actor_slot(owner)->steering.range = (sint16)combat_range;
    if ((sint16)combat_range < 10)
        registered_actor_slot(owner)->steering.range = (sint16)0xAF0;
    steering_range = registered_actor_slot(owner)->steering.range;
    level_set_actor_property(owner, 5, steering_range);
    steering_range = registered_actor_slot(owner)->steering.range;
    level_set_actor_property(owner, 6, steering_range >> 1);
    steering_range = registered_actor_slot(owner)->steering.range;
    level_set_actor_property(owner, 7, steering_range / 3);
    level_set_actor_property(owner, 0x1F, trigger->placement.selector);
    angle_degrees = trigger->combat.angle_degrees;
    registered_actor_slot(owner)->steering.limit_idx = (sint16)0;
    registered_actor_slot(owner)->steering.slow_distance = (sint16)0;
    registered_actor_slot(owner)->steering.reverse_facing = 0;
    registered_actor_slot(owner)->steering.view_angle = (sint16)(angle_degrees * 11);
    counter = level_actor_pools.live_count;
    col_radius = registered_actor_slot(owner)->col_radius;
    registered_actor_slot(owner)->steering.col_radius = (sint16)col_radius;
    level_actor_pools.live_count = counter + 1;
    counter = actors.scaled_hit_count;
    bounds_radius = registered_actor_slot(owner)->bounds_radius;
    actors.scaled_hit_count = counter + 1;
    registered_actor_slot(owner)->steering.bounds_radius = (sint16)bounds_radius;
    contact_threshold = registered_actor_slot(owner)->motion.contact_threshold;
    registered_actor_slot(owner)->steering.default_ratio = 0x10000;
    registered_actor_slot(owner)->steering.default_limit[1] = (sint16)100;
    registered_actor_slot(owner)->steering.default_limit[0] = (sint16)100;
    registered_actor_slot(owner)->steering.limit[1] = (sint16)100;
    registered_actor_slot(owner)->steering.limit[0] = (sint16)100;
    registered_actor_slot(owner)->steering.contact_threshold = (sint16)contact_threshold;
    return owner;
}
