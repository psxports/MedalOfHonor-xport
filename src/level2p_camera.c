#include "level2p_camera.h"

#include <string.h>

#include "actors.h"
#include "controls.h"
#include "diagnostics.h"
#include "geometry.h"
#include "heap.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_display.h"
#include "level2p_models.h"
#include "level2p_terrain.h"
#include "level2p_view.h"
#include "models.h"
#include "regions.h"
#include "render.h"

static void multiplayer_update_camera(uint32 owner);
static void multiplayer_set_camera_pos(ACTOR_SLOT *camera, uint32 x, uint32 y, uint32 z);

static void multiplayer_update_joint_positions(uint32 owner)
{
    MODEL_WORK work = {0};
    uint32 flags, has_playback, packet_idx, packet, limit;
    FUNCTION_MARKER(0x8004701C, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->camera.mode;
    has_playback = registered_actor_slot(owner)->playback.present;
    if (!(flags & 0x800) || !has_playback)
        return;
    if (!registered_actor_slot(owner)->playback.material)
        return;
    if (!registered_actor_slot(owner)->playback.clips)
        multiplayer_missing_clips();
    else
        multiplayer_refresh_pose_once(owner);
    packet_idx = level_disp.packet_idx;
    const MESH_VERTICES *mesh = registered_actor_slot(owner)->playback.mesh_vertices;
    packet = multiplayer_packet_cursor(packet_idx, &limit);
    if (packet + (mesh->count << 4) <= limit)
        multiplayer_transform_skeleton(&registered_actor_slot(owner)->playback, &work);
}

static void multiplayer_set_camera_offset(uint32 owner, uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x80046E80, "LEVEL2P.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(owner)->camera;
    tracking->offset.wrap.x = (uint16)x;
    tracking->offset.wrap.y = (uint16)y;
    tracking->offset.wrap.z = (uint16)z;
}

void multiplayer_shake_camera(uint32 owner, uint32 amplitude, uint32 duration)
{
    FUNCTION_MARKER(0x80046E98, "LEVEL2P.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(owner)->camera;
    /* keep first-person shake above the ground even while crouched */
    if ((tracking->mode & 0x80) && (sint32)tracking->eye_height < 0)
    {
        uint32 limit = (0u - tracking->eye_height) / 2;
        if (amplitude > limit)
            amplitude = limit;
    }
    tracking->shake = (uint16)amplitude;
    tracking->shake_ticks = (uint16)duration;
}

static void multiplayer_blend_camera_offsets(ACTOR_CAMERA *tracking)
{
    uint32 idx, current, target, shift;
    FUNCTION_MARKER(0x80046EAC, "LEVEL2P.BIN");
    uint32 *offsets[] = {tracking->eye_offset.axis, tracking->focus_offset.axis, tracking->ahead_offset.axis};
    const uint32 *targets[] = {tracking->eye_target.axis, tracking->focus_target.axis, tracking->ahead_target.axis};
    for (idx = 0; idx < 9; ++idx)
    {
        uint32 *component = &offsets[idx / 3][idx % 3];
        current = *component;
        target = targets[idx / 3][idx % 3];
        if (current == target)
            continue;
        shift = tracking->blend_shift & 31;
        *component = current + ((sint32)(target - current) >> shift);
    }
}

static void multiplayer_track_camera_joint(ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x80047678, "LEVEL2P.BIN");
    const SCENE_MATERIAL *material = actor->playback.material;
    track_joint_camera(&actor->camera, &actor->playback, material->anchor_bones[0], material->anchor_offsets);
}

static void multiplayer_destroy_camera(uint32 owner)
{
    VIEW_FRUSTUM *frustum;
    FUNCTION_MARKER(0x80047DC8, "LEVEL2P.BIN");
    frustum = registered_actor_slot(owner)->frustum;
    if (frustum)
        multiplayer_destroy_frustum(frustum, 3);
    multiplayer_release_model_actor(owner);
}

void multiplayer_reset_camera_offsets(ACTOR_CAMERA *tracking)
{
    FUNCTION_MARKER(0x80047E10, "LEVEL2P.BIN");
    if (!tracking)
        runtime_error("Missing bound player camera", 0);
    tracking->eye_height = 0xFFFFFF10;
    tracking->focus_height = 0xFFFFFF12;
    tracking->focus_offset.wrap.z = 0xC80000;
    tracking->focus_target.wrap.z = 0xC80000;
    tracking->focus_default.wrap.z = 0xC80000;
    tracking->ahead_offset.wrap.x = 0xC80000;
    tracking->ahead_target.wrap.x = 0xC80000;
    tracking->focus_offset.wrap.x = 0;
    tracking->focus_target.wrap.x = 0;
    tracking->focus_default.wrap.x = 0;
    tracking->eye_offset.wrap.x = 0;
    tracking->eye_offset.wrap.z = 0;
    tracking->eye_target.wrap.x = 0;
    tracking->eye_target.wrap.z = 0;
    tracking->eye_default.wrap.x = 0;
    tracking->eye_default.wrap.z = 0;
    tracking->ahead_offset.wrap.z = 0;
    tracking->focus_offset.wrap.y = tracking->focus_height << 16;
    tracking->focus_target.wrap.y = tracking->focus_height << 16;
    tracking->focus_default.wrap.y = tracking->focus_height << 16;
    tracking->eye_offset.wrap.y = tracking->eye_height << 16;
    tracking->eye_target.wrap.y = tracking->eye_height << 16;
    tracking->eye_default.wrap.y = tracking->eye_height << 16;
    tracking->ahead_offset.wrap.y = tracking->eye_height << 16;
    tracking->ahead_target.wrap.y = tracking->eye_height << 16;
    tracking->ahead_target.wrap.z = 0;
}

void multiplayer_reset_camera(uint32 owner)
{
    uint32 flags, x, y, z, far_depth, proj;
    VIEW_FRUSTUM *frustum;
    FUNCTION_MARKER(0x80047EC8, "LEVEL2P.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(owner)->camera;
    registered_actor_slot(owner)->flags = 0x20002;
    registered_actor_slot(owner)->update = multiplayer_update_camera;
    registered_actor_slot(owner)->destroy = multiplayer_destroy_camera;
    flags = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->kind = 2;
    registered_actor_slot(owner)->col_mask = 0;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->touch = NULL;
    registered_actor_slot(owner)->motion.grounded = 0;
    registered_actor_slot(owner)->roles = flags | 0x213;
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    registered_actor_slot(owner)->motion.prev_pos.wrap.x = x;
    registered_actor_slot(owner)->motion.prev_pos.wrap.y = y;
    registered_actor_slot(owner)->motion.prev_pos.wrap.z = z;
    tracking->mode = 0x400;
    tracking->yaw_shift = 0;
    tracking->pos_shift = (uint16)3;
    tracking->focus_shift = (uint16)3;
    tracking->height_shift = (uint16)2;
    multiplayer_set_camera_offset(owner, 0, 0, 0);
    multiplayer_reset_camera_offsets(tracking);
    tracking->blend_shift = 0;
    registered_actor_slot(owner)->view_handle = 0;
    tracking->shake_ticks = (uint16)0;
    far_depth = level_scene.lighting.far_depth;
    if ((sint32)far_depth <= 0)
        far_depth = 0x1194;
    tracking->far_depth = far_depth;
    tracking->roll = 0;
    frustum = registered_actor_slot(owner)->frustum;
    frustum->up.wrap.x = 0;
    frustum->up.wrap.y = 0xFFFF0000;
    frustum->up.wrap.z = 0;
    frustum = registered_actor_slot(owner)->frustum;
    frustum->extent.wrap.x = 0x2000000;
    frustum->extent.wrap.y = 0xC00000;
    frustum->extent.wrap.z = 0;
    proj = level_disp.proj;
    frustum = registered_actor_slot(owner)->frustum;
    frustum->proj = proj << 16;
    far_depth = tracking->far_depth;
    frustum = registered_actor_slot(owner)->frustum;
    frustum->far_depth = far_depth << 16;
}

uint32 multiplayer_create_camera(VIEW_FRUSTUM *frustum)
{
    SCENE_MATERIAL *desc;
    uint32 owner, roles, has_playback;
    sint32 idx;
    sint32 anim;
    FUNCTION_MARKER(0x80048038, "LEVEL2P.BIN");
    idx = multiplayer_find_material(0xCBE42983);
    if (idx > 0)
    {
        desc = multiplayer_material_at(idx);
        owner = multiplayer_allocate_actor(1, 0x120, 0xCBE42983, 0x157, 0, 5, 0, desc);
        if (!owner)
            return 0;
        roles = registered_actor_slot(owner)->roles;
        has_playback = registered_actor_slot(owner)->playback.present;
        registered_actor_slot(owner)->roles = roles | 0x200;
        if (!has_playback || !registered_actor_slot(owner)->playback.material)
            registered_actor_slot(owner)->draw = NULL;
        else
        {
            multiplayer_build_actor_matrix(owner);
            anim = registered_actor_slot(owner)->playback.material->initial_anim;
            if (anim >= 0)
            {
                multiplayer_start_anim_stream(owner, anim, 1, 0);
                multiplayer_update_anim_streams(owner);
            }
            registered_actor_slot(owner)->draw = multiplayer_update_joint_positions;
        }
    }
    else
    {
        owner = multiplayer_allocate_actor(0, 0x120, 0xFFFFFFFF, 0, 0, 0, 0, 0);
        if (!owner)
            return 0;
        roles = registered_actor_slot(owner)->roles;
        registered_actor_slot(owner)->draw = NULL;
        registered_actor_slot(owner)->roles = roles | 0x200;
    }
    frustum->heap_reservation = game_allocate_with_retry(0xF0);
    registered_actor_slot(owner)->frustum = multiplayer_initialize_frustum(frustum);
    multiplayer_reset_camera(owner);
    multiplayer_refresh_col_bounds(owner);
    return owner;
}

static void camera_push_matrix(const uint32 *matrix, uint32 saved_transform[8])
{
    uint32 idx, control_lo, control_hi;
    for (idx = 0; idx < 8; idx += 2)
    {
        control_lo = xport_gte_read_control(idx);
        control_hi = xport_gte_read_control(idx + 1);
        saved_transform[idx] = control_lo;
        saved_transform[idx + 1] = control_hi;
    }
    for (idx = 0; idx < 8; ++idx)
    {
        xport_gte_write_control(idx, matrix[idx]);
    }
}

static void camera_pop_matrix(const uint32 saved_transform[8])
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

static void multiplayer_update_camera_focus(ACTOR_SLOT *camera, ACTOR_SLOT *target)
{
    uint32 saved_transform[8];
    uint32 focus_x, ahead_x, target_coord, default_focus_x, focus_y, ahead_y, ahead_delta, focus_z, ahead_z, z;
    uint32 shift, focus_coord, offset, ahead_coord, delta;
    uint32 angle, matrix_words[8];
    MATRIX matrix;
    VECTOR scale, translation, rotated_focus;
    SVECTOR yaw_rot, focus_offset, ahead_offset;
    sint32 sdk_flags;
    MATRIX *body;
    FUNCTION_MARKER(0x8004819C, "LEVEL2P.BIN");
    ACTOR_CAMERA *tracking = &camera->camera;
    if (tracking->mode & 0x1800)
    {
        if (tracking->mode & 0x800)
            body = &camera->matrix;
        else
            body = &target->body_matrix;
        SetRotMatrix(body);
        SetTransMatrix(body);
        z = (sint32)(sint16)(tracking->focus_offset.wrap.z >> 16);
        xport_gte_write_data(0, ((uint32)(sint32)(sint16)(tracking->focus_offset.wrap.x >> 16)) & 0xFFFF | ((uint32)(sint32)(sint16)(tracking->focus_offset.wrap.y >> 16)) << 16);
        /* input high half is ignored by VZ0 */
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        focus_x = xport_gte_read_data(25);
        focus_y = xport_gte_read_data(26);
        focus_z = xport_gte_read_data(27);
        tracking->focus.wrap.x = focus_x << 16;
        tracking->focus.wrap.y = focus_y << 16;
        tracking->focus.wrap.z = focus_z << 16;
        tracking->focus_height = (sint32)(sint16)focus_y;
        z = (sint32)(sint16)(tracking->ahead_offset.wrap.z >> 16);
        xport_gte_write_data(0, ((uint32)(sint32)(sint16)(tracking->ahead_offset.wrap.x >> 16)) & 0xFFFF | ((uint32)(sint32)(sint16)(tracking->ahead_offset.wrap.y >> 16)) << 16);
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        ahead_x = xport_gte_read_data(25);
        ahead_y = xport_gte_read_data(26);
        ahead_z = xport_gte_read_data(27);
        tracking->ahead.wrap.x = ahead_x << 16;
        tracking->ahead.wrap.y = ahead_y << 16;
        tracking->ahead.wrap.z = ahead_z << 16;
        return;
    }
    if (tracking->mode & 0x480)
    {
        memset(&translation, 0, sizeof(translation));
        focus_offset.vx = (sint16)(tracking->focus_offset.wrap.x >> 16);
        focus_offset.vy = 0;
        focus_offset.vz = (sint16)(tracking->focus_offset.wrap.z >> 16);
        focus_offset.pad = 0;
        ahead_offset.vx = (sint16)(tracking->ahead_offset.wrap.x >> 16);
        ahead_offset.vy = 0;
        ahead_offset.vz = (sint16)(tracking->ahead_offset.wrap.z >> 16);
        ahead_offset.pad = 0;
        tracking->focus_yaw = target->player.sight.yaw;
        memset(&matrix, 0, sizeof(matrix));
        matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 0x1000;
        RotMatrixY((sint32)((uint32)(sint32)(sint16)(tracking->focus_yaw >> 16)), &matrix);
        TransMatrix(&matrix, &translation);
        memcpy(matrix_words, &matrix, sizeof(matrix_words));
        camera_push_matrix(matrix_words, saved_transform);
        RotTransSV(&focus_offset, &focus_offset, &sdk_flags);
        RotTransSV(&ahead_offset, &ahead_offset, &sdk_flags);
        camera_pop_matrix(saved_transform);
        tracking->focus.wrap.x = target->motion.pos.wrap.x + ((uint32)(uint16)focus_offset.vx << 16);
        tracking->focus.wrap.z = target->motion.pos.wrap.z + ((uint32)(uint16)focus_offset.vz << 16);

        tracking->focus.wrap.y = target->motion.pos.wrap.y + tracking->focus_offset.wrap.y;
        tracking->ahead.wrap.x = target->motion.pos.wrap.x + ((uint32)(uint16)ahead_offset.vx << 16);
        tracking->ahead.wrap.z = target->motion.pos.wrap.z + ((uint32)(uint16)ahead_offset.vz << 16);
        tracking->ahead.wrap.y = target->motion.pos.wrap.y + (tracking->eye_height << 16);
        return;
    }
    if (tracking->mode & 0x10)
    {
        shift = (uint32)(sint32)(sint16)tracking->focus_shift & 31;
        tracking->focus.wrap.x += (uint32)((sint32)(target->motion.pos.wrap.x + tracking->focus_offset.wrap.x - tracking->focus.wrap.x) >> shift);

        tracking->focus.wrap.y += (uint32)((sint32)(target->motion.pos.wrap.y + tracking->focus_offset.wrap.y - tracking->focus.wrap.y) >> shift);

        tracking->focus.wrap.z += (uint32)((sint32)(target->motion.pos.wrap.z + tracking->focus_offset.wrap.z - tracking->focus.wrap.z) >> shift);
        for (offset = 0; offset < 12; offset += 4)
        {
            target_coord = target->motion.pos.axis[offset / 4];
            ahead_delta = tracking->ahead_offset.axis[offset / 4];
            focus_coord = tracking->focus.axis[offset / 4];
            shift = (uint32)(sint32)(sint16)tracking->focus_shift & 31;
            ahead_coord = tracking->ahead.axis[offset / 4];
            tracking->ahead.axis[offset / 4] = ahead_coord + ((sint32)(target_coord + ahead_delta - focus_coord) >> shift);
        }
        return;
    }
    if (tracking->mode & 8)
    {
        delta = tracking->focus_target.wrap.y - tracking->focus_offset.wrap.y;
        tracking->focus.wrap.x += ((uint32)((sint32)(tracking->focus_target.wrap.x - tracking->focus_offset.wrap.x) >> ((uint32)(sint32)(sint16)tracking->focus_shift & 31)));

        delta = (sint32)delta >> ((uint32)(sint32)(sint16)tracking->focus_shift & 31);
        tracking->focus.wrap.y += delta;

        delta = tracking->ahead_target.wrap.x - tracking->focus_offset.wrap.x;
        tracking->focus.wrap.z += ((uint32)((sint32)(tracking->focus_target.wrap.z - tracking->focus_offset.wrap.z) >> ((uint32)(sint32)(sint16)tracking->focus_shift & 31)));

        delta = (sint32)delta >> ((uint32)(sint32)(sint16)tracking->focus_shift & 31);
        tracking->ahead.wrap.x += delta;

        tracking->ahead.wrap.y += ((uint32)((sint32)(tracking->ahead_target.wrap.y - tracking->focus_offset.wrap.y) >> ((uint32)(sint32)(sint16)tracking->focus_shift & 31)));
        tracking->ahead.wrap.z += (uint32)((sint32)(tracking->ahead_target.wrap.z - tracking->focus_offset.wrap.z) >> ((uint32)(sint32)(sint16)tracking->focus_shift & 31));
        return;
    }
    if (!(tracking->mode & 0x120))
        return;
    memset(&yaw_rot, 0, sizeof(yaw_rot));
    memset(&translation, 0, sizeof(translation));
    scale = (VECTOR){4096, 4096, 4096, 0};
    focus_offset.vx = (sint16)(tracking->focus_offset.wrap.x >> 16);
    focus_offset.vy = (sint16)(tracking->focus_offset.wrap.y >> 16);
    focus_offset.vz = (sint16)(tracking->focus_offset.wrap.z >> 16);
    focus_offset.pad = 0;
    if (tracking->mode & 0x100)
    {
        default_focus_x = tracking->focus_default.wrap.x;
        default_focus_x *= target->motion.dir;
        angle = tracking->focus_yaw;

        tracking->focus_target.wrap.y = tracking->focus_default.wrap.y;
        tracking->focus_target.wrap.z = tracking->focus_default.wrap.z;
        tracking->focus_target.wrap.x = default_focus_x;
    }
    else
    {
        angle = tracking->focus_yaw;
    }
    delta = target->motion.rot.wrap.y - (angle + (target->motion.dir == 1 ? 0 : 0x8000000));
    while ((sint32)delta > 0x8000000)
    {
        delta -= 0x10000000;
    }
    while ((sint32)delta < -0x8000000)
    {
        delta += 0x10000000;
    }

    tracking->focus_yaw += (uint32)((sint32)delta >> (tracking->yaw_shift & 31));
    yaw_rot.vx = 0;
    angle = (sint32)(sint16)(tracking->focus_yaw >> 16);
    yaw_rot.vz = 0;
    yaw_rot.vy = (sint16)angle;
    memset(&matrix, 0, sizeof(matrix));
    RotMatrix(&yaw_rot, &matrix);
    TransMatrix(&matrix, &translation);
    ScaleMatrix(&matrix, &scale);
    memcpy(matrix_words, &matrix, sizeof(matrix_words));
    camera_push_matrix(matrix_words, saved_transform);
    RotTrans(&focus_offset, &rotated_focus, &sdk_flags);
    camera_pop_matrix(saved_transform);

    shift = (uint32)(sint32)(sint16)tracking->focus_shift & 31;
    tracking->focus.wrap.x += (uint32)((sint32)(target->motion.pos.wrap.x + ((uint32)rotated_focus.vx << 16) - tracking->focus.wrap.x) >> shift);

    tracking->focus.wrap.z += (uint32)((sint32)(target->motion.pos.wrap.z + ((uint32)rotated_focus.vz << 16) - tracking->focus.wrap.z) >> shift);

    tracking->focus.wrap.y += (uint32)((sint32)(target->motion.pos.wrap.y + ((uint32)rotated_focus.vy << 16) - tracking->focus.wrap.y) >> 1);
}

static void camera_update_yaw(ACTOR_CAMERA *tracking, ACTOR_SLOT *target)
{
    uint32 eye_x, delta;
    if (tracking->mode & 0x200)
    {
        eye_x = tracking->eye_default.wrap.x;
        eye_x *= target->motion.dir;

        tracking->eye_target.wrap.y = tracking->eye_default.wrap.y;
        tracking->eye_target.wrap.z = tracking->eye_default.wrap.z;
        tracking->eye_target.wrap.x = eye_x;
    }
    else
    {
    }
    delta = target->motion.rot.wrap.y - (tracking->eye_yaw + (target->motion.dir == 1 ? 0 : 0x8000000));
    while ((sint32)delta > 0x8000000)
    {
        delta -= 0x10000000;
    }
    while ((sint32)delta < -0x8000000)
    {
        delta += 0x10000000;
    }

    tracking->eye_yaw += (uint32)((sint32)delta >> (tracking->yaw_shift & 31));
}

static void multiplayer_update_camera_pos(ACTOR_SLOT *camera, ACTOR_SLOT *target)
{
    uint32 saved_transform[8];
    static const uint32 reset_axes[3] = {0, 2, 1};
    uint32 x, y, z, eye_x, eye_z_goal, target_y, target_x, eye_y, default_eye, eye_z, camera_x, shift, idx;
    uint32 matrix_words[8], query[3];
    MATRIX matrix;
    VECTOR translation, rotated_eye, rotated_ahead;
    SVECTOR vector, ahead_vector, axis;
    sint32 sdk_flags;
    uint32 height, vertical, pos;
    MATRIX *body;
    FUNCTION_MARKER(0x80048B98, "LEVEL2P.BIN");
    ACTOR_CAMERA *tracking = &camera->camera;
    if (tracking->mode & 0x800)
    {
        x = (sint32)(sint16)(tracking->eye_offset.wrap.x >> 16);
        y = (sint32)(sint16)(tracking->eye_offset.wrap.y >> 16);
        z = (sint32)(sint16)(tracking->eye_offset.wrap.z >> 16);
        tracking->eye_height = y;
        SetRotMatrix(&camera->matrix);
        SetTransMatrix(&camera->matrix);
        xport_gte_write_data(0, x & 0xFFFF | y << 16);
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        eye_x = xport_gte_read_data(25);
        eye_y = xport_gte_read_data(26);
        eye_z = xport_gte_read_data(27);
        tracking->eye.wrap.x = eye_x << 16;
        tracking->eye.wrap.z = eye_z << 16;
        height = camera->motion.floor_y;
        if ((sint32)((uint32)((sint32)height >> 16) - (uint32)(sint32)(sint16)eye_y) < 0x55)
            tracking->eye.wrap.y = height - 0x550000;
        else
            tracking->eye.wrap.y = eye_y << 16;
        return;
    }
    if (tracking->mode & 0x80)
        goto copy_target_with_height;
    if (tracking->mode & 0x1000)
    {
        x = (sint32)(sint16)(tracking->eye_offset.wrap.x >> 16);
        body = &target->body_matrix;
        y = (sint32)(sint16)(tracking->eye_offset.wrap.y >> 16);
        z = (sint32)(sint16)(tracking->eye_offset.wrap.z >> 16);
        tracking->eye_height = y;
        SetRotMatrix(body);
        SetTransMatrix(body);
        xport_gte_write_data(0, x & 0xFFFF | y << 16);
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        eye_x = xport_gte_read_data(25);
        eye_y = xport_gte_read_data(26);
        eye_z = xport_gte_read_data(27);
        tracking->eye.wrap.x = eye_x << 16;
        tracking->eye.wrap.y = eye_y << 16;
        tracking->eye.wrap.z = eye_z << 16;
        camera->motion.pos.wrap.x = target->motion.pos.wrap.x;
        camera->motion.pos.wrap.y = target->motion.pos.wrap.y;
        goto copy_target_z;
    }
    if (tracking->mode & 0x400)
        goto copy_target_with_height;
    if (tracking->mode & 2)
    {
        camera->motion.delta.wrap.x = (sint32)(target->motion.pos.wrap.x + tracking->eye_offset.wrap.x - camera->motion.pos.wrap.x) >> ((uint32)(sint32)(sint16)tracking->pos_shift & 31);

        camera->motion.delta.wrap.y = (sint32)(target->motion.pos.wrap.y + tracking->eye_offset.wrap.y - camera->motion.pos.wrap.y) >> ((uint32)(sint32)(sint16)tracking->pos_shift & 31);
        eye_z_goal = target->motion.pos.wrap.z;
        eye_z_goal += tracking->eye_offset.wrap.z;
        goto write_vel_z;
    }
    if (tracking->mode & 1)
    {
        camera->motion.delta.wrap.x = (sint32)(tracking->eye_target.wrap.x - camera->motion.pos.wrap.x) >> ((uint32)(sint32)(sint16)tracking->pos_shift & 31);

        camera->motion.delta.wrap.y = (sint32)(tracking->eye_target.wrap.y - camera->motion.pos.wrap.y) >> ((uint32)(sint32)(sint16)tracking->pos_shift & 31);
        eye_z_goal = tracking->eye_target.wrap.z;
        goto write_vel_z;
    }
    if (tracking->mode & 0x204)
    {
        memset(&translation, 0, sizeof(translation));
        memset(&axis, 0, sizeof(axis));
        vector.pad = ahead_vector.pad = 0;
        axis.vy = 0x1000;
        vector.vx = (sint16)(((uint32)(sint32)(sint16)(tracking->focus_offset.wrap.x >> 16)) - ((uint32)(sint32)(sint16)(tracking->eye_offset.wrap.x >> 16)));
        vector.vy = (sint16)(((uint32)(sint32)(sint16)(tracking->focus_offset.wrap.y >> 16)) - ((uint32)(sint32)(sint16)(tracking->eye_offset.wrap.y >> 16)));
        vector.vz = (sint16)(((uint32)(sint32)(sint16)(tracking->focus_offset.wrap.z >> 16)) - ((uint32)(sint32)(sint16)(tracking->eye_offset.wrap.z >> 16)));
        xport_gte_write_control(0, axis.vx);
        xport_gte_write_control(2, axis.vy);
        xport_gte_write_control(4, axis.vz);
        xport_gte_write_data(9, vector.vx);
        xport_gte_write_data(10, vector.vy);
        xport_gte_write_data(11, vector.vz);
        xport_gte_execute(0x178000C);
        ahead_vector.vx = (sint16)xport_gte_read_data(9);
        ahead_vector.vy = (sint16)xport_gte_read_data(10);
        ahead_vector.vz = (sint16)xport_gte_read_data(11);
        ahead_vector.vy = (sint16)(tracking->eye_offset.wrap.y >> 16);
        vector.vx = (sint16)(tracking->eye_offset.wrap.x >> 16);
        vector.vy = (sint16)(tracking->eye_offset.wrap.y >> 16);
        vector.vz = (sint16)(tracking->eye_offset.wrap.z >> 16);
        camera_update_yaw(tracking, target);
        memset(&matrix, 0, sizeof(matrix));
        matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 0x1000;
        RotMatrixY((sint32)((uint32)(sint32)(sint16)(tracking->eye_yaw >> 16)), &matrix);
        TransMatrix(&matrix, &translation);
        memcpy(matrix_words, &matrix, sizeof(matrix_words));
        camera_push_matrix(matrix_words, saved_transform);
        RotTrans(&vector, &rotated_eye, &sdk_flags);
        RotTrans(&ahead_vector, &rotated_ahead, &sdk_flags);
        camera_pop_matrix(saved_transform);

        multiplayer_set_camera_pos(camera, target->motion.pos.wrap.x + ((uint32)rotated_eye.vx << 16), target->motion.pos.wrap.y + tracking->eye_offset.wrap.y, target->motion.pos.wrap.z + ((uint32)rotated_eye.vz << 16));
        tracking->ahead.wrap.x = target->motion.pos.wrap.x + ((uint32)rotated_ahead.vx << 16);
        tracking->ahead.wrap.y = camera->motion.pos.wrap.y;
        tracking->ahead.wrap.z = target->motion.pos.wrap.z + ((uint32)rotated_ahead.vz << 16);
        return;
    }
    if (!(tracking->mode & 0x40))
        return;
    memset(&translation, 0, sizeof(translation));
    vector.pad = 0;
    x = (sint32)(target->motion.pos.wrap.x - target->motion.frame_pos.wrap.x) >> 16;
    if ((sint32)x < 0)
        x = 0 - x;
    z = (sint32)(target->motion.pos.wrap.z - target->motion.frame_pos.wrap.z) >> 16;
    if ((sint32)z < 0)
        z = 0 - z;
    if ((sint32)(x + z) >= 0x15)
    {
        for (idx = 0; idx < 3; ++idx)
        {
            default_eye = tracking->eye_default.axis[reset_axes[idx]];
            if (tracking->eye_target.axis[reset_axes[idx]] != default_eye)
                tracking->eye_target.axis[reset_axes[idx]] = default_eye;
        }
    }

    vector.vx = (sint16)(((sint16)(tracking->eye_offset.wrap.x >> 16)) + (uint32)tracking->offset.wrap.x);

    vertical = target->motion.frame_pos.wrap.y - target->motion.pos.wrap.y;
    vector.vy = (sint16)(((sint16)(tracking->eye_offset.wrap.y >> 16)) + (uint32)tracking->offset.wrap.y);

    vertical = (sint32)vertical >> 16;
    vector.vz = (sint16)(((sint16)(tracking->eye_offset.wrap.z >> 16)) + (uint32)tracking->offset.wrap.z);
    if ((sint32)vertical < 0)
        vertical = 0 - vertical;
    camera_update_yaw(tracking, target);
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 0x1000;
    RotMatrixY((sint32)((uint32)(sint32)(sint16)(tracking->eye_yaw >> 16)), &matrix);
    TransMatrix(&matrix, &translation);
    memcpy(matrix_words, &matrix, sizeof(matrix_words));
    camera_push_matrix(matrix_words, saved_transform);
    RotTrans(&vector, &rotated_eye, &sdk_flags);
    camera_pop_matrix(saved_transform);
    query[0] = target->motion.pos.wrap.x + ((uint32)rotated_eye.vx << 16);
    query[1] = target->motion.pos.wrap.y + tracking->eye_target.wrap.y;
    query[2] = target->motion.pos.wrap.z + ((uint32)rotated_eye.vz << 16);
    height = multiplayer_query_floor(query, NULL, 1, NULL, 0, 0) - 0x100;
    tracking->floor_y = (uint16)height;
    if ((sint32)(height << 16) < (sint32)((((uint32)(sint32)(sint16)(camera->motion.pos.wrap.y >> 16)) - 0x100) << 16))
    {
        tracking->floor_y = tracking->prev_floor_y;
    }

    if ((sint32)(((uint32)(sint32)(sint16)(camera->motion.pos.wrap.y >> 16)) - ((uint32)(sint32)(sint16)tracking->floor_y)) < 0x40)
        tracking->floor_y = (uint16)(tracking->floor_y - 0x40);
    target_y = (sint32)((sint16)(target->motion.pos.wrap.y >> 16));
    if ((sint16)(target_y + 0x200) < (sint32)((uint32)(sint32)(sint16)tracking->floor_y))
        tracking->floor_y = (uint16)target_y;
    tracking->prev_floor_y = tracking->floor_y;
    if (camera->frame_flags & 0x10000)
    {
        target_x = target->motion.pos.wrap.x;
        shift = (uint32)(sint32)(sint16)tracking->pos_shift & 31;
        camera_x = camera->motion.pos.wrap.x;
        camera->motion.delta.wrap.y = 0;
        camera->motion.delta.wrap.x = (sint32)(target_x + ((uint32)rotated_eye.vx << 16) - camera_x) >> shift;

        camera->motion.delta.wrap.z = (sint32)(target->motion.pos.wrap.z + ((uint32)rotated_eye.vz << 16) - camera->motion.pos.wrap.z) >> ((uint32)(sint32)(sint16)tracking->pos_shift & 31);
        pos = camera->motion.pos.wrap.x;
        pos += (uint32)((sint32)camera->motion.delta.wrap.x >> ((uint32)(sint32)(sint16)tracking->height_shift & 31));
        camera->motion.pos.wrap.x = pos;
        camera->motion.pos.wrap.z += (uint32)((sint32)camera->motion.delta.wrap.z >> ((uint32)(sint32)(sint16)tracking->height_shift & 31));
        camera->frame_flags &= 0xFFFEFFFF;

        return;
    }

    camera->motion.delta.wrap.x = (sint32)(target->motion.pos.wrap.x + ((uint32)rotated_eye.vx << 16) - camera->motion.pos.wrap.x) >> ((uint32)(sint32)(sint16)tracking->pos_shift & 31);

    camera->motion.delta.wrap.y = (uint32)((sint32)(((((uint32)(sint32)(sint16)tracking->floor_y) + (uint32)rotated_eye.vy) << 16) - camera->motion.pos.wrap.y + tracking->eye_target.wrap.y) >> ((uint32)(sint32)(sint16)tracking->pos_shift & 31)) + (((uint32)(sint32)(sint16)tracking->offset.wrap.y) << 16) - (vertical << 16);
    eye_z_goal = target->motion.pos.wrap.z + ((uint32)rotated_eye.vz << 16);
write_vel_z:;
    camera->motion.delta.wrap.z = (sint32)(eye_z_goal - camera->motion.pos.wrap.z) >> ((uint32)(sint32)(sint16)tracking->pos_shift & 31);
    return;
copy_target_with_height:;
    camera->motion.pos.wrap.x = target->motion.pos.wrap.x;

    camera->motion.pos.wrap.y = target->motion.pos.wrap.y + (tracking->eye_height << 16);
copy_target_z:;
    camera->motion.pos.wrap.z = target->motion.pos.wrap.z;
}

static void multiplayer_update_camera(uint32 owner)
{
    uint32 related;
    FUNCTION_MARKER(0x80047BA0, "LEVEL2P.BIN");
    ACTOR_SLOT *camera = registered_actor_slot(owner);
    ACTOR_CAMERA *tracking = &camera->camera;
    related = resolve_actor_handle(tracking->target_handle);
    if (related)
    {
        if (tracking->mode & 0x800)
        {
            if (!camera->playback.present || !camera->playback.material)
                tracking->mode = tracking->mode & 0xFFFFF7FF | 0x400;
            else
            {
                if (!level_pause.active)
                {
                    multiplayer_check_anim_conditions(owner);
                    multiplayer_update_anim_streams(owner);
                }
                related = resolve_actor_handle(tracking->target_handle);
                /* original resolves A1 even though the pose callee ignores it */
                (void)related;
                multiplayer_track_camera_joint(camera);
            }
        }
        else if (tracking->mode & 0x1000)
        {
            related = resolve_actor_handle(tracking->target_handle);
            multiplayer_track_body_camera(tracking, registered_actor_slot(related));
        }
        multiplayer_blend_camera_offsets(tracking);
        related = resolve_actor_handle(tracking->target_handle);
        multiplayer_update_camera_focus(camera, registered_actor_slot(related));
        related = resolve_actor_handle(tracking->target_handle);
        multiplayer_update_camera_pos(camera, registered_actor_slot(related));
    }
    if ((sint16)tracking->shake_ticks <= 0)
        return;

    camera->motion.pos.wrap.y += ((uint32)(sint32)(sint16)tracking->shake) << 16;

    tracking->focus.wrap.y += ((uint32)(sint32)(sint16)tracking->shake) << 16;
    tracking->ahead.wrap.y += ((uint32)(sint32)(sint16)tracking->shake) << 16;
    tracking->shake = (uint16)(0 - (uint32)(((sint16)(uint32)tracking->shake) >> 1));
    tracking->shake_ticks = (uint16)(tracking->shake_ticks - 1);
}

void multiplayer_bind_camera_target(uint32 owner, uint32 target, const uint32 focus_offset[3])
{
    uint32 prev_target, has_target;
    FUNCTION_MARKER(0x800497AC, "LEVEL2P.BIN");
    ACTOR_SLOT *slot = registered_actor_slot(owner);
    if (!target)
        runtime_error("Missing player at camera setup", owner);
    prev_target = resolve_actor_handle(slot->camera.target_handle);
    has_target = resolve_actor_handle(slot->camera.target_handle);
    if (has_target && registered_actor_slot(prev_target)->flags & 1)
        multiplayer_clear_actor_handle(&registered_actor_slot(prev_target)->view_handle);
    multiplayer_copy_actor_handle(&slot->camera.target_handle, target);
    if (focus_offset)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            slot->camera.focus_offset.axis[axis] = focus_offset[axis];
        }
    }
    if (registered_actor_slot(target)->flags & 1)
    {
        multiplayer_copy_actor_handle(&registered_actor_slot(target)->view_handle, owner);
    }
}

static void multiplayer_build_view_matrix(uint32 owner)
{
    VECTOR difference = {0}, forward = {0}, right = {0}, up = {0, 4096, 0, 0};
    VECTOR relative = {0}, reference = {0}, negative = {0}, translated = {0};
    uint32 components[3], axis, product;
    FUNCTION_MARKER(0x800498D0, "LEVEL2P.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(owner)->camera;
    CAMERA_VIEW *view = &tracking->view;
    difference.vx = view->focus.wrap.x - view->eye.wrap.x;
    difference.vy = view->focus.wrap.y - view->eye.wrap.y;
    difference.vz = view->focus.wrap.z - view->eye.wrap.z;
    relative.vx = ((uint32)(sint16)(tracking->ahead.wrap.x >> 16)) - view->eye.wrap.x;
    relative.vy = ((uint32)(sint16)(tracking->ahead.wrap.y >> 16)) - view->eye.wrap.y;
    relative.vz = ((uint32)(sint16)(tracking->ahead.wrap.z >> 16)) - view->eye.wrap.z;
    game_bind_normalization();
    VectorNormal(&relative, &reference);
    VectorNormal(&difference, &forward);
    OuterProduct12(&forward, &reference, &up);
    OuterProduct12(&up, &forward, &right);
    view->matrix.m[0][0] = (sint16)((uint32)right.vx << 1);
    view->matrix.m[0][1] = (sint16)((uint32)right.vy << 1);
    view->matrix.m[0][2] = (sint16)((uint32)right.vz << 1);
    components[0] = up.vx;
    components[1] = up.vy;
    components[2] = up.vz;
    for (axis = 0; axis < 3; ++axis)
    {
        product = components[axis] * 5;
        if ((sint32)product < 0)
            product += 7;
        product = (uint32)((sint32)product >> 3) << 1;
        view->matrix.m[1][axis] = (sint16)product;
    }
    view->matrix.m[2][0] = (sint16)((uint32)forward.vx << 1);
    view->matrix.m[2][1] = (sint16)((uint32)forward.vy << 1);
    view->matrix.t[0] = 0;
    view->matrix.t[1] = 0;
    view->matrix.t[2] = 0;
    view->matrix.m[2][2] = (sint16)((uint32)forward.vz << 1);
    if (!(tracking->mode & 0x1800) && (tracking->mode & 0x480))
        modern_camera(resolve_actor_handle(tracking->target_handle), &view->matrix);
    negative.vx = 0 - view->eye.wrap.x;
    negative.vy = 0 - view->eye.wrap.y;
    negative.vz = 0 - view->eye.wrap.z;
    ApplyMatrixLV(&view->matrix, &negative, &translated);
    view->matrix.t[0] = translated.vx;
    view->matrix.t[1] = translated.vy;
    view->matrix.t[2] = translated.vz;
}

void multiplayer_update_view_matrix(uint32 object)
{
    CAMERA_VIEW *view;
    uint32 src, eye_coord, focus_coord, far_depth, proj, target_handle, target, idx;
    VIEW_FRUSTUM *frustum;
    uint32 pos[3], focus[3], ahead[3];
    FUNCTION_MARKER(0x80049B20, "LEVEL2P.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(object)->camera;
    src = tracking->mode & 0x1800;
    view = &tracking->view;
    for (idx = 0; idx < 3; ++idx)
    {
        eye_coord = src ? (uint32)(sint32)(sint16)(tracking->eye.axis[idx] >> 16) : (uint32)(sint32)(sint16)(registered_actor_slot(object)->motion.pos.axis[idx] >> 16);
        view->eye.axis[idx] = eye_coord;
    }
    for (idx = 0; idx < 3; ++idx)
    {
        focus_coord = (sint32)(sint16)(tracking->focus.axis[idx] >> 16);
        view->focus.axis[idx] = focus_coord;
    }
    view->roll = ((sint32)(sint16)(tracking->roll >> 16));
    multiplayer_build_view_matrix(object);
    if (tracking->mode & 0x1800)
    {
        pos[0] = tracking->eye.wrap.x;
        pos[1] = tracking->eye.wrap.y;
        pos[2] = tracking->eye.wrap.z;
    }
    else
    {
        memcpy(pos, registered_actor_slot(object)->motion.pos.axis, sizeof(pos));
    }
    focus[0] = tracking->focus.wrap.x;
    focus[1] = tracking->focus.wrap.y;
    focus[2] = tracking->focus.wrap.z;
    ahead[0] = tracking->ahead.wrap.x;
    ahead[1] = tracking->ahead.wrap.y;
    ahead[2] = tracking->ahead.wrap.z;
    frustum = registered_actor_slot(object)->frustum;
    frustum->focus.wrap.x = focus[0];
    frustum->focus.wrap.y = focus[1];
    frustum->focus.wrap.z = focus[2];
    frustum = registered_actor_slot(object)->frustum;
    frustum->pos.wrap.x = pos[0];
    frustum->pos.wrap.y = pos[1];
    frustum->pos.wrap.z = pos[2];
    frustum = registered_actor_slot(object)->frustum;
    frustum->ahead.wrap.x = ahead[0];
    frustum->ahead.wrap.y = ahead[1];
    frustum->ahead.wrap.z = ahead[2];
    far_depth = registered_actor_slot(object)->camera.far_depth;
    frustum = registered_actor_slot(object)->frustum;
    frustum->far_depth = far_depth << 16;
    target_handle = registered_actor_slot(object)->camera.target_handle;
    target = resolve_actor_handle(target_handle);
    proj = registered_actor_slot(target)->player.proj;
    frustum = registered_actor_slot(object)->frustum;
    frustum->proj = proj << 16;
    frustum = registered_actor_slot(object)->frustum;
    multiplayer_update_frustum(frustum);
}

static void multiplayer_set_camera_pos(ACTOR_SLOT *camera, uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x800684D4, "LEVEL2P.BIN");
    camera->motion.pos.wrap.x = x;
    camera->motion.pos.wrap.y = y;
    camera->motion.pos.wrap.z = z;
}
