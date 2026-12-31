#include "level_view.h"
#include "lan.h"

#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "game_main.h"
#include "level_actors.h"
#include "level_body.h"
#include "level_camera.h"
#include "level_collision.h"
#include "level_combat.h"
#include "level_controls.h"
#include "level_hud.h"
#include "level_models.h"
#include "level_scene.h"
#include "level_world.h"
#include "level2p_world.h"
#include "models.h"
#include "render.h"
#include "surfaces.h"
#include "transforms.h"
#include "triangles.h"

static void level_after_camera_anim(void);

static void level_update_player_camera_sequence(uint32 owner)
{
    ACTOR_SLOT *src;
    uint32 flags;
    uint32 grounded, pos_x, rot_x, frame_x, frame_rot_x, yaw;
    uint32 pos_y, rot_y, frame_y, frame_rot_y;
    uint32 pos_z, rot_z, frame_z, frame_rot_z;
    uint32 effect;
    uint32 port;

    FUNCTION_MARKER(0x80079A50, "LEVEL.BIN");
    src = registered_actor_slot(actors.cameras[0]);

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
        if (level_find_actor_by_id(0x32, port) != 0)
            goto finish;
    }
    else
    {
        if (src->properties[2] != 0xFFFFFFFF)
            goto finish;
        effect = level_create_fade(1, 0x32, 0xF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0);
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
    level_set_vibration(port, 0, 0, 0, 0);
    flags = registered_actor_slot(owner)->frame_flags;
    registered_actor_slot(owner)->frame_flags = flags | 0x4000;
    goto finish;

inactive_src:
    if ((registered_actor_slot(owner)->flags & 0x100000) != 0)
    {
        actors.light = 0;
        level_disp.scene_flags |= 0x202;
        level_create_fade(1, 0, 5, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, &level_disp.draw[0].clip);
        level_create_fade(1, 5, 0x19, 0, 0xFF, 0xFF, 0xFF, 0, 0, 0, &level_disp.draw[0].clip);
        port = registered_actor_slot(owner)->player.port;
        level_set_vibration(port, 0, 0, 0, 0);
    }
finish:
    level_check_anim_conditions(owner);
    if ((sint32)registered_actor_slot(owner)->motion.dir < 0)
    {
        registered_actor_slot(owner)->motion.dir = 1;
        registered_actor_slot(owner)->motion.prev_dir = 1;
        yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
        registered_actor_slot(owner)->motion.rot.wrap.y = yaw + 0x08000000;
    }
    level_update_anim_streams(owner);
    level_after_camera_anim();
}

static void level_after_camera_anim(void)
{
    FUNCTION_MARKER(0x80080478, "LEVEL.BIN");
    return;
}

uint32 level_begin_death_camera(uint32 owner, uint32 unused, uint32 reason)
{
    uint32 flags;
    ACTOR_SLOT *src;
    uint32 grounded, pos_x, rot_x, frame_x, frame_rot_x, scale_x, bounds_radius, col_radius, col_height, contact_threshold, floor_y;
    uint32 pos_y, rot_y, frame_y, frame_rot_y, scale_y;
    uint32 pos_z, rot_z, frame_z, frame_rot_z, scale_z;
    uint32 selection;
    uint32 product;
    uint32 owner_flags;

    FUNCTION_MARKER(0x80079D10, "LEVEL.BIN");

    flags = registered_actor_slot(owner)->frame_flags;
    if ((flags & 0x4000) == 0)
        return 0;
    // keep the player callbacks intact until the owner deploys the next life
    if (online_playing() && lan_coop() && registered_actor_slot(level_closest_player(owner))->health)
        return 0;
    src = registered_actor_slot(actors.cameras[0]);
    registered_actor_slot(owner)->update = level_update_player_camera_sequence;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->touch = NULL;
    if ((uint32)src->playback.present == 0 || !src->playback.clips)
    {
        level_create_fade(1, 0x32, 0xF, 0x78, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0);
    }
    else
    {
        flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->frame_flags = flags & 0xFFFFBFFF;
        level_start_anim_stream(owner, 0xF, 0, 0);
        src->camera.mode = 0x800;
        src->camera.blend_shift = 3;
        registered_actor_slot(owner)->motion.rot.wrap.x = 0;
        registered_actor_slot(owner)->motion.rot.wrap.z = 0;
        src->flags = 0x102A;
        src->roles = 0x200;
        src->touch = level_camera_touch;
        src->col_mask = 0x08000400;
        src->events = level_camera_events;
        grounded = registered_actor_slot(owner)->motion.grounded;
        src->motion.grounded = grounded;
        pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
        pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
        pos_z = registered_actor_slot(owner)->motion.pos.wrap.z;
        src->motion.pos.wrap.x = pos_x;
        src->motion.pos.wrap.y = pos_y;
        src->motion.pos.wrap.z = pos_z;
        rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
        rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
        rot_z = registered_actor_slot(owner)->motion.rot.wrap.z;
        src->motion.rot.wrap.x = rot_x;
        src->motion.rot.wrap.y = rot_y;
        src->motion.rot.wrap.z = rot_z;
        frame_x = registered_actor_slot(owner)->motion.frame_pos.wrap.x;
        frame_y = registered_actor_slot(owner)->motion.frame_pos.wrap.y;
        frame_z = registered_actor_slot(owner)->motion.frame_pos.wrap.z;
        src->motion.frame_pos.wrap.x = frame_x;
        src->motion.frame_pos.wrap.y = frame_y;
        src->motion.frame_pos.wrap.z = frame_z;
        frame_rot_x = registered_actor_slot(owner)->motion.frame_rot.wrap.x;
        frame_rot_y = registered_actor_slot(owner)->motion.frame_rot.wrap.y;
        frame_rot_z = registered_actor_slot(owner)->motion.frame_rot.wrap.z;
        src->motion.frame_rot.wrap.x = frame_rot_x;
        src->motion.frame_rot.wrap.y = frame_rot_y;
        src->motion.frame_rot.wrap.z = frame_rot_z;
        scale_x = registered_actor_slot(owner)->scale.wrap.x;
        scale_y = registered_actor_slot(owner)->scale.wrap.y;
        scale_z = registered_actor_slot(owner)->scale.wrap.z;
        src->scale.wrap.x = scale_x;
        src->scale.wrap.y = scale_y;
        src->scale.wrap.z = scale_z;
        src->centers = registered_actor_slot(owner)->centers;
        bounds_radius = registered_actor_slot(owner)->bounds_radius;
        src->bounds_radius = (uint16)bounds_radius;
        col_radius = registered_actor_slot(owner)->col_radius;
        src->col_radius = (uint16)col_radius;
        col_height = registered_actor_slot(owner)->col_height;
        src->col_height = col_height;
        contact_threshold = registered_actor_slot(owner)->motion.contact_threshold;
        src->motion.contact_threshold = (uint16)contact_threshold;
        floor_y = registered_actor_slot(owner)->motion.floor_y;
        src->motion.floor_y = floor_y;
        flags = registered_actor_slot(owner)->player.flags;
        selection = 0x1E;
        if ((flags & 2) == 0)
        {
            selection = 0x14;
            if (reason == 0x31)
            {
                src->camera.blend_shift = 3;
            }
            else
            {
                product = random_next() * 100;
                if ((uint32)((sint32)product >> 15) < 0x32)
                {
                    product = random_next() * 3;
                    selection = ((sint32)product >> 15) + 10;
                }
                else
                {
                    product = random_next() * 3;
                    selection = (sint32)product >> 15;
                }
            }
        }
        src->properties[2] = selection;
        flags = registered_actor_slot(owner)->flags;
        owner_flags = registered_actor_slot(owner)->roles;
        registered_actor_slot(owner)->flags = flags & 0xFFFFFFD7 | 0x20000;
        registered_actor_slot(owner)->roles = owner_flags | 0x13;
    }
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = flags & 0xFFDFBE9F;
    flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->flags = flags | 0x20;
    flags = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->roles = flags & 0xFFFFFFEF;
    return 1;
}

void level_apply_camera_pitch(uint32 player, ACTOR_CAMERA *tracking)
{
    sint32 x, z, angle, s, c, numerator;
    uint32 distance, camera_mode;
    FUNCTION_MARKER(0x8007BADC, "LEVEL.BIN");
    x = (sint16)(tracking->focus_target.wrap.x >> 16);
    z = (sint16)(tracking->focus_target.wrap.z >> 16);
    angle = (sint16)(registered_actor_slot(player)->player.sight.pitch >> 16);
    if (x < 0)
        x = -x;
    if (z < 0)
        z = -z;
    distance = x + z - ((x < z ? x : z) >> 1);
    s = rsin(angle);
    c = rcos(angle);
    numerator = 0 - distance * s;
    if (!c || c == -1 && numerator == (sint32)0x80000000)
    {
        /* native failure retains the original division fault boundary */
        abort();
    }
    camera_mode = terrain.crouch_subdiv;
    tracking->focus_target.wrap.y = (numerator / c + tracking->focus_height) << 16;
    if (!camera_mode)
    {
        if ((sint16)(registered_actor_slot(player)->motion.rot.wrap.x >> 16) < -300)
        {
            if ((sint32)terrain.subdiv_depth < 2)
                terrain.subdiv_depth = 2;
        }
        else if ((sint32)terrain.subdiv_depth > 1)
            terrain.subdiv_depth = 1;
    }
}

uint32 level_weapon_aim_mode(uint32 player)
{
    FUNCTION_MARKER(0x8007BA20, "LEVEL.BIN");
    if (!(registered_actor_slot(player)->player.flags & 0x20))
    {
        switch (registered_actor_slot(player)->inventory.selection.active.kind)
        {
            case 0:
            case 4:
            case 5:
            case 8:
            case 9:
            case 12:
                return 7;
            case 1:
            case 6:
            case 11:
                return 8;
            case 2:
            case 3:
            case 7:
            case 10:
                return 9;
        }
    }
    else
    {
        switch (registered_actor_slot(player)->inventory.selection.active.kind)
        {
            case 0:
            case 4:
            case 8:
            case 9:
            case 12:
                return 0;
            case 1:
            case 6:
            case 11:
                return 1;
            case 2:
                return 5;
            case 3:
            case 7:
            case 10:
                return 6;
            case 5:
                return 2;
        }
    }
    return 7;
}

void level_create_player_cameras(void)
{
    ACTOR_SLOT *prev;
    SCENE_DESCRIPTOR *player_desc;
    uint32 node, player;
    FUNCTION_MARKER(0x80087294, "LEVEL.BIN");
    node = level_create_camera(&actors.frusta[0]);
    prev = actors.head;
    actors.cameras[0] = node;
    actors.head = registered_actor_slot(node);
    actors.head->next = prev;
    for (uint32 i = 1; lan_coop() && i < online_capacity(); ++i)
    {
        actors.cameras[i] = level_create_camera(&actors.frusta[i]);
        ACTOR_SLOT *second = registered_actor_slot(actors.cameras[i]);
        second->next = prev;
        registered_actor_slot(actors.cameras[i - 1])->next = second;
    }
    player_desc = level_find_player_desc(0);
    player = level_spawn_actor(1, player_desc);
    actors.players[0] = player;
    level_setup_player(player);
    level_bind_camera_target(actors.cameras[0], actors.players[0], 0);
    for (uint32 i = 1; lan_coop() && i < online_capacity(); ++i)
    {
        static SCENE_DESCRIPTOR partners[4];
        partners[i] = *player_desc;
        partners[i].flags &= ~1u;
        partners[i].kind = 0;
        actors.players[i] = level_spawn_actor(1, &partners[i]);
        level_setup_player(actors.players[i]);
        level_bind_camera_target(actors.cameras[i], actors.players[i], 0);
    }
    for (uint32 i = 0; lan_coop() && i < online_capacity(); ++i)
    {
        load_campaign_partner(i);
    }
}

static uint32 player_distance_measure(uint32 x, uint32 y, uint32 z)
{
    uint32 prev_max;
    x = (sint32)x < 0 ? 0 - x : x;
    y = (sint32)y < 0 ? 0 - y : y;
    z = (sint32)z < 0 ? 0 - z : z;
    if ((sint32)x < (sint32)y)
    {
        prev_max = x;
        x = y;
        y = prev_max;
    }
    if ((sint32)x < (sint32)z)
    {
        prev_max = x;
        x = z;
        z = prev_max;
    }
    return x + ((sint32)(y + z) >> 2);
}

static uint32 player_angle_step(uint32 difference, uint32 distance)
{
    uint32 turn = difference & 0xFFF;
    if (turn > 0x800)
        turn -= 0x1000;
    if ((sint32)distance <= 0x257FFFF)
        turn = (sint32)turn >> 2;
    else if ((sint32)distance < 0x6400000)
        turn = (sint32)turn >> 1;
    else if ((sint32)distance < 0xC800000)
        turn -= (uint32)((sint32)turn >> 2);
    if ((sint32)motion_mag(turn) < 8)
        turn = (sint32)turn >> 2;
    return turn;
}

static void player_sq_components(const uint32 input[3], uint32 squares[3])
{
    xport_gte_write_data(9, input[0]);
    xport_gte_write_data(10, input[1]);
    xport_gte_write_data(11, input[2]);
    xport_gte_execute(0xA00428);
    squares[0] = xport_gte_read_data(25);
    squares[1] = xport_gte_read_data(26);
    squares[2] = xport_gte_read_data(27);
}

void level_update_player_aim(uint32 object)
{
    const SVECTOR *anchor_offset_a = NULL, *anchor_offset_b = NULL;
    uint32 saved_transform[8];
    MATRIX *camera_matrix;
    uint32 camera, flags, mode, initial_pitch_input, initial_yaw_input, initial_pitch, yaw_error, sight_x, saved_control, actor_x, actor_y, actor_z, camera_x, camera_y, camera_z, rot_x, rot_y, sight_pitch, sight_yaw, initial_pitch_error, initial_rot_y, kick, saved_control_hi, restored_control, target_x, target_y, target_z, pitch_vel, yaw_vel, pitch_error, free_pitch, sight_y, camera_oz, pitch_input, yaw_input, free_sight_pitch, free_sight_yaw, initial_rot_x, aim_target_z, adjusted_pitch, adjusted_yaw, camera_tz;
    uint32 axis, controls[8], squares[3], dir_components[3], origin[3], target[3];
    uint32 near_point[3], middle[3], anchor[3], t[3], delta[3], relative[3];
    uint32 cursor, next, candidate, closest, len;
    uint32 sq_len, denominator, flat_target, flat_anchor, distance, angle, step;
    uint32 x, y, z, ax, az, bx, bz, ray_coord, ray_delta, interpolation_product, proj_xy, target_yaw, muzzle_distance, target_distance, target_pitch, rot_x_fixed, yaw, pitch, first_bone, second_bone;
    uint32 ray_distance, shape, contact_flags, contact_distance;
    SVECTOR n;
    ACTOR_IMPACT material;
    SVECTOR contact_point, contact_n;
    sint32 large_ray, hit_candidate;
    MATRIX matrix = {0};
    SVECTOR hit, dir, contact_start, bone_first, bone_second;
    VECTOR target_dir, muzzle_dir;

    FUNCTION_MARKER(0x8007E034, "LEVEL.BIN");
    if (registered_actor_slot(object)->player.proj > 400 && !(registered_actor_slot(object)->player.flags & 0x200000))
    {
        registered_actor_slot(object)->motion.angular_vel.wrap.x = 0;
        registered_actor_slot(object)->motion.angular_vel.wrap.y = 0;
        return;
    }
    flags = registered_actor_slot(object)->player.flags;
    if (flags & 0x800000)
    {
        mode = registered_actor_slot(object)->player.sight.mode;
        if (mode < 2)
        {
            initial_pitch_input = registered_actor_slot(object)->player.sight.pitch_input;
            sight_pitch = registered_actor_slot(object)->player.sight.pitch;
            pitch_error = registered_actor_slot(object)->player.sight.pitch_error;
            initial_rot_x = registered_actor_slot(object)->motion.rot.wrap.x;
            registered_actor_slot(object)->motion.angular_vel.wrap.x = sight_pitch - initial_pitch_input * 4 + pitch_error - initial_rot_x;
            initial_yaw_input = registered_actor_slot(object)->player.sight.yaw_input;
            sight_yaw = registered_actor_slot(object)->player.sight.yaw;
            yaw = sight_yaw + initial_yaw_input * 8;
        }
        else
        {
            initial_pitch = registered_actor_slot(object)->player.sight.pitch;
            initial_pitch_error = registered_actor_slot(object)->player.sight.pitch_error;
            free_pitch = registered_actor_slot(object)->motion.rot.wrap.x;
            registered_actor_slot(object)->motion.angular_vel.wrap.x = initial_pitch + initial_pitch_error - free_pitch;
            yaw = registered_actor_slot(object)->player.sight.yaw;
        }
        yaw_error = registered_actor_slot(object)->player.sight.yaw_error;
        initial_rot_y = registered_actor_slot(object)->motion.rot.wrap.y;
        registered_actor_slot(object)->motion.angular_vel.wrap.y = yaw + yaw_error - initial_rot_y;
        return;
    }
    camera = actors.cameras[registered_actor_slot(object)->player.port];
    camera_matrix = &registered_actor_slot(camera)->camera.view.matrix;
    memset(&matrix, 0, sizeof(matrix));
    TransposeMatrix(camera_matrix, &matrix);
    matrix.m[0][1] = (sint16)(matrix.m[0][1] * 64 / 25);
    matrix.m[1][1] = (sint16)(matrix.m[1][1] * 64 / 25);
    matrix.m[2][1] = (sint16)(matrix.m[2][1] * 64 / 25);
    sight_x = (sint32)(sint16)registered_actor_slot(object)->player.sight.x;
    kick = (sint32)(sint16)(registered_actor_slot(object)->player.kick >> 16);
    sight_y = (sint32)(sint16)registered_actor_slot(object)->player.sight.y;
    camera_tz = camera_matrix->t[2];
    x = (sight_x - 256) * 64 - camera_matrix->t[0];
    y = (sight_y - (kick + 120)) * 64;
    z = registered_actor_slot(object)->player.proj * 64 - camera_tz;
    y -= camera_matrix->t[1];
    hit.vx = (sint16)((sint32)x >> 2);
    hit.vy = (sint16)((sint32)y >> 2);
    hit.vz = (sint16)((sint32)z >> 2);
    for (axis = 0; axis < 8; axis += 2)
    {
        saved_control = xport_gte_read_control(axis);
        saved_control_hi = xport_gte_read_control(axis + 1);
        saved_transform[axis] = saved_control;
        saved_transform[axis + 1] = saved_control_hi;
    }
    /* control 4 ignores the initialized native padding halfword */
    memcpy(controls, &matrix, sizeof(controls));
    for (axis = 0; axis < 8; ++axis)
    {
        xport_gte_write_control(axis, controls[axis]);
    }
    xport_gte_write_data(0, (uint16)hit.vx | (uint32)(uint16)hit.vy << 16);
    xport_gte_write_data(1, (uint16)hit.vz);
    xport_gte_execute(0x486012);
    for (axis = 0; axis < 3; ++axis)
    {
        t[axis] = xport_gte_read_data(25 + axis);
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
    origin[0] = registered_actor_slot(camera)->motion.pos.wrap.x;
    origin[1] = registered_actor_slot(camera)->motion.pos.wrap.y;
    origin[2] = registered_actor_slot(camera)->motion.pos.wrap.z;
    large_ray = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        if ((sint32)motion_mag(t[axis]) > 0x4000)
        {
            large_ray = 1;
            break;
        }
    }
    for (axis = 0; axis < 3; ++axis)
    {
        ray_coord = t[axis];
        x = origin[axis];
        if (large_ray)
            ray_delta = (((uint32)((sint32)ray_coord >> 2) << 16) - (uint32)((sint32)x >> 2)) * 2u;
        else
            ray_delta = (sint32)((ray_coord << 16) - x) >> 1;
        target[axis] = x + ray_delta;
        near_point[axis] = x + ((sint32)(target[axis] - x) >> 3);
        middle[axis] = x + ((sint32)(target[axis] - x) >> 1);
    }
    if (((sint32)level_trace_world(near_point, origin, &n, &hit, &ray_distance, &material, 0)) < 0)
    {
        if (((sint32)level_trace_world(middle, near_point, &n, &hit, &ray_distance, &material, 0)) < 0)
        {
            if (((sint32)level_trace_world(target, middle, &n, &hit, &ray_distance, &material, 0)) < 0)
            {
                hit.vx = (sint16)(target[0] >> 16);
                hit.vy = (sint16)(target[1] >> 16);
                hit.vz = (sint16)(target[2] >> 16);
            }
        }
    }
    flags = registered_actor_slot(object)->player.flags;
    registered_actor_slot(object)->player.flags = flags & 0x7FEFFFFF;
    delta[0] = hit.vx - (sint16)(origin[0] >> 16);
    delta[1] = hit.vy - (sint16)(origin[1] >> 16);
    delta[2] = hit.vz - (sint16)(origin[2] >> 16);
    dir.vx = (sint16)delta[0];
    dir.vy = (sint16)delta[1];
    dir.vz = (sint16)delta[2];
    len = player_distance_measure(delta[0], delta[1], delta[2]);
    dir_components[0] = (uint16)dir.vx;
    dir_components[1] = (uint16)dir.vy;
    dir_components[2] = (uint16)dir.vz;
    player_sq_components(dir_components, squares);
    sq_len = squares[0] + squares[1] + squares[2];
    VectorNormalSS(&dir, &dir);
    closest = len;
    cursor = actor_id(actors.head);
    while (cursor)
    {
        next = actor_id(registered_actor_slot(cursor)->next);
        if (cursor != object && !(registered_actor_slot(cursor)->flags & 0x20000000) && !(registered_actor_slot(cursor)->roles & 0x206) && level_query_sphere_seg(origin, cursor, &dir, NULL))
        {
            hit_candidate = 1;
            flags = registered_actor_slot(cursor)->flags;
            if (flags & 0x10400)
            {
                if (!registered_actor_slot(cursor)->plane_count)
                {
                    hit_candidate = level_query_shape_seg(origin, &dir, sq_len, cursor, &shape);
                }
                else
                {
                    contact_start.vx = (sint16)(origin[0] >> 16);
                    contact_start.vy = (sint16)(origin[1] >> 16);
                    contact_start.vz = (sint16)(origin[2] >> 16);
                    hit_candidate = level_intersect_planes(&contact_start, &hit, cursor, &contact_distance, &contact_point, &contact_n, &contact_flags);
                }
            }
            if (hit_candidate)
            {
                actor_x = registered_actor_slot(cursor)->motion.pos.wrap.x;
                delta[0] = (sint32)(origin[0] - actor_x) >> 16;
                actor_y = registered_actor_slot(cursor)->motion.pos.wrap.y;
                delta[1] = (sint32)(origin[1] - actor_y) >> 16;
                actor_z = registered_actor_slot(cursor)->motion.pos.wrap.z;
                delta[2] = (sint32)(origin[2] - actor_z) >> 16;
                candidate = player_distance_measure(delta[0], delta[1], delta[2]);
                if ((sint32)candidate < (sint32)closest)
                {
                    closest = candidate;
                    if ((sint32)candidate >= 0x4B0 && registered_actor_slot(cursor)->flags & 0x50)
                    {
                        flags = registered_actor_slot(object)->player.flags | 0x100000;
                        registered_actor_slot(object)->player.flags = flags;
                        if ((sint32)candidate >= 0xABEu)
                            registered_actor_slot(object)->player.flags = flags | 0x80000000;
                    }
                }
            }
        }
        cursor = next;
    }
    if (closest != len)
    {
        x = (sint32)(sint16)(origin[0] >> 16);
        y = (sint32)(sint16)(origin[1] >> 16);
        z = (sint32)(sint16)(origin[2] >> 16);
        delta[0] = hit.vx - x;
        delta[1] = hit.vy - y;
        delta[2] = hit.vz - z;
        denominator = player_distance_measure(delta[0], delta[1], delta[2]) + 1;
        if (!denominator)
            abort();
        for (axis = 0; axis < 3; ++axis)
        {
            interpolation_product = delta[axis] * closest;
            if (denominator == 0xFFFFFFFF && interpolation_product == 0x80000000)
                abort();
            delta[axis] = (sint32)interpolation_product / (sint32)denominator;
        }
        hit.vx = (sint16)(x + delta[0]);
        hit.vy = (sint16)(y + delta[1]);
        hit.vz = (sint16)(z + delta[2]);
    }
    registered_actor_slot(object)->player.sight.target.wrap.x = (uint32)hit.vx << 16;
    registered_actor_slot(object)->player.sight.target.wrap.y = (uint32)hit.vy << 16;
    registered_actor_slot(object)->player.sight.target.wrap.z = (uint32)hit.vz << 16;
    if (!registered_actor_slot(object)->playback.present)
        return;
    first_bone = registered_actor_slot(object)->playback.material->anchor_bones[0];
    second_bone = registered_actor_slot(object)->playback.material->anchor_bones[1];
    anchor_offset_a = &registered_actor_slot(object)->playback.material->anchor_offsets[0];
    anchor_offset_b = &registered_actor_slot(object)->playback.material->anchor_offsets[1];
    level_weapon_anchor(object, anchor, first_bone, second_bone, 0, anchor_offset_a, anchor_offset_b, &bone_first, &bone_second);
    camera_x = registered_actor_slot(camera)->motion.pos.wrap.x;
    target_x = registered_actor_slot(object)->player.sight.target.wrap.x;
    camera_oz = registered_actor_slot(camera)->motion.pos.wrap.z;
    aim_target_z = registered_actor_slot(object)->player.sight.target.wrap.z;
    x = camera_x;
    z = camera_oz;
    delta[0] = camera_x - target_x;
    delta[2] = camera_oz - aim_target_z;
    ax = (sint32)delta[0] >> 2;
    az = (sint32)delta[2] >> 2;
    if ((sint32)ax < 0)
        ax = 0 - ax;
    if ((sint32)az < 0)
        az = 0 - az;
    flat_target = ax + az - ((sint32)((sint32)ax < (sint32)az ? ax : az) >> 1);
    bx = (sint32)(x - anchor[0]) >> 2;
    bz = (sint32)(z - anchor[2]) >> 2;
    if ((sint32)bx < 0)
        bx = 0 - bx;
    if ((sint32)bz < 0)
        bz = 0 - bz;
    flat_anchor = bx + bz - ((sint32)((sint32)bx < (sint32)bz ? bx : bz) >> 1);
    camera_y = registered_actor_slot(camera)->motion.pos.wrap.y;
    target_y = registered_actor_slot(object)->player.sight.target.wrap.y;
    delta[1] = camera_y - target_y;
    camera_z = registered_actor_slot(camera)->motion.pos.wrap.z;
    target_z = registered_actor_slot(object)->player.sight.target.wrap.z;
    delta[2] = camera_z - target_z;
    distance = player_distance_measure(delta[0], delta[1], delta[2]);
    for (axis = 0; axis < 3; ++axis)
    {
        relative[axis] = registered_actor_slot(camera)->motion.pos.axis[axis] - anchor[axis];
    }
    if ((sint32)flat_target < (sint32)(flat_anchor + 0x140000))
    {
        for (axis = 0; axis < 3; ++axis)
        {
            registered_actor_slot(object)->player.sight.origin.axis[axis] = origin[axis];
        }
        flags = registered_actor_slot(object)->player.flags;
        registered_actor_slot(object)->player.flags = flags | 0x20000;
        SetRotMatrix(camera_matrix);
        SetTransMatrix(camera_matrix);
        xport_gte_write_data(0, (uint16)bone_second.vx | (uint32)(uint16)bone_second.vy << 16);
        xport_gte_write_data(1, (uint16)bone_second.vz);
        xport_gte_execute(0x180001);
        proj_xy = xport_gte_read_data(14);
        x = (sint32)(sint16)registered_actor_slot(object)->player.sight.x - (sint16)proj_xy;
        yaw = x << 16;
        if ((sint32)motion_mag(x) < 9)
            yaw = (sint32)yaw >> 1;
        registered_actor_slot(object)->motion.angular_vel.wrap.y = yaw;
        x = ((sint16)(proj_xy >> 16)) - (sint16)registered_actor_slot(object)->player.sight.y;
        if ((sint32)motion_mag(x) >= 9)
            pitch = (x + ((sint32)x >> 2)) << 16;
        else if ((sint32)motion_mag(x) > 4)
            pitch = x << 16;
        else
            pitch = (sint32)(x << 16) >> 1;
    }
    else
    {
        flags = registered_actor_slot(object)->player.flags;
        for (axis = 0; axis < 3; ++axis)
        {
            registered_actor_slot(object)->player.sight.origin.axis[axis] = (flags & 0x200000) ? origin[axis] : anchor[axis];
        }
        flags = registered_actor_slot(object)->player.flags;
        registered_actor_slot(object)->player.flags = flags & 0xFFFDFFFF;
        target_dir.vx = hit.vx - bone_first.vx;
        target_dir.vy = hit.vy - bone_first.vy;
        target_dir.vz = hit.vz - bone_first.vz;
        target_dir.pad = 0;
        muzzle_dir.vx = bone_second.vx - bone_first.vx;
        muzzle_dir.vy = bone_second.vy - bone_first.vy;
        muzzle_dir.vz = bone_second.vz - bone_first.vz;
        muzzle_dir.pad = 0;
        VectorNormal(&target_dir, &target_dir);
        VectorNormal(&muzzle_dir, &muzzle_dir);
        angle = ratan2(muzzle_dir.vz, muzzle_dir.vx);
        target_yaw = ratan2(target_dir.vz, target_dir.vx);
        step = player_angle_step(angle - target_yaw, distance);
        registered_actor_slot(object)->motion.angular_vel.wrap.y = step << 16;
        dir_components[0] = muzzle_dir.vx;
        dir_components[1] = muzzle_dir.vy;
        dir_components[2] = muzzle_dir.vz;
        player_sq_components(dir_components, squares);
        muzzle_distance = SquareRoot0((sint32)(squares[0] + squares[2]));
        angle = ratan2(muzzle_dir.vy, (sint32)muzzle_distance);
        dir_components[0] = target_dir.vx;
        dir_components[1] = target_dir.vy;
        dir_components[2] = target_dir.vz;
        player_sq_components(dir_components, squares);
        target_distance = SquareRoot0((sint32)(squares[0] + squares[2]));
        target_pitch = ratan2(target_dir.vy, (sint32)target_distance);
        step = player_angle_step(angle - target_pitch, distance);
        rot_x_fixed = registered_actor_slot(object)->motion.rot.wrap.x;
        pitch = rot_x_fixed + (step << 16);
        if ((sint32)pitch > 0x2AA0000)
            pitch = 0x2AA0000;
        if ((sint32)pitch <= -0x2AA0000)
            pitch = 0xFD560000;
        pitch = ((sint32)(rot_x_fixed + (pitch << 3) - pitch) >> 3) - rot_x_fixed;
    }
    registered_actor_slot(object)->motion.angular_vel.wrap.x = pitch;
    mode = registered_actor_slot(object)->player.sight.mode;
    if (mode < 2)
    {
        rot_x = registered_actor_slot(object)->motion.rot.wrap.x;
        pitch_vel = registered_actor_slot(object)->motion.angular_vel.wrap.x;
        pitch_input = registered_actor_slot(object)->player.sight.pitch_input;
        adjusted_pitch = registered_actor_slot(object)->player.sight.pitch;
        registered_actor_slot(object)->player.sight.pitch_error = rot_x + pitch_vel - (adjusted_pitch - pitch_input * 4);
        rot_y = registered_actor_slot(object)->motion.rot.wrap.y;
        yaw_vel = registered_actor_slot(object)->motion.angular_vel.wrap.y;
        yaw_input = registered_actor_slot(object)->player.sight.yaw_input;
        adjusted_yaw = registered_actor_slot(object)->player.sight.yaw;
        registered_actor_slot(object)->player.sight.yaw_error = rot_y + yaw_vel - (adjusted_yaw + yaw_input * 8);
    }
    else
    {
        rot_x = registered_actor_slot(object)->motion.rot.wrap.x;
        pitch_vel = registered_actor_slot(object)->motion.angular_vel.wrap.x;
        free_sight_pitch = registered_actor_slot(object)->player.sight.pitch;
        registered_actor_slot(object)->player.sight.pitch_error = rot_x + pitch_vel - free_sight_pitch;
        rot_y = registered_actor_slot(object)->motion.rot.wrap.y;
        yaw_vel = registered_actor_slot(object)->motion.angular_vel.wrap.y;
        free_sight_yaw = registered_actor_slot(object)->player.sight.yaw;
        registered_actor_slot(object)->player.sight.yaw_error = rot_y + yaw_vel - free_sight_yaw;
    }
}
