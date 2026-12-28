#include "level2p_parts.h"

#include "actors.h"
#include "animation.h"
#include "diagnostics.h"
#include "effects.h"
#include "level2p_actors.h"
#include "level2p_body.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_display.h"
#include "level2p_messages.h"
#include "level2p_models.h"
#include "level2p_terrain.h"
#include "models.h"
#include "render.h"

static void multiplayer_age_hidden_actor(uint32 owner);
static void multiplayer_draw_actor_model(uint32 owner, uint32 depth_bias);
static uint32 multiplayer_create_bounds_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material);
static void multiplayer_update_model_bounds(uint32 owner);

void multiplayer_offset_tracer(uint32 owner, uint32 other)
{
    PROJECTILE_STATE *shot;
    sint32 dir[3], owner_x, owner_z, other_x, other_z, x, z, distance, product;
    uint32 tracer_pos, axis;
    FUNCTION_MARKER(0x80051E2C, "LEVEL2P.BIN");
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

void multiplayer_pose_slot(uint32 owner, const MODEL_INSTANCE *playback, ACTOR_PART *part, uint32 bone)
{
    MATRIX matrix = {0};
    SVECTOR axis_start = {0}, axis_end = {0}, primary = {0}, secondary = {0}, cross = {0};
    VECTOR proj = {0}, rotated = {0}, translation = {0}, scale = {0};
    uint32 quat_xy, quat_zw, rot_x, rot_y, rot_z, quat_zy, matrix_zz, axis_bone, qx, qy, qz, qw;
    uint32 twice_qx, twice_qy, twice_qw, qz_sq, qw_sq, x, y, z;
    FUNCTION_MARKER(0x80051840, "LEVEL2P.BIN");
    uint32 has_playback = playback->present;
    if (!part)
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
        if (!has_playback)
            runtime_error("Missing model for attachment", 0x8008BCF0);
        multiplayer_model_slot(owner, playback, bone, &axis_start, NULL, NULL);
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
        if (!has_playback)
            runtime_error("Missing model for attachment", 0x8008BCF0);
        multiplayer_model_slot(owner, playback, axis_bone, &axis_start, NULL, NULL);
        axis_bone = part->axis_bones[3];
        if (!has_playback)
            runtime_error("Missing model for attachment", 0x8008BCF0);
        multiplayer_model_slot(owner, playback, axis_bone, &axis_end, NULL, NULL);
        primary.vx = (uint32)(uint16)axis_end.vx - (uint16)axis_start.vx;
        primary.vy = (uint32)(uint16)axis_end.vy - (uint16)axis_start.vy;
        primary.vz = (uint32)(uint16)axis_end.vz - (uint16)axis_start.vz;
        slot_normalize(&primary);
        axis_bone = part->axis_bones[0];
        if (!has_playback)
            runtime_error("Missing model for attachment", 0x8008BCF0);
        multiplayer_model_slot(owner, playback, axis_bone, &axis_start, NULL, NULL);
        axis_bone = part->axis_bones[1];
        if (!has_playback)
            runtime_error("Missing model for attachment", 0x8008BCF0);
        multiplayer_model_slot(owner, playback, axis_bone, &axis_end, NULL, NULL);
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

void multiplayer_draw_actor_list(uint32 object)
{
    ACTOR_DRAW draw;
    SCENE_DESCRIPTOR *desc;
    uint32 next, has_playback, playback_flags;
    FUNCTION_MARKER(0x800677FC, "LEVEL2P.BIN");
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
            if (desc)
            {
                if (desc->kind)
                    multiplayer_send_direct_message(0, desc, 2);
            }
            multiplayer_remove_actor(object);
        }
        object = next;
    }
}

static uint32 multiplayer_actor_in_camera_range(uint32 object, uint32 reference)
{
    uint32 target_handle, target, axis_x, axis_y, axis_z;
    sint32 actor_x, actor_y, actor_z, camera_x, camera_y, camera_z, dx, dy, dz, x, y, z, swap, distance;
    FUNCTION_MARKER(0x8006547C, "LEVEL2P.BIN");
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

static void multiplayer_install_part_transform(ACTOR_PART *part)
{
    MATRIX matrix, *scene;
    VECTOR input, translated;
    uint32 tz;
    FUNCTION_MARKER(0x800685CC, "LEVEL2P.BIN");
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

void multiplayer_draw_model_part(ACTOR_PART *part)
{
    uint32 *ordering_table, packet_idx;
    FUNCTION_MARKER(0x80068694, "LEVEL2P.BIN");
    if (!(part->flags & 1))
        return;
    if (part->bone)
        multiplayer_install_part_transform(part);
    else
        multiplayer_install_free_part_transform(part);
    ordering_table = level_disp.ordering;
    packet_idx = level_disp.packet_idx;
    multiplayer_draw_model(&part->playback, ordering_table, packet_idx, 0x80, NULL);
}

void multiplayer_draw_model_actor(uint32 owner)
{
    uint32 animate = 1, visible = 1, view_handle, depth_bias;
    FUNCTION_MARKER(0x80065698, "LEVEL2P.BIN");
    if (owner != actors.active_player && registered_actor_slot(owner)->flags & 1)
        visible = multiplayer_actor_bounds_visible(owner);
    else if (registered_actor_slot(owner)->flags & 0x3000000 && !multiplayer_actor_bounds_visible(owner))
    {
        if (registered_actor_slot(owner)->flags & 0x2000000 && registered_actor_slot(owner)->visibility.started)
            animate = 0;
        if (registered_actor_slot(owner)->flags & 0x1000000)
            visible = 0;
    }
    if (animate)
    {
        if (!registered_actor_slot(owner)->playback.clips)
            multiplayer_missing_clips();
        else
            multiplayer_refresh_pose_once(owner);
        if (owner != actors.active_player && registered_actor_slot(owner)->flags & 1)
        {
            if (!registered_actor_slot(owner)->body_playback.clips)
                multiplayer_missing_body_clips();
            else
            {
                multiplayer_update_body_pose(owner);
                multiplayer_pose_upper_body(owner);
            }
        }
    }
    else
        multiplayer_refresh_col_bounds(owner);
    if (!visible)
    {
        multiplayer_age_hidden_actor(owner);
        return;
    }
    view_handle = registered_actor_slot(actors.active_camera)->view_handle;
    if (resolve_actor_handle(view_handle) == owner)
        return;
    if (!(registered_actor_slot(owner)->flags & 1))
    {
        depth_bias = (registered_actor_slot(owner)->roles & 0x80) ? 0xFFFFFFC0 : 128;
        multiplayer_draw_actor_model(owner, depth_bias);
    }
    else if (owner == actors.active_player)
    {
        SetGeomScreen(0x85);
        multiplayer_draw_actor_model(owner, 192);
        SetGeomScreen((sint32)level_disp.proj);
    }
    else
        multiplayer_draw_actor_model(owner, 192);
}

static void multiplayer_age_hidden_actor(uint32 owner)
{
    uint32 remaining;
    FUNCTION_MARKER(0x80065630, "LEVEL2P.BIN");
    if (!multiplayer_actor_in_camera_range(owner, actors.cameras[0]))
    {
        if (!multiplayer_actor_in_camera_range(owner, actors.cameras[1]))
        {
            remaining = registered_actor_slot(owner)->visibility.remaining;
            registered_actor_slot(owner)->visibility.draw_result = 0;
            registered_actor_slot(owner)->visibility.remaining = remaining - 1;
        }
    }
}

static void multiplayer_draw_actor_model(uint32 owner, uint32 depth_bias)
{
    MODEL_ORDERING *ordering_table;
    MODEL_INSTANCE *playback;
    uint32 visible, flags, duration;
    FUNCTION_MARKER(0x800684E4, "LEVEL2P.BIN");
    if (owner == actors.active_player)
        multiplayer_install_scaled_camera(owner);
    else
        multiplayer_install_actor_matrix(owner);
    if (owner != actors.active_player && registered_actor_slot(owner)->flags & 1)
    {
        playback = &registered_actor_slot(owner)->body_playback;
        ordering_table = player_body_ordering(owner);
    }
    else
    {
        playback = &registered_actor_slot(owner)->playback;
        ordering_table = actor_model_ordering(owner);
    }
    visible = multiplayer_draw_model(playback, level_disp.ordering, level_disp.packet_idx, depth_bias, ordering_table);
    flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->visibility.draw_result = visible;
    if (flags & 0x8000)
    {
        if (visible)
        {
            duration = registered_actor_slot(owner)->visibility.duration;
            registered_actor_slot(owner)->visibility.started = 1;
            registered_actor_slot(owner)->visibility.remaining = duration;
        }
        else if (registered_actor_slot(owner)->visibility.started)
            multiplayer_age_hidden_actor(owner);
    }
}

uint32 multiplayer_construct_model_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material)
{
    FUNCTION_MARKER(0x8005CA84, "LEVEL2P.BIN");
    if (material->kind == 0x1776)
        return multiplayer_create_bounds_actor(desc, material);
    return 0;
}

static uint32 multiplayer_create_bounds_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material)
{
    uint32 owner, kind, duration, counter, intensity;
    FUNCTION_MARKER(0x8005AAA4, "LEVEL2P.BIN");
    owner = multiplayer_allocate_actor(3, 0, material->identity, 0x157, 0, 10, 6, material);
    if (!owner)
        return 0;
    kind = material->kind;
    registered_actor_slot(owner)->col_mask = 0x88214051;
    registered_actor_slot(owner)->flags = 0x03008400;
    registered_actor_slot(owner)->roles = 0x00044030;
    registered_actor_slot(owner)->kind = kind;
    duration = desc->placement.duration;
    counter = actors.serials.split_bounds;
    registered_actor_slot(owner)->visibility.duration = duration;
    registered_actor_slot(owner)->visibility.remaining = duration;
    intensity = desc->placement.initial_health;
    actors.serials.split_bounds = (uint8)(counter + 1);
    registered_actor_slot(owner)->update = multiplayer_update_model_bounds;
    registered_actor_slot(owner)->draw = multiplayer_draw_model_actor;
    registered_actor_slot(owner)->destroy = multiplayer_release_model_actor;
    registered_actor_slot(owner)->col_radius = (uint16)0;
    registered_actor_slot(owner)->identifier = (uint8)counter;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->initial_health = intensity << 16;
    registered_actor_slot(owner)->health = intensity << 16;
    multiplayer_set_box_bounds(owner, material->corners[0], material->corners[7], 0xFFFFFFFF);
    registered_actor_slot(owner)->shape_count = 0;
    multiplayer_build_actor_matrix(owner);
    multiplayer_refresh_col_bounds(owner);
    return owner;
}

static void multiplayer_update_model_bounds(uint32 owner)
{
    FUNCTION_MARKER(0x8005AA78, "LEVEL2P.BIN");
    multiplayer_check_anim_conditions(owner);
    multiplayer_update_anim_streams(owner);
}
