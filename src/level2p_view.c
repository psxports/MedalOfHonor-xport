#include "level2p_view.h"
#include "lan.h"

#include <string.h>

#include "actors.h"
#include "callbacks.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "geometry.h"
#include "level2p_actors.h"
#include "level2p_body.h"
#include "level2p_camera.h"
#include "level2p_collision.h"
#include "level2p_combat.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_hud.h"
#include "level2p_match.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "level2p_pickups.h"
#include "level2p_scene.h"
#include "level2p_world.h"
#include "models.h"
#include "render.h"
#include "surfaces.h"
#include "transforms.h"
#include "triangles.h"

static void multiplayer_update_player_camera_sequence(uint32 owner)
{
    ACTOR_SLOT *src;
    uint32 handle;
    uint32 flags;
    uint32 grounded, pos_x, rot_x, frame_x, frame_rot_x, yaw;
    uint32 pos_y, rot_y, frame_y, frame_rot_y;
    uint32 pos_z, rot_z, frame_z, frame_rot_z;
    uint32 effect;
    uint32 port;
    uint32 clock;
    uint32 deadline;
    uint32 other;
    uint32 saved_flags;
    uint32 other_flags;

    FUNCTION_MARKER(0x80074648, "LEVEL2P.BIN");
    handle = registered_actor_slot(owner)->view_handle;
    src = registered_actor_slot(resolve_actor_handle(handle));
    if ((uint32)src->playback.present == 0 || !src->playback.clips || (src->camera.mode & 0x800) == 0)
        goto inactive_src;

    grounded = src->motion.grounded;
    registered_actor_slot(owner)->motion.grounded = grounded;
    pos_x = src->motion.pos.wrap.x;
    pos_y = src->motion.pos.wrap.y;
    pos_z = src->motion.pos.wrap.z;
    registered_actor_slot(owner)->motion.pos.wrap.x = pos_x;
    registered_actor_slot(owner)->motion.pos.wrap.y = pos_y;
    registered_actor_slot(owner)->motion.pos.wrap.z = pos_z;
    rot_x = src->motion.rot.wrap.x;
    rot_y = src->motion.rot.wrap.y;
    rot_z = src->motion.rot.wrap.z;
    registered_actor_slot(owner)->motion.rot.wrap.x = rot_x;
    registered_actor_slot(owner)->motion.rot.wrap.y = rot_y;
    registered_actor_slot(owner)->motion.rot.wrap.z = rot_z;
    frame_x = src->motion.frame_pos.wrap.x;
    frame_y = src->motion.frame_pos.wrap.y;
    frame_z = src->motion.frame_pos.wrap.z;
    registered_actor_slot(owner)->motion.frame_pos.wrap.x = frame_x;
    registered_actor_slot(owner)->motion.frame_pos.wrap.y = frame_y;
    registered_actor_slot(owner)->motion.frame_pos.wrap.z = frame_z;
    frame_rot_x = src->motion.frame_rot.wrap.x;
    frame_rot_y = src->motion.frame_rot.wrap.y;
    frame_rot_z = src->motion.frame_rot.wrap.z;
    registered_actor_slot(owner)->motion.frame_rot.wrap.x = frame_rot_x;
    registered_actor_slot(owner)->motion.frame_rot.wrap.y = frame_rot_y;
    registered_actor_slot(owner)->motion.frame_rot.wrap.z = frame_rot_z;
    if ((sint16)registered_actor_slot(owner)->streams[0].threshold == -1)
    {
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = flags | 0x8000;
    }
    flags = registered_actor_slot(owner)->player.flags;
    if ((flags & 0x10000) != 0)
    {
        port = (sint8)registered_actor_slot(owner)->player.port;
        if (multiplayer_find_actor_by_id(0x32, port) != 0)
            goto finish;
    }
    else
    {
        if (src->properties[2] != 0xFFFFFFFF)
            goto finish;
        port = registered_actor_slot(owner)->player.port;
        effect = multiplayer_create_fade(8u << (port & 31) | 1, 0x32, 0xF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0);
        if (effect != 0)
        {
            flags = registered_actor_slot(owner)->player.flags;
            port = registered_actor_slot(owner)->player.port;
            registered_actor_slot(owner)->player.flags = flags | 0x10000;
            registered_actor_slot(effect)->identifier = (uint8)port;
            goto finish;
        }
    }
    level_disp.scene_flags |= 2;
    port = registered_actor_slot(owner)->player.port;
    multiplayer_set_vibration(port, 0, 0, 0, 0);
    flags = registered_actor_slot(owner)->frame_flags;
    registered_actor_slot(owner)->frame_flags = flags | 0x4000;
    goto finish;

inactive_src:
    if ((registered_actor_slot(owner)->flags & 0x100000) == 0)
        goto finish;
    clock = level_timing.ticks;
    deadline = registered_actor_slot(owner)->player.camera_deadline;
    if (clock < deadline)
    {
        flags = registered_actor_slot(owner)->player.body.flags;
        if ((flags & 2) == 0)
            goto finish;
        port = registered_actor_slot(owner)->player.port;
        if ((level_input.ports[port].buttons & 0xF0FF) == 0)
            goto finish;
    }
    other = actors.players[0];
    if (owner == other)
        other = actors.players[1];
    saved_flags = level_disp.scene_flags;
    actors.light = 0;
    other_flags = registered_actor_slot(other)->player.flags;
    level_disp.scene_flags = saved_flags | 2;
    registered_actor_slot(other)->player.flags = other_flags & 0xF7FFFFFF;
    port = registered_actor_slot(owner)->player.port;
    level_disp.scene_flags = saved_flags | (2 | (0x200u << port));
    port = registered_actor_slot(owner)->player.port;
    multiplayer_create_fade(8u << (port & 31) | 1, 0, 5, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, &level_disp.draw[0].clip);
    port = registered_actor_slot(owner)->player.port;
    multiplayer_create_fade(8u << (port & 31) | 1, 5, 0x19, 0, 0xFF, 0xFF, 0xFF, 0, 0, 0, &level_disp.draw[0].clip);
    port = registered_actor_slot(owner)->player.port;
    multiplayer_set_vibration(port, 0, 0, 0, 0);
finish:
    multiplayer_check_anim_conditions(owner);
    if ((sint32)registered_actor_slot(owner)->motion.dir < 0)
    {
        registered_actor_slot(owner)->motion.dir = 1;
        registered_actor_slot(owner)->motion.prev_dir = 1;
        yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
        registered_actor_slot(owner)->motion.rot.wrap.y = yaw + 0x08000000;
    }
    multiplayer_update_anim_streams(owner);
    multiplayer_update_body_reaction(owner);
    if (multiplayer_match.limits.time_limit != 0xFFFFFFFF)
    {
        if ((level_timing.ticks & 0x1F) == 0)
            multiplayer_update_scoreboard(owner);
    }
}

uint32 multiplayer_begin_death_camera(uint32 owner)
{
    ACTOR_SLOT *src;
    uint32 view_handle;
    uint32 pos_x, pos_y, pos_z;
    uint32 flags;
    uint32 clock;
    uint32 other;
    uint32 port;
    uint32 choice;

    FUNCTION_MARKER(0x80074A2C, "LEVEL2P.BIN");
    if ((registered_actor_slot(owner)->frame_flags & 0x4000) == 0)
        return 0;
    view_handle = registered_actor_slot(owner)->view_handle;
    src = registered_actor_slot(resolve_actor_handle(view_handle));
    src->camera.mode = 0x1000;
    src->camera.blend_shift = 0;
    pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    src->motion.pos.wrap.x = pos_x;
    pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
    src->motion.pos.wrap.y = pos_y;
    pos_z = registered_actor_slot(owner)->motion.pos.wrap.z;
    src->motion.pos.wrap.z = pos_z;
    registered_actor_slot(owner)->update = multiplayer_update_player_camera_sequence;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->touch = NULL;
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = (flags | 0x1000) & 0xBFDFBE9F;
    flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->flags = flags | 0x20;
    flags = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->motion.vel.wrap.x = 0;
    registered_actor_slot(owner)->motion.vel.wrap.y = 0;
    registered_actor_slot(owner)->motion.speed = 0;
    registered_actor_slot(owner)->motion.angular_vel.wrap.x = 0;
    registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
    registered_actor_slot(owner)->motion.angular_vel.wrap.z = 0;
    registered_actor_slot(owner)->roles = flags & 0xFFFFFFEF;
    registered_actor_slot(owner)->player.height_limit = 0;
    flags = registered_actor_slot(owner)->flags;
    clock = level_timing.ticks;
    registered_actor_slot(owner)->flags = flags | 0x20;
    registered_actor_slot(owner)->player.camera_deadline = clock + 300;
    multiplayer_select_hit_reaction(owner);
    multiplayer_drop_ammo(owner);
    multiplayer_configure_hit_shapes(owner, 0xFFFFFFFF, 7, 0, 0);
    multiplayer_update_scoreboard(owner);
    other = actors.players[0];
    if (owner == other)
        other = actors.players[1];
    if (registered_actor_slot(other)->player.scoreboard_visible != 0)
        multiplayer_update_scoreboard(other);
    multiplayer_pause_effects(other);
    choice = ((sint32)(random_next() << 1) >> 15) + 3;
    port = registered_actor_slot(owner)->player.port;
    multiplayer_play_voice((port & 1) + 4, choice, owner, 0x20000, 0, 0x8000, 0x1999, 0, 0, 0, 0);
    return 1;
}

static uint32 aim_metric(uint32 x, uint32 y, uint32 z)
{
    uint32 swap;
    if ((sint32)x < 0)
        x = 0 - x;
    if ((sint32)y < 0)
        y = 0 - y;
    if ((sint32)z < 0)
        z = 0 - z;
    if ((sint32)x < (sint32)y)
    {
        swap = x;
        x = y;
        y = swap;
    }
    if ((sint32)x < (sint32)z)
    {
        swap = x;
        x = z;
        z = swap;
    }
    return x + ((sint32)(y + z) >> 2);
}

static uint32 aim_flat_metric(uint32 x, uint32 z)
{
    x = (sint32)x >> 2;
    z = (sint32)z >> 2;
    if ((sint32)x < 0)
        x = 0 - x;
    if ((sint32)z < 0)
        z = 0 - z;
    return x + z - ((x < z ? x : z) >> 1);
}

static uint32 aim_turn(uint32 difference, uint32 distance)
{
    difference &= 0xFFF;
    if (difference > 0x800)
        difference -= 0x1000;
    if ((sint32)distance <= 0x0257FFFF)
        difference = (sint32)difference >> 2;
    else if ((sint32)distance <= 0x063FFFFF)
        difference = (sint32)difference >> 1;
    else if ((sint32)distance <= 0x0C7FFFFF)
        difference -= (uint32)((sint32)difference >> 2);
    if ((sint32)motion_mag(difference) < 8)
        difference = (sint32)difference >> 2;
    return difference;
}

static void aim_push_controls(uint32 saved_transform[8])
{
    uint32 idx, control_lo, control_hi;
    for (idx = 0; idx < 8; idx += 2)
    {
        control_lo = xport_gte_read_control(idx);
        control_hi = xport_gte_read_control(idx + 1);
        saved_transform[idx] = control_lo;
        saved_transform[idx + 1] = control_hi;
    }
}

static void aim_pop_controls(const uint32 saved_transform[8])
{
    uint32 idx, control_hi;
    control_hi = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, control_hi);
    for (idx = 2; idx < 8; idx += 2)
    {
        control_hi = saved_transform[idx + 1];
        xport_gte_write_control(idx, saved_transform[idx]);
        xport_gte_write_control(idx + 1, control_hi);
    }
}

void multiplayer_update_player_aim(uint32 owner)
{
    const SVECTOR *anchor_offset_a = NULL, *anchor_offset_b = NULL;
    uint32 saved_transform[8];
    MATRIX inverse;
    SVECTOR point, dir, shape_start, shape_point, shape_n, first_bone_point, second_bone_point;
    VECTOR t, desired_dir, bone_dir;
    uint32 origin[3], endpoint[3], near_point[3], middle_point[3], weapon_origin[3];
    SVECTOR query_n;
    ACTOR_IMPACT query_hit;
    uint32 flags, proj, ray_mag, plane_count, actor_distance, sight_x, sight_y, target_yaw, target_pitch, mode, pitch_error, yaw_error, kick_angle, ray_x_sq, muzzle_x_sq, target_x_sq, rot_x, rot_y, rot_x_bits, rot_y_bits, camera_ty, ray_y_sq, target_y, muzzle_y_sq, target_y_sq, pitch_vel, yaw_vel, camera_tz, target_z, muzzle_z_sq, target_z_sq, base, gain, related, view_handle;
    uint32 x, y, z, dx, dy, dz, raw_dx, raw_dy, distance, nearest, sq, hit_candidate, error_mag, axis;
    uint32 candidate, next, shape_idx, shape_flags, shape_best, fraction;
    uint32 first_bone, second_bone;
    uint32 related_x, related_z, near_distance, bone_distance, full_distance;
    uint32 scr, angle, turn, root, divisor;
    sint32 difference, clamped;
    FUNCTION_MARKER(0x8007ABB4, "LEVEL2P.BIN");
    proj = registered_actor_slot(owner)->player.proj;
    if (proj > 400)
    {
        flags = registered_actor_slot(owner)->player.flags;
        if (!(flags & 0x200000))
        {
            registered_actor_slot(owner)->motion.angular_vel.wrap.x = 0;
            registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
            return;
        }
    }
    flags = registered_actor_slot(owner)->player.flags;
    if (flags & 0x800000)
    {
        mode = registered_actor_slot(owner)->player.sight.mode;
        if (mode < 2)
        {
            gain = registered_actor_slot(owner)->player.sight.pitch_input;
            base = registered_actor_slot(owner)->player.sight.pitch;
            pitch_error = registered_actor_slot(owner)->player.sight.pitch_error;
            rot_x_bits = registered_actor_slot(owner)->motion.rot.wrap.x;
            registered_actor_slot(owner)->motion.angular_vel.wrap.x = base - (gain << 2) + pitch_error - rot_x_bits;
            gain = registered_actor_slot(owner)->player.sight.yaw_input;
            base = registered_actor_slot(owner)->player.sight.yaw;
            base += gain << 3;
        }
        else
        {
            base = registered_actor_slot(owner)->player.sight.pitch;
            pitch_error = registered_actor_slot(owner)->player.sight.pitch_error;
            rot_x_bits = registered_actor_slot(owner)->motion.rot.wrap.x;
            registered_actor_slot(owner)->motion.angular_vel.wrap.x = base + pitch_error - rot_x_bits;
            base = registered_actor_slot(owner)->player.sight.yaw;
        }
        yaw_error = registered_actor_slot(owner)->player.sight.yaw_error;
        rot_y_bits = registered_actor_slot(owner)->motion.rot.wrap.y;
        registered_actor_slot(owner)->motion.angular_vel.wrap.y = base + yaw_error - rot_y_bits;
        return;
    }
    view_handle = registered_actor_slot(owner)->view_handle;
    related = resolve_actor_handle(view_handle);
    MATRIX *camera_matrix = &registered_actor_slot(related)->camera.view.matrix;
    memset(&inverse, 0, sizeof(inverse));
    TransposeMatrix(camera_matrix, &inverse);
    inverse.t[0] = 0;
    inverse.t[1] = 0;
    inverse.t[2] = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        inverse.m[axis][1] = (sint16)(inverse.m[axis][1] * 64 / 25);
    }
    x = (sint16)registered_actor_slot(owner)->player.sight.x;
    kick_angle = (sint16)(registered_actor_slot(owner)->player.kick >> 16);
    y = (sint16)registered_actor_slot(owner)->player.sight.y;
    camera_tz = camera_matrix->t[2];
    x = ((x - 256) << 6) - camera_matrix->t[0];
    y = (y - (kick_angle + 60)) << 6;
    z = registered_actor_slot(owner)->player.proj;
    camera_ty = camera_matrix->t[1];
    point.vx = (sint16)((sint32)x >> 2);
    y -= camera_ty;
    z = (z << 6) - camera_tz;
    point.vy = (sint16)((sint32)y >> 2);
    point.vz = (sint16)((sint32)z >> 2);
    aim_push_controls(saved_transform);
    SetRotMatrix(&inverse);
    SetTransMatrix(&inverse);
    xport_gte_write_data(0, (uint16)point.vx | (uint32)(uint16)point.vy << 16);
    xport_gte_write_data(1, (uint16)point.vz);
    xport_gte_execute(0x486012);
    t.vx = xport_gte_read_data(25);
    t.vy = xport_gte_read_data(26);
    t.vz = xport_gte_read_data(27);
    aim_pop_controls(saved_transform);
    origin[0] = registered_actor_slot(related)->motion.pos.wrap.x;
    origin[1] = registered_actor_slot(related)->motion.pos.wrap.y;
    origin[2] = registered_actor_slot(related)->motion.pos.wrap.z;
    ray_mag = motion_mag(t.vx);
    if ((sint32)ray_mag <= 0x4000)
    {
        ray_mag = motion_mag(t.vy);
        if ((sint32)ray_mag <= 0x4000)
            ray_mag = motion_mag(t.vz);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        x = axis == 0 ? t.vx : axis == 1 ? t.vy : t.vz;
        if ((sint32)ray_mag > 0x4000)
        {
            x = ((uint32)((sint32)x >> 2) << 16) - (uint32)((sint32)origin[axis] >> 2);
            endpoint[axis] = origin[axis] + (x << 1);
        }
        else
        {
            x = (x << 16) - origin[axis];
            endpoint[axis] = origin[axis] + ((sint32)x >> 1);
        }
        x = endpoint[axis] - origin[axis];
        near_point[axis] = origin[axis] + ((sint32)x >> 3);
        middle_point[axis] = origin[axis] + ((sint32)x >> 1);
    }
    if ((sint32)multiplayer_trace_world(near_point, origin, &query_n, &point, &fraction, &query_hit, 0) < 0)
    {
        if ((sint32)multiplayer_trace_world(middle_point, near_point, &query_n, &point, &fraction, &query_hit, 0) < 0)
        {
            if ((sint32)multiplayer_trace_world(endpoint, middle_point, &query_n, &point, &fraction, &query_hit, 0) < 0)
            {
                point.vx = (sint16)(endpoint[0] >> 16);
                point.vy = (sint16)(endpoint[1] >> 16);
                point.vz = (sint16)(endpoint[2] >> 16);
            }
        }
    }
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = flags & 0x7FEFFFFF;
    dx = point.vx - (sint16)(origin[0] >> 16);
    dy = point.vy - (sint16)(origin[1] >> 16);
    dz = point.vz - (sint16)(origin[2] >> 16);
    raw_dx = dx;
    raw_dy = dy;
    dir.vx = (sint16)dx;
    dir.vy = (sint16)dy;
    dir.vz = (sint16)dz;
    dir.pad = 0;
    distance = aim_metric(dx, dy, dz);
    xport_gte_write_data(9, (uint16)dir.vx);
    xport_gte_write_data(10, (uint16)dir.vy);
    xport_gte_write_data(11, (uint16)dir.vz);
    xport_gte_execute(0xA00428);
    ray_x_sq = xport_gte_read_data(25);
    ray_y_sq = xport_gte_read_data(26);
    sq = ray_x_sq + ray_y_sq + xport_gte_read_data(27);
    game_bind_normalization();
    VectorNormalSS(&dir, &dir);
    nearest = distance;
    candidate = actor_id(actors.head);
    /* TODO: original actor list assumes no cycles */
    while (candidate)
    {
        next = actor_id(registered_actor_slot(candidate)->next);
        if (candidate != owner)
        {
            flags = registered_actor_slot(candidate)->flags;
            if (!(flags & 0x20000000))
            {
                flags = registered_actor_slot(candidate)->roles;
                if (!(flags & 0x206) && multiplayer_query_sphere_seg(origin, candidate, &dir, 0))
                {
                    hit_candidate = 1;
                    flags = registered_actor_slot(candidate)->flags;
                    if (flags & 0x10400)
                    {
                        plane_count = registered_actor_slot(candidate)->plane_count;
                        if (plane_count)
                        {
                            shape_start.vx = (sint16)(origin[0] >> 16);
                            shape_start.vy = (sint16)(origin[1] >> 16);
                            shape_start.vz = (sint16)(origin[2] >> 16);
                            hit_candidate = multiplayer_intersect_planes(&shape_start, &point, candidate, &shape_best, &shape_point, &shape_n, &shape_flags);
                        }
                        else
                            hit_candidate = multiplayer_query_shape_seg(origin, &dir, sq, candidate, &shape_idx);
                    }
                    if (hit_candidate)
                    {
                        x = registered_actor_slot(candidate)->motion.pos.wrap.x;
                        dx = (sint32)(origin[0] - x) >> 16;
                        y = registered_actor_slot(candidate)->motion.pos.wrap.y;
                        dy = (sint32)(origin[1] - y) >> 16;
                        z = registered_actor_slot(candidate)->motion.pos.wrap.z;
                        actor_distance = aim_metric(dx, dy, ((uint32)((sint32)(origin[2] - z) >> 16)));
                        if ((sint32)actor_distance < (sint32)nearest)
                        {
                            nearest = actor_distance;
                            if ((sint32)actor_distance >= 1200)
                            {
                                flags = registered_actor_slot(candidate)->flags;
                                if (flags & 1)
                                {
                                    flags = registered_actor_slot(owner)->player.flags;
                                    registered_actor_slot(owner)->player.flags = flags | 0x100000;
                                    if ((sint32)actor_distance >= 2750)
                                        registered_actor_slot(owner)->player.flags = flags | 0x80100000;
                                }
                            }
                        }
                    }
                }
            }
        }
        candidate = next;
    }
    if (nearest != distance)
    {
        dx = point.vx - (sint16)(origin[0] >> 16);
        dy = point.vy - (sint16)(origin[1] >> 16);
        dz = point.vz - (sint16)(origin[2] >> 16);
        divisor = aim_metric(dx, dy, dz) + 1;
        /* signed16 differences bound the positive divisor to 1..98303 */
        point.vx = (sint16)((uint32)(sint32)(sint16)(origin[0] >> 16) + ((uint32)((sint32)(dx * nearest) / (sint32)divisor)));
        point.vy = (sint16)((uint32)(sint32)(sint16)(origin[1] >> 16) + ((uint32)((sint32)(dy * nearest) / (sint32)divisor)));
        point.vz = (sint16)((uint32)(sint32)(sint16)(origin[2] >> 16) + ((uint32)((sint32)(dz * nearest) / (sint32)divisor)));
    }
    registered_actor_slot(owner)->player.sight.target.wrap.x = (uint32)point.vx << 16;
    registered_actor_slot(owner)->player.sight.target.wrap.y = (uint32)point.vy << 16;
    registered_actor_slot(owner)->player.sight.target.wrap.z = (uint32)point.vz << 16;
    if (!registered_actor_slot(owner)->playback.present)
        return;
    first_bone = registered_actor_slot(owner)->playback.material->anchor_bones[0];
    second_bone = registered_actor_slot(owner)->playback.material->anchor_bones[1];
    anchor_offset_a = &registered_actor_slot(owner)->playback.material->anchor_offsets[0];
    anchor_offset_b = &registered_actor_slot(owner)->playback.material->anchor_offsets[1];
    first_bone_point = dir;
    /* retain prior packed values if an attachment helper leaves its output unchanged */
    second_bone_point.vx = (sint16)raw_dx;
    second_bone_point.vy = (sint16)(raw_dx >> 16);
    second_bone_point.vz = (sint16)raw_dy;
    multiplayer_weapon_anchor(owner, weapon_origin, first_bone, second_bone, 0, anchor_offset_a, anchor_offset_b, &first_bone_point, &second_bone_point);
    related_x = registered_actor_slot(related)->motion.pos.wrap.x;
    x = registered_actor_slot(owner)->player.sight.target.wrap.x;
    related_z = registered_actor_slot(related)->motion.pos.wrap.z;
    dx = related_x - x;
    z = registered_actor_slot(owner)->player.sight.target.wrap.z;
    near_distance = aim_flat_metric(dx, related_z - z);

    bone_distance = aim_flat_metric(related_x - weapon_origin[0], related_z - weapon_origin[2]);
    y = registered_actor_slot(related)->motion.pos.wrap.y;
    target_y = registered_actor_slot(owner)->player.sight.target.wrap.y;
    dy = y - target_y;
    z = registered_actor_slot(related)->motion.pos.wrap.z;
    target_z = registered_actor_slot(owner)->player.sight.target.wrap.z;
    full_distance = aim_metric(dx, dy, z - target_z);
    /* retain original guest reads whose private difference results are later dead */
    (void)registered_actor_slot(related)->motion.pos.wrap.x;
    (void)registered_actor_slot(related)->motion.pos.wrap.y;
    (void)registered_actor_slot(related)->motion.pos.wrap.z;
    if ((sint32)near_distance < (sint32)(bone_distance + 0x140000))
    {
        registered_actor_slot(owner)->player.sight.origin.wrap.x = origin[0];
        registered_actor_slot(owner)->player.sight.origin.wrap.y = origin[1];
        registered_actor_slot(owner)->player.sight.origin.wrap.z = origin[2];
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = flags | 0x20000;
        SetRotMatrix(camera_matrix);
        SetTransMatrix(camera_matrix);
        xport_gte_write_data(0, (uint16)second_bone_point.vx | (uint32)(uint16)second_bone_point.vy << 16);
        xport_gte_write_data(1, (uint16)second_bone_point.vz);
        xport_gte_execute(0x180001);
        scr = xport_gte_read_data(14);
        sight_x = (sint16)registered_actor_slot(owner)->player.sight.x;
        difference = (sint32)sight_x - (sint16)scr;
        error_mag = motion_mag(difference);
        x = (uint32)difference << 16;
        if ((sint32)error_mag < 9)
            x = (sint32)x >> 1;
        registered_actor_slot(owner)->motion.angular_vel.wrap.y = x;
        sight_y = (sint16)registered_actor_slot(owner)->player.sight.y;
        difference = (sint16)(scr >> 16) - (sint32)sight_y;
        error_mag = motion_mag(difference);
        if ((sint32)error_mag >= 9)
            x = (difference + (uint32)(difference >> 2)) << 16;
        else
        {
            error_mag = motion_mag(difference);
            x = (uint32)difference << 16;
            if ((sint32)error_mag < 5)
                x = (sint32)x >> 1;
        }
        registered_actor_slot(owner)->motion.angular_vel.wrap.x = x;
    }
    else
    {
        flags = registered_actor_slot(owner)->player.flags;
        if (flags & 0x200000)
        {
            registered_actor_slot(owner)->player.sight.origin.wrap.x = origin[0];
            registered_actor_slot(owner)->player.sight.origin.wrap.y = origin[1];
            registered_actor_slot(owner)->player.sight.origin.wrap.z = origin[2];
        }
        else
        {
            registered_actor_slot(owner)->player.sight.origin.wrap.x = weapon_origin[0];
            registered_actor_slot(owner)->player.sight.origin.wrap.y = weapon_origin[1];
            registered_actor_slot(owner)->player.sight.origin.wrap.z = weapon_origin[2];
        }
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = flags & 0xFFFDFFFF;
        bone_dir.vx = second_bone_point.vx - first_bone_point.vx;
        bone_dir.vy = second_bone_point.vy - first_bone_point.vy;
        bone_dir.vz = second_bone_point.vz - first_bone_point.vz;
        desired_dir.vx = point.vx - first_bone_point.vx;
        desired_dir.vy = point.vy - first_bone_point.vy;
        desired_dir.vz = point.vz - first_bone_point.vz;
        desired_dir.pad = 0;
        bone_dir.pad = 0;
        game_bind_normalization();
        VectorNormal(&desired_dir, &desired_dir);
        VectorNormal(&bone_dir, &bone_dir);
        angle = ratan2(bone_dir.vz, bone_dir.vx);
        target_yaw = ratan2(desired_dir.vz, desired_dir.vx);
        turn = aim_turn(angle - target_yaw, full_distance);
        registered_actor_slot(owner)->motion.angular_vel.wrap.y = turn << 16;
        xport_gte_write_data(9, bone_dir.vx);
        xport_gte_write_data(10, bone_dir.vy);
        xport_gte_write_data(11, bone_dir.vz);
        xport_gte_execute(0xA00428);
        muzzle_x_sq = xport_gte_read_data(25);
        muzzle_y_sq = xport_gte_read_data(26);
        muzzle_z_sq = xport_gte_read_data(27);
        root = SquareRoot0WithNegativeTable(muzzle_x_sq + muzzle_z_sq, negative_root_coefficients);
        angle = ratan2(bone_dir.vy, root);
        xport_gte_write_data(9, desired_dir.vx);
        xport_gte_write_data(10, desired_dir.vy);
        xport_gte_write_data(11, desired_dir.vz);
        xport_gte_execute(0xA00428);
        target_x_sq = xport_gte_read_data(25);
        target_y_sq = xport_gte_read_data(26);
        target_z_sq = xport_gte_read_data(27);
        root = SquareRoot0WithNegativeTable(target_x_sq + target_z_sq, negative_root_coefficients);
        target_pitch = ratan2(desired_dir.vy, root);
        turn = aim_turn(angle - target_pitch, full_distance);
        rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
        clamped = rot_x + (turn << 16);
        if (clamped > 0x02AA0000)
            clamped = 0x02AA0000;
        if (clamped <= -0x02AA0000)
            clamped = -0x02AA0000;
        x = clamped;
        x = rot_x + (x << 3) - x;
        x = ((sint32)x >> 3) - rot_x;
        registered_actor_slot(owner)->motion.angular_vel.wrap.x = x;
    }
    mode = registered_actor_slot(owner)->player.sight.mode;
    rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
    pitch_vel = registered_actor_slot(owner)->motion.angular_vel.wrap.x;
    if (mode < 2)
    {
        gain = registered_actor_slot(owner)->player.sight.pitch_input;
        base = registered_actor_slot(owner)->player.sight.pitch;
        registered_actor_slot(owner)->player.sight.pitch_error = rot_x + pitch_vel - (base - (gain << 2));
        rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
        yaw_vel = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
        gain = registered_actor_slot(owner)->player.sight.yaw_input;
        base = registered_actor_slot(owner)->player.sight.yaw;
        registered_actor_slot(owner)->player.sight.yaw_error = rot_y + yaw_vel - (base + (gain << 3));
    }
    else
    {
        base = registered_actor_slot(owner)->player.sight.pitch;
        registered_actor_slot(owner)->player.sight.pitch_error = rot_x + pitch_vel - base;
        rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
        yaw_vel = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
        base = registered_actor_slot(owner)->player.sight.yaw;
        registered_actor_slot(owner)->player.sight.yaw_error = rot_y + yaw_vel - base;
    }
}

void multiplayer_track_body_camera(ACTOR_CAMERA *tracking, ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x800470FC, "LEVEL2P.BIN");
    track_joint_camera(tracking, &actor->body_playback, actor->player.camera_bone, actor->player.camera_offsets);
}

static void multiplayer_inverse_vector(uint32 owner, const SVECTOR *input, SVECTOR *output)
{
    FUNCTION_MARKER(0x8004B820, "LEVEL2P.BIN");
    inverse_actor_vector(owner, input, output);
}

static void multiplayer_inverse_points(uint32 owner, const SVECTOR *world_a, SVECTOR *local_a, const SVECTOR *world_b, SVECTOR *local_b, const SVECTOR *world_c, SVECTOR *local_c)
{
    FUNCTION_MARKER(0x8004B8F8, "LEVEL2P.BIN");
    inverse_actor_points(owner, world_a, local_a, world_b, local_b, world_c, local_c);
}

void multiplayer_track_col_center(uint32 owner)
{
    uint32 slot_handle, attached_actor = 0, actor_flags, center_x, center_y, center_z, tick, stamp, bone, x, old_x, y, old_y, old_z, delta_x, delta_y, delta_z;
    FUNCTION_MARKER(0x8004E178, "LEVEL2P.BIN");
    slot_handle = registered_actor_slot(owner)->slot_handle;
    if (slot_handle)
        attached_actor = resolve_actor_handle(slot_handle);
    if (attached_actor)
        return;
    actor_flags = registered_actor_slot(owner)->flags;
    if (actor_flags & 0x20000)
        return;
    tick = actors.update_stamp;
    stamp = registered_actor_slot(owner)->bounds_stamp;
    if (tick - stamp >= 30)
    {
        multiplayer_refresh_col_bounds(owner);
        return;
    }
    bone = registered_actor_slot(owner)->bounds_bone;
    if (bone != 0xFFFFFFFF)
    {
        ACTOR_SLOT *actor = registered_actor_slot(owner);
        SVECTOR center;
        if (actor->playback.present)
        {
            multiplayer_model_slot(owner, &registered_actor_slot(owner)->playback, bone, &center, NULL, NULL);
            actor->centers.world.x = center.vx;
            actor->centers.world.y = center.vy;
            actor->centers.world.z = center.vz;
        }
        return;
    }
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    old_x = registered_actor_slot(owner)->motion.frame_pos.wrap.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    old_y = registered_actor_slot(owner)->motion.frame_pos.wrap.y;
    delta_x = (sint32)(x - old_x) >> 16;
    delta_y = (sint32)(y - old_y) >> 16;
    center_x = (uint16)registered_actor_slot(owner)->centers.world.x;
    old_z = registered_actor_slot(owner)->motion.frame_pos.wrap.z;
    registered_actor_slot(owner)->centers.world.x = (sint16)(center_x + delta_x);
    center_y = (uint16)registered_actor_slot(owner)->centers.world.y;
    x = registered_actor_slot(owner)->motion.pos.wrap.z;
    delta_z = x - old_z;
    registered_actor_slot(owner)->centers.world.y = (sint16)(center_y + delta_y);
    center_z = (uint16)registered_actor_slot(owner)->centers.world.z;
    registered_actor_slot(owner)->centers.world.z = (sint16)(center_z + ((sint32)delta_z >> 16));
}

void multiplayer_apply_camera_pitch(uint32 owner, ACTOR_CAMERA *tracking)
{
    uint32 abs_focus_x, abs_focus_z, measure, s, c, numerator, offset;
    sint32 angle;
    FUNCTION_MARKER(0x80078060, "LEVEL2P.BIN");

    abs_focus_x = (sint16)(tracking->focus_target.wrap.x >> 16);
    abs_focus_z = (sint16)(tracking->focus_target.wrap.z >> 16);
    angle = (sint16)(registered_actor_slot(owner)->player.sight.pitch >> 16);
    if ((sint32)abs_focus_x < 0)
        abs_focus_x = 0 - abs_focus_x;
    if ((sint32)abs_focus_z < 0)
        abs_focus_z = 0 - abs_focus_z;
    measure = abs_focus_x + abs_focus_z - (((sint32)abs_focus_x < (sint32)abs_focus_z ? abs_focus_x : abs_focus_z) >> 1);
    s = rsin(angle);
    c = rcos(angle);
    numerator = 0 - measure * s;
    if (!c)
    {
        runtime_error("MIPS BREAK division by zero", 0x800780E8);
        return;
    }
    if (c == 0xFFFFFFFF && numerator == 0x80000000)
    {
        runtime_error("MIPS BREAK signed division overflow", 0x80078100);
        return;
    }
    offset = tracking->focus_height;
    terrain.near_depth = 250;
    tracking->focus_target.wrap.y = ((sint32)numerator / (sint32)c + offset) << 16;
    terrain.subdiv_depth = 1;
}

uint32 multiplayer_weapon_aim_mode(uint32 owner)
{
    static const uint32 active[13] = {0, 1, 5, 6, 0, 2, 1, 6, 0, 0, 6, 1, 0};
    static const uint32 idle[13] = {7, 8, 9, 9, 7, 7, 8, 9, 7, 7, 9, 8, 7};
    uint32 flags, kind;
    FUNCTION_MARKER(0x80077FA4, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->player.flags;
    kind = registered_actor_slot(owner)->inventory.selection.active.kind;
    if (kind >= 13)
        return 7;
    return flags & 0x20 ? active[kind] : idle[kind];
}

void multiplayer_create_player_cameras(void)
{
    ACTOR_SLOT *prev;
    SCENE_DESCRIPTOR *desc;
    uint32 player1_camera, player2_camera, player;
    FUNCTION_MARKER(0x800866F4, "LEVEL2P.BIN");
    player1_camera = multiplayer_create_camera(&actors.frusta[0]);
    actors.cameras[0] = player1_camera;
    player2_camera = multiplayer_create_camera(&actors.frusta[1]);
    player1_camera = actors.cameras[0];
    prev = actors.head;
    actors.cameras[1] = player2_camera;
    registered_actor_slot(player1_camera)->next = registered_actor_slot(player2_camera);
    registered_actor_slot(player2_camera)->next = prev;
    actors.head = registered_actor_slot(player1_camera);
    for (uint32 i = 2; i < online_capacity(); ++i)
    {
        actors.cameras[i] = multiplayer_create_camera(&actors.frusta[i]);
        registered_actor_slot(actors.cameras[i - 1])->next = registered_actor_slot(actors.cameras[i]);
        registered_actor_slot(actors.cameras[i])->next = prev;
    }
    desc = multiplayer_find_player_desc(0);
    player = multiplayer_spawn_actor(1, desc);
    player_ordering[0] = (MODEL_ORDERING){0};
    actors.players[0] = player;
    multiplayer_setup_player(player);
    desc = multiplayer_find_player_desc(1);
    player = multiplayer_spawn_actor(1, desc);
    player_ordering[1] = (MODEL_ORDERING){0};
    actors.players[1] = player;
    multiplayer_setup_player(player);
    multiplayer_bind_camera_target(actors.cameras[0], actors.players[0], 0);
    multiplayer_bind_camera_target(actors.cameras[1], actors.players[1], 0);
    for (uint32 i = 2; i < online_capacity(); ++i)
    {
        static SCENE_DESCRIPTOR extra[2];
        desc = &extra[i - 2];
        *desc = *multiplayer_find_player_desc(i & 1);
        desc->flags &= ~1u;
        desc->kind = 0;
        actors.players[i] = multiplayer_spawn_actor(1, desc);
        player_ordering[i] = (MODEL_ORDERING){0};
        multiplayer_setup_player(actors.players[i]);
        multiplayer_bind_camera_target(actors.cameras[i], actors.players[i], 0);
    }
}

static void multiplayer_vector_angles(const sint16 *vector, uint32 *pitch_output, uint32 *heading_output)
{
    FUNCTION_MARKER(0x80043594, "LEVEL2P.BIN");
    calculate_vector_angles(vector, pitch_output, heading_output);
}
