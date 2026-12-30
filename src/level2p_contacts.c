#include "hd.h"
#include "lan.h"
#include "level2p_contacts.h"

#include <string.h>

#include "actors.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "geometry.h"
#include "level2p_actions.h"
#include "level2p_camera.h"
#include "level2p_collision.h"
#include "level2p_controls.h"
#include "level2p_movement.h"
#include "level2p_music.h"
#include "models.h"
#include "render.h"
#include "surfaces.h"
#include "transforms.h"

void multiplayer_process_actor_contacts(uint32 head)
{
    ACTOR_HIT hit;
    ACTOR_EVENTS events;
    SVECTOR dir;
    uint32 distance, owner_shape, target_shape;
    uint32 *distance_output;
    uint32 owner = head, next_owner, target, next_target, owner_flags, target_flags, owner_roles, target_roles, forward_x, forward_y, forward_z, col_mask;
    uint32 delta_x, delta_y, dir_y, delta_z, dir_z, prev_x, prev_y, prev_z, sq_x, sq_y, sq_len;
    FUNCTION_MARKER(0x80067404, "LEVEL2P.BIN");
    if (!head)
        return;
    while (owner)
    {
        owner_flags = registered_actor_slot(owner)->flags;
        next_owner = actor_id(registered_actor_slot(owner)->next);
        if (owner_flags & 0x80000)
            goto next_col_owner;
        owner_roles = registered_actor_slot(owner)->roles;
        if (owner_roles & 2)
            goto next_col_owner;
        if (!(owner_roles & 4))
        {
            target = next_owner;
            while (target)
            {
                target_flags = registered_actor_slot(target)->flags;
                next_target = actor_id(registered_actor_slot(target)->next);
                if (target_flags & 0x80000)
                    goto next_pair;
                target_roles = registered_actor_slot(target)->roles;
                if (target_roles & 6)
                    goto next_pair;
                col_mask = registered_actor_slot(owner)->col_mask;
                if (!(col_mask & target_flags))
                    goto next_pair;
                if (!multiplayer_actor_spheres_overlap(owner, target))
                    goto next_pair;
                multiplayer_object_touch(owner, target);
                multiplayer_object_touch(target, owner);
                multiplayer_refresh_col_bounds(owner);
                multiplayer_refresh_col_bounds(target);
                if (!multiplayer_query_shape_pair(owner, &owner_shape, target, &target_shape))
                    goto next_pair;
                hit = registered_actor_slot(owner)->hit;
                if (hit)
                {
                    hit(owner, owner_shape, target, target_shape);
                }
                hit = registered_actor_slot(target)->hit;
                if (hit)
                {
                    hit(target, target_shape, owner, owner_shape);
                }
                owner_flags = registered_actor_slot(owner)->flags;
                if (owner_flags & 0x80000)
                    goto next_col_owner;
            next_pair:
                target = next_target;
            }
            goto next_col_owner;
        }
        distance_output = owner_roles & 0x80000 ? &distance : NULL;
        delta_x = registered_actor_slot(owner)->motion.pos.wrap.x;
        prev_x = registered_actor_slot(owner)->motion.frame_pos.wrap.x;
        delta_x -= prev_x;
        dir.vx = (sint16)((sint32)delta_x >> 16);
        delta_y = registered_actor_slot(owner)->motion.pos.wrap.y;
        prev_y = registered_actor_slot(owner)->motion.frame_pos.wrap.y;
        delta_y -= prev_y;
        dir.vy = (sint16)((sint32)delta_y >> 16);
        delta_z = registered_actor_slot(owner)->motion.pos.wrap.z;
        prev_z = registered_actor_slot(owner)->motion.frame_pos.wrap.z;
        delta_z -= prev_z;
        dir.vz = (sint16)((sint32)delta_z >> 16);
        dir_y = (uint16)dir.vy;
        dir_z = (uint16)dir.vz;
        xport_gte_write_data(9, ((uint16)dir.vx));
        xport_gte_write_data(10, dir_y);
        xport_gte_write_data(11, dir_z);
        xport_gte_execute(0xA00428);
        sq_x = xport_gte_read_data(25);
        sq_y = xport_gte_read_data(26);
        sq_len = sq_x + sq_y + xport_gte_read_data(27);
        VectorNormalSS(&dir, &dir);
        if (!((uint32)dir.vx))
        {
            if (!((uint32)dir.vy))
            {
                if (!((uint32)dir.vz))
                {
                    forward_x = (uint16)registered_actor_slot(owner)->matrix.m[0][2];
                    dir.vx = (sint16)forward_x;
                    forward_y = (uint16)registered_actor_slot(owner)->matrix.m[1][2];
                    dir.vy = (sint16)forward_y;
                    forward_z = (uint16)registered_actor_slot(owner)->matrix.m[2][2];
                    dir.vz = (sint16)forward_z;
                }
            }
        }
        target = head;
        while (target)
        {
            target_flags = registered_actor_slot(target)->flags;
            next_target = actor_id(registered_actor_slot(target)->next);
            if (target_flags & 0x80000)
                goto next_projectile_pair;
            target_roles = registered_actor_slot(target)->roles;
            if (target_roles & 6)
                goto next_projectile_pair;
            col_mask = registered_actor_slot(owner)->col_mask;
            if (!(col_mask & target_flags) || target == owner)
                goto next_projectile_pair;
            if (!multiplayer_query_motion_sphere(owner, target, &dir, distance_output))
                goto next_projectile_pair;
            multiplayer_object_touch(owner, target);
            multiplayer_refresh_col_bounds(owner);
            multiplayer_refresh_col_bounds(target);
            if (!multiplayer_query_motion_shapes(owner, &dir, sq_len, target, &target_shape))
                goto next_projectile_pair;
            hit = registered_actor_slot(owner)->hit;
            if (hit)
            {
                hit(owner, 0xFFFFFFFF, target, target_shape);
            }
            hit = registered_actor_slot(target)->hit;
            if (hit)
            {
                hit(target, target_shape, owner, 0xFFFFFFFF);
            }
            owner_flags = registered_actor_slot(owner)->flags;
            if (owner_flags & 0x80000)
                goto next_col_owner;
        next_projectile_pair:
            target = next_target;
        }
        owner_flags = registered_actor_slot(owner)->flags;
        if (!(owner_flags & 0x80000))
        {
            owner_roles = registered_actor_slot(owner)->roles;
            if (owner_roles & 8)
            {
                events = registered_actor_slot(owner)->events;
                if (events)
                    events(owner, 0);
            }
        }
    next_col_owner:
        owner = next_owner;
    }
}

void multiplayer_object_touch(uint32 owner, uint32 other)
{
    ACTOR_TOUCH touch = registered_actor_slot(owner)->touch;
    if (touch)
        touch(owner, other);
}

uint32 multiplayer_player_hit(uint32 owner, uint32 damage, uint32 other, uint32 desc_idx)
{
    uint32 kind, flags, port, accepted = 1;
    uint32 count, idx, reference, prev_health;
    uint32 saved_parameter, recovery_stamp, pos_x, other_x, forward_x, random, health, update_stamp, pos_y, other_y, forward_y, random_choice, body_damage, pos_z, other_z, forward_z, total_damage;
    uint32 choice, variation, distance;
    sint16 other_pos[3], owner_pos[3];

    FUNCTION_MARKER(0x80078D50, "LEVEL2P.BIN");
    kind = registered_actor_slot(other)->kind;
    if (kind == 0x1772)
    {
        flags = registered_actor_slot(owner)->player.flags;
        port = registered_actor_slot(owner)->player.port;
        if (flags & 0x4020)
            goto tail;
        if (registered_actor_slot(owner)->player.switching_weapon)
            goto tail;
        if (registered_actor_slot(owner)->player.throw_ticks)
            goto tail;
        recovery_stamp = registered_actor_slot(owner)->recovery_stamp;
        update_stamp = registered_actor_slot(owner)->update_stamp;
        if (recovery_stamp == update_stamp)
            goto tail;
        if (!multiplayer_action_pressed(port, 5))
            goto tail;

        other_pos[0] = (sint16)(registered_actor_slot(other)->motion.pos.wrap.x >> 16);
        other_pos[1] = (sint16)(registered_actor_slot(other)->motion.pos.wrap.y >> 16);
        other_pos[2] = (sint16)(registered_actor_slot(other)->motion.pos.wrap.z >> 16);
        owner_pos[0] = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        owner_pos[1] = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
        owner_pos[2] = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        if (!actor_faces_displacement(other, owner_pos, other_pos))
            goto tail;

        multiplayer_notify_active_triggers(owner);
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = flags | 0x4000;
        registered_actor_slot(owner)->update = multiplayer_update_player_hit_recovery;
        registered_actor_slot(owner)->player.recovery_handle = actor_slot_handle(registered_actor_slot(other));
        pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
        pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
        pos_z = registered_actor_slot(owner)->motion.pos.wrap.z;
        registered_actor_slot(owner)->player.recovery_pos.wrap.x = pos_x;
        registered_actor_slot(owner)->player.recovery_pos.wrap.y = pos_y;
        registered_actor_slot(owner)->player.recovery_pos.wrap.z = pos_z;
        goto tail;
    }

    if (kind == 0x1405 || kind == 0x1402)
    {
        count = registered_actor_slot(other)->shape_count;
        if (count)
        {
            for (idx = 0; idx < count; ++idx)
            {
                if (registered_actor_slot(other)->shapes[idx].kind == 5 && registered_actor_slot(other)->shapes[idx].contact)
                {
                    desc_idx = idx;
                    break;
                }
            }
        }
    }
    kind = registered_actor_slot(other)->kind;
    if (kind - 0x13F0 < 10)
    {
        if (projectile_shooter(actor_projectile(other)) == owner)
        {
            accepted = 0;
            goto tail;
        }
    }

    kind = registered_actor_slot(other)->kind;
    prev_health = registered_actor_slot(owner)->health;
    if (kind == 0x31)
    {
        distance = multiplayer_approximate_distance_xz(owner, other);
        if (desc_idx >= ACTOR_SHAPE_LIMIT)
            runtime_error("Explosion shape", desc_idx);
        saved_parameter = registered_actor_slot(other)->shapes[desc_idx].damage;
        registered_actor_slot(other)->shapes[desc_idx].damage = (sint32)saved_parameter >> (distance >> 7 & 31);
        if (!damage)
            damage = 1;
        multiplayer_apply_part_damage(owner, damage, other, desc_idx);
        registered_actor_slot(other)->shapes[desc_idx].damage = saved_parameter;
    }
    else
    {
        multiplayer_apply_part_damage(owner, damage, other, desc_idx);
    }
    if (prev_health == registered_actor_slot(owner)->health)
        return accepted;

    registered_actor_slot(owner)->bounds_radius = (uint16)200;
    kind = registered_actor_slot(other)->kind;
    registered_actor_slot(owner)->player.damage_kind = kind;
    other_x = registered_actor_slot(other)->motion.frame_pos.wrap.x;
    other_y = registered_actor_slot(other)->motion.frame_pos.wrap.y;
    other_z = registered_actor_slot(other)->motion.frame_pos.wrap.z;
    registered_actor_slot(owner)->player.body.hit_src.wrap.x = other_x;
    registered_actor_slot(owner)->player.body.hit_src.wrap.y = other_y;
    registered_actor_slot(owner)->player.body.hit_src.wrap.z = other_z;
    forward_x = (uint16)registered_actor_slot(other)->matrix.m[0][2];
    forward_y = (uint16)registered_actor_slot(other)->matrix.m[1][2];
    forward_z = (uint16)registered_actor_slot(other)->matrix.m[2][2];
    registered_actor_slot(owner)->player.hit_delta.wrap.x = (sint16)forward_x * 96;
    reference = registered_actor_slot(owner)->view_handle;
    registered_actor_slot(owner)->player.hit_delta.wrap.y = (sint16)forward_y * 96;
    registered_actor_slot(owner)->player.hit_ticks = (uint16)8;
    registered_actor_slot(owner)->player.hit_delta.wrap.z = (sint16)forward_z * 96;
    multiplayer_shake_camera(resolve_actor_handle(reference), 20, 10);

    random = random_next() * 100;
    if ((sint32)random >> 15 < 30)
    {
        random_choice = random_next() * 3;
        choice = (sint32)random_choice >> 15;
        port = registered_actor_slot(owner)->player.port;
        multiplayer_play_voice((port & 1) + 4, choice, owner, 0x10000, 0, 0x8000, 0x1999, 0, 0, 0, 0);
    }
    flags = registered_actor_slot(other)->flags;
    if (flags & 1)
    {
        if (desc_idx >= ACTOR_SHAPE_LIMIT)
            runtime_error("Attack shape", desc_idx);
        registered_actor_slot(other)->shapes[desc_idx].kind = 1;
        choice = 34;
        variation = 0x3333;
    }
    else
    {
        random = random_next() * 100;
        choice = (sint32)random >> 15 < 50 ? 12 : 13;
        variation = 0x7FFF;
    }
    multiplayer_play_voice(0, choice, owner, 0x20000, 0, 0x10000, variation, 0, 0, 0, 0);
    port = registered_actor_slot(owner)->player.port;
    multiplayer_set_vibration(port, 1, 0xFF, 2, 0);
    health = registered_actor_slot(owner)->health;
    body_damage = registered_actor_slot(owner)->player.body.damage;
    total_damage = body_damage + (prev_health - health);
    registered_actor_slot(owner)->player.body.damage = total_damage;
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = flags | ((sint32)total_damage > 0x5FFFF ? 0x400 : 0x200);
    return accepted;

tail:
    kind = registered_actor_slot(other)->kind;
    registered_actor_slot(owner)->player.damage_kind = kind;
    registered_actor_slot(owner)->shapes[1].kind = 7;
    return accepted;
}

static void player_contact_axis(uint32 *owner_pos, uint32 *other_pos, uint32 separation, uint32 strength)
{
    uint32 adjust, player_coord, other_coord;
    if ((sint32)separation > 0)
    {
        adjust = strength - ((sint32)separation >> 1);
        if ((sint32)adjust > 0x320000)
            adjust = 0x320000;
        player_coord = *owner_pos;
        *owner_pos = player_coord + adjust;
        other_coord = *other_pos;
        *other_pos = other_coord - adjust;
    }
    else
    {
        adjust = strength + ((sint32)separation >> 1);
        if ((sint32)adjust > 0x320000)
            adjust = 0x320000;
        player_coord = *owner_pos;
        *owner_pos = player_coord - adjust;
        other_coord = *other_pos;
        *other_pos = other_coord + adjust;
    }
}

uint32 multiplayer_player_touch(uint32 owner, uint32 other)
{
    SVECTOR dir, n;
    uint32 flags, kind, pos_x, pos_z, adjust_x, other_world_x, other_world_z, other_x, other_z, adjust_z, world_x, world_z, dx, dz, ax, az, distance;
    uint32 quotient, strength_x, strength_z, correction, pos;
    sint32 divisor, overlap, radius, scaled;

    FUNCTION_MARKER(0x80078958, "LEVEL2P.BIN");
    flags = registered_actor_slot(other)->flags;
    if (flags & 1)
    {
        if (registered_actor_slot(owner)->player.port >= registered_actor_slot(other)->player.port || !online_present(registered_actor_slot(other)->player.port) || !online_present(registered_actor_slot(owner)->player.port) || registered_actor_slot(owner)->flags & 0x20000000 || flags & 0x20000000)
            return 0;
        pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
        other_x = registered_actor_slot(other)->motion.pos.wrap.x;
        dx = pos_x - other_x;
        pos_z = registered_actor_slot(owner)->motion.pos.wrap.z;
        other_z = registered_actor_slot(other)->motion.pos.wrap.z;
        dz = pos_z - other_z;
        ax = dx;
        az = dz;
        if ((sint32)ax < 0)
            ax = 0 - ax;
        if ((sint32)az < 0)
            az = 0 - az;
        distance = ax + az - ((sint32)((sint32)ax < (sint32)az ? ax : az) >> 1);
        if ((sint32)distance > 0x12C0000)
            return 0;
        divisor = (sint32)distance >> 16;
        if (!divisor)
        {
            runtime_error("MIPS BREAK division by zero", 0x80078A44);
            return 0;
        }
        quotient = 0x9600 / divisor;
        adjust_x = motion_mag(((sint32)dx >> 2) * quotient);
        adjust_z = motion_mag(((sint32)dz >> 2) * quotient);
        strength_x = ((sint32)adjust_x >> 6) + ((sint32)adjust_x >> 10);
        strength_z = ((sint32)adjust_z >> 6) + ((sint32)adjust_z >> 10);
        player_contact_axis(&registered_actor_slot(owner)->motion.delta.wrap.x, &registered_actor_slot(other)->motion.delta.wrap.x, dx, strength_x);
        player_contact_axis(&registered_actor_slot(owner)->motion.delta.wrap.z, &registered_actor_slot(other)->motion.delta.wrap.z, dz, strength_z);
        return 1;
    }
    kind = registered_actor_slot(other)->kind;
    if (kind == 0x1402 || kind == 0x1405)
    {
        if (registered_actor_slot(other)->playback.tint == 0x80)
        {
            other_world_x = (sint16)(registered_actor_slot(other)->motion.pos.wrap.x >> 16);
            world_x = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
            dir.vy = 0;
            dir.vx = (sint16)(other_world_x - world_x);
            other_world_z = (sint16)(registered_actor_slot(other)->motion.pos.wrap.z >> 16);
            world_z = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
            dir.vz = (sint16)(other_world_z - world_z);
            dir.pad = 0;
            ax = dir.vx;
            az = dir.vz;
            if ((sint32)ax < 0)
                ax = 0 - ax;
            if ((sint32)az < 0)
                az = 0 - az;
            distance = ax >= az ? ax + (az >> 2) : az + (ax >> 2);
            overlap = (sint16)registered_actor_slot(other)->col_radius;
            radius = (sint16)registered_actor_slot(owner)->col_radius;
            overlap = overlap + radius - (sint32)distance;
            if (overlap <= 0)
                return 0;
            game_bind_normalization();
            VectorNormalSS(&dir, &dir);
            if (overlap >= 66)
                overlap = 65;
            scaled = -dir.vx * overlap;
            pos = registered_actor_slot(owner)->motion.delta.wrap.x;
            correction = scaled >> 12;
            registered_actor_slot(owner)->motion.delta.wrap.x = pos + (correction << 16);
            scaled = -dir.vz * overlap;
            pos = registered_actor_slot(owner)->motion.delta.wrap.z;
            registered_actor_slot(owner)->motion.speed = 0;
            registered_actor_slot(owner)->motion.vel.wrap.x = 0;
            registered_actor_slot(owner)->motion.vel.wrap.z = 0;
            correction = scaled >> 12;
            registered_actor_slot(owner)->motion.delta.wrap.z = pos + (correction << 16);
            return 1;
        }
    }
    if (!multiplayer_test_convex_contact(owner, other, &n, 0))
        return 0;
    multiplayer_build_actor_matrix(owner);
    return 1;
}

uint32 multiplayer_approximate_distance_xz(uint32 owner, uint32 target)
{
    uint32 x, owner_x, z, owner_z;
    FUNCTION_MARKER(0x800517E8, "LEVEL2P.BIN");
    x = registered_actor_slot(target)->motion.pos.wrap.x;
    owner_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    z = registered_actor_slot(target)->motion.pos.wrap.z;
    x -= owner_x;
    owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
    if ((sint32)x < 0)
        x = 0 - x;
    z -= owner_z;
    if ((sint32)z < 0)
        z = 0 - z;
    return ((sint32)x >> 16) + ((sint32)z >> 16) - ((sint32)((sint32)z < (sint32)x ? z : x) >> 17);
}

uint32 multiplayer_approximate_distance(sint16 x, sint16 y, sint16 z)
{
    FUNCTION_MARKER(0x800548C4, "LEVEL2P.BIN");
    return approximate_distance(x, y, z);
}

static uint32 multiplayer_abs(uint32 value)
{
    FUNCTION_MARKER(0x800548B0, "LEVEL2P.BIN");
    return (sint32)value < 0 ? 0 - value : value;
}

static sint32 multiplayer_distance_deltas(uint32 x, uint32 z)
{
    if ((sint32)x < 0)
        x = 0 - x;
    if ((sint32)z < 0)
        z = 0 - z;
    return (sint32)(x + z - ((sint32)((sint32)z < (sint32)x ? z : x) >> 1));
}

sint32 multiplayer_horizontal_distance(const uint32 origin[3], const uint32 target[3])
{
    uint32 x;
    FUNCTION_MARKER(0x8006883C, "LEVEL2P.BIN");
    x = target[0];
    x -= origin[0];
    return multiplayer_distance_deltas(x, target[2] - origin[2]);
}

sint32 distance_xz_from_origin(const uint32 *origin, uint32 target[3])
{
    uint32 x;

    x = target[0];
    x -= origin[0];
    return multiplayer_distance_deltas(x, target[2] - origin[2]);
}

uint32 multiplayer_relative_bearing(uint32 owner, const SVECTOR *point, uint32 *angle_output)
{
    FUNCTION_MARKER(0x80054510, "LEVEL2P.BIN");
    return actor_relative_bearing(owner, point, angle_output);
}

uint32 multiplayer_wrap_angle(uint32 angle)
{
    FUNCTION_MARKER(0x80054850, "LEVEL2P.BIN");
    while ((sint16)angle < -0x800)
    {
        angle += 0x1000;
    }
    while ((sint16)angle > 0x800)
    {
        angle -= 0x1000;
    }
    return (uint32)(sint16)angle;
}

uint32 multiplayer_set_scene_bearing(uint32 owner, uint32 idx)
{
    FUNCTION_MARKER(0x80054EB0, "LEVEL2P.BIN");
    return calculate_scene_bearing(owner, &registered_actor_slot(owner)->steering.bearing, idx);
}

sint32 multiplayer_relative_heading(uint32 owner, uint32 target)
{
    uint32 target_x, owner_x, target_z, owner_z, angle;
    sint32 heading, x;
    FUNCTION_MARKER(0x8003FB68, "LEVEL2P.BIN");
    target_x = registered_actor_slot(target)->motion.pos.wrap.x;
    owner_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    heading = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.y >> 16);
    x = (sint32)(target_x - owner_x) >> 16;
    target_z = registered_actor_slot(target)->motion.pos.wrap.z;
    owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
    angle = ratan2(x, (sint32)(target_z - owner_z) >> 16) - (uint32)heading;
    while ((sint16)angle < -2048)
    {
        angle += 4096;
    }
    while ((sint16)angle > 2048)
    {
        angle -= 4096;
    }
    return (sint16)angle;
}

void multiplayer_snapshot_transform(uint32 owner)
{
    uint32 x, y, z, pitch, yaw, roll;
    FUNCTION_MARKER(0x800678F0, "LEVEL2P.BIN");
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    pitch = registered_actor_slot(owner)->motion.rot.wrap.x;
    yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
    roll = registered_actor_slot(owner)->motion.rot.wrap.z;
    registered_actor_slot(owner)->motion.frame_pos.wrap.x = x;
    registered_actor_slot(owner)->motion.frame_pos.wrap.y = y;
    registered_actor_slot(owner)->motion.frame_pos.wrap.z = z;
    registered_actor_slot(owner)->motion.frame_rot.wrap.x = pitch;
    registered_actor_slot(owner)->motion.frame_rot.wrap.y = yaw;
    registered_actor_slot(owner)->motion.frame_rot.wrap.z = roll;
}

uint32 multiplayer_step_actor_physics(uint32 object)
{
    FUNCTION_MARKER(0x80067924, "LEVEL2P.BIN");
    return physics_owner(object, 1);
}

uint32 multiplayer_set_motion_impulse(uint32 value)
{
    uint32 prev;
    FUNCTION_MARKER(0x80068974, "LEVEL2P.BIN");
    prev = actors.motion_impulse;
    actors.motion_impulse = value;
    return prev;
}

void multiplayer_clear_grounded(uint32 object)
{
    FUNCTION_MARKER(0x8006F44C, "LEVEL2P.BIN");
    registered_actor_slot(object)->motion.grounded = 0;
}

void multiplayer_install_scaled_camera(uint32 object)
{
    MATRIX actor_matrix = {0}, scene;
    uint32 prepared, axis, angle, rot[3], matrix_words[8];
    uint32 rot_xz_yx, rot_zx_zy, trans_y, rot_zz, trans_z;
    FUNCTION_MARKER(0x8008B860, "LEVEL2P.BIN");
    uint32 view_handle, camera;
    view_handle = registered_actor_slot(object)->view_handle;
    camera = resolve_actor_handle(view_handle);
    prepared = !(registered_actor_slot(camera)->camera.mode & 0x1800);
    if (prepared)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            angle = registered_actor_slot(object)->motion.rot.axis[axis];
            angle += registered_actor_slot(object)->motion.camera_rot.axis[axis];
            rot[axis] = angle & 0xFFFFFFF;
        }
        multiplayer_build_scaled_matrix(registered_actor_slot(object)->motion.pos.axis, rot, registered_actor_slot(object)->scale.axis, &actor_matrix);
    }
    memcpy(&scene, &level_disp.camera, sizeof(scene));
    for (axis = 0; axis < 6; ++axis)
    {
        scene.m[axis / 3][axis % 3] = (sint16)(scene.m[axis / 3][axis % 3] * 3);
    }
    /* legacy repair: take alternate translation from the published scene camera */
    for (axis = 0; axis < 3; ++axis)
    {
        scene.t[axis] = (uint32)scene.t[axis] * 3;
    }
    if (registered_actor_slot(camera)->camera.mode & 0x1800)
    {
        memcpy(matrix_words, &scene, sizeof(matrix_words));
    }
    else
    {
        if (!prepared)
        {
            /* legacy repair: build a missing first matrix when the fresh flag selects it */
            for (axis = 0; axis < 3; ++axis)
            {
                angle = registered_actor_slot(object)->motion.rot.axis[axis];
                angle += registered_actor_slot(object)->motion.camera_rot.axis[axis];
                rot[axis] = angle & 0xFFFFFFF;
            }
            multiplayer_build_scaled_matrix(registered_actor_slot(object)->motion.pos.axis, rot, registered_actor_slot(object)->scale.axis, &actor_matrix);
        }
        actor_matrix.t[1] = 0;
        actor_matrix.t[2] = 0;
        actor_matrix.t[0] = 0;
        MulMatrix2(&scene, &actor_matrix);
        modern_viewmodel(object, &actor_matrix);
        memcpy(matrix_words, &actor_matrix, sizeof(matrix_words));
    }
    hd_weapon_matrix(object, matrix_words);
    rot_xz_yx = matrix_words[1];
    xport_gte_write_control(0, matrix_words[0]);
    xport_gte_write_control(1, rot_xz_yx);
    rot_zx_zy = matrix_words[3];
    rot_zz = matrix_words[4];
    xport_gte_write_control(2, matrix_words[2]);
    xport_gte_write_control(3, rot_zx_zy);
    xport_gte_write_control(4, rot_zz);
    trans_y = matrix_words[6];
    xport_gte_write_control(5, matrix_words[5]);
    trans_z = matrix_words[7];
    xport_gte_write_control(6, trans_y);
    xport_gte_write_control(7, trans_z);
}

void multiplayer_actor_rot(uint32 owner, MATRIX *output)
{
    FUNCTION_MARKER(0x80065B2C, "LEVEL2P.BIN");
    build_actor_rot(owner, output);
}

static void multiplayer_built_scene_matrix_apply(MATRIX *matrix)
{
    MATRIX *scene;
    VECTOR input, translated;

    scene = &level_disp.camera;
    input.vx = matrix->t[0];
    input.vy = matrix->t[1];
    input.vz = matrix->t[2];
    input.pad = 0;
    ApplyMatrixLV(scene, &input, &translated);
    MulMatrix2(scene, matrix);
    matrix->t[0] = (uint32)translated.vx + (uint32)level_disp.camera.t[0];
    matrix->t[2] = (uint32)translated.vz + ((uint32)level_disp.camera.t[2]);
    matrix->t[1] = (uint32)translated.vy + ((uint32)level_disp.camera.t[1]);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
}

void multiplayer_install_scaled_transform(const uint32 pos[3], const uint32 rot[3], const uint32 scale[3])
{
    MATRIX matrix;

    memset(&matrix, 0, sizeof(matrix));
    multiplayer_build_scaled_matrix(pos, rot, scale, &matrix);
    multiplayer_built_scene_matrix_apply(&matrix);
}

void multiplayer_install_free_part_transform(ACTOR_PART *part)
{
    MATRIX matrix;
    FUNCTION_MARKER(0x8008BC04, "LEVEL2P.BIN");
    memset(&matrix, 0, sizeof(matrix));
    multiplayer_build_scaled_matrix(part->pos.axis, part->rot.axis, part->scale.axis, &matrix);
    part->matrix = matrix;
    multiplayer_built_scene_matrix_apply(&matrix);
}

void multiplayer_build_actor_matrix(uint32 owner)
{
    SVECTOR rot = {0};
    VECTOR translation = {0}, scale;
    MATRIX *matrix;
    PsxGteContext gte_ctx;
    FUNCTION_MARKER(0x8006591C, "LEVEL2P.BIN");
    scale.pad = 0;
    rot.vx = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.x >> 16);
    rot.vy = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.y >> 16);
    rot.vz = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.z >> 16);
    matrix = &registered_actor_slot(owner)->matrix;
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&gte_ctx);
    RotMatrixYXZ(&rot, matrix);
    psx_gte_restore_context(&gte_ctx);
    translation.vx = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    translation.vy = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
    translation.vz = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    TransMatrix(matrix, &translation);
    scale.vx = registered_actor_slot(owner)->scale.x >> 4;
    scale.vy = registered_actor_slot(owner)->scale.y >> 4;
    scale.vz = registered_actor_slot(owner)->scale.z >> 4;
    slot_scale(matrix, &scale);
}

void multiplayer_build_scaled_matrix(const uint32 pos[3], const uint32 rot[3], const uint32 scale[3], MATRIX *matrix)
{
    FUNCTION_MARKER(0x8008BB44, "LEVEL2P.BIN");
    build_scaled_transform(pos, rot, scale, matrix);
}

void multiplayer_install_actor_matrix(uint32 owner)
{
    FUNCTION_MARKER(0x8008BA7C, "LEVEL2P.BIN");
    install_scene_matrix(registered_actor_slot(owner)->matrix);
}

SVECTOR *multiplayer_transform_model_point(struct ACTOR_PART *part, uint32 bone, SVECTOR *output)
{
    uint32 saved_transform[8];
    MATRIX matrix;
    VECTOR t;
    sint32 flags;
    uint32 idx, saved_control, saved_control_hi, restored_control;
    FUNCTION_MARKER(0x8008C61C, "LEVEL2P.BIN");
    if (!part)
        return output;
    const sint16 *point = model_point(part->playback.material, bone);
    output->vx = point[0];
    output->vy = point[1];
    output->vz = point[2];
    for (idx = 0; idx < 8; idx += 2)
    {
        saved_control = xport_gte_read_control(idx);
        saved_control_hi = xport_gte_read_control(idx + 1);
        saved_transform[idx] = saved_control;
        saved_transform[idx + 1] = saved_control_hi;
    }
    if (part->bone && part->flags & 1)
    {
        SetRotMatrix(&part->matrix);
        SetTransMatrix(&part->matrix);
    }
    else
    {
        memset(&matrix, 0, sizeof(matrix));
        multiplayer_build_scaled_matrix(part->pos.axis, part->rot.axis, part->scale.axis, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
    }
    RotTrans(output, &t, &flags);
    restored_control = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, restored_control);
    for (idx = 2; idx < 8; idx += 2)
    {
        restored_control = saved_transform[idx + 1];
        xport_gte_write_control(idx, saved_transform[idx]);
        xport_gte_write_control(idx + 1, restored_control);
    }
    output->vx = (sint16)t.vx;
    output->vy = (sint16)t.vy;
    output->vz = (sint16)t.vz;
    return output;
}

void multiplayer_set_model_blend(MODEL_INSTANCE *playback, uint32 blend)
{
    FUNCTION_MARKER(0x8008BCDC, "LEVEL2P.BIN");
    if (playback->present)
        playback->blend = blend;
}

static SVECTOR *multiplayer_actor_slot(uint32 owner, uint32 bone, SVECTOR *output, const SVECTOR *offset, MATRIX *matrix)
{
    FUNCTION_MARKER(0x8008C5E4, "LEVEL2P.BIN");
    return multiplayer_model_slot(owner, &registered_actor_slot(owner)->playback, bone, output, offset, matrix);
}

SVECTOR *multiplayer_model_slot(uint32 owner, const MODEL_INSTANCE *playback, uint32 bone, SVECTOR *output, const SVECTOR *offset, MATRIX *matrix)
{
    FUNCTION_MARKER(0x8008BCF0, "LEVEL2P.BIN");
    transform_slot_point(owner, playback, bone, output, offset, matrix, 1);
    return output;
}

static uint32 multiplayer_vertical_contact(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *vertex_a, const SVECTOR *vertex_b, const SVECTOR *vertex_c, const SVECTOR *plane)
{
    FUNCTION_MARKER(0x80071CCC, "LEVEL2P.BIN");
    return test_vertical_contact(point, radius, height, vertex_a, vertex_b, vertex_c, plane);
}

static uint32 multiplayer_cylinder_triangle(const SVECTOR *point, uint32 radius, uint32 height, uint32 mode, const SVECTOR *vertex_a, const SVECTOR *vertex_b, const SVECTOR *vertex_c, const SVECTOR *plane)
{
    FUNCTION_MARKER(0x80072270, "LEVEL2P.BIN");
    return intersect_cylinder_triangle(point, radius, height, mode, vertex_a, vertex_b, vertex_c, plane);
}

void multiplayer_collect_contact_groups(void)
{
    FUNCTION_MARKER(0x80071C58, "LEVEL2P.BIN");
    collect_col_groups(&col_world.contact);
}

uint32 multiplayer_contact_distance(const SVECTOR *plane, const uint32 pos[3], uint32 height, uint32 radius)
{
    uint32 component, total;
    FUNCTION_MARKER(0x8007377C, "LEVEL2P.BIN");

    total = (uint32)plane->vx * ((sint32)pos[0] >> 15);

    total += (uint32)plane->vz * ((sint32)pos[2] >> 15);
    component = (sint32)pos[1] >> 15;
    if ((sint32)(uint32)plane->vy >= 0)
        component -= height << 1;
    component *= plane->vy;
    return total + component + ((uint32)plane->pad << 16) - (radius << 16);
}

void multiplayer_resolve_contact(const SVECTOR *plane, uint32 pos[3], const uint32 prev_pos[3], uint32 height, uint32 radius)
{
    uint32 distance, n, move_x, x, z;
    FUNCTION_MARKER(0x800737FC, "LEVEL2P.BIN");
    distance = multiplayer_contact_distance(plane, pos, height, radius);
    distance = (sint32)distance >> 8;
    n = (uint16)plane->vx;
    n <<= 16;
    move_x = ((sint32)n >> 23) * distance;
    n = (uint16)plane->vz;
    n <<= 16;
    x = pos[0];
    x -= prev_pos[0];
    x -= move_x;
    z = pos[2];
    z -= prev_pos[2];
    z -= ((sint32)n >> 23) * distance;
    pos[0] = x + prev_pos[0];
    pos[2] = z + prev_pos[2];
}

static uint32 multiplayer_select_contact(uint32 begin, uint32 count, const uint32 prev_pos[3], const uint32 pos[3], uint32 radius, uint32 height, SVECTOR **planes, uint16 *distances)
{
    FUNCTION_MARKER(0x800738CC, "LEVEL2P.BIN");
    return col_select_contact(1, begin, count, prev_pos, pos, radius, height, planes, distances);
}

static uint32 multiplayer_contact_region(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *n, uint16 *auxiliary_output, SVECTOR **plane_output, uint16 *distance_output, uint32 capacity, uint32 filter, uint32 mode)
{
    FUNCTION_MARKER(0x80073370, "LEVEL2P.BIN");
    return collect_region_contacts(1, point, radius, height, n, auxiliary_output, plane_output, distance_output, capacity, filter, mode, 0);
}

static COLLISION_GROUP *multiplayer_contact_grp_at(uint32 x, uint32 z, uint32 idx)
{
    COLLISION_GROUP *grp;
    FUNCTION_MARKER(0x800735E8, "LEVEL2P.BIN");
    grp = col_world.contact.grps[idx];

    if ((sint32)x < (sint32)(uint32)grp->min_x || (sint32)(uint32)grp->max_x < (sint32)x)
        return NULL;

    if ((sint32)z < (sint32)(uint32)grp->min_z || (sint32)(uint32)grp->max_z < (sint32)z)
        return NULL;
    return grp;
}

COLLISION_GROUP *multiplayer_contact_grp_near(uint32 x, uint32 z, uint32 radius, uint32 idx)
{
    COLLISION_GROUP *grp;
    uint32 near_x, near_z, dz, dx, sum, sq;
    FUNCTION_MARKER(0x80073654, "LEVEL2P.BIN");
    grp = multiplayer_contact_grp_at(x, z, idx);
    if (grp)
        return grp;
    grp = col_world.contact.grps[idx];

    near_x = grp->min_x;
    if ((sint32)(uint32)grp->min_x < (sint32)x)
    {
        near_x = grp->max_x;
        if ((sint32)x < (sint32)(uint32)grp->max_x)
        {
            if ((sint32)((uint32)grp->max_x - x) >= (sint32)(x - (uint32)grp->min_x))
                near_x = grp->min_x;
        }
    }
    near_z = grp->min_z;
    if ((sint32)(uint32)grp->min_z < (sint32)z)
    {
        near_z = grp->max_z;
        if ((sint32)z < (sint32)(uint32)grp->max_z)
        {
            if ((sint32)((uint32)grp->max_z - z) >= (sint32)(z - (uint32)grp->min_z))
                near_z = grp->min_z;
        }
    }
    dz = z - near_z;
    dx = x - near_x;
    sum = dz * dz + dx * dx;
    sq = radius * radius;
    return (sint32)sum < (sint32)sq ? grp : NULL;
}

static uint32 multiplayer_contact_candidates(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *n, uint16 *auxiliary_output, SVECTOR **plane_output, uint16 *distance_output, uint32 capacity, uint32 filter, uint32 mode)
{
    FUNCTION_MARKER(0x800739DC, "LEVEL2P.BIN");
    return collect_contact_candidates(1, point, radius, height, n, auxiliary_output, plane_output, distance_output, capacity, filter, mode);
}

static uint32 multiplayer_test_contact_plane(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *plane)
{
    FUNCTION_MARKER(0x80072F00, "LEVEL2P.BIN");
    return cylinder_crosses_plane(1, point, radius, height, plane);
}

static uint32 multiplayer_contact_leaf(const SVECTOR *point, uint32 radius, uint32 height, const COLLISION_FACE *triangles, const sint16 *indices, uint32 idx_count, const SVECTOR *n, uint32 mode, uint16 *auxiliary_output, SVECTOR **plane_output, uint16 *distance_output, uint32 capacity, uint32 prev_count, uint32 filter)
{
    FUNCTION_MARKER(0x8007303C, "LEVEL2P.BIN");
    return collect_leaf_contacts(1, point, radius, height, triangles, indices, idx_count, n, mode, auxiliary_output, plane_output, distance_output, capacity, prev_count, filter, 0);
}

uint32 multiplayer_check_movement(uint32 owner, const SVECTOR *n, const uint32 prev_pos[3], uint32 *contact_output)
{
    FUNCTION_MARKER(0x80073B10, "LEVEL2P.BIN");
    return check_actor_movement(1, owner, n, prev_pos, contact_output);
}
