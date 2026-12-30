#include "level_camera.h"

#include <string.h>

#include "actors.h"
#include "controls.h"
#include "diagnostics.h"
#include "geometry.h"
#include "heap.h"
#include "hud.h"
#include "level_actors.h"
#include "level_collision.h"
#include "level_contacts.h"
#include "level_display.h"
#include "level_models.h"
#include "level_terrain.h"
#include "models.h"
#include "regions.h"
#include "render.h"

static void level_update_joint_positions(uint32 object);

void level_shake_camera(uint32 camera, uint32 amplitude, uint32 duration)
{
    FUNCTION_MARKER(0x80046C50, "LEVEL.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(camera)->camera;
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

static void level_track_camera_joint(ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x80046EB4, "LEVEL.BIN");
    const SCENE_MATERIAL *material = actor->playback.material;
    track_joint_camera(&actor->camera, &actor->playback, material->anchor_bones[0], material->anchor_offsets);
}

static void level_destroy_camera(uint32 owner)
{
    VIEW_FRUSTUM *frustum;
    FUNCTION_MARKER(0x800475C4, "LEVEL.BIN");
    frustum = registered_actor_slot(owner)->frustum;
    if (frustum)
        level_destroy_frustum(frustum, 3);
    level_release_model_actor(owner);
}

uint32 level_camera_touch(uint32 object, uint32 other)
{
    SVECTOR n;
    FUNCTION_MARKER(0x800476C4, "LEVEL.BIN");
    return level_test_convex_contact(object, other, &n, 0) != 0;
}

static void level_set_camera_pos(ACTOR_SLOT *camera, uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x8006D2D4, "LEVEL.BIN");
    camera->motion.pos.wrap.x = x;
    camera->motion.pos.wrap.y = y;
    camera->motion.pos.wrap.z = z;
}

uint32 level_camera_events(uint32 object, uint32 flags)
{
    uint32 object_flags;

    FUNCTION_MARKER(0x800476E8, "LEVEL.BIN");
    if (flags & 1)
    {
        object_flags = registered_actor_slot(object)->frame_flags;
        registered_actor_slot(object)->motion.speed = 0;
        registered_actor_slot(object)->frame_flags = object_flags | 2;
    }
    return 0;
}

uint32 level_create_camera(VIEW_FRUSTUM *frustum)
{
    sint32 material_idx, anim;
    uint32 object, has_playback, roles;
    FUNCTION_MARKER(0x8004787C, "LEVEL.BIN");
    material_idx = level_find_material(0xCBE42983);
    if (material_idx <= 0)
    {
        object = level_allocate_actor(0, 0x120, 0xFFFFFFFF, 0, 0, 0, 0, 0);
        if (!object)
            return 0;
        roles = registered_actor_slot(object)->roles;
        registered_actor_slot(object)->draw = NULL;
        registered_actor_slot(object)->roles = roles | 0x200;
    }
    else
    {
        SCENE_MATERIAL *camera_material = level_material_at(material_idx);
        object = level_allocate_actor(1, 0x120, 0xCBE42983, 0x157, 0, 5, 0, camera_material);
        if (!object)
            return 0;
        roles = registered_actor_slot(object)->roles;
        has_playback = registered_actor_slot(object)->playback.present;
        registered_actor_slot(object)->roles = roles | 0x200;
        if (!has_playback || !registered_actor_slot(object)->playback.material)
            registered_actor_slot(object)->draw = NULL;
        else
        {
            level_build_actor_matrix(object);
            anim = registered_actor_slot(object)->playback.material->initial_anim;
            if (anim >= 0)
            {
                level_start_anim_stream(object, anim, 1, 0);
                level_update_anim_streams(object);
            }
            registered_actor_slot(object)->draw = level_update_joint_positions;
        }
    }
    frustum->heap_reservation = game_allocate_with_retry(0xF0);
    registered_actor_slot(object)->frustum = level_initialize_frustum(frustum);
    level_reset_camera(object);
    return object;
}

static void level_build_view_matrix(uint32 object)
{
    VECTOR difference = {0}, forward = {0}, right = {0}, up = {0, 4096, 0, 0};
    VECTOR relative = {0}, reference = {0}, negative = {0}, translated = {0};
    uint32 components[3], axis, product;
    FUNCTION_MARKER(0x80048EEC, "LEVEL.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(object)->camera;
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

void level_update_view_matrix(uint32 object)
{
    CAMERA_VIEW *view;
    uint32 src, eye_coord, focus_coord, far_depth, proj, target_handle, target, idx;
    VIEW_FRUSTUM *frustum;
    uint32 pos[3], focus[3], ahead[3];
    FUNCTION_MARKER(0x8004913C, "LEVEL.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(object)->camera;
    src = tracking->mode & 0x1800;
    MATRIXF mounted;
    if (!src && (tracking->mode & 0x480) && mounted_view(resolve_actor_handle(tracking->target_handle), &mounted))
    {
        for (idx = 0; idx < 3; ++idx)
        {
            uint32 eye = (uint32)(sint32)(mounted.t[idx] * 65536.0f);
            registered_actor_slot(object)->motion.pos.axis[idx] = eye;
            tracking->focus.axis[idx] = eye + (uint32)(sint32)(mounted.m[2][idx] * (200.0f * 65536.0f));
            tracking->ahead.axis[idx] = eye + (uint32)(sint32)(mounted.m[0][idx] * (200.0f * 65536.0f));
        }
    }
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
    level_build_view_matrix(object);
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
    level_update_frustum(frustum);
}

static void level_update_camera_pos(ACTOR_SLOT *camera, ACTOR_SLOT *target)
{
    uint32 saved_transform[8];
    uint32 flags, saved_control, target_x, restored_control, x, y, z, desired, camera_coord, camera_x, shift;
    uint32 idx, delta, adjusted;
    sint32 distance, vertical = 0, coord, target_y, sdk_flags;
    SVECTOR input = {0}, cross = {0};
    VECTOR zero = {0}, rotated_eye, rotated_cross;
    uint32 point[3];
    MATRIX matrix;
    sint32 cross_mode;
    FUNCTION_MARKER(0x800482A4, "LEVEL.BIN");
    ACTOR_CAMERA *tracking = &camera->camera;
    flags = tracking->mode;
    if (flags & 0x800)
    {
        input.vx = (sint16)(tracking->eye_offset.wrap.x >> 16);
        input.vy = (sint16)(tracking->eye_offset.wrap.y >> 16);
        input.vz = (sint16)(tracking->eye_offset.wrap.z >> 16);
        tracking->eye_height = input.vy;
        SetRotMatrix(&camera->matrix);
        SetTransMatrix(&camera->matrix);
        xport_gte_write_data(0, (uint16)input.vx | (uint32)(uint16)input.vy << 16);
        xport_gte_write_data(1, input.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        tracking->eye.wrap.x = x << 16;
        tracking->eye.wrap.z = z << 16;
        tracking->eye.wrap.y = (sint32)((uint32)((sint32)camera->motion.floor_y >> 16) - (uint32)(sint32)((sint16)y)) < 85 ? camera->motion.floor_y - 0x550000 : y << 16;
        return;
    }
    if (flags & 0x80)
    {
        camera->motion.pos.wrap.x = target->motion.pos.wrap.x;

        camera->motion.pos.wrap.y = target->motion.pos.wrap.y + (tracking->eye_height << 16);
        camera->motion.pos.wrap.z = target->motion.pos.wrap.z;
        return;
    }
    if (flags & 3)
    {
        for (idx = 0; idx < 3; ++idx)
        {
            if (flags & 2)
            {
                desired = target->motion.pos.axis[idx] + tracking->eye_offset.axis[idx];
            }
            else
                desired = tracking->eye_target.axis[idx];
            camera_coord = camera->motion.pos.axis[idx];
            shift = (uint32)(sint16)tracking->pos_shift & 31;
            camera->motion.delta.axis[idx] = (sint32)(desired - camera_coord) >> shift;
        }
        return;
    }
    cross_mode = (flags & 0x204) != 0;
    if (cross_mode)
    {
        input.vx = (sint16)(((sint16)(tracking->focus_offset.wrap.x >> 16)) - ((sint16)(tracking->eye_offset.wrap.x >> 16)));

        input.vy = (sint16)(((sint16)(tracking->focus_offset.wrap.y >> 16)) - ((sint16)(tracking->eye_offset.wrap.y >> 16)));

        input.vz = (sint16)(((sint16)(tracking->focus_offset.wrap.z >> 16)) - ((sint16)(tracking->eye_offset.wrap.z >> 16)));
        xport_gte_write_control(0, 0);
        xport_gte_write_control(2, 0x1000);
        xport_gte_write_control(4, 0);
        xport_gte_write_data(9, input.vx);
        xport_gte_write_data(10, input.vy);
        xport_gte_write_data(11, input.vz);
        xport_gte_execute(0x178000C);
        x = xport_gte_read_data(9);
        y = xport_gte_read_data(10);
        z = xport_gte_read_data(11);
        cross.vx = (sint16)x;
        cross.vy = (sint16)y;
        cross.vz = (sint16)z;
        cross.vy = (sint16)(tracking->eye_offset.wrap.y >> 16);
        input.vx = (sint16)(tracking->eye_offset.wrap.x >> 16);
        input.vy = (sint16)(tracking->eye_offset.wrap.y >> 16);
        input.vz = (sint16)(tracking->eye_offset.wrap.z >> 16);
    }
    else
    {
        if (!(flags & 0x40))
            return;
        distance = (sint32)(target->motion.pos.wrap.x - target->motion.frame_pos.wrap.x) >> 16;
        if (distance < 0)
            distance = -distance;
        coord = (sint32)(target->motion.pos.wrap.z - target->motion.frame_pos.wrap.z) >> 16;
        if (coord < 0)
            coord = -coord;
        if (distance + coord > 20)
        {
            if (tracking->eye_target.wrap.x != tracking->eye_default.wrap.x)
                tracking->eye_target.wrap.x = tracking->eye_default.wrap.x;
            if (tracking->eye_target.wrap.z != tracking->eye_default.wrap.z)
                tracking->eye_target.wrap.z = tracking->eye_default.wrap.z;
            if (tracking->eye_target.wrap.y != tracking->eye_default.wrap.y)
                tracking->eye_target.wrap.y = tracking->eye_default.wrap.y;
        }

        input.vx = (sint16)(((sint16)(tracking->eye_offset.wrap.x >> 16)) + tracking->offset.wrap.x);

        input.vy = (sint16)(((sint16)(tracking->eye_offset.wrap.y >> 16)) + tracking->offset.wrap.y);

        input.vz = (sint16)(((sint16)(tracking->eye_offset.wrap.z >> 16)) + tracking->offset.wrap.z);
        vertical = (sint32)(target->motion.frame_pos.wrap.y - target->motion.pos.wrap.y) >> 16;
        if (vertical < 0)
            vertical = -vertical;
    }
    if (tracking->mode & 0x200)
    {
        desired = tracking->eye_default.wrap.x * target->motion.dir;

        tracking->eye_target.wrap.y = tracking->eye_default.wrap.y;
        tracking->eye_target.wrap.z = tracking->eye_default.wrap.z;
        tracking->eye_target.wrap.x = desired;
    }
    else
    {
    }
    delta = target->motion.rot.wrap.y - (tracking->eye_yaw + (target->motion.dir == 1 ? 0 : 0x08000000));
    while ((sint32)delta > 0x08000000)
    {
        delta -= 0x10000000;
    }
    while ((sint32)delta < -0x08000000)
    {
        delta += 0x10000000;
    }
    tracking->eye_yaw += (uint32)((sint32)delta >> (tracking->yaw_shift & 31));
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 0x1000;
    RotMatrixY((sint16)(tracking->eye_yaw >> 16), &matrix);
    TransMatrix(&matrix, &zero);
    saved_control = xport_gte_read_control(0);
    saved_transform[1] = xport_gte_read_control(1);
    saved_transform[0] = saved_control;
    saved_control = xport_gte_read_control(2);
    saved_transform[3] = xport_gte_read_control(3);
    saved_transform[2] = saved_control;
    saved_control = xport_gte_read_control(4);
    saved_transform[5] = xport_gte_read_control(5);
    saved_transform[4] = saved_control;
    saved_control = xport_gte_read_control(6);
    saved_transform[7] = xport_gte_read_control(7);
    saved_transform[6] = saved_control;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTrans(&input, &rotated_eye, &sdk_flags);
    if (cross_mode)
        RotTrans(&cross, &rotated_cross, &sdk_flags);
    restored_control = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, restored_control);
    restored_control = saved_transform[3];
    xport_gte_write_control(2, saved_transform[2]);
    xport_gte_write_control(3, restored_control);
    restored_control = saved_transform[5];
    xport_gte_write_control(4, saved_transform[4]);
    xport_gte_write_control(5, restored_control);
    restored_control = saved_transform[7];
    xport_gte_write_control(6, saved_transform[6]);
    xport_gte_write_control(7, restored_control);
    if (cross_mode)
    {
        level_set_camera_pos(camera, target->motion.pos.wrap.x + ((uint32)rotated_eye.vx << 16), target->motion.pos.wrap.y + tracking->eye_offset.wrap.y, target->motion.pos.wrap.z + ((uint32)rotated_eye.vz << 16));
        tracking->ahead.wrap.x = target->motion.pos.wrap.x + ((uint32)rotated_cross.vx << 16);
        tracking->ahead.wrap.y = camera->motion.pos.wrap.y;
        tracking->ahead.wrap.z = target->motion.pos.wrap.z + ((uint32)rotated_cross.vz << 16);
        return;
    }
    point[0] = target->motion.pos.wrap.x + ((uint32)rotated_eye.vx << 16);
    point[1] = target->motion.pos.wrap.y + tracking->eye_target.wrap.y;
    point[2] = target->motion.pos.wrap.z + ((uint32)rotated_eye.vz << 16);
    adjusted = level_query_floor(point, NULL, 1, NULL, 0, 0) - 0x100u;
    tracking->floor_y = (uint16)adjusted;
    if ((sint32)(adjusted << 16) < (sint32)((((sint16)(camera->motion.pos.wrap.y >> 16)) - 0x100u) << 16))
    {
        tracking->floor_y = tracking->prev_floor_y;
    }

    if (((sint16)(camera->motion.pos.wrap.y >> 16)) - ((sint16)tracking->floor_y) < 0x40)
        tracking->floor_y = (uint16)(tracking->floor_y - 0x40);
    target_y = ((sint16)(target->motion.pos.wrap.y >> 16));
    if ((sint16)(target_y + 0x200) < ((sint16)tracking->floor_y))
        tracking->floor_y = ((uint16)target_y);
    tracking->prev_floor_y = tracking->floor_y;
    if (camera->frame_flags & 0x10000)
    {
        target_x = target->motion.pos.wrap.x;
        shift = (uint32)(sint16)tracking->pos_shift & 31;
        camera_x = camera->motion.pos.wrap.x;
        camera->motion.delta.wrap.y = 0;
        camera->motion.delta.wrap.x = (sint32)(target_x + ((uint32)rotated_eye.vx << 16) - camera_x) >> shift;

        camera->motion.delta.wrap.z = (sint32)(target->motion.pos.wrap.z + ((uint32)rotated_eye.vz << 16) - camera->motion.pos.wrap.z) >> ((uint32)(sint16)tracking->pos_shift & 31);

        camera->motion.pos.wrap.x += (uint32)((sint32)camera->motion.delta.wrap.x >> ((uint32)(sint16)tracking->height_shift & 31));
        camera->motion.pos.wrap.z += (uint32)((sint32)camera->motion.delta.wrap.z >> ((uint32)(sint16)tracking->height_shift & 31));
        camera->frame_flags &= 0xFFFEFFFF;

        return;
    }

    camera->motion.delta.wrap.x = (sint32)(target->motion.pos.wrap.x + ((uint32)rotated_eye.vx << 16) - camera->motion.pos.wrap.x) >> ((uint32)(sint16)tracking->pos_shift & 31);

    desired = (((uint32)(sint32)((sint16)tracking->floor_y) + (uint32)rotated_eye.vy) << 16) - camera->motion.pos.wrap.y + tracking->eye_target.wrap.y;

    desired = (uint32)((sint32)desired >> ((uint32)(sint16)tracking->pos_shift & 31)) + ((uint32)(sint32)((sint16)tracking->offset.wrap.y) << 16) - ((uint32)vertical << 16);
    camera->motion.delta.wrap.y = desired;

    camera->motion.delta.wrap.z = (sint32)(target->motion.pos.wrap.z + ((uint32)rotated_eye.vz << 16) - camera->motion.pos.wrap.z) >> ((uint32)(sint16)tracking->pos_shift & 31);
}

static void level_update_camera_focus(ACTOR_SLOT *camera, ACTOR_SLOT *target)
{
    uint32 saved_transform[8];
    uint32 focus_x, ahead_x, saved_control, focus_y, ahead_y, restored_control, focus_z, ahead_z, shift, focus_coord, ahead_coord, focus_goal, ahead_delta, default_focus_x;
    uint32 idx, delta;
    SVECTOR yaw_rot = {0}, focus_offset = {0}, ahead_offset = {0};
    VECTOR zero = {0}, scale, rotated_focus;
    MATRIX matrix;
    sint32 sdk_flags;
    FUNCTION_MARKER(0x800479D8, "LEVEL.BIN");
    ACTOR_CAMERA *tracking = &camera->camera;
    if (tracking->mode & 0x800)
    {
        SetRotMatrix(&camera->matrix);
        SetTransMatrix(&camera->matrix);
        focus_offset.vx = (sint16)(tracking->focus_offset.wrap.x >> 16);
        focus_offset.vy = (sint16)(tracking->focus_offset.wrap.y >> 16);
        focus_offset.vz = (sint16)(tracking->focus_offset.wrap.z >> 16);
        xport_gte_write_data(0, (uint16)focus_offset.vx | (uint32)(uint16)focus_offset.vy << 16);
        xport_gte_write_data(1, focus_offset.vz);
        xport_gte_execute(0x480012);
        focus_x = xport_gte_read_data(25);
        focus_y = xport_gte_read_data(26);
        focus_z = xport_gte_read_data(27);
        tracking->focus.wrap.x = focus_x << 16;
        tracking->focus.wrap.y = focus_y << 16;
        ahead_offset.vx = (sint16)(tracking->ahead_offset.wrap.x >> 16);
        tracking->focus.wrap.z = focus_z << 16;
        tracking->focus_height = (sint32)(sint16)focus_y;
        ahead_offset.vy = (sint16)(tracking->ahead_offset.wrap.y >> 16);
        ahead_offset.vz = (sint16)(tracking->ahead_offset.wrap.z >> 16);
        xport_gte_write_data(0, (uint16)ahead_offset.vx | (uint32)(uint16)ahead_offset.vy << 16);
        xport_gte_write_data(1, ahead_offset.vz);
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
        focus_offset.vx = (sint16)(tracking->focus_offset.wrap.x >> 16);
        focus_offset.vy = 0;
        focus_offset.vz = (sint16)(tracking->focus_offset.wrap.z >> 16);
        ahead_offset.vx = (sint16)(tracking->ahead_offset.wrap.x >> 16);
        ahead_offset.vy = 0;
        ahead_offset.vz = (sint16)(tracking->ahead_offset.wrap.z >> 16);
        tracking->focus_yaw = target->player.sight.yaw;
        /* initialize native padding that is ignored by rt33 */
        memset(&matrix, 0, sizeof(matrix));
        matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 0x1000;
        RotMatrixY((sint16)(tracking->focus_yaw >> 16), &matrix);
        TransMatrix(&matrix, &zero);
        saved_control = xport_gte_read_control(0);
        saved_transform[1] = xport_gte_read_control(1);
        saved_transform[0] = saved_control;
        saved_control = xport_gte_read_control(2);
        saved_transform[3] = xport_gte_read_control(3);
        saved_transform[2] = saved_control;
        saved_control = xport_gte_read_control(4);
        saved_transform[5] = xport_gte_read_control(5);
        saved_transform[4] = saved_control;
        saved_control = xport_gte_read_control(6);
        saved_transform[7] = xport_gte_read_control(7);
        saved_transform[6] = saved_control;
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        RotTransSV(&focus_offset, &focus_offset, &sdk_flags);
        RotTransSV(&ahead_offset, &ahead_offset, &sdk_flags);
        restored_control = saved_transform[1];
        xport_gte_write_control(0, saved_transform[0]);
        xport_gte_write_control(1, restored_control);
        restored_control = saved_transform[3];
        xport_gte_write_control(2, saved_transform[2]);
        xport_gte_write_control(3, restored_control);
        restored_control = saved_transform[5];
        xport_gte_write_control(4, saved_transform[4]);
        xport_gte_write_control(5, restored_control);
        restored_control = saved_transform[7];
        xport_gte_write_control(6, saved_transform[6]);
        xport_gte_write_control(7, restored_control);
        tracking->focus.wrap.x = target->motion.pos.wrap.x + ((uint32)focus_offset.vx << 16);
        tracking->focus.wrap.z = target->motion.pos.wrap.z + ((uint32)focus_offset.vz << 16);

        tracking->focus.wrap.y = target->motion.pos.wrap.y + tracking->focus_offset.wrap.y;
        tracking->ahead.wrap.x = target->motion.pos.wrap.x + ((uint32)ahead_offset.vx << 16);
        tracking->ahead.wrap.z = target->motion.pos.wrap.z + ((uint32)ahead_offset.vz << 16);
        tracking->ahead.wrap.y = target->motion.pos.wrap.y + (tracking->eye_height << 16);
        return;
    }
    if (tracking->mode & 0x10)
    {
        for (idx = 0; idx < 3; ++idx)
        {
            focus_goal = target->motion.pos.axis[idx] + tracking->focus_offset.axis[idx];
            focus_coord = tracking->focus.axis[idx];
            if (!idx)
                shift = (uint32)(sint16)tracking->focus_shift & 31;
            tracking->focus.axis[idx] = focus_coord + ((sint32)(focus_goal - focus_coord) >> shift);
        }
        for (idx = 0; idx < 3; ++idx)
        {
            ahead_delta = target->motion.pos.axis[idx] + tracking->ahead_offset.axis[idx] - tracking->focus.axis[idx];
            shift = (uint32)(sint16)tracking->focus_shift & 31;
            ahead_coord = tracking->ahead.axis[idx];
            tracking->ahead.axis[idx] = ahead_coord + ((sint32)ahead_delta >> shift);
        }
        return;
    }
    if (tracking->mode & 8)
    {
        uint32 focus_step_x, focus_step_y, focus_step_z, ahead_step_x, ahead_step_y, ahead_step_z;
        uint32 new_focus_x, new_focus_y, new_focus_z, new_ahead_x, new_ahead_y;
        focus_step_x = tracking->focus_target.wrap.x;
        focus_step_x = (sint32)(focus_step_x - tracking->focus_offset.wrap.x) >> ((uint32)(sint16)tracking->focus_shift & 31);
        new_focus_x = tracking->focus.wrap.x;
        focus_step_y = tracking->focus_target.wrap.y;
        new_focus_x += focus_step_x;
        focus_step_y -= tracking->focus_offset.wrap.y;
        tracking->focus.wrap.x = new_focus_x;
        new_focus_y = tracking->focus.wrap.y;
        focus_step_y = (sint32)focus_step_y >> ((uint32)(sint16)tracking->focus_shift & 31);
        focus_step_z = tracking->focus_target.wrap.z;
        new_focus_y += focus_step_y;
        tracking->focus.wrap.y = new_focus_y;
        focus_step_z = (sint32)(focus_step_z - tracking->focus_offset.wrap.z) >> ((uint32)(sint16)tracking->focus_shift & 31);
        new_focus_z = tracking->focus.wrap.z;
        ahead_step_x = tracking->ahead_target.wrap.x;
        new_focus_z += focus_step_z;
        ahead_step_x -= tracking->focus_offset.wrap.x;
        tracking->focus.wrap.z = new_focus_z;
        new_ahead_x = tracking->ahead.wrap.x;
        ahead_step_x = (sint32)ahead_step_x >> ((uint32)(sint16)tracking->focus_shift & 31);
        ahead_step_y = tracking->ahead_target.wrap.y;
        new_ahead_x += ahead_step_x;
        tracking->ahead.wrap.x = new_ahead_x;
        ahead_step_y = (sint32)(ahead_step_y - tracking->focus_offset.wrap.y) >> ((uint32)(sint16)tracking->focus_shift & 31);
        new_ahead_y = tracking->ahead.wrap.y;
        ahead_step_z = tracking->ahead_target.wrap.z;
        new_ahead_y += ahead_step_y;
        ahead_step_z -= tracking->focus_offset.wrap.z;
        tracking->ahead.wrap.y = new_ahead_y;
        ahead_step_z = (sint32)ahead_step_z >> ((uint32)(sint16)tracking->focus_shift & 31);
        tracking->ahead.wrap.z += ahead_step_z;
        return;
    }
    if (!(tracking->mode & 0x120))
        return;
    scale = (VECTOR){4096, 4096, 4096, 0};
    focus_offset.vx = (sint16)(tracking->focus_offset.wrap.x >> 16);
    focus_offset.vy = (sint16)(tracking->focus_offset.wrap.y >> 16);
    focus_offset.vz = (sint16)(tracking->focus_offset.wrap.z >> 16);
    if (tracking->mode & 0x100)
    {
        default_focus_x = tracking->focus_default.wrap.x * target->motion.dir;

        tracking->focus_target.wrap.y = tracking->focus_default.wrap.y;
        tracking->focus_target.wrap.z = tracking->focus_default.wrap.z;
        tracking->focus_target.wrap.x = default_focus_x;
    }
    else
    {
    }
    delta = target->motion.rot.wrap.y - (tracking->focus_yaw + (target->motion.dir == 1 ? 0 : 0x08000000));
    while ((sint32)delta > 0x08000000)
    {
        delta -= 0x10000000;
    }
    while ((sint32)delta < -0x08000000)
    {
        delta += 0x10000000;
    }
    tracking->focus_yaw += (uint32)((sint32)delta >> (tracking->yaw_shift & 31));
    yaw_rot.vx = 0;
    yaw_rot.vy = (sint16)(tracking->focus_yaw >> 16);
    yaw_rot.vz = 0;
    memset(&matrix, 0, sizeof(matrix));
    RotMatrix(&yaw_rot, &matrix);
    TransMatrix(&matrix, &zero);
    ScaleMatrix(&matrix, &scale);
    saved_control = xport_gte_read_control(0);
    saved_transform[1] = xport_gte_read_control(1);
    saved_transform[0] = saved_control;
    saved_control = xport_gte_read_control(2);
    saved_transform[3] = xport_gte_read_control(3);
    saved_transform[2] = saved_control;
    saved_control = xport_gte_read_control(4);
    saved_transform[5] = xport_gte_read_control(5);
    saved_transform[4] = saved_control;
    saved_control = xport_gte_read_control(6);
    saved_transform[7] = xport_gte_read_control(7);
    saved_transform[6] = saved_control;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTrans(&focus_offset, &rotated_focus, &sdk_flags);
    restored_control = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, restored_control);
    restored_control = saved_transform[3];
    xport_gte_write_control(2, saved_transform[2]);
    xport_gte_write_control(3, restored_control);
    restored_control = saved_transform[5];
    xport_gte_write_control(4, saved_transform[4]);
    xport_gte_write_control(5, restored_control);
    restored_control = saved_transform[7];
    xport_gte_write_control(6, saved_transform[6]);
    xport_gte_write_control(7, restored_control);
    shift = (uint32)(sint16)tracking->focus_shift & 31;
    tracking->focus.wrap.x += (uint32)((sint32)(target->motion.pos.wrap.x + ((uint32)rotated_focus.vx << 16) - tracking->focus.wrap.x) >> shift);
    tracking->focus.wrap.z += (uint32)((sint32)(target->motion.pos.wrap.z + ((uint32)rotated_focus.vz << 16) - tracking->focus.wrap.z) >> shift);
    tracking->focus.wrap.y += (uint32)((sint32)(target->motion.pos.wrap.y + ((uint32)rotated_focus.vy << 16) - tracking->focus.wrap.y) >> 1);
}

static void level_blend_camera_offsets(ACTOR_CAMERA *tracking)
{
    uint32 idx, current, target, shift;
    FUNCTION_MARKER(0x80046C64, "LEVEL.BIN");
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

static void level_update_camera(uint32 object)
{
    uint32 related, focus_y, ahead_y;
    FUNCTION_MARKER(0x800473DC, "LEVEL.BIN");
    ACTOR_SLOT *camera = registered_actor_slot(object);
    ACTOR_CAMERA *tracking = &camera->camera;
    related = resolve_actor_handle(tracking->target_handle);
    if (related)
    {
        if (tracking->mode & 0x800)
        {
            if (!camera->playback.present || !camera->playback.material)
            {
                tracking->mode = tracking->mode & 0xFFFFF7FF | 0x80;
            }
            else
            {
                if (!level_pause.active)
                {
                    level_check_anim_conditions(object);
                    level_update_anim_streams(object);
                }
                related = resolve_actor_handle(tracking->target_handle);
                (void)related;
                level_track_camera_joint(camera);
            }
        }
        level_blend_camera_offsets(tracking);
        related = resolve_actor_handle(tracking->target_handle);
        level_update_camera_focus(camera, registered_actor_slot(related));
        related = resolve_actor_handle(tracking->target_handle);
        level_update_camera_pos(camera, registered_actor_slot(related));
    }
    if ((sint16)tracking->shake_ticks > 0)
    {
        camera->motion.pos.wrap.y += (uint32)(sint32)((sint16)tracking->shake) << 16;
        focus_y = tracking->focus.wrap.y;
        focus_y += (uint32)(sint32)((sint16)tracking->shake) << 16;
        ahead_y = tracking->ahead.wrap.y;
        tracking->focus.wrap.y = focus_y;
        ahead_y += (uint32)(sint32)((sint16)tracking->shake) << 16;
        tracking->ahead.wrap.y = ahead_y;
        tracking->shake = (uint16)(0u - ((sint16)tracking->shake >> 1));
        tracking->shake_ticks = (uint16)(tracking->shake_ticks - 1);
    }
}

static void level_set_camera_offset(uint32 camera, uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x80046C38, "LEVEL.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(camera)->camera;
    tracking->offset.wrap.x = (uint16)x;
    tracking->offset.wrap.y = (uint16)y;
    tracking->offset.wrap.z = (uint16)z;
}

void level_reset_camera_offsets(ACTOR_CAMERA *tracking)
{
    FUNCTION_MARKER(0x8004760C, "LEVEL.BIN");
    if (!tracking)
        runtime_error("Missing bound player camera", 0);
    tracking->eye_height = 0xFFFFFF10;
    tracking->focus_height = 0xFFFFFF12;
    tracking->focus_offset.wrap.z = 0x00C80000;
    tracking->focus_target.wrap.z = 0x00C80000;
    tracking->focus_default.wrap.z = 0x00C80000;
    tracking->ahead_offset.wrap.x = 0x00C80000;
    tracking->ahead_target.wrap.x = 0x00C80000;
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

static void level_update_joint_positions(uint32 object)
{
    MODEL_WORK work = {0};
    uint32 flags, has_playback, packet_idx, packet, limit;
    FUNCTION_MARKER(0x80046DD4, "LEVEL.BIN");
    flags = registered_actor_slot(object)->camera.mode;
    has_playback = registered_actor_slot(object)->playback.present;
    if (!(flags & 0x800) || !has_playback)
        return;
    if (!registered_actor_slot(object)->playback.material)
        return;
    if (!registered_actor_slot(object)->playback.clips)
        level_missing_clips();
    else
        level_refresh_pose_once(object);
    packet_idx = level_disp.packet_idx;
    const MESH_VERTICES *mesh = registered_actor_slot(object)->playback.mesh_vertices;
    packet = level_packet_cursor(packet_idx, &limit);
    if (packet + (mesh->count << 4) <= limit)
        level_transform_skeleton(&registered_actor_slot(object)->playback, &work);
}

void level_reset_camera(uint32 camera)
{
    uint32 flags, x, y, z, far_depth, proj;
    VIEW_FRUSTUM *frustum;
    FUNCTION_MARKER(0x8004770C, "LEVEL.BIN");
    ACTOR_CAMERA *tracking = &registered_actor_slot(camera)->camera;
    registered_actor_slot(camera)->flags = 0x20002;
    registered_actor_slot(camera)->update = level_update_camera;
    registered_actor_slot(camera)->destroy = level_destroy_camera;
    flags = registered_actor_slot(camera)->roles;
    registered_actor_slot(camera)->kind = 2;
    registered_actor_slot(camera)->col_mask = 0;
    registered_actor_slot(camera)->hit = NULL;
    registered_actor_slot(camera)->events = NULL;
    registered_actor_slot(camera)->touch = NULL;
    registered_actor_slot(camera)->motion.grounded = 0;
    registered_actor_slot(camera)->roles = flags | 0x213;
    x = registered_actor_slot(camera)->motion.pos.wrap.x;
    y = registered_actor_slot(camera)->motion.pos.wrap.y;
    z = registered_actor_slot(camera)->motion.pos.wrap.z;
    registered_actor_slot(camera)->motion.prev_pos.wrap.x = x;
    registered_actor_slot(camera)->motion.prev_pos.wrap.y = y;
    registered_actor_slot(camera)->motion.prev_pos.wrap.z = z;
    tracking->mode = 0x80;
    tracking->yaw_shift = 0;
    tracking->pos_shift = (uint16)3;
    tracking->focus_shift = (uint16)3;
    tracking->height_shift = (uint16)2;
    level_set_camera_offset(camera, 0, 0, 0);
    level_reset_camera_offsets(tracking);
    tracking->blend_shift = 0;
    registered_actor_slot(camera)->view_handle = 0;
    tracking->shake_ticks = (uint16)0;
    far_depth = level_scene.lighting.far_depth;
    if ((sint32)far_depth <= 0)
        far_depth = 0x1194;
    tracking->far_depth = far_depth;
    tracking->roll = 0;
    frustum = registered_actor_slot(camera)->frustum;
    frustum->up.wrap.x = 0;
    frustum->up.wrap.y = 0xFFFF0000;
    frustum->up.wrap.z = 0;
    frustum = registered_actor_slot(camera)->frustum;
    frustum->extent.wrap.x = 0x2000000;
    frustum->extent.wrap.y = 0x1800000;
    frustum->extent.wrap.z = 0;
    proj = level_disp.proj;
    frustum = registered_actor_slot(camera)->frustum;
    frustum->proj = proj << 16;
    far_depth = tracking->far_depth;
    frustum = registered_actor_slot(camera)->frustum;
    frustum->far_depth = far_depth << 16;
}

void level_bind_camera_target(uint32 camera, uint32 player, const uint32 focus_offset[3])
{
    uint32 prev_target, has_target;
    FUNCTION_MARKER(0x80048DC8, "LEVEL.BIN");
    ACTOR_SLOT *slot = registered_actor_slot(camera);
    if (!player)
        runtime_error("Missing player at camera setup", camera);
    prev_target = resolve_actor_handle(slot->camera.target_handle);
    has_target = resolve_actor_handle(slot->camera.target_handle);
    if (has_target && registered_actor_slot(prev_target)->flags & 1)
        level_clear_actor_handle(&registered_actor_slot(prev_target)->view_handle);
    level_copy_actor_handle(&slot->camera.target_handle, player);
    if (focus_offset)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            slot->camera.focus_offset.axis[axis] = focus_offset[axis];
        }
    }
    if (registered_actor_slot(player)->flags & 1)
    {
        level_copy_actor_handle(&registered_actor_slot(player)->view_handle, camera);
    }
}
