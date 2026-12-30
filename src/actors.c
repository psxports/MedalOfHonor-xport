#include "actors.h"
#include "lan.h"

#include <string.h>

#include "animation.h"
#include "diagnostics.h"
#include "effects.h"
#include "level2p_actors.h"
#include "level2p_contacts.h"
#include "level2p_terrain.h"
#include "level2p_world.h"
#include "level_actors.h"
#include "level_contacts.h"
#include "level_terrain.h"
#include "level_world.h"
#include "models.h"
#include "render.h"

const ACTOR_WEAPON actor_weapons[5] = {
    {0x20B78C80, 0x1401, 2,  10,      {{4, 0}, {32, 0}, {10, 10}},                             0, 1         },
    {0x6EB4A258, 0x1406, 13, 1,       {{0, 0}, {1, 1}, {30, 30}},                              4, 1         },
    {0x722419EA, 0x1407, 2,  10,      {{12, 0}, {11, 0}, {10, 10}},                            2, 1         },
    {0xF63FC614, 0x1773, 10, 2,       {{0, 0}, {1, 1}, {90, 90}},                              9, 1         },
    {60,         1,      0,  0x40000, {{0xFFFFFFFF, 0xFFE20000}, {0x50000, 0x20000}, {0, 26}}, 1, 0xFFFFFFFF},
};
ACTOR_REGISTRY actors;

ACTOR_EFFECTS actor_effects[256];

LEVEL_ACTOR_POOLS level_actor_pools;

void quad_axis(uint32 scalar, const sint16 axis[3], uint16 output[3])
{
    uint32 scaled_x, axis_y, scaled_y, axis_z, scaled_z;
    xport_gte_write_data(8, scalar);
    axis_y = (uint16)axis[1];
    axis_z = (uint16)axis[2];
    xport_gte_write_data(9, ((uint16)axis[0]));
    xport_gte_write_data(10, axis_y);
    xport_gte_write_data(11, axis_z);
    xport_gte_execute(0x198003D);
    scaled_x = xport_gte_read_data(9);
    scaled_y = xport_gte_read_data(10);
    scaled_z = xport_gte_read_data(11);
    output[0] = (uint16)scaled_x;
    output[1] = (uint16)scaled_y;
    output[2] = (uint16)scaled_z;
}

void quad_axis_sum(uint16 output[3], const uint16 delta[3])
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        output[axis] = (uint16)(output[axis] + delta[axis]);
    }
}

uint32 actor_faces_displacement(uint32 owner, const sint16 start_point[3], const sint16 end_point[3])
{
    /* original occurrences
     * LEVEL.BIN:0x8004C108
     * LEVEL2P.BIN:0x8004CB60
     */
    uint32 forward_x, forward_y, forward_z, axis_idx;
    uint16 delta[3];
    forward_x = (uint16)registered_actor_slot(owner)->matrix.m[0][2];
    forward_y = (uint16)registered_actor_slot(owner)->matrix.m[1][2];
    forward_z = (uint16)registered_actor_slot(owner)->matrix.m[2][2];
    for (axis_idx = 0; axis_idx < 3; ++axis_idx)
    {
        delta[axis_idx] = (uint16)(end_point[axis_idx] - start_point[axis_idx]);
    }
    xport_gte_write_control(0, forward_x | forward_y << 16);
    /* approved legacy repair: unproduced R21 is zero; later GTE observers remain unverified */
    xport_gte_write_control(1, forward_z);
    xport_gte_write_data(9, delta[0]);
    xport_gte_write_data(10, delta[1]);
    xport_gte_write_data(11, delta[2]);
    xport_gte_execute(0x41E012);
    return (sint32)xport_gte_read_data(25) > 0;
}

uint32 actor_relative_bearing(uint32 owner, const SVECTOR *point, uint32 *angle_output)
{
    SVECTOR orientation = {0}, dir = {0};
    sint32 ox, oz, cross_y;
    uint32 bearing, heading, difference, turn, turn_mag;
    uint32 angle;
    orientation.vx = (uint16)registered_actor_slot(owner)->matrix.m[0][2];
    orientation.vz = (uint16)registered_actor_slot(owner)->matrix.m[2][2];
    ox = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    dir.vx = ((uint16)point->vx) - ox;
    oz = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    dir.vz = ((uint16)point->vz) - oz;
    bearing = ratan2(dir.vx, dir.vz);
    heading = registered_actor_slot(owner)->motion.rot.wrap.y;
    while ((sint32)heading < -0x08000000)
    {
        heading += 0x10000000;
    }
    while ((sint32)heading > 0x08000000)
    {
        heading -= 0x10000000;
    }
    difference = ((sint32)heading >> 16) - bearing;
    turn = 0x1000 - difference;
    if ((sint32)difference < (sint32)turn)
        turn = difference;
    angle = turn << 16;
    *angle_output = angle;
    turn_mag = (sint32)turn < 0 ? 0 - turn : turn;
    xport_gte_write_control(0, orientation.vx);
    xport_gte_write_control(2, orientation.vy);
    xport_gte_write_control(4, orientation.vz);
    xport_gte_write_data(9, dir.vx);
    xport_gte_write_data(10, dir.vy);
    xport_gte_write_data(11, dir.vz);
    xport_gte_execute(0x178000C);
    xport_gte_read_data(9);
    cross_y = (sint16)xport_gte_read_data(10);
    xport_gte_read_data(11);
    if (turn_mag - 0x641 < 0x2BB)
        return 3;
    if (turn_mag - 0x259 >= 0x383)
        return 0;
    return cross_y < 0 ? 1 : 2;
}

uint32 calculate_scene_bearing(uint32 owner, SCENE_BEARING *state, uint32 idx)
{
    sint16 difference[3];
    sint32 dir_x, dir_z, abs_x, abs_z, shift_x = 0, shift_z = 0;
    const SCENE_POINT *waypoint;
    uint32 offset_mode, point_kind, packed_pos[2];
    uint32 point_x, point_y, point_z, use_offset;
    waypoint = scene_point(idx);
    dir_x = waypoint->dir.vx;
    dir_z = waypoint->dir.vz;
    offset_mode = waypoint->properties[4];
    point_kind = waypoint->properties[3];
    memcpy(packed_pos, &waypoint->pos, sizeof(packed_pos));
    point_x = packed_pos[0] & 0xFFFF;
    point_y = packed_pos[0] >> 16;
    point_z = packed_pos[1] & 0xFFFF;
    difference[0] = point_x - (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    difference[1] = point_y - (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
    difference[2] = point_z - (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    state->use_offset = 1;
    state->offset_x = 0;
    state->offset_z = 0;
    abs_x = dir_x < 0 ? -dir_x : dir_x;
    abs_z = dir_z < 0 ? -dir_z : dir_z;
    if (offset_mode == 4)
    {
        state->use_offset = 0;
    }
    else if (abs_z < abs_x)
    {
        if (dir_x && (offset_mode == 1 || offset_mode == 2))
        {
            if (dir_x < 0 && offset_mode == 1 || dir_x > 0 && offset_mode == 2)
            {
                state->offset_z = ((uint16)100);
                shift_z = -40;
            }
            else
            {
                state->offset_z = (sint16)((uint16)-100);
                shift_z = 40;
            }
        }
        else
        {
            state->use_offset = 0;
        }
    }
    else
    {
        if (dir_z && (offset_mode == 1 || offset_mode == 2))
        {
            if (dir_z < 0 && offset_mode == 2 || dir_z > 0 && offset_mode == 1)
            {
                state->offset_x = ((uint16)100);
                shift_x = -40;
            }
            else
            {
                state->offset_x = (sint16)((uint16)-100);
                shift_x = 40;
            }
        }
        else
        {
            state->use_offset = 0;
        }
    }
    if (level_approximate_distance(difference[0], difference[1], difference[2]) < 250)
    {
        state->use_offset = 0;
    }
    if (point_kind == 8)
    {
        memcpy(&state->pos, packed_pos, sizeof(packed_pos));
    }
    else
    {
        state->pos.vx = (sint16)(uint16)(point_x + shift_x - ((dir_x * 5) >> 10));
        state->pos.vy = (sint16)(uint16)point_y;
        state->pos.vz = (sint16)(uint16)(point_z + shift_z - ((dir_z * 5) >> 10));
        state->offset_x = (sint16)(uint16)((uint32)((uint16)state->offset_x) + point_x + shift_x - ((dir_x * 25) >> 12));
        state->offset_z = (sint16)(uint16)((uint32)((uint16)state->offset_z) + point_z + shift_z - ((dir_z * 25) >> 12));
    }
    use_offset = state->use_offset;
    state->idx = (sint16)(uint16)idx;
    return use_offset;
}

void calculate_vector_angles(const sint16 *vector, uint32 *pitch_output, uint32 *heading_output)
{
    sint32 heading, pitch, horizontal_len;
    uint16 z_word;
    uint32 sq_x, horizontal_sq;
    heading = ratan2(vector[0], vector[2]);
    *heading_output = (uint32)heading << 16;
    z_word = vector[2];
    xport_gte_write_data(9, ((uint16)vector[0]));
    xport_gte_write_data(10, heading);
    xport_gte_write_data(11, z_word);
    xport_gte_execute(0xA00428);
    sq_x = xport_gte_read_data(25);
    xport_gte_read_data(26);
    horizontal_sq = sq_x + xport_gte_read_data(27);
    /* retain the original sqrt call's lzcs side effect */
    xport_gte_write_data(30, horizontal_sq);
    horizontal_len = SquareRoot0((sint32)horizontal_sq);
    pitch = ratan2(vector[1], horizontal_len);
    *pitch_output = 0 - ((uint32)pitch << 16);
}

sint32 approximate_distance(sint16 x, sint16 y, sint16 z)
{
    uint32 swap_mag;
    uint32 largest = level_abs(x);
    uint32 remaining0 = level_abs(y);
    uint32 remaining1 = level_abs(z);
    if (largest < remaining0)
    {
        swap_mag = largest;
        largest = remaining0;
        remaining0 = swap_mag;
    }
    if (largest < remaining1)
    {
        swap_mag = largest;
        largest = remaining1;
        remaining1 = swap_mag;
    }
    return largest + ((remaining0 + remaining1) >> 2);
}

static void motion_restore_pos(uint32 object, const uint32 prev[3])
{
    uint32 x = prev[0], y = prev[1], z = prev[2];
    registered_actor_slot(object)->motion.pos.wrap.x = x;
    registered_actor_slot(object)->motion.pos.wrap.y = y;
    registered_actor_slot(object)->motion.pos.wrap.z = z;
}

uint32 physics_owner(uint32 object, uint32 peer_overlay)
{
    uint32 contact_mode, old_ground, contact_events = 0;
    uint32 fraction;
    SVECTOR contact_n, ray_point;
    uint32 point_produced = 0;
    uint32 origin[3];
    MATRIX native_matrix;
    uint32 player_rot[3], matrix_words[8];
    uint32 movement_words[2];
    uint32 has_playback, rot_x, rot_y, pose_x, speed_limit, fall_limit, stride_x, world_dx, pos_x, pos_y, pos_z, nx, ground_xy, final_x, angular_vel_x, rot_z, pose_z, stride_y, rot_xz_yx, rot_zx_zy, trans_y, world_dy, ground_z_pad, final_y, angular_vel_y, stride_z, rot_zz, trans_z, world_dz, nz, final_z, angular_vel_z, pose_y, accelerated_speed, speed, dx, dz, fall_speed, stride_scale, dy, scene, scene_flags, roles, movement_status, trace_status, hit_x, hit_y, hit_z, rebound_speed, effect_flags, grounded, actor_flags, ox, oy, oz, col_mask, frame_flags, hit_result = 0, angle_mask;
    sint32 frame, clip, pose_rot_z;
    sint32 vertical, floor_height, cur_height, difference;
    uint32 grounded_before_height;
    uint32 player_col = 0, actor_col = 0, line_col = 0;
    uint32 *prev = registered_actor_slot(object)->motion.prev_pos.axis;
    if (peer_overlay)
        multiplayer_snapshot_transform(object);
    else
        level_snapshot_transform(object);
    origin[0] = registered_actor_slot(object)->motion.pos.wrap.x;
    origin[1] = registered_actor_slot(object)->motion.pos.wrap.y;
    origin[2] = registered_actor_slot(object)->motion.pos.wrap.z;
    rot_x = registered_actor_slot(object)->motion.rot.wrap.x;
    angular_vel_x = registered_actor_slot(object)->motion.angular_vel.wrap.x;
    angular_vel_y = registered_actor_slot(object)->motion.angular_vel.wrap.y;
    angular_vel_z = registered_actor_slot(object)->motion.angular_vel.wrap.z;
    old_ground = registered_actor_slot(object)->motion.grounded;
    rot_x += angular_vel_x;
    rot_z = registered_actor_slot(object)->motion.rot.wrap.z;
    registered_actor_slot(object)->motion.rot.wrap.x = rot_x;
    rot_y = registered_actor_slot(object)->motion.rot.wrap.y;
    registered_actor_slot(object)->motion.rot.wrap.z = rot_z + angular_vel_z;
    has_playback = registered_actor_slot(object)->playback.present;
    registered_actor_slot(object)->motion.rot.wrap.y = rot_y + angular_vel_y;
    if (has_playback && (frame = (sint16)registered_actor_slot(object)->playback.frame) >= 0 && (clip = (sint16)registered_actor_slot(object)->playback.clip) >= 0)
    {
        const MODEL_INSTANCE *model = &registered_actor_slot(object)->playback;
        const sint16 *rot = model->clips ? model_frame(model_clip(model, clip), frame)->angles.axis : vertex_frame(model->material, clip, frame)->angles.axis;
        {
            ACTOR_SLOT *actor = registered_actor_slot(object);
            uint32 *angles = actor->kind == 1 ? actor->motion.camera_rot.axis : actor->motion.rot.axis;
            angle_mask = actor->kind == 1 ? 0x0FFFFFFF : 0x0FFF0000;

            angles[0] += (uint32)rot[0] << 16;
            pose_y = angles[1];
            pose_y += (uint32)rot[1] << 16;
            pose_x = angles[0];
            angles[1] = pose_y;
            pose_rot_z = rot[2];
            angles[0] = pose_x & angle_mask;
            angles[2] += (uint32)pose_rot_z << 16;
            pose_z = angles[2];
            angles[1] &= angle_mask;
            angles[2] = pose_z & angle_mask;
        }
    }
    accelerated_speed = registered_actor_slot(object)->motion.acceleration;
    if (accelerated_speed)
    {
        accelerated_speed += registered_actor_slot(object)->motion.speed;
        speed_limit = registered_actor_slot(object)->motion.speed_limit;
        if ((sint32)accelerated_speed > (sint32)speed_limit)
            accelerated_speed = speed_limit;
        registered_actor_slot(object)->motion.speed = accelerated_speed;
    }
    speed = registered_actor_slot(object)->motion.speed;
    if (peer_overlay)
    {
        uint32 impulse, admitted = 0, player;
        impulse = actors.motion_impulse;
        registered_actor_slot(object)->motion.vel.wrap.z = speed;
        if (impulse)
        {
            player = actors.players[0];
            effect_flags = registered_actor_slot(player)->player.effect_flags;
            if (effect_flags & 0x4000 && (object == player || registered_actor_slot(object)->roles & 0x1000))
                admitted = 1;
            player = actors.players[1];
            effect_flags = registered_actor_slot(player)->player.effect_flags;
            if (effect_flags & 0x4000 && (object == player || registered_actor_slot(object)->roles & 0x2000))
                admitted = 1;
            if (admitted)
            {
                impulse = actors.motion_impulse;
                switch (impulse)
                {
                    case 2:
                        dx = registered_actor_slot(object)->motion.delta.wrap.x;
                        registered_actor_slot(object)->motion.delta.wrap.x = dx + 0xA0000;
                        break;
                    case 3:
                        dx = registered_actor_slot(object)->motion.delta.wrap.x;
                        registered_actor_slot(object)->motion.delta.wrap.x = dx - 0xA0000;
                        break;
                    case 4:
                        dz = registered_actor_slot(object)->motion.delta.wrap.z;
                        registered_actor_slot(object)->motion.delta.wrap.z = dz + 0xA0000;
                        break;
                    case 5:
                        dz = registered_actor_slot(object)->motion.delta.wrap.z;
                        registered_actor_slot(object)->motion.delta.wrap.z = dz - 0xA0000;
                        break;
                    default:
                        break;
                }
            }
        }
        grounded = registered_actor_slot(object)->motion.grounded;
    }
    else
    {
        grounded = registered_actor_slot(object)->motion.grounded;
        registered_actor_slot(object)->motion.vel.wrap.z = speed;
    }
    if (!grounded)
    {
        actor_flags = registered_actor_slot(object)->flags;
        if (actor_flags & 0x20)
        {
            if (actor_flags & 1 && (peer_overlay ? registered_actor_slot(object)->player.effect_flags : registered_actor_slot(object)->player.flags) & (peer_overlay ? 0x100 : 0x10000000))
            {
                fall_speed = registered_actor_slot(object)->motion.vel.wrap.y + 0x2000;
                fall_limit = 0x4B000;
            }
            else
            {
                fall_speed = registered_actor_slot(object)->motion.vel.wrap.y + 0x20000;
                fall_limit = 0x4B0000;
            }
            registered_actor_slot(object)->motion.vel.wrap.y = fall_speed;
            if ((sint32)fall_speed > (sint32)fall_limit)
                registered_actor_slot(object)->motion.vel.wrap.y = fall_limit;
        }
    }
    stride_scale = registered_actor_slot(object)->motion.stride_scale;
    if (stride_scale == 0x10000)
    {
        stride_x = registered_actor_slot(object)->motion.vel.wrap.x >> 12;
        stride_z = registered_actor_slot(object)->motion.vel.wrap.z >> 12;
        stride_y = registered_actor_slot(object)->motion.vel.wrap.y >> 12;
    }
    else
    {
        stride_x = ((uint32)(sint16)(registered_actor_slot(object)->motion.vel.wrap.x >> 16) * stride_scale) >> 12;
        stride_y = ((uint32)(sint16)(registered_actor_slot(object)->motion.vel.wrap.y >> 16) * stride_scale) >> 12;
        stride_z = ((uint32)(sint16)(registered_actor_slot(object)->motion.vel.wrap.z >> 16) * stride_scale) >> 12;
    }
    movement_words[0] = stride_x & 0xFFFF | stride_y << 16;
    /* gte data1 consumes only VZ16 here; the later ground output defines all8 bytes */
    movement_words[1] = stride_z & 0xFFFF;
    memset(&native_matrix, 0, sizeof(native_matrix));
    if (registered_actor_slot(object)->flags & 1)
    {
        player_rot[0] = 0;
        player_rot[1] = registered_actor_slot(object)->player.sight.yaw;
        player_rot[2] = registered_actor_slot(object)->motion.rot.wrap.z;
        build_scaled_transform(registered_actor_slot(object)->motion.pos.axis, player_rot, registered_actor_slot(object)->scale.axis, &native_matrix);
    }
    else if (peer_overlay)
        multiplayer_actor_rot(object, &native_matrix);
    else
        level_actor_rot(object, &native_matrix);
    memcpy(matrix_words, &native_matrix, sizeof(matrix_words));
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
    xport_gte_write_data(0, movement_words[0]);
    xport_gte_write_data(1, movement_words[1]);
    xport_gte_execute(0x486012);
    world_dx = xport_gte_read_data(25);
    world_dy = xport_gte_read_data(26);
    world_dz = xport_gte_read_data(27);
    dx = registered_actor_slot(object)->motion.delta.wrap.x;
    ox = registered_actor_slot(object)->motion.pos.wrap.x;
    registered_actor_slot(object)->motion.pos.wrap.x = ox + (world_dx << 12) + dx;
    dy = registered_actor_slot(object)->motion.delta.wrap.y;
    oy = registered_actor_slot(object)->motion.pos.wrap.y;
    registered_actor_slot(object)->motion.pos.wrap.y = oy + (world_dy << 12) + dy;
    dz = registered_actor_slot(object)->motion.delta.wrap.z;
    oz = registered_actor_slot(object)->motion.pos.wrap.z;
    registered_actor_slot(object)->motion.pos.wrap.z = oz + (world_dz << 12) + dz;
    vertical = (sint32)world_dy >> 4;
    scene = actors.scene;
    col_mask = registered_actor_slot(object)->col_mask;
    scene_flags = registered_actor_slot(scene)->flags;
    if (!(col_mask & scene_flags))
        goto finish;
    pos_x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    contact_n.vx = (sint16)(pos_x - (uint32)((sint16)(prev[0] >> 16)));
    pos_y = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    contact_n.vy = (sint16)(pos_y - (uint32)((sint16)(prev[1] >> 16)));
    pos_z = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
    /* legacy repair: define the private halfword later copied into the actor normal */
    contact_n.vz = (sint16)(pos_z - (uint32)((sint16)(prev[2] >> 16)));
    contact_n.pad = 0;
    actor_flags = registered_actor_slot(object)->flags;
    contact_mode = 0;
    if (actor_flags & 8)
    {
        if (actor_flags & 1)
            player_col = 1;
        else
        {
            roles = registered_actor_slot(object)->roles;
            if (!(roles & 1))
            {
                if (!(roles & 0x44))
                    actor_col = 1;
                else
                    line_col = 1;
            }
        }
    }
    if (player_col || actor_col)
    {
        if (peer_overlay)
            movement_status = multiplayer_check_movement(object, &contact_n, prev, &contact_mode);
        else
            movement_status = level_check_movement(object, &contact_n, prev, &contact_mode);
        hit_result = (sint32)movement_status > 0;
    }
    else if (line_col)
    {
        if (peer_overlay)
            trace_status = multiplayer_trace_world(registered_actor_slot(object)->motion.pos.axis, origin, &contact_n, &ray_point, &fraction, &registered_actor_slot(object)->impact, 0);
        else
            trace_status = level_trace_world(registered_actor_slot(object)->motion.pos.axis, origin, &contact_n, &ray_point, &fraction, &registered_actor_slot(object)->impact, 0);
        hit_result = (sint32)trace_status >= 0;
        point_produced = hit_result;
    }
    if (player_col && contact_mode == 1)
    {
        motion_restore_pos(object, prev);
        registered_actor_slot(object)->motion.grounded = old_ground;
    }
    else if (contact_mode == 2)
    {
        frame_flags = registered_actor_slot(object)->frame_flags;
        contact_events |= 2;
        registered_actor_slot(object)->frame_flags = frame_flags | 0x8000;
    }
    if (hit_result)
    {
        if (contact_n.vy > 0x800 && vertical < 0 && registered_actor_slot(object)->motion.vel.y > 0)
        {
            uint32 prev_y = prev[1];
            registered_actor_slot(object)->motion.vel.wrap.y = 0;
            registered_actor_slot(object)->motion.pos.wrap.y = prev_y;
        }
        if (!player_col)
            contact_events |= 2;
        registered_actor_slot(object)->motion.vel.wrap.x = 0;
        registered_actor_slot(object)->motion.vel.wrap.z = 0;
        registered_actor_slot(object)->contact_n = contact_n;
        frame_flags = registered_actor_slot(object)->frame_flags;
        if (player_col)
            contact_events |= 2;
        else
            actor_flags = registered_actor_slot(object)->flags;
        registered_actor_slot(object)->frame_flags = frame_flags | 0x8000;
        if (!player_col)
        {
            if (!(actor_flags & 0x80))
            {
                if (registered_actor_slot(object)->roles & 0x44)
                {
                    /* legacy repair: preserve position when this query did not produce a hit point */
                    if (point_produced)
                    {
                        hit_x = ray_point.vx;
                        registered_actor_slot(object)->motion.pos.wrap.x = hit_x << 16;
                        hit_y = ray_point.vy;
                        registered_actor_slot(object)->motion.pos.wrap.y = hit_y << 16;
                        hit_z = ray_point.vz;
                        registered_actor_slot(object)->motion.pos.wrap.z = hit_z << 16;
                    }
                }
                else if ((sint32)contact_mode < 0)
                {
                    motion_restore_pos(object, prev);
                    registered_actor_slot(object)->motion.grounded = old_ground;
                }
            }
            else
            {
                nx = contact_n.vx;
                registered_actor_slot(object)->motion.pos.wrap.x = origin[0] + (nx * 32 + 0x8000 & 0xFFFF0000);
                nz = contact_n.vz;
                registered_actor_slot(object)->motion.pos.wrap.z = origin[2] + (nz * 32 + 0x8000 & 0xFFFF0000);
            }
        }
    }
    if (registered_actor_slot(object)->support_flags & 1 || registered_actor_slot(object)->roles & 0x10 || !registered_actor_slot(object)->motion.grounded && !(registered_actor_slot(object)->flags & 8))
        goto finish;
    if (peer_overlay)
        floor_height = (sint16)multiplayer_actor_ground_height(object, movement_words);
    else
        floor_height = (sint16)level_actor_ground_height(object, movement_words);
    if (floor_height == -0x7FFF)
    {
        if (registered_actor_slot(object)->flags & 7 && !(registered_actor_slot(object)->roles & 0x10000))
        {
            motion_restore_pos(object, prev);
            if (!old_ground)
                registered_actor_slot(object)->motion.pos.wrap.y = registered_actor_slot(object)->motion.floor_y;
            contact_events |= 2;
            frame_flags = registered_actor_slot(object)->frame_flags;
            registered_actor_slot(object)->motion.grounded = 1;
            registered_actor_slot(object)->frame_flags = frame_flags | 0x80008000;
        }
        goto finish;
    }
    cur_height = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    grounded_before_height = registered_actor_slot(object)->motion.grounded;
    registered_actor_slot(object)->motion.floor_y = (uint32)floor_height << 16;
    difference = cur_height - floor_height;
    if (grounded_before_height)
    {
        if (difference + 0x20u < 0x121 || difference >= 0)
        {
            registered_actor_slot(object)->motion.pos.wrap.y = (uint32)floor_height << 16;
            goto finish;
        }
        if (!(registered_actor_slot(object)->roles & 0x200000) || difference > -0x3A)
        {
            frame_flags = registered_actor_slot(object)->frame_flags;
            registered_actor_slot(object)->motion.grounded = 0;
            registered_actor_slot(object)->frame_flags = frame_flags | 1;
        }
        else
        {
            contact_events |= 0x80;
            registered_actor_slot(object)->motion.vel.wrap.z = 0;
            registered_actor_slot(object)->motion.vel.wrap.y = 0;
            registered_actor_slot(object)->motion.vel.wrap.x = 0;
            registered_actor_slot(object)->motion.speed = 0;
            motion_restore_pos(object, prev);
            frame_flags = registered_actor_slot(object)->frame_flags;
            registered_actor_slot(object)->motion.grounded = old_ground;
            registered_actor_slot(object)->frame_flags = frame_flags | 0x80000000;
        }
        goto finish;
    }
    if (!(registered_actor_slot(object)->flags & 0x20))
        goto finish;
    if (difference < 0)
    {
        if ((vertical < 0x30 ? vertical + 16 : 64) < -difference)
            goto finish;
    }
    actor_flags = registered_actor_slot(object)->flags;
    if (actor_flags & 1)
    {
        if (vertical < 0)
            goto finish;
    }
    else if (actor_flags & 0x80)
    {
        if ((uint32)(vertical < 0 ? -vertical : vertical) >= 8)
        {
            if (!hit_result)
            {
                ground_xy = movement_words[0];
                ground_z_pad = movement_words[1];
                registered_actor_slot(object)->contact_n = (SVECTOR){(sint16)ground_xy, (sint16)(ground_xy >> 16), (sint16)ground_z_pad, (sint16)(ground_z_pad >> 16)};
            }
            rebound_speed = registered_actor_slot(object)->motion.vel.wrap.y;
            contact_events |= 1;
            registered_actor_slot(object)->motion.grounded = 0;
            if ((sint32)rebound_speed < 0)
                rebound_speed = 0 - rebound_speed;
            registered_actor_slot(object)->motion.pos.wrap.y = (uint32)floor_height << 16;
            registered_actor_slot(object)->motion.vel.wrap.y = 0 - rebound_speed;
            goto finish;
        }
    }
    contact_events |= 1;
    registered_actor_slot(object)->motion.grounded = 1;
    registered_actor_slot(object)->motion.pos.wrap.y = (uint32)floor_height << 16;
    frame_flags = registered_actor_slot(object)->frame_flags;
    registered_actor_slot(object)->motion.delta.wrap.y = 0;
    registered_actor_slot(object)->motion.vel.wrap.y = 0;
    registered_actor_slot(object)->frame_flags = frame_flags & 0xFFFFFFFE;
finish:
    registered_actor_slot(object)->motion.delta.wrap.y = 0;
    registered_actor_slot(object)->motion.delta.wrap.x = 0;
    registered_actor_slot(object)->motion.delta.wrap.z = 0;
    final_x = registered_actor_slot(object)->motion.pos.wrap.x;
    final_y = registered_actor_slot(object)->motion.pos.wrap.y;
    final_z = registered_actor_slot(object)->motion.pos.wrap.z;
    prev[0] = final_x;
    prev[1] = final_y;
    prev[2] = final_z;
    return contact_events;
}

uint32 *actor_property_word(ACTOR_SLOT *actor, uint32 property_idx)
{
    if (property_idx < 40)
        return &actor->properties[property_idx];
    switch (property_idx)
    {
        case 40:
            return &actor->property_bits;
        case 41:
            return &actor->initial_health;
        case 42:
            return &actor->health;
        case 43:
            return &actor->contact_damage;
        case 44:
            return &actor->voice_channel;
        default:
            runtime_error("Invalid actor property", property_idx);
            return NULL;
    }
}

uint32 actor_matches_reference(uint32 handle, uint32 object, uint32 peer_overlay)
{
    uint32 invalid, resolved = 0;
    if (peer_overlay)
        invalid = multiplayer_actor_handle_expired(handle);
    else
        invalid = level_actor_handle_expired(handle);
    if (!invalid)
    {
        resolved = resolve_actor_handle(handle);
    }
    return object == resolved;
}

ACTOR_SLOT *actor_slot(uint32 idx)
{
    if (idx >= 256)
        runtime_error("Invalid actor slot", idx);
    return &actors.slots[idx];
}

uint32 actor_slot_handle(const ACTOR_SLOT *slot)
{
    return slot->generation << 16 | (uint32)(slot - actors.slots);
}

uint32 actor_id(const ACTOR_SLOT *slot)
{
    /* script and animation references use one-based slot numbers */
    return slot && slot->occupied ? (uint32)(slot - actors.slots) + 1 : 0;
}

uint32 resolve_actor_handle(uint32 handle)
{
    return actor_handle_expired(handle) ? 0 : (handle & 0xFFFF) + 1;
}

uint32 live_actor(uint32 object)
{
    if (!object || object > actors.count)
        return 0;
    const ACTOR_SLOT *slot = &actors.slots[object - 1];
    return slot->occupied && !slot->pending_removal && !(slot->flags & 0x80000) ? object : 0;
}

/* scripts can supply literal slot numbers, but cached targets must survive slot reuse */
uint32 animation_actor(uint32 value)
{
    return live_actor(value >> 16 ? resolve_actor_handle(value) : value);
}

uint32 animation_actor_handle(uint32 value)
{
    uint32 object = animation_actor(value);
    return object ? actor_slot_handle(&actors.slots[object - 1]) : 0;
}

uint32 actor_handle_expired(uint32 handle)
{
    if (!handle || (handle & 0xFFFF) >= actors.count)
        return 1;
    const ACTOR_SLOT *slot = &actors.slots[handle & 0xFFFF];
    return !slot->occupied || slot->generation != handle >> 16;
}

uint32 actor_handle_resolves_to(uint32 handle, uint32 owner)
{
    if (actor_handle_expired(handle))
        return owner == 0;
    return owner == resolve_actor_handle(handle);
}

void initialize_actor_slot(uint32 idx)
{
    ACTOR_SLOT *slot = actor_slot(idx);
    memset(slot, 0, sizeof(*slot));
    slot->occupied = 1;
    actors.generation = (actors.generation + 1) & 0xFFFF;
    if (!actors.generation)
        actors.generation = 1;
    slot->generation = actors.generation;
    slot->bounds_stamp = 0xFFFFFFFF;
    slot->triggers.current = 0xFFFF;
    slot->triggers.prev = 0xFFFF;
    actor_effects[idx] = (ACTOR_EFFECTS){0};
}

uint32 registered_actor_idx(uint32 object)
{
    uint32 idx = object - 1;
    if (!actor_slot(idx)->occupied)
        runtime_error("Actor slot owner", idx);
    return idx;
}

ACTOR_SLOT *registered_actor_slot(uint32 object)
{
    return actor_slot(registered_actor_idx(object));
}

ACTOR_TRIGGERS *actor_triggers(uint32 object)
{
    return &registered_actor_slot(object)->triggers;
}

PROJECTILE_STATE *actor_projectile(uint32 object)
{
    return &actor_effects[registered_actor_idx(object)].projectile;
}

uint32 projectile_shooter(const PROJECTILE_STATE *shot)
{
    if (actor_handle_expired(shot->shooter))
        return 0;
    return resolve_actor_handle(shot->shooter);
}

BILLBOARD_BANK *actor_billboards(uint32 object)
{
    return &actor_effects[registered_actor_idx(object)].billboards;
}

ACTOR_FADE *actor_fade(uint32 object)
{
    return &actor_effects[registered_actor_idx(object)].fade;
}

POLY_FT4 *actor_ammo_icons(uint32 object)
{
    return actor_effects[registered_actor_idx(object)].ammo_icons;
}

MUZZLE_FLASH *actor_muzzle_flash(uint32 object)
{
    return &actor_effects[registered_actor_idx(object)].muzzle;
}

static void inverse_object_rot(uint32 owner)
{
    SVECTOR angles = {0};
    MATRIX matrix;
    PsxGteContext gte_ctx;
    uint32 angle;
    angle = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.x >> 16);
    angles.vx = (sint16)(0 - angle);
    angle = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.y >> 16);
    angles.vy = (sint16)(0 - angle);
    angle = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.z >> 16);
    angles.vz = (sint16)(0 - angle);
    memset(&matrix, 0, sizeof(matrix));
    psx_gte_save_context(&gte_ctx);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&gte_ctx);
    SetRotMatrix(&matrix);
}

void inverse_actor_vector(uint32 owner, const SVECTOR *input, SVECTOR *output)
{
    uint32 x, y, z;
    inverse_object_rot(owner);
    xport_gte_write_data(0, (uint16)input->vx | (uint32)(uint16)input->vy << 16);
    xport_gte_write_data(1, (uint16)input->vz);
    xport_gte_execute(0x486012);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    output->vx = (sint16)x;
    output->vy = (sint16)y;
    output->vz = (sint16)z;
}

static void inverse_actor_point_array(uint32 owner, const SVECTOR *const *inputs, SVECTOR *const *outputs, uint32 point_count)
{
    uint32 idx, pos, x, y, z;
    inverse_object_rot(owner);
    for (idx = 0; idx < point_count; ++idx)
    {
        pos = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        x = ((uint16)inputs[idx]->vx) - pos;
        pos = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
        y = ((uint16)inputs[idx]->vy) - pos;
        pos = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        z = ((uint16)inputs[idx]->vz) - pos;
        xport_gte_write_data(0, x & 0xFFFF | y << 16);
        xport_gte_write_data(1, (sint16)z);
        xport_gte_execute(0x486012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        outputs[idx]->vx = (sint16)x;
        outputs[idx]->vy = (sint16)y;
        outputs[idx]->vz = (sint16)z;
    }
}

void inverse_actor_points(uint32 owner, const SVECTOR *center, SVECTOR *local_center, const SVECTOR *top, SVECTOR *local_top, const SVECTOR *bottom, SVECTOR *local_bottom)
{
    const SVECTOR *inputs[3];
    SVECTOR *outputs[3];
    inputs[0] = center;
    inputs[1] = top;
    inputs[2] = bottom;
    outputs[0] = local_center;
    outputs[1] = local_top;
    outputs[2] = local_bottom;
    inverse_actor_point_array(owner, inputs, outputs, 3);
}

void inverse_actor_point_pair(uint32 owner, const SVECTOR *start, SVECTOR *local_start, const SVECTOR *end, SVECTOR *local_end)
{
    const SVECTOR *inputs[2];
    SVECTOR *outputs[2];
    inputs[0] = start;
    inputs[1] = end;
    outputs[0] = local_start;
    outputs[1] = local_end;
    inverse_actor_point_array(owner, inputs, outputs, 2);
}

void game_bind_normalization(void)
{
    static const sint16 coefficients[256] = {
        502,  503,  503,  503,  504,  504,  504,  505,  505,  505,  506,  506,  506,  507,  507,  507,  508,  508,  508,  509,  509,  509,  510,  510,  510,  511,  511,  511,  511,  512,  512,  0,    0,    0,    0,    0,    0,    0,    29520, 6,    0,    70,   6164, 8064, 4368, 8064, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    4096, 4064, 4033, 4003, 3973, 3944, 3916, 3888, 3861, 3835, 3809, 3783, 3758, 3734, 3710, 3686, 3663, 3640, 3618, 3596, 3575, 3554, 3533, 3513, 3493, 3473, 3454, 3435, 3416, 3397, 3379, 3361, 3344, 3327, 3310, 3293, 3276, 3260, 3244, 3228, 3213, 3197, 3182, 3167, 3153, 3138, 3124, 3110, 3096, 3082, 3069, 3055, 3042, 3029, 3016, 3003, 2991, 2978, 2966, 2954, 2942, 2930, 2919, 2907,
        2896, 2885, 2873, 2862, 2852, 2841, 2830, 2820, 2809, 2799, 2789, 2779, 2769, 2759, 2749, 2740, 2730, 2721, 2711, 2702, 2693, 2684, 2675, 2666, 2657, 2649, 2640, 2631, 2623, 2615, 2606, 2598, 2590, 2582, 2574, 2566, 2558, 2550, 2543,  2535, 2528, 2520, 2513, 2505, 2498, 2491, 2484, 2477, 2469, 2462, 2456, 2449, 2442, 2435, 2428, 2422, 2415, 2409, 2402, 2396, 2389, 2383, 2377, 2371, 2364, 2358, 2352, 2346, 2340, 2334, 2328, 2322, 2317, 2311, 2305, 2299, 2294, 2288, 2283, 2277, 2272, 2266, 2261, 2255, 2250, 2245, 2239, 2234, 2229, 2224, 2219, 2214, 2209, 2204, 2199, 2194, 2189, 2184, 2179, 2174, 2170, 2165, 2160, 2155, 2151, 2146, 2142, 2137, 2133, 2128, 2124, 2119, 2115, 2110, 2106, 2102, 2097, 2093, 2089, 2084, 2080, 2076, 2072, 2068, 2064, 2060, 2056, 2052,
    };
    xport_gte_bind_normalization_profile(coefficients, -64, 256, 0);
}

void build_actor_rot(uint32 object, MATRIX *matrix)
{
    SVECTOR angles = {0};
    VECTOR translation = {0};
    PsxGteContext gte_ctx;

    angles.vx = (sint16)(registered_actor_slot(object)->motion.rot.wrap.x >> 16);
    angles.vy = (sint16)(registered_actor_slot(object)->motion.rot.wrap.y >> 16);
    angles.vz = (sint16)(registered_actor_slot(object)->motion.rot.wrap.z >> 16);
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&gte_ctx);
    RotMatrixYXZ(&angles, matrix);
    psx_gte_restore_context(&gte_ctx);
    TransMatrix(matrix, &translation);
}

void build_scaled_transform(const uint32 pos[3], const uint32 rot[3], const uint32 scale[3], MATRIX *matrix)
{
    SVECTOR angles = {0};
    VECTOR vector = {0};
    PsxGteContext gte_ctx;
    angles.vx = (sint16)(rot[0] >> 16);
    angles.vy = (sint16)(rot[1] >> 16);
    angles.vz = (sint16)(rot[2] >> 16);
    /* retain the scalar SDK's lack of GTE effects */
    psx_gte_save_context(&gte_ctx);
    RotMatrixYXZ(&angles, matrix);
    psx_gte_restore_context(&gte_ctx);
    vector.vx = (sint16)(pos[0] >> 16);
    vector.vy = (sint16)(pos[1] >> 16);
    vector.vz = (sint16)(pos[2] >> 16);
    TransMatrix(matrix, &vector);
    vector.vx = (sint32)scale[0] >> 4;
    vector.vy = (sint32)scale[1] >> 4;
    vector.vz = (sint32)scale[2] >> 4;
    slot_scale(matrix, &vector);
}

void install_scene_matrix(MATRIX matrix)
{
    MATRIX *scene;
    VECTOR input, translated;
    uint32 tz;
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

void slot_scale(MATRIX *matrix, VECTOR *scale)
{
    VECTOR factors;
    uint32 packed_tail;
    if (!matrix || !scale)
    {
        runtime_error("Missing native attachment scale buffer", 0x800165D8);
        return;
    }
    factors.vx = scale->vx;
    factors.vy = scale->vy;
    factors.vz = scale->vz;
    packed_tail = matrix->m[2][2] * (uint32)factors.vz;
    packed_tail = (sint32)packed_tail >> 12;
    ScaleMatrix(matrix, &factors);
    /* preserve the original full-word output, including matrix padding */
    memcpy((uint8 *)matrix + 16, &packed_tail, sizeof(packed_tail));
}

void slot_normalize(SVECTOR *vector)
{
    game_bind_normalization();
    VectorNormalSS(vector, vector);
}

uint32 player_camera(uint32 owner, uint32 multiplayer)
{
    if (multiplayer || lan_coop())
    {
        uint32 view = resolve_actor_handle(registered_actor_slot(owner)->view_handle);
        if (view || multiplayer)
            return view;
        return actors.cameras[registered_actor_slot(owner)->player.port];
    }
    return actors.cameras[0];
}

void transform_slot_point(uint32 owner, const MODEL_INSTANCE *playback, uint32 bone, SVECTOR *output, const SVECTOR *offset, MATRIX *matrix, uint32 multiplayer)
{
    uint32 saved_transform[8];
    uint32 axis, animated, saved_control, quat_xy, tx, saved_control_hi, quat_zw, ty, restored_control, tz, adjusted_y;
    uint32 related, rot[5], translation[3];
    VECTOR t;
    sint32 flags;
    if (!playback || !playback->present)
        return;
    animated = playback->skeleton != NULL;
    if (!animated)
    {
        const sint16 *point = model_point(playback->material, bone);
        output->vx = point[0];
        output->vy = point[1];
        output->vz = point[2];
        if (registered_actor_slot(owner)->kind == 1)
        {
            related = player_camera(owner, multiplayer);
            adjusted_y = (uint16)output->vy + ((uint16)registered_actor_slot(related)->camera.eye_height);
            output->vy = (sint16)adjusted_y;
        }
    }
    for (axis = 0; axis < 8; axis += 2)
    {
        saved_control = xport_gte_read_control(axis);
        saved_control_hi = xport_gte_read_control(axis + 1);
        saved_transform[axis] = saved_control;
        saved_transform[axis + 1] = saved_control_hi;
    }
    if (animated)
    {
        if (bone >= MODEL_JOINT_LIMIT)
            runtime_error("Invalid attachment joint", bone);
        if (offset)
        {
            const MODEL_ROTATION *pose = playback->cur_pose ? playback->cur_pose : playback->prev_pose;
            quat_xy = rot_xy(pose, bone);
            quat_zw = rot_zw(pose, bone);
            bone_rot(quat_xy, quat_zw, rot);
            for (axis = 0; axis < 3; ++axis)
            {
                translation[axis] = playback->joint_pos[bone].axis[axis];
            }
            for (axis = 0; axis < 5; ++axis)
            {
                xport_gte_write_control(axis, rot[axis]);
            }
            for (axis = 0; axis < 3; ++axis)
            {
                xport_gte_write_control(5 + axis, translation[axis]);
            }
            xport_gte_write_data(0, (uint16)offset->vx | (uint32)(uint16)offset->vy << 16);
            xport_gte_write_data(1, (uint16)offset->vz | (uint32)(uint16)offset->pad << 16);
            xport_gte_execute(0x480012);
            tx = xport_gte_read_data(25);
            ty = xport_gte_read_data(26);
            tz = xport_gte_read_data(27);
            output->vx = (sint16)tx;
            output->vy = (sint16)ty;
            output->vz = (sint16)tz;
        }
        else
        {
            output->vx = playback->joint_pos[bone].x;
            output->vy = playback->joint_pos[bone].y;
            output->vz = playback->joint_pos[bone].z;
        }
    }
    if (!matrix)
        matrix = &registered_actor_slot(owner)->matrix;
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    if (animated)
    {
        xport_gte_write_data(0, (uint16)output->vx | (uint32)(uint16)output->vy << 16);
        xport_gte_write_data(1, (uint16)output->vz);
        xport_gte_execute(0x480012);
        tx = xport_gte_read_data(25);
        ty = xport_gte_read_data(26);
        tz = xport_gte_read_data(27);
        output->vx = (sint16)tx;
        output->vy = (sint16)ty;
        output->vz = (sint16)tz;
        if (registered_actor_slot(owner)->kind == 1)
        {
            related = player_camera(owner, multiplayer);
            adjusted_y = (uint16)output->vy + ((uint16)registered_actor_slot(related)->camera.eye_height);
            output->vy = (sint16)adjusted_y;
        }
    }
    else
    {
        RotTrans(output, &t, &flags);
    }
    restored_control = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, restored_control);
    for (axis = 2; axis < 8; axis += 2)
    {
        restored_control = saved_transform[axis + 1];
        xport_gte_write_control(axis, saved_transform[axis]);
        xport_gte_write_control(axis + 1, restored_control);
    }
    if (!animated)
    {
        output->vx = (sint16)t.vx;
        output->vy = (sint16)t.vy;
        output->vz = (sint16)t.vz;
    }
}

const sint16 *model_point(const SCENE_MATERIAL *material, uint32 idx)
{
    if (!material || idx >= material->vertex_count)
        runtime_error("Invalid model vertex", idx);
    return material->points[idx].axis;
}
