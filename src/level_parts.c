#include "level_parts.h"

#include "actors.h"
#include "hd.h"
#include "animation.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "level_actors.h"
#include "level_body.h"
#include "level_collision.h"
#include "level_combat.h"
#include "level_contacts.h"
#include "level_effects.h"
#include "level_explosions.h"
#include "level_messages.h"
#include "level_models.h"
#include "level_music.h"
#include "level_part_hits.h"
#include "level_pickups.h"
#include "level_terrain.h"
#include "models.h"
#include "render.h"
#include "shell_progress.h"

static void level_set_sphere_bounds(uint32 owner, const sint16 lower[4], const sint16 upper[4]);
static void level_update_visible_lifetime(uint32 owner);

void level_release_attached_models(uint32 owner)
{
    sint32 idx = 0, count;
    FUNCTION_MARKER(0x800506B0, "LEVEL.BIN");
    count = registered_actor_slot(owner)->part_count;
    if (count <= 0)
        return;
    do
    {
        level_release_model(&registered_actor_slot(owner)->parts[idx].playback, 0, 2);
        ++idx;
        count = registered_actor_slot(owner)->part_count;
    } while (idx < count);
}

static uint32 particle_wrap_angle(uint32 angle)
{
    while ((sint32)angle < -0x08000000)
    {
        angle += 0x10000000;
    }
    while ((sint32)angle > 0x08000000)
    {
        angle -= 0x10000000;
    }
    return angle;
}

static uint32 particle_random_offset(uint32 twice_range, uint32 center)
{
    uint32 offset = 0 - center, product;
    if (twice_range)
    {
        product = random_next() * twice_range;
        offset += (uint32)((sint32)product >> 15);
    }
    return offset;
}

uint32 level_step_detached_part(ACTOR_PART *flight, sint32 floor_limit)
{
    uint32 x, y, z, timer, spin_z, angle_x, angle_y, angle_z;
    uint32 vel_x, vel_y, vel_z;
    uint32 bounced = 0, floor_n[2];
    sint32 floor;
    FUNCTION_MARKER(0x80050E34, "LEVEL.BIN");

    flight->prev_pos.wrap.x = flight->pos.wrap.x;
    flight->prev_pos.wrap.y = flight->pos.wrap.y;
    flight->prev_pos.wrap.z = flight->pos.wrap.z;
    timer = flight->lifetime - 1;
    flight->lifetime = timer;
    if ((sint32)timer <= 0)
    {
        floor = level_query_floor(flight->pos.axis, NULL, 1, floor_n, 0, 0);
        angle_x = flight->rot.wrap.x;
        flight->pos.wrap.y = ((uint32)floor << 16) - 0xF0000;
        angle_x = particle_wrap_angle(angle_x);
        angle_y = flight->rot.wrap.y;
        flight->rot.wrap.x = angle_x;
        angle_y = particle_wrap_angle(angle_y);
        angle_z = flight->rot.wrap.z;
        flight->rot.wrap.y = angle_y;
        angle_z = particle_wrap_angle(angle_z);
        flight->rot.wrap.z = angle_z;
        flight->lifetime = 0;
        flight->flags = (flight->flags | 0x14) & 0xFFFFFFFD;
        return 0;
    }

    flight->rot.wrap.x += flight->spin.wrap.x;
    angle_y = flight->rot.wrap.y;
    flight->rot.wrap.z += flight->spin.wrap.z;
    x = flight->pos.wrap.x;
    flight->rot.wrap.y = angle_y + flight->spin.wrap.y;
    x += (sint32)flight->vel.wrap.x > 0 ? flight->vel.wrap.x - flight->friction : flight->vel.wrap.x + flight->friction;
    y = flight->pos.wrap.y;
    flight->pos.wrap.x = x;
    z = flight->pos.wrap.z;
    flight->pos.wrap.y = y + flight->vel.wrap.y;
    z += (sint32)flight->vel.wrap.z > 0 ? flight->vel.wrap.z - flight->friction : flight->vel.wrap.z + flight->friction;
    flight->pos.wrap.z = z;
    if ((sint16)level_query_floor(flight->pos.axis, NULL, 1, floor_n, 0, 0) == -32767)
    {
        flight->pos.wrap.x = flight->prev_pos.wrap.x;
        flight->pos.wrap.y = flight->prev_pos.wrap.y;
        flight->pos.wrap.z = flight->prev_pos.wrap.z;
        vel_z = flight->vel.wrap.z;
        flight->vel.wrap.x = 0 - flight->vel.wrap.x;
        flight->vel.wrap.z = 0 - vel_z;
    }
    vel_y = flight->vel.wrap.y;
    vel_y += flight->gravity;
    flight->vel.wrap.y = vel_y;
    if ((sint32)vel_y > 0x004B0000)
        flight->vel.wrap.y = 0x004B0000;
    if (floor_limit >= (sint32)flight->pos.wrap.y)
        return 0;

    flight->pos.wrap.y = floor_limit;
    if ((sint32)flight->bounce_count < (sint32)flight->max_bounces)
    {
        bounced = 1;

        flight->gravity = (sint32)flight->gravity >> 1;
        vel_x = flight->vel.wrap.x;
        flight->vel.wrap.y = 0 - (uint32)((sint32)flight->vel.wrap.y >> 2);
        flight->vel.wrap.x = (sint32)vel_x >> 2;
        flight->spin.wrap.x = 0 - (uint32)((sint32)flight->spin.wrap.x >> 2);
        flight->vel.wrap.z = (sint32)flight->vel.wrap.z >> 2;
        spin_z = flight->spin.wrap.z;
        flight->friction = (sint32)flight->friction >> 2;
        flight->spin.wrap.y = (sint32)flight->spin.wrap.y >> 2;
        flight->spin.wrap.z = 0 - (uint32)((sint32)spin_z >> 2);
        flight->bounce_count += 1;
    }
    else
    {
        flight->lifetime = 0;
    }
    vel_x = flight->vel.wrap.x;
    if ((sint32)vel_x < 0)
        vel_x = 0 - vel_x;
    if ((sint32)vel_x > 0xFFFF)
        return bounced;
    vel_z = flight->vel.wrap.z;
    if ((sint32)vel_z < 0)
        vel_z = 0 - vel_z;
    if ((sint32)vel_z > 0xFFFF)
        return bounced;
    flight->lifetime = 0;
    return bounced;
}

void level_launch_detached_part(ACTOR_PART *flight, uint32 owner, sint32 speed, uint32 vertical_vel, uint32 lifetime, uint32 friction, uint32 unused, uint32 gravity, uint32 max_bounces, uint32 spin_range, uint32 flags)
{
    uint32 vel_x, vel_z, z, prev_z;
    uint32 half_speed, twice_range, product_x, product_z, idx, spin;
    FUNCTION_MARKER(0x80051200, "LEVEL.BIN");

    flags &= 0xE0000000;
    if (flags & 0x20000000)
    {
        vertical_vel = 0;
        vel_x = 0;
        vel_z = 0;
        flight->max_bounces -= 1;
    }
    else if (speed == -1)
    {
        z = flight->pos.wrap.z;
        prev_z = flight->prev_pos.wrap.z;
        vel_x = flight->pos.wrap.x - flight->prev_pos.wrap.x;
        vertical_vel = flight->pos.wrap.y - flight->prev_pos.wrap.y;
        vel_z = z - prev_z;
    }
    else
    {
        half_speed = speed >> 16;
        if ((sint32)flags < 0)
        {
            twice_range = half_speed << 1;
            vel_x = particle_random_offset(twice_range, half_speed) << 16;
            vel_z = particle_random_offset(twice_range, half_speed) << 16;
        }
        else
        {
            product_x = registered_actor_slot(owner)->matrix.m[0][2] * (sint32)half_speed;
            product_z = registered_actor_slot(owner)->matrix.m[2][2] * (sint32)half_speed;
            vel_x = (uint32)((sint32)product_x >> 12) << 16;
            vel_z = (uint32)((sint32)product_z >> 12) << 16;
        }
    }
    flight->vel.wrap.x = vel_x;
    flight->vel.wrap.y = vertical_vel;
    flight->vel.wrap.z = vel_z;
    if (!(flags & 0x20000000))
    {
        twice_range = spin_range << 1;
        for (idx = 0; idx < 3; ++idx)
        {
            spin = particle_random_offset(twice_range, spin_range);
            flight->spin.axis[idx] = spin;
        }
    }
    flight->lifetime = lifetime;
    flight->friction = friction;
    flight->gravity = gravity;
    flight->bounce_count = 0;
    flight->max_bounces = max_bounces;
}

static void level_extract_part_angles(ACTOR_PART *part)
{
    MATRIX transposed;
    sint32 axis_y, axis_x;
    uint32 len;
    FUNCTION_MARKER(0x80051408, "LEVEL.BIN");
    /* transpose reads and defines only the eighteen-byte rotation prefix */
    TransposeMatrix(&part->matrix, &transposed);
    axis_y = transposed.m[1][1];
    axis_x = transposed.m[0][1];
    len = SquareRoot12(((axis_y * axis_y) >> 12) + ((axis_x * axis_x) >> 12));
    part->rot.wrap.x = (uint32)ratan2(-transposed.m[2][1], len) << 16;
    if (len)
    {
        part->rot.wrap.y = (uint32)ratan2(transposed.m[2][0], transposed.m[2][2]) << 16;
        part->rot.wrap.z = (uint32)ratan2(transposed.m[0][1], transposed.m[1][1]) << 16;
    }
    else
    {
        part->rot.wrap.y = (uint32)ratan2(-transposed.m[0][2], transposed.m[0][0]) << 16;
        part->rot.wrap.z = 0;
    }
}

void level_offset_tracer(uint32 owner, uint32 other)
{
    PROJECTILE_STATE *shot;
    sint32 dir[3], owner_x, owner_z, other_x, other_z, x, z, distance, product;
    uint32 tracer_pos, axis;
    FUNCTION_MARKER(0x800514E8, "LEVEL.BIN");
    dir[0] = registered_actor_slot(owner)->matrix.m[0][2];
    shot = actor_projectile(owner);
    dir[1] = registered_actor_slot(owner)->matrix.m[1][2];
    dir[2] = registered_actor_slot(owner)->matrix.m[2][2];
    owner_x = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    other_x = (sint16)(registered_actor_slot(other)->motion.pos.wrap.x >> 16);
    x = (sint16)(owner_x - other_x);
    owner_z = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    other_z = (sint16)(registered_actor_slot(other)->motion.pos.wrap.z >> 16);
    if (x < 0)
        x = -x;
    z = (sint16)(owner_z - other_z);
    if (z < 0)
        z = -z;

    distance = (x < z ? z : x) + ((x < z ? x : z) >> 2);
    distance -= distance >> 2;
    for (axis = 0; axis < 3; ++axis)
    {
        product = -dir[axis] * distance;
        tracer_pos = registered_actor_slot(owner)->motion.pos.axis[axis];
        registered_actor_slot(owner)->motion.pos.axis[axis] = tracer_pos + ((uint32)(product >> 12) << 16);
    }
    shot->flags = (uint16)(shot->flags | 0x2000);
}

void level_apply_impact_effect(uint32 owner, uint32 *effect_mode, uint32 bone)
{
    uint32 pos[3], impact_setting, mode, random;
    uint32 trail_count, duration, horizontal_spread, vertical_spread, size, scale, choice;
    FUNCTION_MARKER(0x80052084, "LEVEL.BIN");
    if (bone >= ACTOR_SHAPE_LIMIT)
        runtime_error("Impact shape", bone);
    pos[0] = registered_actor_slot(owner)->shapes[bone].center.wrap.x << 16;
    pos[1] = registered_actor_slot(owner)->shapes[bone].center.wrap.y << 16;
    pos[2] = registered_actor_slot(owner)->shapes[bone].center.wrap.z << 16;
    impact_setting = level_parameters.impact_effect_mode;
    if (impact_setting == 0)
    {
        mode = *effect_mode;
        if (mode == 1 || mode == 4 || mode == 8)
            *effect_mode = 2;
    }
    else if (impact_setting == 1)
    {
        mode = *effect_mode;
        if (mode == 4 || mode == 8)
            *effect_mode = 1;
    }
    mode = *effect_mode;
    switch (mode)
    {
        case 1:
            impact_setting = level_parameters.impact_effect_mode;
            random = random_next();
            if (impact_setting == 1)
            {
                trail_count = 11;
                duration = 25;
                horizontal_spread = 8;
                vertical_spread = 10;
                size = ((random * 10) >> 15) + 15;
            }
            else
            {
                trail_count = 15;
                duration = 35;
                horizontal_spread = 10;
                vertical_spread = 12;
                size = ((random * 15) >> 15) + 20;
            }
            level_spawn_impact_trails(registered_actor_slot(owner)->hit_particles.trails, pos, trail_count, duration, horizontal_spread, vertical_spread, size, 0x10000, 4);
            *effect_mode = 0;
            return;
        case 2:
            level_spawn_rotating_quad(registered_actor_slot(owner)->hit_particles.quads, pos);
            *effect_mode = 0;
            return;
        case 4:
            choice = (random_next() * 100) >> 15;
            horizontal_spread = ((random_next() * 8) >> 15) + 6;
            vertical_spread = ((random_next() * 18) >> 15) + 6;
            size = ((random_next() * 15) >> 15) + 15;
            duration = choice < 70 ? 20 : 500;
            trail_count = 1;
            scale = 0x60000;
            break;
        case 8:
            choice = (random_next() * 100) >> 15;
            size = ((random_next() * 10) >> 15) + 5;
            if (choice < 80)
            {
                duration = 15;
                horizontal_spread = 6;
                vertical_spread = 8;
                trail_count = 5;
                scale = 0x10000;
            }
            else
            {
                horizontal_spread = ((random_next() * 8) >> 15) + 6;
                vertical_spread = ((random_next() * 18) >> 15) + 6;
                duration = 500;
                trail_count = 1;
                scale = 0x60000;
            }
            break;
        default:
            return;
    }
    level_spawn_impact_trails(registered_actor_slot(owner)->hit_particles.trails, pos, trail_count, duration, horizontal_spread, vertical_spread, size, scale, 4);
}

void level_detach_actor_parts(uint32 owner, uint32 flags, uint32 bone)
{
    const DETACHED_PART_PROFILE *profile = actors.part_profiles;
    SVECTOR point;
    ACTOR_PART *part;
    uint32 idx = 0, player, player_height, owner_x, player_z, center_x, center_y, center_z, player_y, player_x, owner_z;
    uint32 projectile, model_bone, distance, speed, angle;
    FUNCTION_MARKER(0x800523E4, "LEVEL.BIN");
    while ((sint32)idx < (sint32)registered_actor_slot(owner)->part_count)
    {
        if (!(flags >> (idx & 31) & 1))
            goto next;
        part = &registered_actor_slot(owner)->parts[idx];
        if (part->flags & 6)
            goto next;
        if (flags & 0x10000000)
        {
            part->bone = bone;
            goto next;
        }
        if (flags & 0x08000000)
        {
            part->flags = part->flags & 0xFFFFFFFE | 0x20;
            goto next;
        }
        if (flags & 0x04000000)
        {
            part->flags = (part->flags | 1) & 0xFFFFFFDF;
            goto next;
        }
        if (flags & 0x20000000 && 1U << (idx & 31) == 4)
        {
            if (!(part->flags & 1))
                goto next;
            model_bone = part->bone;
            projectile = level_create_grenade(owner, 0x61282777, model_bone, model_bone, 90, 0, 0, 0, 0);
            if (projectile)
            {
                registered_actor_slot(projectile)->motion.vel.wrap.y = 0xFFFF0000;
                registered_actor_slot(projectile)->col_mask = 0x08000451;
            }
            goto detached;
        }
        if (flags & 0x02000000)
        {
            if (!(part->flags & 1))
                goto next;
            if (part->playback.material->identity != 0x61282777)
                goto next;
            player = level_closest_player(owner);
            point.vx = (sint16)(registered_actor_slot(player)->motion.pos.wrap.x >> 16);
            player_height = registered_actor_slot(player)->col_height;
            player_y = registered_actor_slot(player)->motion.pos.wrap.y;
            point.vy = (sint32)(player_y - ((sint32)player_height >> 1)) >> 16;
            point.vz = (sint16)(registered_actor_slot(player)->motion.pos.wrap.z >> 16);
            distance = level_approximate_distance_xz(owner, player) - 700;
            if ((sint32)distance < 0)
                distance = 0;
            speed = (distance >> 4) + 30;
            if (speed >= 101)
                speed = 100;
            if (distance >= 2001 || distance >= 1301)
                speed += 5;
            model_bone = part->bone;
            /* the constructor's fixed 13f3 resource ignores the explicit point */
            projectile = level_create_grenade(owner, 0x61282777, model_bone, model_bone, 90, speed, 0, 0, 0);
            if (projectile)
            {
                registered_actor_slot(projectile)->col_mask = 0x08000451;
                registered_actor_slot(projectile)->motion.vel.wrap.y = 0xFFE20000;
                if (distance >= 2001)
                    registered_actor_slot(projectile)->motion.vel.wrap.y = 0xFFDD0000;
            }
            goto detached;
        }
        if (flags & 0x01000000)
        {
            if (!(part->flags & 1))
                goto next;
            if (part->playback.material->identity != 0x61282777)
                goto next;
            player = level_closest_player(owner);
            owner_x = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
            player_x = (sint16)(registered_actor_slot(player)->motion.pos.wrap.x >> 16);
            point.vy = 0;
            point.vx = player_x - owner_x;
            player_z = (sint16)(registered_actor_slot(player)->motion.pos.wrap.z >> 16);
            owner_z = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
            point.vz = player_z - owner_z;
            slot_normalize(&point);
            angle = ratan2(point.vx, point.vz);
            distance = level_approximate_distance_xz(owner, player) - 700;
            if ((sint32)distance < 0)
                distance = 0;
            speed = (distance >> 4) + 50;
            if (speed >= 151)
                speed = 150;
            model_bone = part->bone;
            projectile = level_create_grenade(owner, 0x61282777, model_bone, model_bone, 90, speed, 0, 0, 0);
            if (projectile)
            {
                registered_actor_slot(projectile)->motion.rot.wrap.y = angle << 16;
                registered_actor_slot(projectile)->col_mask = 0x08000451;
            }
            goto detached;
        }
        if (part->flags & 0x20 || (idx == 1 && hd_keep_helmet(owner)))
            goto next;
        if (!part->bone)
        {
            if (bone >= ACTOR_SHAPE_LIMIT)
                runtime_error("Detached part shape", bone);
            center_x = registered_actor_slot(owner)->shapes[bone].center.wrap.x;
            part->pos.wrap.x = center_x << 16;
            center_y = registered_actor_slot(owner)->shapes[bone].center.wrap.y;
            part->pos.wrap.y = center_y << 16;
            center_z = registered_actor_slot(owner)->shapes[bone].center.wrap.z;
            part->pos.wrap.z = center_z << 16;
        }
        else
        {
            level_extract_part_angles(part);
            part->bone = 0;
        }
        if (profile->replacement)
        {
            if (part->playback.material->identity != profile->replacement)
            {
                level_release_model(&part->playback, 0, 0);
                level_bind_model(&part->playback, profile->replacement, 0x156, 0);
            }
        }

        level_launch_detached_part(part, actors.players[0], profile->speed, profile->vertical, profile->lifetime, profile->friction, profile->unused, profile->gravity, profile->bounces, profile->spin, flags);
        part->playback.owner_handle = 0;
        part->playback.parent = NULL;
        part->flags |= 3;
        goto next;
    detached:;
        part->flags = (part->flags | 0x20) & 0xFFFFFFFE;
    next:
        ++profile;
        ++idx;
    }
}

static uint32 enemy_rotate_toward(uint32 *angle, uint32 current, uint32 target)
{
    uint32 next;
    if (current == target)
        return 1;
    if ((sint32)target < (sint32)current)
    {
        next = current - 0x2240000;
        *angle = next;
        if ((sint32)next < (sint32)target)
            *angle = target;
    }
    else
    {
        next = current + 0x2240000;
        *angle = next;
        if ((sint32)target < (sint32)next)
            *angle = target;
    }
    return 0;
}

void level_update_detached_parts(uint32 owner)
{
    const DETACHED_PART_PROFILE *profile = actors.part_profiles;
    ACTOR_PART *part;
    uint32 idx = 0, flags, replacement, sound, bank, volume_shift;
    uint32 random, part_angle, target_angle, aligned_x, aligned_z, weapon_idx;
    sint32 floor_limit;
    FUNCTION_MARKER(0x80055198, "LEVEL.BIN");
    while ((sint32)idx < (sint32)registered_actor_slot(owner)->part_count)
    {
        part = &registered_actor_slot(owner)->parts[idx];
        flags = part->flags;
        if (flags & 2)
        {
            floor_limit = registered_actor_slot(owner)->motion.pos.y;
            if (level_step_detached_part(part, floor_limit))
            {
                sound = profile->sample;
                if (sound != 0xFFFFFFFF)
                {
                    volume_shift = part->bounce_count - 1;
                    if ((sint32)volume_shift < 0)
                        volume_shift = 0;
                    if ((sint32)sound >= 0)
                    {
                        if (profile->variation)
                        {
                            random = random_next();
                            sound += (uint32)((sint32)(random * profile->variation) >> 15);
                        }
                        bank = profile->bank;
                        if ((sint32)bank < 0)
                        {
                            bank = registered_actor_slot(owner)->playback.material->sound_bank;
                        }
                        level_play_voice((sint16)bank, (sint32)sound, owner, 0x10000 >> (volume_shift & 31), 0, 0x10000, 0x1800, 0, 0, 0, 0);
                    }
                }
            }
        }
        else if (flags & 1 && level_actor_property(0xD, owner) == 0xFFFFFFFF && !(idx == 1 && hd_keep_helmet(owner)))
        {
            replacement = profile->replacement;
            if (replacement)
            {
                if (part->playback.material->identity != replacement)
                {
                    level_release_model(&part->playback, 0, 0);
                    level_bind_model(&part->playback, replacement, 0x156, 0);
                }
            }
            part->playback.owner_handle = 0;
            part->playback.parent = NULL;
            part->flags |= 8;
        }
        flags = part->flags;
        if (flags & 0x10)
        {
            part_angle = part->rot.wrap.x;
            target_angle = profile->rot.wrap.x;
            if ((sint32)part_angle < 0)
            {
                if ((sint32)part_angle < -0x4000000)
                    target_angle -= 0x8000000;
            }
            else
            {
                if ((sint32)part_angle > 0x4000000)
                    target_angle += 0x8000000;
                part_angle = part->rot.wrap.x;
            }
            aligned_x = enemy_rotate_toward(&part->rot.wrap.x, part_angle, target_angle);
            part_angle = part->rot.wrap.z;
            target_angle = profile->rot.wrap.z;
            if ((sint32)part_angle < 0)
                target_angle = 0 - target_angle;
            aligned_z = enemy_rotate_toward(&part->rot.wrap.z, part_angle, target_angle);
            if (aligned_x && aligned_z)
            {
                flags = part->flags;
                part->flags = flags & ~0x10;
                if (flags & 0x40)
                {
                    if (registered_actor_slot(owner)->desc->placement.drop_identity)
                    {
                        weapon_idx = level_actor_property(0xF, owner) & 0xFF;
                        part->flags = part->flags & ~1 | 0x20;
                        if (weapon_idx > 4)
                            runtime_error("Dropped weapon index", weapon_idx);
                        level_drop_actor_pickup(owner, part->pos.axis, part->rot.axis, actor_weapons[weapon_idx].model, weapon_idx);
                    }
                }
            }
        }
        ++profile;
        ++idx;
    }
}

uint32 level_attach_models(uint32 object, const uint32 material_ids[4])
{
    uint32 count, material_id;
    ACTOR_SLOT *slot = registered_actor_slot(object);
    ACTOR_PART *part;
    FUNCTION_MARKER(0x80050720, "LEVEL.BIN");
    for (count = 0; count < 3; ++count)
    {
        slot->parts[count].playback.present = 1;
    }
    slot->part_count = 0;
    for (count = 0;; ++count)
    {
        if (!material_ids[count])
            return 1;
        if (count == 3)
            return 0;
        part = &slot->parts[count];
        ++slot->part_count;
        material_id = material_ids[count];
        if (material_id != 0xFFFFFFFF)
            level_bind_model(&part->playback, material_id, 0x157, 0);
        part->playback.owner_handle = actor_slot_handle(slot);
        part->playback.parent = &slot->playback;
        part->scale.wrap.x = slot->scale.wrap.x;
        part->scale.wrap.y = slot->scale.wrap.y;
        part->bone = 0;
        part->scale.wrap.z = slot->scale.wrap.z;
        part->flags = 0;
    }
}

static void level_pose_slot(uint32 owner, const MODEL_INSTANCE *playback, ACTOR_PART *part, uint32 bone)
{
    MATRIX matrix = {0};
    SVECTOR axis_start = {0}, axis_end = {0}, primary = {0}, secondary = {0}, cross = {0};
    VECTOR proj = {0}, rotated = {0}, translation = {0}, scale = {0};
    uint32 quat_xy, quat_zw, rot_x, rot_y, rot_z, quat_zy, matrix_zz, axis_bone, qx, qy, qz, qw;
    uint32 twice_qx, twice_qy, twice_qw, qz_sq, qw_sq, x, y, z;
    FUNCTION_MARKER(0x8005081C, "LEVEL.BIN");
    if (!part || !playback || !playback->present)
        return;

    part->prev_pos.wrap.x = part->pos.wrap.x;
    part->prev_pos.wrap.y = part->pos.wrap.y;
    part->prev_pos.wrap.z = part->pos.wrap.z;
    if (playback->skeleton)
    {
        rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
        part->rot.wrap.x = rot_x;
        rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
        part->rot.wrap.y = rot_y;
        rot_z = registered_actor_slot(owner)->motion.rot.wrap.z;
        part->rot.wrap.z = rot_z;
        if (!playback->cur_pose)
            return;
        quat_xy = rot_xy(playback->cur_pose, bone);
        quat_zw = rot_zw(playback->cur_pose, bone);
        qx = (uint32)(sint16)quat_xy;
        qy = (sint32)quat_xy >> 16;
        qz = (uint32)(sint16)quat_zw;
        qw = (sint32)quat_zw >> 16;
        xport_gte_write_control(0, qw << 16 | qx & 0xFFFF);
        quat_zy = qy << 16 | qz & 0xFFFF;
        xport_gte_write_control(1, quat_zy);
        xport_gte_write_control(3, quat_zy);
        xport_gte_write_control(2, (0 - qz) & 0xFFFF | qw << 16);
        xport_gte_write_control(4, 0 - qx);
        twice_qx = qx << 1;
        twice_qy = qy << 1;
        twice_qw = qw << 1;
        xport_gte_write_data(0, qw << 17 | twice_qx & 0xFFFF);
        xport_gte_write_data(1, 0);
        xport_gte_execute(0x486012);
        qw_sq = qw * qw;
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        xport_gte_write_data(0, twice_qy & 0xFFFF);
        xport_gte_write_data(1, twice_qw);
        xport_gte_execute(0x486012);
        matrix.m[0][0] = x - 0x1000;
        matrix.m[1][0] = y;
        matrix.m[2][0] = z;
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        qz_sq = qz * qz;
        xport_gte_write_data(0, (0 - twice_qy) << 16);
        xport_gte_write_data(1, twice_qx);
        xport_gte_execute(0x486012);
        matrix_zz = (((uint32)((sint32)qz_sq >> 12) + (uint32)((sint32)qw_sq >> 12)) << 1) - 0x1000;
        matrix.m[0][1] = x;
        matrix.m[1][1] = y - 0x1000;
        matrix.m[2][1] = z;
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        matrix.m[0][2] = x;
        matrix.m[1][2] = y;
        matrix.m[2][2] = matrix_zz;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            matrix.t[axis] = playback->joint_pos[bone].axis[axis];
        }
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        xport_gte_write_data(0, part->offset.wrap.x | (uint32)part->offset.wrap.y << 16);
        xport_gte_write_data(1, part->offset.wrap.z | (uint32)part->offset.wrap.w << 16);
        xport_gte_execute(0x480012);
        matrix.t[0] = xport_gte_read_data(25);
        matrix.t[1] = xport_gte_read_data(26);
        matrix.t[2] = xport_gte_read_data(27);
        proj.vx = matrix.t[0];
        proj.vy = matrix.t[1];
        proj.vz = matrix.t[2];
        ApplyMatrixLV(&registered_actor_slot(owner)->matrix, &proj, &rotated);
        MulMatrix2(&registered_actor_slot(owner)->matrix, &matrix);
        x = rotated.vx + (uint32)registered_actor_slot(owner)->matrix.t[0];
        y = rotated.vy + (uint32)registered_actor_slot(owner)->matrix.t[1];
        z = rotated.vz + (uint32)registered_actor_slot(owner)->matrix.t[2];
        matrix.t[0] = x;
        matrix.t[1] = y;
        matrix.t[2] = z;
        part->pos.wrap.x = x << 16;
        part->pos.wrap.y = (uint32)matrix.t[1] << 16;
        part->pos.wrap.z = (uint32)matrix.t[2] << 16;
    }
    else
    {
        level_model_slot(owner, playback, bone, &axis_start, NULL, NULL);
        part->pos.wrap.x = (uint32)axis_start.vx << 16;
        part->pos.wrap.y = (uint32)axis_start.vy << 16;
        part->pos.wrap.z = (uint32)axis_start.vz << 16;
        rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
        part->rot.wrap.x = rot_x;
        rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
        part->rot.wrap.y = rot_y;
        rot_z = registered_actor_slot(owner)->motion.rot.wrap.z;
        part->rot.wrap.z = rot_z;
        if (!bone)
            return;
        axis_bone = part->axis_bones[2];
        level_model_slot(owner, playback, axis_bone, &axis_start, NULL, NULL);
        axis_bone = part->axis_bones[3];
        level_model_slot(owner, playback, axis_bone, &axis_end, NULL, NULL);
        primary.vx = (uint32)(uint16)axis_end.vx - (uint16)axis_start.vx;
        primary.vy = (uint32)(uint16)axis_end.vy - (uint16)axis_start.vy;
        primary.vz = (uint32)(uint16)axis_end.vz - (uint16)axis_start.vz;
        slot_normalize(&primary);
        axis_bone = part->axis_bones[0];
        level_model_slot(owner, playback, axis_bone, &axis_start, NULL, NULL);
        axis_bone = part->axis_bones[1];
        level_model_slot(owner, playback, axis_bone, &axis_end, NULL, NULL);
        secondary.vx = (uint32)(uint16)axis_end.vx - (uint16)axis_start.vx;
        secondary.vy = (uint32)(uint16)axis_end.vy - (uint16)axis_start.vy;
        secondary.vz = (uint32)(uint16)axis_end.vz - (uint16)axis_start.vz;
        slot_normalize(&secondary);
        xport_gte_write_control(0, primary.vx);
        xport_gte_write_control(2, primary.vy);
        xport_gte_write_control(4, primary.vz);
        xport_gte_write_data(9, secondary.vx);
        xport_gte_write_data(10, secondary.vy);
        xport_gte_write_data(11, secondary.vz);
        xport_gte_execute(0x178000C);
        cross.vx = xport_gte_read_data(9);
        cross.vy = xport_gte_read_data(10);
        cross.vz = xport_gte_read_data(11);
        xport_gte_write_control(0, primary.vx);
        xport_gte_write_control(2, primary.vy);
        xport_gte_write_control(4, primary.vz);
        xport_gte_write_data(9, cross.vx);
        xport_gte_write_data(10, cross.vy);
        xport_gte_write_data(11, cross.vz);
        xport_gte_execute(0x178000C);
        secondary.vx = xport_gte_read_data(9);
        secondary.vy = xport_gte_read_data(10);
        secondary.vz = xport_gte_read_data(11);
        matrix.m[0][0] = secondary.vx;
        matrix.m[1][0] = secondary.vy;
        matrix.m[2][0] = secondary.vz;
        matrix.m[0][1] = cross.vx;
        matrix.m[1][1] = cross.vy;
        matrix.m[2][1] = cross.vz;
        matrix.m[0][2] = primary.vx;
        matrix.m[1][2] = primary.vy;
        matrix.m[2][2] = primary.vz;
        translation.vx = (sint16)(part->pos.wrap.x >> 16);
        translation.vy = (sint16)(part->pos.wrap.y >> 16);
        translation.vz = (sint16)(part->pos.wrap.z >> 16);
        TransMatrix(&matrix, &translation);
        scale.vx = part->scale.x >> 4;
        scale.vy = part->scale.y >> 4;
        scale.vz = part->scale.z >> 4;
        slot_scale(&matrix, &scale);
    }
    part->matrix = matrix;
}

void level_pose_actor_part(uint32 object, ACTOR_PART *part, uint32 bone)
{
    FUNCTION_MARKER(0x80050E08, "LEVEL.BIN");
    level_pose_slot(object, &registered_actor_slot(object)->playback, part, bone);
}

static uint32 level_actor_in_camera_range(uint32 object, uint32 reference)
{
    uint32 target_handle, target, axis_x, axis_y, axis_z;
    sint32 actor_x, actor_y, actor_z, camera_x, camera_y, camera_z, dx, dy, dz, x, y, z, swap, distance;
    FUNCTION_MARKER(0x8006A3BC, "LEVEL.BIN");
    actor_x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    camera_x = ((sint16)(registered_actor_slot(reference)->motion.pos.wrap.x >> 16));
    dx = (sint16)(actor_x - camera_x);
    actor_y = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    camera_y = ((sint16)(registered_actor_slot(reference)->motion.pos.wrap.y >> 16));
    dy = (sint16)(actor_y - camera_y);
    actor_z = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
    camera_z = ((sint16)(registered_actor_slot(reference)->motion.pos.wrap.z >> 16));
    dz = (sint16)(actor_z - camera_z);
    x = dx < 0 ? -dx : dx;
    y = dy < 0 ? -dy : dy;
    z = dz < 0 ? -dz : dz;
    if (x < y)
    {
        swap = x;
        x = y;
        y = swap;
    }
    if (x < z)
    {
        swap = x;
        x = z;
        z = swap;
    }
    distance = x + ((y + z) >> 2);
    if (registered_actor_slot(object)->roles & 0x40000)
    {
        if ((sint32)level_actor_pools.live_count >= (sint32)(level_actor_pools.limit - 1))
        {
            if (level_scene.spawns.count && distance >= 0xDAD)
            {
                target_handle = registered_actor_slot(reference)->camera.target_handle;
                target = resolve_actor_handle(target_handle);
                axis_x = (uint16)registered_actor_slot(target)->matrix.m[0][2];
                axis_y = (uint16)registered_actor_slot(target)->matrix.m[1][2];
                axis_z = (uint16)registered_actor_slot(target)->matrix.m[2][2];
                xport_gte_write_control(0, (uint32)(uint16)dy << 16 | (uint16)dx);
                /* approved legacy repair: unproduced R21 is zero; later GTE observers remain unverified */
                xport_gte_write_control(1, (uint16)dz);
                xport_gte_write_data(9, axis_x);
                xport_gte_write_data(10, axis_y);
                xport_gte_write_data(11, axis_z);
                xport_gte_execute(0x41E012);
                if ((sint32)xport_gte_read_data(25) < 0)
                {
                    registered_actor_slot(object)->visibility.started = 1;
                    registered_actor_slot(object)->visibility.remaining = 1;
                    return 0;
                }
            }
        }
    }
    return distance <= ((sint32)registered_actor_slot(reference)->camera.far_depth);
}

void level_age_hidden_actor(uint32 object)
{
    uint32 life;
    FUNCTION_MARKER(0x8006A570, "LEVEL.BIN");
    if (!level_actor_in_camera_range(object, actors.cameras[0]))
    {
        life = registered_actor_slot(object)->visibility.remaining;
        registered_actor_slot(object)->visibility.draw_result = 0;
        registered_actor_slot(object)->visibility.remaining = life - 1;
    }
}

static void level_draw_actor_model(uint32 object, uint32 depth_bias)
{
    uint32 *ordering_table, buffer_idx, visible, flags, duration;
    FUNCTION_MARKER(0x8006D2E4, "LEVEL.BIN");
    if (registered_actor_slot(object)->kind == 1)
        level_install_scaled_camera(object);
    else
        level_install_actor_matrix(object);
    ordering_table = level_disp.ordering;
    buffer_idx = level_disp.packet_idx;
    uint32 start = level_packets.cursor;
    visible = level_draw_model(&registered_actor_slot(object)->playback, ordering_table, buffer_idx, depth_bias, actor_model_ordering(object));
    hd_actor(object, &registered_actor_slot(object)->playback, visible ? start : level_packets.cursor);
    flags = registered_actor_slot(object)->flags;
    registered_actor_slot(object)->visibility.draw_result = visible;
    if (flags & 0x8000)
    {
        if (visible)
        {
            duration = registered_actor_slot(object)->visibility.duration;
            registered_actor_slot(object)->visibility.started = 1;
            registered_actor_slot(object)->visibility.remaining = duration;
        }
        else if (registered_actor_slot(object)->visibility.started)
            level_age_hidden_actor(object);
    }
}

void level_draw_model_actor(uint32 object)
{
    uint32 transform = 1, draw = 1, flags, handle, actor = 0, owner;
    FUNCTION_MARKER(0x8006A5B4, "LEVEL.BIN");
    if (registered_actor_slot(object)->flags & 0x3000000 && !level_actor_bounds_visible(object))
    {
        flags = registered_actor_slot(object)->flags;
        if (flags & 0x2000000)
            transform = registered_actor_slot(object)->visibility.started == 0;
        if (flags & 0x1000000)
            draw = 0;
    }
    if (transform)
    {
        if (!registered_actor_slot(object)->playback.clips)
            level_missing_clips();
        else
            level_refresh_pose_once(object);
    }
    else
        level_refresh_col_bounds(object);
    if (!draw)
    {
        hd_actor(object, &registered_actor_slot(object)->playback, level_packets.cursor);
        level_age_hidden_actor(object);
        return;
    }
    owner = actors.cameras[0];
    handle = registered_actor_slot(owner)->view_handle;
    if (handle)
        actor = resolve_actor_handle(handle);
    if (actor == object)
        return;
    if (registered_actor_slot(object)->flags & 1)
    {
        SetGeomScreen(0x85);
        level_draw_actor_model(object, 0xC0);
        SetGeomScreen((sint32)level_disp.proj);
    }
    else
    {
        flags = registered_actor_slot(object)->roles;
        level_draw_actor_model(object, (flags & 0x80) ? 0xFFFFFFC0 : 0x80);
    }
}

static void level_install_part_transform(ACTOR_PART *part)
{
    MATRIX matrix, *scene;
    VECTOR input, translated;
    uint32 tz;
    FUNCTION_MARKER(0x8006D398, "LEVEL.BIN");
    matrix = part->matrix;
    scene = &level_disp.camera;
    input.vx = matrix.t[0];
    input.vy = matrix.t[1];
    input.vz = matrix.t[2];
    input.pad = 0;
    ApplyMatrixLV(scene, &input, &translated);
    MulMatrix2(scene, &matrix);
    matrix.t[0] = (uint32)translated.vx + (uint32)level_disp.camera.t[0];
    tz = level_disp.camera.t[2];
    matrix.t[1] = (uint32)translated.vy + ((uint32)level_disp.camera.t[1]);
    matrix.t[2] = translated.vz + tz;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
}

static void level_draw_model_part(uint32 owner, uint32 index)
{
    ACTOR_PART *part = &registered_actor_slot(owner)->parts[index];
    uint32 *ordering_table, packet_idx;
    FUNCTION_MARKER(0x8006D460, "LEVEL.BIN");
    if (!(part->flags & 1))
        return;
    if (part->bone)
        level_install_part_transform(part);
    else
        level_install_free_part_transform(part);
    ordering_table = level_disp.ordering;
    packet_idx = level_disp.packet_idx;
    uint32 start = level_packets.cursor;
    level_draw_model(&part->playback, ordering_table, packet_idx, 0x80, NULL);
    hd_part(owner, index, start);
}

void level_draw_model_parts(uint32 owner)
{
    sint32 count, idx;
    FUNCTION_MARKER(0x8006D4DC, "LEVEL.BIN");
    count = registered_actor_slot(owner)->part_count;
    for (idx = 0; idx < count; ++idx)
    {
        if (idx == 1 && hd_keep_helmet(owner) && level_actor_property(0xD, owner) == 0xFFFFFFFF)
            continue;
        level_draw_model_part(owner, idx);
    }
}

void level_draw_actor_list(uint32 object)
{
    ACTOR_DRAW draw;
    SCENE_DESCRIPTOR *desc;
    uint32 next, has_playback, playback_flags;
    FUNCTION_MARKER(0x8006C714, "LEVEL.BIN");
    while (object)
    {
        draw = registered_actor_slot(object)->draw;
        next = actor_id(registered_actor_slot(object)->next);
        if (draw)
            draw(object);
        has_playback = registered_actor_slot(object)->playback.present;
        if (has_playback)
        {
            playback_flags = registered_actor_slot(object)->playback.flags;
            if (!(playback_flags & 0x10))
                registered_actor_slot(object)->playback.flags = playback_flags & ~0x20;
        }
        if (registered_actor_slot(object)->flags & 0x8000 && (sint32)registered_actor_slot(object)->visibility.remaining <= 0 && registered_actor_slot(object)->visibility.started)
        {
            desc = registered_actor_slot(object)->desc;
            if (desc && desc->kind)
                level_send_direct_message(0, desc, 2);
            level_remove_actor(object);
        }
        object = next;
    }
}

static void level_update_scripted_rot(uint32 object)
{
    uint32 step, spin_x, spin_y, spin_z;
    FUNCTION_MARKER(0x80046A88, "LEVEL.BIN");
    step = level_actor_property(2, object);
    if ((sint32)level_actor_property(6, object) < (sint32)step)
        level_remove_actor(object);
    else
    {
        level_update_anim_streams(object);
        spin_x = level_actor_property(3, object);
        registered_actor_slot(object)->motion.angular_vel.wrap.x = spin_x << 16;
        spin_y = level_actor_property(4, object);
        registered_actor_slot(object)->motion.angular_vel.wrap.y = spin_y << 16;
        spin_z = level_actor_property(5, object);
        registered_actor_slot(object)->motion.angular_vel.wrap.z = spin_z << 16;
    }
}

uint32 level_create_rotating_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *material)
{
    uint32 object, kind, serial, speed;
    sint32 extent;
    FUNCTION_MARKER(0x80046B2C, "LEVEL.BIN");
    object = level_allocate_actor(3, 0, material->identity, 21, 0, 0, 0, material);
    if (!object)
        return 0;
    kind = material->kind;
    registered_actor_slot(object)->flags = 0x3008004;
    registered_actor_slot(object)->col_mask = 0;
    registered_actor_slot(object)->roles = 0x211;
    registered_actor_slot(object)->kind = kind;
    extent = trigger->placement.duration;
    serial = actors.serials.rot;
    registered_actor_slot(object)->visibility.duration = extent;
    registered_actor_slot(object)->visibility.remaining = extent;
    speed = trigger->placement.initial_health;
    actors.serials.rot = (uint8)(serial + 1);
    registered_actor_slot(object)->update = level_update_scripted_rot;
    registered_actor_slot(object)->draw = level_draw_model_actor;
    registered_actor_slot(object)->col_radius = (uint16)0;
    registered_actor_slot(object)->bounds_radius = (uint16)0;
    registered_actor_slot(object)->identifier = (uint8)serial;
    registered_actor_slot(object)->hit = NULL;
    registered_actor_slot(object)->events = NULL;
    registered_actor_slot(object)->destroy = level_release_model_actor;
    speed <<= 16;
    registered_actor_slot(object)->initial_health = speed;
    registered_actor_slot(object)->health = speed;
    level_set_actor_property(object, 1, trigger->placement.selector);
    return object;
}

static uint32 level_apply_contact_damage(uint32 object, uint32 contact)
{
    ACTOR_SHAPE *collider;
    uint32 flags, damage, axis_x, axis_z, dx, dz;
    uint32 x, y, z, center_x, center_y, center_z, radius, sq;
    uint32 counter, effect;
    sint32 contact_x, contact_z, object_x, object_z, sample;
    FUNCTION_MARKER(0x8005D32C, "LEVEL.BIN");
    flags = registered_actor_slot(contact)->flags;
    if (!(flags & 0x101) && registered_actor_slot(contact)->kind != 0x31)
        return 0;
    if (!(flags & 4) || registered_actor_slot(contact)->kind == 0x31)
    {
        if (flags & 1)
        {
            collider = &registered_actor_slot(contact)->shapes[0];
            if (collider->kind != 5)
                return 0;
            contact_x = (sint16)(registered_actor_slot(contact)->motion.pos.wrap.x >> 16);
            object_x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
            dx = (uint16)(contact_x - object_x);
            contact_z = (sint16)(registered_actor_slot(contact)->motion.pos.wrap.z >> 16);
            object_z = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
            dz = (uint16)(contact_z - object_z);
            axis_x = (uint16)registered_actor_slot(contact)->matrix.m[0][2];
            axis_z = (uint16)registered_actor_slot(contact)->matrix.m[2][2];
            xport_gte_write_control(0, dx);
            /* approved legacy repair: unproduced R21 is zero; later GTE observers remain unverified */
            xport_gte_write_control(1, dz);
            xport_gte_write_data(9, axis_x);
            xport_gte_write_data(10, 0);
            xport_gte_write_data(11, axis_z);
            xport_gte_execute(0x41E012);
            if ((sint32)xport_gte_read_data(25) >= 0)
                return 0;
            collider = &registered_actor_slot(contact)->shapes[0];
            x = registered_actor_slot(object)->centers.world.x;
            y = registered_actor_slot(object)->centers.world.y;
            center_x = collider->center.wrap.x;
            z = registered_actor_slot(object)->centers.world.z;
            center_y = collider->center.wrap.y;
            center_z = collider->center.wrap.z;
            xport_gte_write_data(9, x - center_x);
            xport_gte_write_data(10, y - center_y);
            xport_gte_write_data(11, z - center_z);
            xport_gte_execute(0xA00428);
            radius = registered_actor_slot(object)->bounds_radius;
            radius += collider->radius;
            sq = radius * radius;
            x = xport_gte_read_data(25);
            y = xport_gte_read_data(26);
            if ((sint32)(sq - (x + y + xport_gte_read_data(27))) <= 0)
                return 0;
            damage = collider->damage;
        }
        else
        {
            damage = registered_actor_slot(contact)->contact_damage;
        }
        level_apply_damage(object, damage, contact);
        level_send_direct_message(object, 0, 1);
        flags = registered_actor_slot(object)->flags;
        if (flags & 0x20000000 && !(flags & 0x100000))
        {
            registered_actor_slot(object)->flags = flags | 0x100000;
            counter = mission_stats.objects_destroyed;
            effect = registered_actor_slot(object)->desc->placement.drop_identity;
            mission_stats.objects_destroyed = counter + 1;
            if (effect)
                level_drop_destroyed_object_pickup(object, 0xFFFFFFFF);
        }
        if (registered_actor_slot(contact)->kind == 0x31)
            return 1;
    }
    sample = -1;
    const MODEL_INSTANCE *model = &registered_actor_slot(object)->playback;
    if (model->present && model->material)
    {
        switch (model->material->identity)
        {
            case 0x69960D1C:
            case 0x4D682091:
            case 0x5C8D7E20:
                sample = 0x23;
                break;
            case 0x4A4B9B8A:
            case 0xA1EBF698:
            case 0xD2E7F597:
            case 0xE68BC914:
            case 0xEBF2A379:
                sample = 0x25;
                break;
            case 0x5151A6DA:
                sample = 0x27;
                break;
        }
    }
    if (sample != -1)
        level_play_voice(0, sample, object, 0x20000, 0, 0x10000, 0x4000, 0, 0, 1, 0);
    return 1;
}

static uint32 level_create_visibility_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material)
{
    uint32 owner, kind, duration, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, counter, intensity;
    sint32 extent;
    sint16 lower[4], upper[4];
    FUNCTION_MARKER(0x8005E7B0, "LEVEL.BIN");
    owner = level_allocate_actor(0, 0, 0xFFFFFFFF, 0, 0, 0, 6, 0);
    if (!owner)
        return 0;
    kind = material->kind;
    counter = actors.serials.visibility;
    registered_actor_slot(owner)->kind = kind;
    duration = desc->placement.duration;
    registered_actor_slot(owner)->visibility.duration = duration;
    registered_actor_slot(owner)->visibility.remaining = duration;
    intensity = desc->placement.initial_health;
    actors.serials.visibility = (uint8)(counter + 1);
    registered_actor_slot(owner)->identifier = (uint8)counter;
    intensity <<= 16;
    registered_actor_slot(owner)->initial_health = intensity;
    registered_actor_slot(owner)->health = intensity;
    pos_x = desc->placement.pos.x;
    registered_actor_slot(owner)->motion.pos.wrap.x = pos_x << 16;
    pos_y = desc->placement.pos.y;
    registered_actor_slot(owner)->motion.pos.wrap.y = pos_y << 16;
    pos_z = desc->placement.pos.z;
    registered_actor_slot(owner)->motion.pos.wrap.z = pos_z << 16;
    rot_x = desc->placement.rot.x;
    registered_actor_slot(owner)->motion.frame_rot.wrap.x = rot_x << 16;
    rot_y = desc->placement.rot.y;
    registered_actor_slot(owner)->motion.frame_rot.wrap.y = rot_y << 16;
    rot_z = desc->placement.rot.z;
    registered_actor_slot(owner)->motion.frame_rot.wrap.z = rot_z << 16;
    pos_x = desc->placement.pos.x;
    registered_actor_slot(owner)->motion.frame_pos.wrap.x = pos_x << 16;
    pos_y = desc->placement.pos.y;
    registered_actor_slot(owner)->motion.frame_pos.wrap.y = pos_y << 16;
    pos_z = desc->placement.pos.z;
    registered_actor_slot(owner)->visibility.duration = 5;
    registered_actor_slot(owner)->visibility.remaining = 5;
    registered_actor_slot(owner)->col_radius = (uint16)0;
    registered_actor_slot(owner)->shape_count = 0;
    registered_actor_slot(owner)->motion.frame_pos.wrap.z = pos_z << 16;
    registered_actor_slot(owner)->update = NULL;
    registered_actor_slot(owner)->draw = level_update_visible_lifetime;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->destroy = level_release_model_actor;
    extent = desc->placement.extents.x;
    if (extent < 0)
        extent = -extent;
    lower[0] = (sint16) - (extent >> 1);
    extent = desc->placement.extents.y;
    if (extent < 0)
        extent = -extent;
    lower[1] = (sint16) - (extent >> 1);
    extent = desc->placement.extents.z;
    if (extent < 0)
        extent = -extent;
    lower[2] = (sint16) - (extent >> 1);
    extent = desc->placement.extents.x;
    if (extent < 0)
        extent = -extent;
    upper[0] = (sint16)(extent >> 1);
    extent = desc->placement.extents.y;
    if (extent < 0)
        extent = -extent;
    upper[1] = (sint16)(extent >> 1);
    extent = desc->placement.extents.z;
    if (extent < 0)
        extent = -extent;
    upper[2] = (sint16)(extent >> 1);
    /* legacy repair: define the two previously unproduced escaping halfwords */
    lower[3] = 0;
    upper[3] = 0;
    if (registered_actor_slot(owner)->kind == 0x1779)
    {
        registered_actor_slot(owner)->col_mask = 0;
        registered_actor_slot(owner)->flags = 0x13028000;
        registered_actor_slot(owner)->roles = 0x40213;
        level_set_sphere_bounds(owner, lower, upper);
        registered_actor_slot(owner)->touch = NULL;
        registered_actor_slot(owner)->plane_count = (uint16)0;
    }
    else
    {
        registered_actor_slot(owner)->roles = 0x44011;
        registered_actor_slot(owner)->col_mask = 0x88214051;
        registered_actor_slot(owner)->flags = 0x13028400;
        registered_actor_slot(owner)->touch = level_apply_contact_damage;
        level_set_box_bounds(owner, lower, upper, 0xFFFFFFFF);
    }
    return owner;
}

static void level_set_sphere_bounds(uint32 owner, const sint16 lower[4], const sint16 upper[4])
{
    sint32 component, largest;
    sint16 width[3];
    uint32 axis, base;
    FUNCTION_MARKER(0x8005D238, "LEVEL.BIN");

    for (axis = 0; axis < 3; ++axis)
    {
        component = upper[axis];
        component -= lower[axis];
        if (component < 0)
            component = -component;
        width[axis] = (sint16)component;
    }
    largest = width[0] < width[1] ? width[1] : width[0];
    if (largest < width[2])
        largest = width[2];
    registered_actor_slot(owner)->bounds_radius = (uint16)((largest + 30) >> 1);
    for (axis = 0; axis < 3; ++axis)
    {
        base = (uint16)lower[axis];
        registered_actor_slot(owner)->centers.local.axis[axis] = (sint16)(base + (width[axis] >> 1));
    }
}

static uint32 level_create_static_model_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material)
{
    uint32 n[2];
    uint32 owner, kind, counter, intensity, duration, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z;
    sint32 floor, difference;
    FUNCTION_MARKER(0x8005D678, "LEVEL.BIN");
    owner = level_allocate_actor(3, 0, material->identity, 0x157, 0, 0, 6, material);
    if (!owner)
        return 0;
    kind = material->kind;
    counter = actors.serials.static_model;
    registered_actor_slot(owner)->kind = kind;
    duration = desc->placement.duration;
    registered_actor_slot(owner)->visibility.duration = duration;
    registered_actor_slot(owner)->visibility.remaining = duration;
    intensity = desc->placement.initial_health;
    actors.serials.static_model = (uint8)(counter + 1);
    registered_actor_slot(owner)->identifier = (uint8)counter;
    registered_actor_slot(owner)->initial_health = intensity << 16;
    registered_actor_slot(owner)->health = intensity << 16;
    pos_x = desc->placement.pos.x;
    registered_actor_slot(owner)->motion.pos.wrap.x = pos_x << 16;
    pos_y = desc->placement.pos.y;
    registered_actor_slot(owner)->motion.pos.wrap.y = pos_y << 16;
    pos_z = desc->placement.pos.z;
    registered_actor_slot(owner)->motion.pos.wrap.z = pos_z << 16;
    floor = level_actor_ground_height(owner, n);
    difference = desc->placement.pos.y - floor;
    if (difference < 0)
        difference = -difference;
    if (difference < 55)
        desc->placement.pos.y = (sint16)floor;
    rot_x = desc->placement.rot.x;
    registered_actor_slot(owner)->motion.frame_rot.wrap.x = rot_x << 16;
    rot_y = desc->placement.rot.y;
    registered_actor_slot(owner)->motion.frame_rot.wrap.y = rot_y << 16;
    rot_z = desc->placement.rot.z;
    registered_actor_slot(owner)->motion.frame_rot.wrap.z = rot_z << 16;
    pos_x = desc->placement.pos.x;
    registered_actor_slot(owner)->motion.frame_pos.wrap.x = pos_x << 16;
    pos_y = desc->placement.pos.y;
    registered_actor_slot(owner)->motion.frame_pos.wrap.y = pos_y << 16;
    pos_z = desc->placement.pos.z;
    registered_actor_slot(owner)->draw = level_draw_model_actor;
    registered_actor_slot(owner)->destroy = level_release_model_actor;
    registered_actor_slot(owner)->motion.frame_pos.wrap.z = pos_z << 16;
    kind = registered_actor_slot(owner)->kind;
    registered_actor_slot(owner)->col_radius = (uint16)0;
    registered_actor_slot(owner)->shape_count = 0;
    registered_actor_slot(owner)->update = NULL;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    if (kind == 0x1778)
    {
        registered_actor_slot(owner)->col_mask = 0;
        registered_actor_slot(owner)->flags = 0x13028000;
        registered_actor_slot(owner)->roles = 0x00040213;
        level_set_sphere_bounds(owner, material->corners[0], material->corners[7]);
        registered_actor_slot(owner)->touch = NULL;
        registered_actor_slot(owner)->plane_count = (uint16)0;
    }
    else
    {
        registered_actor_slot(owner)->roles = 0x00044011;
        registered_actor_slot(owner)->flags = 0x13028400;
        registered_actor_slot(owner)->col_mask = 0x88214051;
        registered_actor_slot(owner)->touch = level_apply_contact_damage;
        level_set_box_bounds(owner, material->corners[0], material->corners[7], 0xFFFFFFFF);
    }
    return owner;
}

static void level_update_model_bounds(uint32 owner)
{
    FUNCTION_MARKER(0x8005E4E4, "LEVEL.BIN");
    level_check_anim_conditions(owner);
    level_update_anim_streams(owner);
}

static uint32 level_create_bounds_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material)
{
    uint32 owner, kind, duration, counter, intensity;
    FUNCTION_MARKER(0x8005E510, "LEVEL.BIN");
    owner = level_allocate_actor(3, 0, material->identity, 0x157, 0, 5, 6, material);
    if (!owner)
        return 0;
    kind = material->kind;
    registered_actor_slot(owner)->flags = 0x03008000;
    registered_actor_slot(owner)->col_mask = 0;
    registered_actor_slot(owner)->roles = 0x00040213;
    registered_actor_slot(owner)->kind = kind;
    duration = desc->placement.duration;
    counter = actors.serials.bounds;
    registered_actor_slot(owner)->visibility.duration = duration;
    registered_actor_slot(owner)->visibility.remaining = duration;
    intensity = desc->placement.initial_health;
    actors.serials.bounds = (uint8)(counter + 1);
    registered_actor_slot(owner)->update = level_update_model_bounds;
    registered_actor_slot(owner)->draw = level_draw_model_actor;
    registered_actor_slot(owner)->destroy = level_release_model_actor;
    registered_actor_slot(owner)->col_radius = (uint16)0;
    registered_actor_slot(owner)->identifier = (uint8)counter;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->initial_health = intensity << 16;
    registered_actor_slot(owner)->health = intensity << 16;
    level_set_sphere_bounds(owner, material->corners[0], material->corners[7]);
    registered_actor_slot(owner)->shape_count = 0;
    return owner;
}

static void level_update_model_shapes(uint32 owner)
{
    FUNCTION_MARKER(0x8005E61C, "LEVEL.BIN");
    level_check_anim_conditions(owner);
    level_update_anim_streams(owner);
}

static uint32 level_create_shape_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material)
{
    uint32 owner, kind, duration, counter, intensity;
    FUNCTION_MARKER(0x8005E648, "LEVEL.BIN");
    owner = level_allocate_actor(3, 0, material->identity, 0x157, 0, 10, 6, material);
    if (!owner)
        return 0;
    kind = material->kind;
    registered_actor_slot(owner)->col_mask = 0x88214051;
    registered_actor_slot(owner)->flags = 0x03008400;
    registered_actor_slot(owner)->roles = 0x00044030;
    registered_actor_slot(owner)->kind = kind;
    duration = desc->placement.duration;
    counter = actors.serials.shape;
    registered_actor_slot(owner)->visibility.duration = duration;
    registered_actor_slot(owner)->visibility.remaining = duration;
    intensity = desc->placement.initial_health;
    actors.serials.shape = (uint8)(counter + 1);
    registered_actor_slot(owner)->update = level_update_model_shapes;
    registered_actor_slot(owner)->draw = level_draw_model_actor;
    registered_actor_slot(owner)->destroy = level_release_model_actor;
    registered_actor_slot(owner)->col_radius = (uint16)0;
    registered_actor_slot(owner)->identifier = (uint8)counter;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->initial_health = intensity << 16;
    registered_actor_slot(owner)->health = intensity << 16;
    level_set_box_bounds(owner, material->corners[0], material->corners[7], 0xFFFFFFFF);
    registered_actor_slot(owner)->shape_count = 0;
    return owner;
}

static void level_update_visible_lifetime(uint32 owner)
{
    uint32 duration;
    FUNCTION_MARKER(0x8005E760, "LEVEL.BIN");
    registered_actor_slot(owner)->visibility.started = 1;
    if (!level_actor_bounds_visible(owner))
    {
        level_age_hidden_actor(owner);
    }
    else
    {
        duration = registered_actor_slot(owner)->visibility.duration;
        registered_actor_slot(owner)->visibility.remaining = duration;
    }
}

uint32 level_construct_model_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *material)
{
    FUNCTION_MARKER(0x80061350, "LEVEL.BIN");
    switch ((material->kind))
    {
        case 0x1402:
            return level_create_part_hit_actor(trigger, material);
        case 0x1405:
            return level_create_scaled_hit_actor(trigger, material);
        case 0x1770:
        case 0x1778:
            return level_create_static_model_actor(trigger, material);
        case 0x1771:
            return level_create_rotating_actor(trigger, material);
        case 0x1772:
            return level_create_aim_actor(trigger, material);
        case 0x1774:
            return level_create_light_actor(trigger, material);
        case 0x1775:
            return level_create_bounds_actor(trigger, material);
        case 0x1776:
            return level_create_shape_actor(trigger, material);
        case 0x1777:
        case 0x1779:
        case 0x177A:
            return level_create_visibility_actor(trigger, material);
        default:
            return 0;
    }
}
