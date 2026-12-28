#include "level2p_collision.h"

#include "psx_gte.h"

#include "actors.h"
#include "animation.h"
#include "diagnostics.h"
#include "geometry.h"
#include "level2p_body.h"
#include "level2p_contacts.h"
#include "models.h"

static void multiplayer_disable_attack_shapes(uint32 target);
static void multiplayer_expand_col_bounds(uint32 owner, const MODEL_INSTANCE *playback, MATRIX *matrix, struct ACTOR_SHAPE *shapes, uint32 count, uint32 attached);

uint32 multiplayer_apply_part_damage(uint32 owner, uint32 idx, uint32 target, uint32 target_idx)
{
    sint16 owner_point[3], target_point[3];
    ACTOR_SHAPE *owner_shape, *target_shape = NULL;
    uint32 damage = 0, kind, base_damage, force_unit_damage = 0;
    uint32 forward, owner_kind, owner_y, target_kind, target_y, hit_flags;
    sint32 height_delta;
    FUNCTION_MARKER(0x8004CC0C, "LEVEL2P.BIN");
    if ((sint32)idx < 0)
        return 0;
    if (idx >= ACTOR_SHAPE_LIMIT)
        runtime_error("Hit shape", idx);
    if ((sint32)target_idx < 0 && registered_actor_slot(owner)->flags & 1)
        owner_shape = &registered_actor_slot(owner)->body_shapes[idx];
    else
        owner_shape = &registered_actor_slot(owner)->shapes[idx];
    if ((sint32)target_idx < 0)
        damage = registered_actor_slot(target)->contact_damage;
    else
    {
        if (target_idx >= ACTOR_SHAPE_LIMIT)
            runtime_error("Target shape", target_idx);
        target_shape = &registered_actor_slot(target)->shapes[target_idx];
        if (target_shape->kind == 9 || target_shape->kind == 5 || target_shape->kind == 6)
            damage = target_shape->damage;
    }
    if (damage)
    {
        base_damage = damage;
        if (registered_actor_slot(owner)->flags & 1)
            force_unit_damage = registered_actor_slot(owner)->player.effect_flags & 0x10;
        if (force_unit_damage)
        {
            damage = 1;
            if (owner_shape->mask & 0x200 && registered_actor_slot(target)->kind != 0x31)
                damage = base_damage << 1;
        }
        else
        {
            /* the original switch table selects these damage scales */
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
            }
        }
    }
    if ((sint32)target_idx < 0)
    {
        target_point[0] = ((sint16)(registered_actor_slot(target)->motion.frame_pos.wrap.x >> 16));
        target_point[1] = ((sint16)(registered_actor_slot(target)->motion.frame_pos.wrap.y >> 16));
        target_point[2] = ((sint16)(registered_actor_slot(target)->motion.frame_pos.wrap.z >> 16));
        owner_point[0] = (sint16)owner_shape->center.wrap.x;
        owner_point[1] = (sint16)owner_shape->center.wrap.y;
        owner_point[2] = (sint16)owner_shape->center.wrap.z;
        forward = actor_faces_displacement(owner, owner_point, target_point);
        registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | (forward ? 0x40 : 0x20);
        multiplayer_apply_damage(owner, damage, target);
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
    owner_y = registered_actor_slot(owner)->motion.pos.wrap.y;
    target_y = registered_actor_slot(target)->motion.pos.wrap.y;
    target_point[1] = (sint16)target_shape->center.wrap.y;
    target_point[2] = (sint16)target_shape->center.wrap.z;
    owner_point[0] = (sint16)owner_shape->center.wrap.x;
    owner_point[1] = (sint16)owner_shape->center.wrap.y;
    owner_point[2] = (sint16)owner_shape->center.wrap.z;
    height_delta = (sint32)(owner_y - target_y) >> 16;
    forward = actor_faces_displacement(owner, owner_point, target_point);
    kind = target_shape->kind;
    if (kind == 9 || kind == 5 || kind == 6)
    {
        registered_actor_slot(target)->frame_flags = registered_actor_slot(target)->frame_flags | 0x200000;
        kind = target_shape->kind;
        hit_flags = forward ? 0x40 : 0x20;
        if (kind == 6)
            hit_flags |= 0x100000;
        else if (kind == 9)
            hit_flags |= 0x80000;
        if (kind == 5 || kind == 6 || kind == 9)
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | hit_flags;
        multiplayer_disable_attack_shapes(target);
    }
    else
    {
        if (owner_shape->kind != 9 && owner_shape->kind != 5 && owner_shape->kind != 6)
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | (forward ? 0x400 : 0x200);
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
        multiplayer_apply_damage(owner, damage, target);
    return 1;
}

static void multiplayer_disable_attack_shapes(uint32 target)
{
    uint32 idx = 0, kind, count;
    FUNCTION_MARKER(0x8004B21C, "LEVEL2P.BIN");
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

void multiplayer_clear_contact_records(uint32 owner)
{
    uint32 idx;
    FUNCTION_MARKER(0x8004B180, "LEVEL2P.BIN");
    for (idx = 0; idx < registered_actor_slot(owner)->shape_count; ++idx)
    {
        registered_actor_slot(owner)->shapes[idx].contact = 0;
    }
    if (!(registered_actor_slot(owner)->flags & 1))
        return;
    for (idx = 0; idx < ACTOR_SHAPE_LIMIT; ++idx)
    {
        registered_actor_slot(owner)->body_shapes[idx].contact = 0;
    }
}

uint32 multiplayer_intersect_planes(const SVECTOR *start, const SVECTOR *end, uint32 owner, uint32 *best, SVECTOR *point_output, SVECTOR *n_output, uint32 *flags_output)
{
    FUNCTION_MARKER(0x8004BB48, "LEVEL2P.BIN");
    return intersect_actor_planes(start, end, owner, best, point_output, n_output, flags_output, 0x8004BB48);
}

static uint32 multiplayer_test_motion_planes(uint32 moving, uint32 owner, uint32 *best, SVECTOR *point, SVECTOR *n, uint32 *flags)
{
    FUNCTION_MARKER(0x8004C07C, "LEVEL2P.BIN");
    return test_motion_planes(moving, owner, best, point, n, flags, 0x8004BB48);
}

uint32 multiplayer_test_convex_contact(uint32 moving, uint32 owner, SVECTOR *n_output, uint32 force)
{
    FUNCTION_MARKER(0x8004C134, "LEVEL2P.BIN");
    return test_convex_contact(moving, owner, n_output, force, 1);
}

uint32 multiplayer_query_shape_seg(const uint32 point[3], const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output)
{
    FUNCTION_MARKER(0x8004D268, "LEVEL2P.BIN");
    return intersect_shape_seg(point, dir, sq_len, target, shape_output, registered_actor_slot(target)->flags & 1);
}

uint32 multiplayer_query_motion_shapes(uint32 owner, const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output)
{
    FUNCTION_MARKER(0x8004D48C, "LEVEL2P.BIN");
    return multiplayer_query_shape_seg(registered_actor_slot(owner)->motion.frame_pos.axis, dir, sq_len, target, shape_output);
}

uint32 multiplayer_query_shape_pair(uint32 owner, uint32 *owner_shape_output, uint32 target, uint32 *target_shape_output)
{
    FUNCTION_MARKER(0x8004D4B4, "LEVEL2P.BIN");
    return intersect_actor_shapes(owner, owner_shape_output, target, target_shape_output);
}

uint32 multiplayer_actor_spheres_overlap(uint32 owner, uint32 target)
{
    sint32 tx, ox, ty, tz, oy, oz;
    uint32 radius, other_radius, dx_sq, dy_sq, dz_sq, metric;
    FUNCTION_MARKER(0x8004D63C, "LEVEL2P.BIN");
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

uint32 multiplayer_query_sphere_seg(const uint32 point[3], uint32 target, const SVECTOR *dir, uint32 *distance_output)
{
    FUNCTION_MARKER(0x8004D6EC, "LEVEL2P.BIN");
    return intersect_actor_sphere(point, target, dir, distance_output);
}

uint32 multiplayer_query_motion_sphere(uint32 owner, uint32 target, const SVECTOR *dir, uint32 *distance_output)
{
    FUNCTION_MARKER(0x8004D8B4, "LEVEL2P.BIN");
    return multiplayer_query_sphere_seg(registered_actor_slot(owner)->motion.frame_pos.axis, target, dir, distance_output);
}

void multiplayer_set_box_bounds(uint32 owner, const sint16 lower[4], const sint16 upper[4], uint32 padding)
{
    FUNCTION_MARKER(0x8004B2AC, "LEVEL2P.BIN");
    set_actor_box_bounds(owner, lower, upper, padding);
}

void multiplayer_configure_hit_shapes(uint32 owner, uint32 mask, sint32 kind, sint32 radius, sint32 power)
{
    uint32 idx = 0;
    FUNCTION_MARKER(0x8004D148, "LEVEL2P.BIN");
    if (!registered_actor_slot(owner)->shape_count)
        return;
    do
    {
        ACTOR_SHAPE *shape = &registered_actor_slot(owner)->shapes[idx];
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
    } while ((sint32)idx < (sint32)registered_actor_slot(owner)->shape_count);
}

void multiplayer_rebuild_shape_bounds(uint32 owner)
{
    uint32 idx = 0, axis, radius, pos, lower_bound, upper_bound;
    sint32 limit;
    FUNCTION_MARKER(0x8004D8D4, "LEVEL2P.BIN");
    registered_actor_slot(owner)->shape_bounds.lower.x = 32767;
    registered_actor_slot(owner)->shape_bounds.lower.y = 32767;
    registered_actor_slot(owner)->shape_bounds.lower.z = 32767;
    registered_actor_slot(owner)->shape_bounds.upper.x = -32767;
    registered_actor_slot(owner)->shape_bounds.upper.y = -32767;
    registered_actor_slot(owner)->shape_bounds.upper.z = -32767;
    while ((sint32)idx < (sint32)registered_actor_slot(owner)->shape_count)
    {
        for (axis = 0; axis < 3; axis++)
        {
            radius = (sint32)(sint16)registered_actor_slot(owner)->shapes[idx].radius;
            pos = registered_actor_slot(owner)->shapes[idx].center.axis[axis];
            limit = registered_actor_slot(owner)->shape_bounds.lower.axis[axis];
            lower_bound = pos - radius;
            if (limit < (sint32)lower_bound)
                lower_bound = limit;
            registered_actor_slot(owner)->shape_bounds.lower.axis[axis] = (sint16)lower_bound;
        }
        for (axis = 0; axis < 3; axis++)
        {
            radius = (sint32)(sint16)registered_actor_slot(owner)->shapes[idx].radius;
            pos = registered_actor_slot(owner)->shapes[idx].center.axis[axis];
            limit = registered_actor_slot(owner)->shape_bounds.upper.axis[axis];
            upper_bound = pos + radius;
            if ((sint32)upper_bound <= limit)
                upper_bound = limit;
            registered_actor_slot(owner)->shape_bounds.upper.axis[axis] = (sint16)upper_bound;
        }
        idx++;
    }
}

void multiplayer_refresh_col_bounds(uint32 owner)
{
    MATRIX matrix;
    uint32 rot[3], local_matrix, center_x, center_y, center_z;
    uint32 stamp;
    uint32 count, flags;
    sint32 bone;
    FUNCTION_MARKER(0x8004DFBC, "LEVEL2P.BIN");
    stamp = registered_actor_slot(owner)->bounds_stamp;
    if (stamp == actors.update_stamp)
        return;
    bone = registered_actor_slot(owner)->bounds_bone;
    if (bone == -1)
    {
        local_matrix = registered_actor_slot(owner)->flags & 1;
        if (local_matrix)
        {
            rot[0] = 0;
            rot[1] = registered_actor_slot(owner)->motion.rot.wrap.y;
            rot[2] = registered_actor_slot(owner)->motion.rot.wrap.z;
            multiplayer_build_scaled_matrix(registered_actor_slot(owner)->motion.pos.axis, rot, registered_actor_slot(owner)->scale.axis, &matrix);
        }
        SetRotMatrix(local_matrix ? &matrix : &registered_actor_slot(owner)->matrix);
        SetTransMatrix(local_matrix ? &matrix : &registered_actor_slot(owner)->matrix);
        const sint16 *local = registered_actor_slot(owner)->centers.local.axis;
        xport_gte_write_data(0, (uint16)local[0] | (uint32)(uint16)local[1] << 16);
        xport_gte_write_data(1, (uint16)local[2] | (uint32)(uint16)local[3] << 16);
        xport_gte_execute(0x480012);
        center_x = xport_gte_read_data(25);
        center_y = xport_gte_read_data(26);
        center_z = xport_gte_read_data(27);
        registered_actor_slot(owner)->centers.world.x = (sint16)center_x;
        registered_actor_slot(owner)->centers.world.y = (sint16)center_y;
        registered_actor_slot(owner)->centers.world.z = (sint16)center_z;
    }
    else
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
    }
    if (!registered_actor_slot(owner)->shape_count)
        return;
    count = registered_actor_slot(owner)->shape_count;
    registered_actor_slot(owner)->shape_bounds.lower.x = -32767;
    registered_actor_slot(owner)->shape_bounds.lower.y = -32767;
    registered_actor_slot(owner)->shape_bounds.lower.z = -32767;
    registered_actor_slot(owner)->shape_bounds.upper.x = 32767;
    registered_actor_slot(owner)->shape_bounds.upper.y = 32767;
    registered_actor_slot(owner)->shape_bounds.upper.z = 32767;
    flags = registered_actor_slot(owner)->flags & 1;
    multiplayer_expand_col_bounds(owner, &registered_actor_slot(owner)->playback, &registered_actor_slot(owner)->matrix, registered_actor_slot(owner)->shapes, count, flags);
    if (registered_actor_slot(owner)->flags & 1)
    {
        count = ACTOR_SHAPE_LIMIT;
        multiplayer_expand_col_bounds(owner, &registered_actor_slot(owner)->body_playback, &registered_actor_slot(owner)->body_matrix, registered_actor_slot(owner)->body_shapes, count, 0);
    }
    registered_actor_slot(owner)->bounds_stamp = actors.update_stamp;
}

static void multiplayer_col_offset(uint32 quat_xy, uint32 quat_zw, const uint16 offset[4], sint16 rotated_offset[3])
{
    uint32 qx = (sint32)(sint16)quat_xy, qy = (sint32)quat_xy >> 16;
    uint32 qz = (sint32)(sint16)quat_zw, qw = (sint32)quat_zw >> 16;
    uint32 twice_qx, twice_qy, twice_qw, quat_zy, axis, column_x[3], column_y[3], column_z[2], matrix[5];
    xport_gte_write_control(0, qw << 16 | qx & 0xFFFF);
    quat_zy = qy << 16 | qz & 0xFFFF;
    xport_gte_write_control(1, quat_zy);
    xport_gte_write_control(3, quat_zy);
    xport_gte_write_control(2, (0 - qz) & 0xFFFF | qw << 16);
    xport_gte_write_control(4, 0 - qx);
    twice_qx = qx << 1;
    twice_qw = qw << 1;
    twice_qy = qy << 1;
    xport_gte_write_data(0, qw << 17 | twice_qx & 0xFFFF);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x486012);
    for (axis = 0; axis < 3; axis++)
    {
        column_x[axis] = xport_gte_read_data(25 + axis);
    }
    xport_gte_write_data(0, twice_qy & 0xFFFF);
    xport_gte_write_data(1, twice_qw);
    xport_gte_execute(0x486012);
    for (axis = 0; axis < 3; axis++)
    {
        column_y[axis] = xport_gte_read_data(25 + axis);
    }
    xport_gte_write_data(0, (0 - twice_qy) << 16);
    xport_gte_write_data(1, twice_qx);
    xport_gte_execute(0x486012);
    column_z[0] = xport_gte_read_data(25);
    column_z[1] = xport_gte_read_data(26);
    matrix[0] = (column_y[0] & 0xFFFF) << 16 | column_x[0] - 4096 & 0xFFFF;
    matrix[1] = (column_x[1] & 0xFFFF) << 16 | column_z[0] & 0xFFFF;
    matrix[2] = (column_z[1] & 0xFFFF) << 16 | column_y[1] - 4096 & 0xFFFF;
    matrix[3] = (column_y[2] & 0xFFFF) << 16 | column_x[2] & 0xFFFF;
    matrix[4] = (sint32)(sint16)(((uint32)((sint32)(qz * qz) >> 12) + (uint32)((sint32)(qw * qw) >> 12)) * 2 - 4096);
    for (axis = 0; axis < 5; axis++)
    {
        xport_gte_write_control(axis, matrix[axis]);
    }
    for (axis = 5; axis < 8; axis++)
    {
        xport_gte_write_control(axis, 0);
    }
    xport_gte_write_data(0, offset[0] | (uint32)offset[1] << 16);
    xport_gte_write_data(1, offset[2] | (uint32)offset[3] << 16);
    xport_gte_execute(0x480012);
    for (axis = 0; axis < 3; axis++)
    {
        rotated_offset[axis] = (sint16)xport_gte_read_data(25 + axis);
    }
}

static void multiplayer_expand_col_bounds(uint32 owner, const MODEL_INSTANCE *playback, MATRIX *matrix, struct ACTOR_SHAPE *shapes, uint32 count, uint32 attached)
{
    uint32 idx, axis, vertex_a_idx, vertex_b_idx, handle, related;
    uint32 point[3], offset_y, quat_xy, quat_zw, radius, pos, lower_bound, upper_bound;
    uint32 height;
    sint16 offset[3];
    sint32 avg, limit;
    FUNCTION_MARKER(0x8004DA08, "LEVEL2P.BIN");
    count &= 0xFFFF;
    for (idx = 0; idx < count; idx++)
    {
        if (!shapes[idx].model_instance)
            continue;
        vertex_a_idx = shapes[idx].first_vertex;
        vertex_b_idx = shapes[idx].second_vertex;
        if (vertex_a_idx == 0xFFFE)
        {
            handle = registered_actor_slot(owner)->view_handle;
            related = resolve_actor_handle(handle);
            point[0] = shapes[idx].offset.wrap.x;
            offset_y = shapes[idx].offset.wrap.y;
            height = related ? (uint16)registered_actor_slot(related)->camera.eye_height : 0;
            point[1] = offset_y + height & 0xFFFF;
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
                offset[0] = 0;
                offset[1] = 0;
                offset[2] = 0;
                if (vertex_a_idx >= MODEL_JOINT_LIMIT || vertex_b_idx >= MODEL_JOINT_LIMIT)
                    runtime_error("Invalid collision joint pair", idx);
                if (shapes[idx].offset.wrap.x | (uint32)shapes[idx].offset.wrap.y << 16 || (sint16)shapes[idx].offset.wrap.z)
                {
                    const MODEL_ROTATION *quat_base = playback->cur_pose;
                    if (quat_base)
                    {
                        quat_xy = rot_xy(quat_base, vertex_a_idx);
                        quat_zw = rot_zw(quat_base, vertex_a_idx);
                        multiplayer_col_offset(quat_xy, quat_zw, shapes[idx].offset.bits, offset);
                    }
                }
                for (axis = 0; axis < 3; axis++)
                {
                    avg = (playback->joint_pos[vertex_a_idx].axis[axis] + playback->joint_pos[vertex_b_idx].axis[axis]) >> 1;
                    point[axis] = offset[axis] + (uint32)avg & 0xFFFF;
                }
            }
            else
            {
                const SCENE_MATERIAL *material = shapes[idx].model_instance->material;
                const sint16 *left = model_point(material, vertex_a_idx);
                const sint16 *right = model_point(material, vertex_b_idx);
                for (axis = 0; axis < 3; axis++)
                {
                    avg = (left[axis] + right[axis]) >> 1;
                    point[axis] = avg & 0xFFFF;
                }
            }
            if (attached)
            {
                handle = registered_actor_slot(owner)->view_handle;
                related = resolve_actor_handle(handle);
                if (related)
                    point[1] = point[1] + ((uint16)registered_actor_slot(related)->camera.eye_height) & 0xFFFF;
            }
        }
        SetRotMatrix(matrix);
        SetTransMatrix(matrix);
        xport_gte_write_data(0, point[0] | point[1] << 16);
        /* vz0 discards the unspecified upper half of the local word */
        xport_gte_write_data(1, (uint32)(sint32)(sint16)point[2]);
        xport_gte_execute(0x480012);
        for (axis = 0; axis < 3; axis++)
        {
            shapes[idx].center.axis[axis] = xport_gte_read_data(25 + axis);
        }
        for (axis = 0; axis < 3; axis++)
        {
            radius = (sint32)(sint16)shapes[idx].radius;
            pos = shapes[idx].center.axis[axis];
            limit = registered_actor_slot(owner)->shape_bounds.lower.axis[axis];
            lower_bound = pos - radius;
            if (limit < (sint32)lower_bound)
                lower_bound = limit;
            registered_actor_slot(owner)->shape_bounds.lower.axis[axis] = (sint16)lower_bound;
        }
        for (axis = 0; axis < 3; axis++)
        {
            radius = (sint32)(sint16)shapes[idx].radius;
            pos = shapes[idx].center.axis[axis];
            limit = registered_actor_slot(owner)->shape_bounds.upper.axis[axis];
            upper_bound = pos + radius;
            if ((sint32)upper_bound <= limit)
                upper_bound = limit;
            registered_actor_slot(owner)->shape_bounds.upper.axis[axis] = (sint16)upper_bound;
        }
    }
}
