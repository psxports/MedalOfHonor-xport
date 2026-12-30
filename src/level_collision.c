#include "level_collision.h"

#include "psx_gte.h"

#include "actors.h"
#include "animation.h"
#include "diagnostics.h"
#include "geometry.h"
#include "level_body.h"
#include "level_contacts.h"
#include "models.h"

static void level_disable_attack_shapes(uint32 target)
{
    uint32 idx = 0, kind, count;
    FUNCTION_MARKER(0x8004A868, "LEVEL.BIN");
    if (!(registered_actor_slot(target)->roles & 0x20000))
        return;
    if (!registered_actor_slot(target)->shape_count)
        return;
    do
    {
        kind = registered_actor_slot(target)->shapes[idx].kind;
        if (kind == 9 || kind == 5 || kind == 6)
            registered_actor_slot(target)->shapes[idx].kind = 8;
        count = registered_actor_slot(target)->shape_count;
        ++idx;
    } while ((sint32)idx < (sint32)count);
}

void level_set_box_bounds(uint32 owner, const sint16 lower[4], const sint16 upper[4], uint32 padding)
{
    FUNCTION_MARKER(0x8004A8F8, "LEVEL.BIN");
    set_actor_box_bounds(owner, lower, upper, padding);
}

static uint32 level_test_motion_planes(uint32 moving, uint32 owner, uint32 *best, SVECTOR *point, SVECTOR *n, uint32 *flags)
{
    FUNCTION_MARKER(0x8004B624, "LEVEL.BIN");
    return test_motion_planes(moving, owner, best, point, n, flags, 0x8004B0F0);
}

uint32 level_apply_part_damage(uint32 owner, uint32 idx, uint32 target, uint32 target_idx)
{
    ACTOR_SHAPE *owner_shape, *target_shape = NULL;
    uint32 kind, damage, owner_kind, target_kind;
    uint32 owner_height, target_height, forward;
    sint32 height_delta;
    sint16 owner_point[3], target_point[3];
    FUNCTION_MARKER(0x8004C1B4, "LEVEL.BIN");
    if ((sint32)idx < 0)
        return 0;
    if (idx >= ACTOR_SHAPE_LIMIT)
        runtime_error("Hit shape", idx);
    owner_shape = &registered_actor_slot(owner)->shapes[idx];
    if ((sint32)target_idx < 0)
    {
        damage = registered_actor_slot(target)->contact_damage;
    }
    else
    {
        if (target_idx >= ACTOR_SHAPE_LIMIT)
            runtime_error("Target shape", target_idx);
        target_shape = &registered_actor_slot(target)->shapes[target_idx];
        damage = 0;
        if (target_shape->kind == 9 || target_shape->kind == 5 || target_shape->kind == 6)
            damage = target_shape->damage;
    }
    kind = owner_shape->kind;
    switch (kind)
    {
        case 2:
            damage = (uint32)((sint32)damage >> 1) + (uint32)((sint32)damage >> 2);
            break;
        case 3:
            damage = (sint32)damage >> 1;
            break;
        case 4:
            damage = (sint32)damage >> 2;
            break;
        case 10:
            damage <<= 1;
            break;
        case 11:
            damage <<= 2;
            break;
        case 12:
            damage = 0x7FFFFFFF;
            break;
        default:
            break;
    }
    if ((sint32)target_idx < 0)
    {
        target_point[0] = ((sint16)(registered_actor_slot(target)->motion.frame_pos.wrap.x >> 16));
        target_point[1] = ((sint16)(registered_actor_slot(target)->motion.frame_pos.wrap.y >> 16));
        target_point[2] = ((sint16)(registered_actor_slot(target)->motion.frame_pos.wrap.z >> 16));
        owner_point[0] = (sint16)owner_shape->center.wrap.x;
        owner_point[1] = (sint16)owner_shape->center.wrap.y;
        owner_point[2] = (sint16)owner_shape->center.wrap.z;
        if (actor_faces_displacement(owner, owner_point, target_point))
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | 0x40;
        else
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | 0x20;
        level_apply_damage(owner, damage, target);
        return 1;
    }
    if (target_shape->kind == 8 || owner_shape->kind == 8)
    {
        owner_kind = registered_actor_slot(owner)->kind;
        target_kind = registered_actor_slot(target)->kind;
        if (owner_kind != 0x1B && target_kind != 0x1B)
            return 0;
    }
    target_point[0] = (sint16)target_shape->center.wrap.x;
    owner_height = registered_actor_slot(owner)->motion.pos.wrap.y;
    target_height = registered_actor_slot(target)->motion.pos.wrap.y;
    target_point[1] = (sint16)target_shape->center.wrap.y;
    target_point[2] = (sint16)target_shape->center.wrap.z;
    owner_point[0] = (sint16)owner_shape->center.wrap.x;
    owner_point[1] = (sint16)owner_shape->center.wrap.y;
    owner_point[2] = (sint16)owner_shape->center.wrap.z;
    height_delta = (sint32)(owner_height - target_height) >> 16;
    forward = actor_faces_displacement(owner, owner_point, target_point);
    kind = target_shape->kind;
    if (kind == 9 || kind == 5 || kind == 6)
    {
        registered_actor_slot(target)->frame_flags = registered_actor_slot(target)->frame_flags | 0x200000;
        kind = target_shape->kind;
        if (kind == 6)
        {
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | 0x100000 | (forward ? 0x40 : 0x20);
        }
        else if ((sint32)kind < 7)
        {
            if (kind == 5)
                registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | (forward ? 0x40 : 0x20);
        }
        else if (kind == 9)
        {
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | 0x80000 | (forward ? 0x40 : 0x20);
        }
        level_disable_attack_shapes(target);
    }
    else
    {
        if (owner_shape->kind != 9 && owner_shape->kind != 5 && owner_shape->kind != 6)
        {
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | (forward ? 0x400 : 0x200);
        }
    }
    if (height_delta > 0)
    {
        if (target_shape->kind == 9 || target_shape->kind == 5 || target_shape->kind == 6)
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | 0x80;
    }
    if (height_delta < 0)
    {
        if (target_shape->kind == 9 || target_shape->kind == 5 || target_shape->kind == 6)
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | 0x100;
    }
    if (damage)
        level_apply_damage(owner, damage, target);
    return 1;
}

uint32 level_query_motion_shapes(uint32 owner, const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output)
{
    FUNCTION_MARKER(0x8004C968, "LEVEL.BIN");
    return level_query_shape_seg(registered_actor_slot(owner)->motion.frame_pos.axis, dir, sq_len, target, shape_output);
}

uint32 level_query_shape_seg(const uint32 point[3], const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output)
{
    FUNCTION_MARKER(0x8004C76C, "LEVEL.BIN");
    return intersect_shape_seg(point, dir, sq_len, target, shape_output, 0);
}

uint32 level_intersect_planes(const SVECTOR *start, const SVECTOR *end, uint32 owner, uint32 *best, SVECTOR *point, SVECTOR *n, uint32 *flags)
{
    FUNCTION_MARKER(0x8004B0F0, "LEVEL.BIN");
    return intersect_actor_planes(start, end, owner, best, point, n, flags, 0x8004B0F0);
}

static void level_expand_col_bounds(uint32 object, const MODEL_INSTANCE *playback, MATRIX *matrix, struct ACTOR_SHAPE *shapes, uint32 count, uint32 camera_mode)
{
    uint32 idx, axis, vertex_a_idx, vertex_b_idx;
    uint32 actor, bias, quat_xy, quat_zw;
    uint32 products[3][3], radius, coord, offset_y, quat_zy, lower_bound, upper_bound;
    uint16 point[3], offset[3], rot[9];
    sint32 qx, qy, qz, qw, left_coord, right_coord, bound;
    FUNCTION_MARKER(0x8004CEE4, "LEVEL.BIN");
    count &= 0xFFFF;
    for (idx = 0; idx < count; ++idx)
    {
        if (!shapes[idx].model_instance)
            continue;
        vertex_a_idx = shapes[idx].first_vertex;
        vertex_b_idx = shapes[idx].second_vertex;
        if (vertex_a_idx == 0xFFFE)
        {
            actor = camera_mode ? player_camera(object, 0) : actors.cameras[0];
            point[0] = shapes[idx].offset.wrap.x;
            offset_y = shapes[idx].offset.wrap.y;
            bias = ((uint16)registered_actor_slot(actor)->camera.eye_height);
            point[1] = (uint16)(offset_y + bias);
            point[2] = shapes[idx].offset.wrap.z;
        }
        else if (vertex_a_idx == 0xFFFF)
        {
            point[0] = shapes[idx].offset.wrap.x;
            point[1] = shapes[idx].offset.wrap.y;
            point[2] = shapes[idx].offset.wrap.z;
        }
        else
        {
            if (playback->skeleton)
            {
                offset[0] = offset[1] = offset[2] = 0;
                if (vertex_a_idx >= MODEL_JOINT_LIMIT || vertex_b_idx >= MODEL_JOINT_LIMIT)
                    runtime_error("Invalid collision joint pair", idx);
                const MODEL_ROTATION *quat = NULL;
                if (shapes[idx].offset.wrap.x | (uint32)shapes[idx].offset.wrap.y << 16 || (sint16)shapes[idx].offset.wrap.z)
                    quat = playback->cur_pose;
                if (quat)
                {
                    quat_xy = rot_xy(quat, vertex_a_idx);
                    quat_zw = rot_zw(quat, vertex_a_idx);
                    qx = (sint16)quat_xy;
                    qy = (sint16)(quat_xy >> 16);
                    qz = (sint16)quat_zw;
                    qw = (sint16)(quat_zw >> 16);
                    xport_gte_write_control(0, (uint32)qw << 16 | (uint16)qx);
                    quat_zy = (uint32)qy << 16 | (uint16)qz;
                    xport_gte_write_control(1, quat_zy);
                    xport_gte_write_control(3, quat_zy);
                    xport_gte_write_control(2, (uint32)qw << 16 | (uint16)-qz);
                    xport_gte_write_control(4, -qx);
                    xport_gte_write_data(0, (uint32)qw << 17 | (uint16)(qx * 2));
                    xport_gte_write_data(1, 0);
                    xport_gte_execute(0x486012);
                    products[0][0] = xport_gte_read_data(25);
                    products[0][1] = xport_gte_read_data(26);
                    products[0][2] = xport_gte_read_data(27);
                    xport_gte_write_data(0, (uint16)(qy * 2));
                    xport_gte_write_data(1, qw * 2);
                    xport_gte_execute(0x486012);
                    products[1][0] = xport_gte_read_data(25);
                    products[1][1] = xport_gte_read_data(26);
                    products[1][2] = xport_gte_read_data(27);
                    xport_gte_write_data(0, (0 - ((uint32)qy << 1)) << 16);
                    xport_gte_write_data(1, qx * 2);
                    xport_gte_execute(0x486012);
                    products[2][0] = xport_gte_read_data(25);
                    products[2][1] = xport_gte_read_data(26);
                    rot[0] = (uint16)(products[0][0] - 0x1000);
                    rot[1] = (uint16)products[1][0];
                    rot[2] = (uint16)products[2][0];
                    rot[3] = (uint16)products[0][1];
                    rot[4] = (uint16)(products[1][1] - 0x1000);
                    rot[5] = (uint16)products[2][1];
                    rot[6] = (uint16)products[0][2];
                    rot[7] = (uint16)products[1][2];
                    rot[8] = (uint16)((((qw * qw) >> 12) + ((qz * qz) >> 12)) * 2 - 0x1000);
                    for (axis = 0; axis < 4; ++axis)
                    {
                        xport_gte_write_control(axis, rot[axis * 2] | (uint32)rot[axis * 2 + 1] << 16);
                    }
                    xport_gte_write_control(4, rot[8]);
                    xport_gte_write_control(5, 0);
                    xport_gte_write_control(6, 0);
                    xport_gte_write_control(7, 0);
                    xport_gte_write_data(0, shapes[idx].offset.wrap.x | (uint32)shapes[idx].offset.wrap.y << 16);
                    xport_gte_write_data(1, shapes[idx].offset.wrap.z | (uint32)shapes[idx].offset.wrap.w << 16);
                    xport_gte_execute(0x480012);
                    offset[0] = (uint16)xport_gte_read_data(25);
                    offset[1] = (uint16)xport_gte_read_data(26);
                    offset[2] = (uint16)xport_gte_read_data(27);
                }
                for (axis = 0; axis < 3; ++axis)
                {
                    left_coord = playback->joint_pos[vertex_a_idx].axis[axis];
                    right_coord = playback->joint_pos[vertex_b_idx].axis[axis];
                    point[axis] = (uint16)(offset[axis] + ((left_coord + right_coord) >> 1));
                }
            }
            else
            {
                const SCENE_MATERIAL *material = shapes[idx].model_instance->material;
                const sint16 *left = model_point(material, vertex_a_idx);
                const sint16 *right = model_point(material, vertex_b_idx);
                for (axis = 0; axis < 3; ++axis)
                {
                    left_coord = left[axis];
                    right_coord = right[axis];
                    point[axis] = (uint16)((left_coord + right_coord) >> 1);
                }
            }
            if (camera_mode)
            {
                actor = camera_mode ? player_camera(object, 0) : actors.cameras[0];
                bias = ((uint16)registered_actor_slot(actor)->camera.eye_height);
                point[1] = (uint16)(point[1] + bias);
            }
        }
        SetRotMatrix(matrix);
        SetTransMatrix(matrix);
        xport_gte_write_data(0, point[0] | (uint32)point[1] << 16);
        xport_gte_write_data(1, point[2]);
        xport_gte_execute(0x480012);
        shapes[idx].center.wrap.x = xport_gte_read_data(25);
        shapes[idx].center.wrap.y = xport_gte_read_data(26);
        shapes[idx].center.wrap.z = xport_gte_read_data(27);
        for (axis = 0; axis < 3; ++axis)
        {
            radius = (sint32)(sint16)shapes[idx].radius;
            coord = shapes[idx].center.axis[axis];
            bound = registered_actor_slot(object)->shape_bounds.lower.axis[axis];
            lower_bound = coord - radius;
            if (bound < (sint32)lower_bound)
                lower_bound = bound;
            registered_actor_slot(object)->shape_bounds.lower.axis[axis] = (sint16)lower_bound;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            radius = (sint32)(sint16)shapes[idx].radius;
            coord = shapes[idx].center.axis[axis];
            bound = registered_actor_slot(object)->shape_bounds.upper.axis[axis];
            upper_bound = coord + radius;
            if ((sint32)upper_bound <= bound)
                upper_bound = bound;
            registered_actor_slot(object)->shape_bounds.upper.axis[axis] = (sint16)upper_bound;
        }
    }
}

void level_refresh_col_bounds(uint32 object)
{
    MATRIX native_matrix = {0};
    uint32 rot[3];
    uint32 use_native, count, camera_mode;
    uint32 x, y, z;
    sint32 bone;
    FUNCTION_MARKER(0x8004D43C, "LEVEL.BIN");
    ACTOR_SLOT *actor = registered_actor_slot(object);
    if (actor->aim_scale)
        update_aim_scale(actor);
    bone = actor->bounds_bone;
    if (bone == -1)
    {
        use_native = registered_actor_slot(object)->flags & 1;
        if (use_native)
        {
            rot[0] = 0;
            rot[1] = registered_actor_slot(object)->motion.rot.wrap.y;
            rot[2] = registered_actor_slot(object)->motion.rot.wrap.z;
            level_build_scaled_matrix(registered_actor_slot(object)->motion.pos.axis, rot, registered_actor_slot(object)->scale.axis, &native_matrix);
        }
        SetRotMatrix(use_native ? &native_matrix : &registered_actor_slot(object)->matrix);
        SetTransMatrix(use_native ? &native_matrix : &registered_actor_slot(object)->matrix);
        const sint16 *local = registered_actor_slot(object)->centers.local.axis;
        xport_gte_write_data(0, (uint16)local[0] | (uint32)(uint16)local[1] << 16);
        xport_gte_write_data(1, (uint16)local[2] | (uint32)(uint16)local[3] << 16);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        registered_actor_slot(object)->centers.world.x = (sint16)x;
        registered_actor_slot(object)->centers.world.y = (sint16)y;
        registered_actor_slot(object)->centers.world.z = (sint16)z;
    }
    else
    {
        ACTOR_SLOT *actor = registered_actor_slot(object);
        SVECTOR center;
        if (actor->playback.present)
        {
            level_model_slot(object, &registered_actor_slot(object)->playback, bone, &center, NULL, NULL);
            actor->centers.world.x = center.vx;
            actor->centers.world.y = center.vy;
            actor->centers.world.z = center.vz;
        }
    }
    if (registered_actor_slot(object)->shape_count)
    {
        count = registered_actor_slot(object)->shape_count;
        registered_actor_slot(object)->shape_bounds.lower.x = -32767;
        registered_actor_slot(object)->shape_bounds.lower.y = -32767;
        registered_actor_slot(object)->shape_bounds.lower.z = -32767;
        registered_actor_slot(object)->shape_bounds.upper.x = 32767;
        registered_actor_slot(object)->shape_bounds.upper.y = 32767;
        registered_actor_slot(object)->shape_bounds.upper.z = 32767;
        camera_mode = registered_actor_slot(object)->flags & 1;
        level_expand_col_bounds(object, &registered_actor_slot(object)->playback, &registered_actor_slot(object)->matrix, registered_actor_slot(object)->shapes, count, camera_mode);
    }
}

void level_clear_contact_records(uint32 object)
{
    uint32 idx = 0;
    FUNCTION_MARKER(0x8004A828, "LEVEL.BIN");
    if (!registered_actor_slot(object)->shape_count)
        return;
    do
    {
        registered_actor_slot(object)->shapes[idx].contact = 0;
        ++idx;
    } while ((sint32)idx < registered_actor_slot(object)->shape_count);
}

void level_configure_hit_shapes(uint32 object, uint32 mask, sint32 kind, sint32 radius, sint32 power)
{
    uint32 idx = 0;
    FUNCTION_MARKER(0x8004C64C, "LEVEL.BIN");
    if (!registered_actor_slot(object)->shape_count)
        return;
    do
    {
        ACTOR_SHAPE *shape = &registered_actor_slot(object)->shapes[idx];
        if (shape->mask & mask)
        {
            if (kind > 0)
                shape->kind = kind;
            else if (kind < 0)
                shape->kind = shape->default_kind;
            if (power > 0)
                shape->damage = power;
            else if (power < 0)
                shape->damage = shape->default_damage;
            if (radius > 0)
            {
                shape->radius = radius;
                shape->radius_sq = radius * (uint32)radius;
            }
            else if (radius < 0)
            {
                shape->radius = shape->default_radius;
                shape->radius_sq = shape->radius * shape->radius;
            }
        }
        ++idx;
    } while (idx < (uint32)registered_actor_slot(object)->shape_count);
}

uint32 level_test_convex_contact(uint32 object, uint32 other, SVECTOR *n_out, uint32 mode)
{
    FUNCTION_MARKER(0x8004B6DC, "LEVEL.BIN");
    return test_convex_contact(object, other, n_out, mode, 0);
}

uint32 level_actor_spheres_overlap(uint32 owner, uint32 target)
{
    sint32 tx, ox, ty, tz, oy, oz;
    uint32 radius, other_radius, dx_sq, dy_sq, dz_sq, metric;
    FUNCTION_MARKER(0x8004CB18, "LEVEL.BIN");
    if (!registered_actor_slot(target)->bounds_radius || !registered_actor_slot(owner)->bounds_radius)
        return 0;
    tx = registered_actor_slot(target)->centers.world.x;
    ox = registered_actor_slot(owner)->centers.world.x;
    ty = registered_actor_slot(target)->centers.world.y;
    tz = registered_actor_slot(target)->centers.world.z;
    oy = registered_actor_slot(owner)->centers.world.y;
    oz = registered_actor_slot(owner)->centers.world.z;
    xport_gte_write_data(9, tx - ox);
    xport_gte_write_data(10, ty - oy);
    xport_gte_write_data(11, tz - oz);
    xport_gte_execute(0xA00428);
    radius = registered_actor_slot(target)->bounds_radius;
    other_radius = registered_actor_slot(owner)->bounds_radius;
    radius += other_radius;
    metric = radius * radius;
    dx_sq = xport_gte_read_data(25);
    dy_sq = xport_gte_read_data(26);
    dz_sq = xport_gte_read_data(27);
    metric -= dx_sq + dy_sq + dz_sq;
    return (sint32)metric > 0;
}

uint32 level_query_shape_pair(uint32 owner, uint32 *owner_shape_output, uint32 target, uint32 *target_shape_output)
{
    FUNCTION_MARKER(0x8004C990, "LEVEL.BIN");
    return intersect_actor_shapes(owner, owner_shape_output, target, target_shape_output);
}

uint32 level_query_motion_sphere(uint32 object, uint32 other, const SVECTOR *dir, uint32 *distance_out)
{
    FUNCTION_MARKER(0x8004CD90, "LEVEL.BIN");
    return level_query_sphere_seg(registered_actor_slot(object)->motion.frame_pos.axis, other, dir, distance_out);
}

void level_rebuild_shape_bounds(uint32 object)
{
    uint32 idx, axis, radius, lower_bound, upper_bound, bound;
    FUNCTION_MARKER(0x8004CDB0, "LEVEL.BIN");
    registered_actor_slot(object)->shape_bounds.lower.x = 32767;
    registered_actor_slot(object)->shape_bounds.lower.y = 32767;
    registered_actor_slot(object)->shape_bounds.lower.z = 32767;
    registered_actor_slot(object)->shape_bounds.upper.x = -32767;
    registered_actor_slot(object)->shape_bounds.upper.y = -32767;
    registered_actor_slot(object)->shape_bounds.upper.z = -32767;
    for (idx = 0; idx < registered_actor_slot(object)->shape_count; ++idx)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            radius = (sint32)(sint16)registered_actor_slot(object)->shapes[idx].radius;
            lower_bound = registered_actor_slot(object)->shapes[idx].center.axis[axis];
            bound = (sint32)(sint16)(uint16)registered_actor_slot(object)->shape_bounds.lower.axis[axis];
            lower_bound -= radius;
            if ((sint32)bound < (sint32)lower_bound)
                lower_bound = bound;
            registered_actor_slot(object)->shape_bounds.lower.axis[axis] = (sint16)lower_bound;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            radius = (sint32)(sint16)registered_actor_slot(object)->shapes[idx].radius;
            upper_bound = registered_actor_slot(object)->shapes[idx].center.axis[axis];
            bound = (sint32)(sint16)(uint16)registered_actor_slot(object)->shape_bounds.upper.axis[axis];
            upper_bound += radius;
            if ((sint32)bound >= (sint32)upper_bound)
                upper_bound = bound;
            registered_actor_slot(object)->shape_bounds.upper.axis[axis] = (sint16)upper_bound;
        }
    }
}

uint32 level_query_sphere_seg(const uint32 point[3], uint32 target, const SVECTOR *dir, uint32 *distance_output)
{
    FUNCTION_MARKER(0x8004CBC8, "LEVEL.BIN");
    return intersect_actor_sphere(point, target, dir, distance_output);
}
