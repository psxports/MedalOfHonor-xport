#include "geometry.h"

#include <stdlib.h>
#include <string.h>

#include "psx_gte.h"

#include "actors.h"
#include "animation.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "level2p_actors.h"
#include "level2p_body.h"
#include "level2p_contacts.h"
#include "level2p_effects.h"
#include "level2p_explosions.h"
#include "level2p_music.h"
#include "level2p_particles.h"
#include "level_actors.h"
#include "level_body.h"
#include "level_contacts.h"
#include "level_effects.h"
#include "level_explosions.h"
#include "level_music.h"
#include "level_particles.h"
#include "models.h"
#include "regions.h"
#include "surfaces.h"

static uint32 movement_dot_product(const SVECTOR *point, const SVECTOR *plane);

static const ACTOR_PLANE actor_box_planes[6] = {
    {1, {.axis = {0, -32767, 0}}, 0, 61, 60, 0,  0 },
    {2, {.axis = {0, 32767, 0}},  0, 0,  0,  62, 60},
    {2, {.axis = {-32767, 0, 0}}, 0, 0,  0,  51, 51},
    {2, {.axis = {32767, 0, 0}},  0, 0,  0,  51, 51},
    {2, {.axis = {0, 0, -32767}}, 0, 0,  0,  15, 15},
    {2, {.axis = {0, 0, 32767}},  0, 0,  0,  15, 15},
};

void track_joint_camera(ACTOR_CAMERA *tracking, const MODEL_INSTANCE *playback, uint32 bone, const SVECTOR offsets[2])
{
    uint32 quat[2], matrix[8], joint_pos[3], component;
    if (bone >= MODEL_JOINT_LIMIT)
        runtime_error("Invalid camera joint", bone);
    const sint16 *pos = playback->joint_pos[bone].axis;
    for (component = 0; component < 3; ++component)
    {
        tracking->eye_target.axis[component] = (uint32)(uint16)pos[component] << 16;
    }
    const MODEL_ROTATION *pose = playback->cur_pose ? playback->cur_pose : playback->prev_pose;
    quat[0] = rot_xy(pose, bone);
    quat[1] = rot_zw(pose, bone);
    bone_rot(quat[0], quat[1], matrix);
    for (component = 0; component < 3; ++component)
    {
        matrix[5 + component] = pos[component];
    }
    for (component = 0; component < 8; ++component)
    {
        xport_gte_write_control(component, matrix[component]);
    }
    xport_gte_write_data(0, (uint16)offsets[0].vx | (uint32)(uint16)offsets[0].vy << 16);
    xport_gte_write_data(1, (uint16)offsets[0].vz | (uint32)(uint16)offsets[0].pad << 16);
    xport_gte_execute(0x480012);
    joint_pos[0] = xport_gte_read_data(25);
    joint_pos[1] = xport_gte_read_data(26);
    joint_pos[2] = xport_gte_read_data(27);
    tracking->focus_target.wrap.x = joint_pos[0] << 16;
    tracking->focus_target.wrap.y = joint_pos[1] << 16;
    tracking->focus_target.wrap.z = joint_pos[2] << 16;
    xport_gte_write_data(0, (uint16)offsets[1].vx | (uint32)(uint16)offsets[1].vy << 16);
    xport_gte_write_data(1, (uint16)offsets[1].vz | (uint32)(uint16)offsets[1].pad << 16);
    xport_gte_execute(0x480012);
    joint_pos[0] = xport_gte_read_data(25);
    joint_pos[1] = xport_gte_read_data(26);
    joint_pos[2] = xport_gte_read_data(27);
    tracking->ahead_target.wrap.x = joint_pos[0] << 16;
    tracking->ahead_target.wrap.y = joint_pos[1] << 16;
    tracking->ahead_target.wrap.z = joint_pos[2] << 16;
}

void camera_normalize(const uint32 *input, uint32 *output)
{
    uint32 abs_x, abs_y, abs_z, mask = 0x40000000;
    sint32 bit = 30, shift;
    VECTOR scaled, unit_dir;
    abs_x = input[0];
    if ((sint32)abs_x < 0)
        abs_x = 0 - abs_x;
    for (;;)
    {
        if (abs_x & mask)
            break;
        abs_y = input[1];
        if ((sint32)abs_y < 0)
            abs_y = 0 - abs_y;
        if (abs_y & mask)
            break;
        abs_z = input[2];
        if ((sint32)abs_z < 0)
            abs_z = 0 - abs_z;
        if (abs_z & mask)
            break;
        --bit;
        mask >>= 1;
        if (bit < 14)
            break;
    }
    shift = bit - 13;
    scaled.vx = input[0];
    if (shift > 0)
        scaled.vx >>= shift;
    scaled.vy = input[1];
    if (shift > 0)
        scaled.vy >>= shift;
    scaled.vz = input[2];
    if (shift > 0)
        scaled.vz >>= shift;
    game_bind_normalization();
    VectorNormal(&scaled, &unit_dir);
    output[0] = (uint32)unit_dir.vx << 4;
    output[1] = (uint32)unit_dir.vy << 4;
    output[2] = (uint32)unit_dir.vz << 4;
}

void camera_plane_corners(VIEW_PLANE *plane, const uint32 *right_corner, const uint32 *origin, const uint32 *left_corner)
{
    uint32 axis, next_axis, prev_axis, pos[3], delta[3], right_dir[3], left_dir[3], n[3];
    uint32 left, right, sum = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        pos[axis] = origin[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        plane->point.axis[axis] = pos[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        left = origin[axis];
        right = right_corner[axis];
        delta[axis] = left - right;
    }
    camera_normalize(delta, right_dir);
    for (axis = 0; axis < 3; ++axis)
    {
        left = left_corner[axis];
        right = origin[axis];
        delta[axis] = left - right;
    }
    camera_normalize(delta, left_dir);
    for (axis = 0; axis < 3; ++axis)
    {
        next_axis = (axis + 1) % 3;
        prev_axis = (axis + 2) % 3;
        delta[axis] = (uint32)((sint32)right_dir[next_axis] >> 8) * (uint32)((sint32)left_dir[prev_axis] >> 8) - (uint32)((sint32)right_dir[prev_axis] >> 8) * (uint32)((sint32)left_dir[next_axis] >> 8);
    }
    camera_normalize(delta, n);
    for (axis = 0; axis < 3; ++axis)
    {
        plane->n.axis[axis] = n[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        sum += (uint32)((sint32)plane->n.axis[axis] >> 8) * (uint32)((sint32)plane->point.axis[axis] >> 8);
    }
    plane->distance = 0 - sum;
}

void set_actor_box_bounds(uint32 owner, const sint16 lower[4], const sint16 upper[4], uint32 padding)
{
    ACTOR_SLOT *actor = registered_actor_slot(owner);
    sint16 corners[2][4], width[3];
    sint32 difference, maximum;
    uint32 axis, face;
    actor->plane_count = 6;
    for (axis = 0; axis < 3; ++axis)
    {
        difference = upper[axis] - lower[axis];
        if (difference < 0)
            difference = -difference;
        width[axis] = (sint16)difference;
    }
    memcpy(corners[0], lower, sizeof(corners[0]));
    memcpy(corners[1], upper, sizeof(corners[1]));
    if (padding != 0xFFFFFFFF && width[0] != width[2])
    {
        uint32 half = (sint32)padding >> 1;
        axis = width[0] < width[2] ? 0 : 2;
        width[axis] = (sint16)(width[axis] + padding);
        corners[0][axis] = (sint16)(corners[0][axis] - half);
        corners[1][axis] = (sint16)(corners[1][axis] + half);
    }
    maximum = width[1];
    if (maximum <= width[0])
        maximum = width[0];
    if (maximum <= width[2])
        maximum = width[2];
    actor->bounds_radius = (uint16)((maximum + 30) >> 1);
    for (axis = 0; axis < 3; ++axis)
    {
        actor->centers.local.axis[axis] = (sint16)(corners[0][axis] + (width[axis] >> 1));
    }
    for (face = 0; face < 6; ++face)
    {
        actor->planes[face] = actor_box_planes[face];
    }
    for (face = 0; face < 6; ++face)
    {
        difference = corners[face & 1][(uint32)(face < 2 ? 1 : (face < 4 ? 0 : 2))];
        if (difference < 0)
            difference = -difference;
        actor->planes[face].distance = (sint16)((uint32)difference - 1);
    }
    memcpy(actor->box_corners, corners, sizeof(corners));
}

uint32 intersect_shape_seg(const uint32 point[3], const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output, uint32 player_body)
{
    ACTOR_SLOT *actor = registered_actor_slot(target);
    ACTOR_SHAPE *shapes = player_body ? actor->body_shapes : actor->shapes;
    uint32 count = player_body ? ACTOR_SHAPE_LIMIT : actor->shape_count;
    uint32 pos[3], delta[3], gte_components[3], idx, axis, found = 0;
    uint32 dx_sq, cross_x_sq, dy_sq, dy, cross_y_sq, dz, radius, metric, center_coord, dot, cross_sq;
    uint16 packed_components[3];
    for (axis = 0; axis < 3; ++axis)
    {
        pos[axis] = (sint32)(sint16)(point[axis] >> 16);
    }
    for (idx = 0; (sint32)idx < (sint32)count; ++idx)
    {
        if (shapes[idx].kind == 7)
            continue;
        for (axis = 0; axis < 3; ++axis)
        {
            center_coord = shapes[idx].center.axis[axis];
            delta[axis] = center_coord - pos[axis];
            packed_components[axis] = (uint16)delta[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            xport_gte_write_data(9 + axis, delta[axis]);
        }
        xport_gte_execute(0xA00428);
        radius = shapes[idx].radius_sq;
        dx_sq = xport_gte_read_data(25);
        dy_sq = xport_gte_read_data(26);
        metric = dx_sq + dy_sq + xport_gte_read_data(27) - radius;
        if ((sint32)metric > 0)
        {
            xport_gte_write_control(0, packed_components[0] | (uint32)packed_components[1] << 16);
            /* approved legacy repair: private R21 is zero, own dot consumes only MAC1 */
            xport_gte_write_control(1, packed_components[2]);
            gte_components[0] = (uint16)dir->vx;
            gte_components[1] = (uint16)dir->vy;
            gte_components[2] = (uint16)dir->vz;
            for (axis = 0; axis < 3; ++axis)
            {
                xport_gte_write_data(9 + axis, gte_components[axis]);
            }
            xport_gte_execute(0x41E012);
            dot = xport_gte_read_data(25);
            if ((sint32)dot <= 0 || (sint32)sq_len < (sint32)metric)
                continue;
            dy = (sint32)(sint16)packed_components[1];
            xport_gte_write_control(0, ((uint32)(sint32)(sint16)packed_components[0]));
            dz = (sint32)(sint16)packed_components[2];
            xport_gte_write_control(2, dy);
            xport_gte_write_control(4, dz);
            gte_components[0] = dir->vx;
            gte_components[1] = dir->vy;
            gte_components[2] = dir->vz;
            for (axis = 0; axis < 3; ++axis)
            {
                xport_gte_write_data(9 + axis, gte_components[axis]);
            }
            xport_gte_execute(0x178000C);
            for (axis = 0; axis < 3; ++axis)
            {
                gte_components[axis] = xport_gte_read_data(9 + axis);
            }
            packed_components[0] = (uint16)gte_components[0];
            packed_components[1] = (uint16)gte_components[1];
            packed_components[2] = (uint16)gte_components[2];
            gte_components[0] = packed_components[0];
            gte_components[1] = packed_components[1];
            gte_components[2] = packed_components[2];
            for (axis = 0; axis < 3; ++axis)
            {
                xport_gte_write_data(9 + axis, gte_components[axis]);
            }
            xport_gte_execute(0xA00428);
            metric = shapes[idx].radius_sq;
            cross_x_sq = xport_gte_read_data(25);
            cross_y_sq = xport_gte_read_data(26);
            cross_sq = cross_x_sq + cross_y_sq + xport_gte_read_data(27);
            if ((sint32)cross_sq > (sint32)metric)
                continue;
        }
        shapes[idx].contact = 1;
        actor->shape_bounds.hit_metric = metric;
        if (!found)
        {
            found = 1;
            *shape_output = idx;
        }
    }
    return found;
}

uint32 test_motion_planes(uint32 moving, uint32 owner, uint32 *best, SVECTOR *point, SVECTOR *n, uint32 *flags, uint32 query_address)
{
    SVECTOR start, end;
    uint32 x, y, z;
    if (!registered_actor_slot(owner)->plane_count || registered_actor_slot(moving)->support_flags & 1)
        return 0;
    x = (sint16)(registered_actor_slot(moving)->motion.frame_pos.wrap.x >> 16);
    y = registered_actor_slot(moving)->motion.frame_pos.wrap.y;
    z = registered_actor_slot(moving)->motion.frame_pos.wrap.z;
    start.vx = (sint16)x;
    start.vz = (sint16)(z >> 16);
    start.vy = (sint16)(y >> 16);
    x = (sint16)(registered_actor_slot(moving)->motion.pos.wrap.x >> 16);
    y = registered_actor_slot(moving)->motion.pos.wrap.y;
    z = registered_actor_slot(moving)->motion.pos.wrap.z;
    end.vy = (sint16)(y >> 16);
    end.vx = (sint16)x;
    end.vz = (sint16)(z >> 16);
    return intersect_actor_planes(&start, &end, owner, best, point, n, flags, query_address);
}

uint32 intersect_actor_planes(const SVECTOR *start, const SVECTOR *end, uint32 owner, uint32 *best, SVECTOR *point, SVECTOR *n, uint32 *flags, uint32 query_address)
{
    const ACTOR_PLANE *planes, *plane, *inner;
    SVECTOR local_start, local_end, delta, candidate_point;
    sint32 *distances = NULL, *grown;
    uint32 capacity = 0, prepared, count, idx, crossings = 0, bit, hit = 0;
    uint32 x, y, z, start_dot, end_dot, plane_z_distance, initial_distance, best_distance, candidate_dot, hit_distance, plane_flags, numerator, inner_idx, inner_count, rejected;
    uint32 pos[3];
    sint32 start_distance, end_distance, abs_start_distance, abs_end_distance, denominator;
    initial_distance = 0x7FFFFFFF;
    *best = initial_distance;
    planes = registered_actor_slot(owner)->planes;
    /* legacy repair: omit the redundant inverse transform of an unproduced third point */
    inverse_actor_point_pair(owner, start, &local_start, end, &local_end);
    delta.vx = (sint16)((uint16)local_end.vx - (uint16)local_start.vx);
    delta.vz = (sint16)((uint16)local_end.vz - (uint16)local_start.vz);
    delta.vy = (sint16)((uint16)local_end.vy - (uint16)local_start.vy);
    for (idx = 0, plane = planes;; ++idx, ++plane)
    {
        count = registered_actor_slot(owner)->plane_count;
        if (idx >= count)
            break;
        if (count > capacity)
        {
            grown = realloc(distances, count * 2 * sizeof(*distances));
            if (!grown)
                runtime_error("native segment distance allocation failed", query_address);
            distances = grown;
            capacity = count;
        }
        xport_gte_write_control(0, (uint16)local_start.vx | (uint32)(uint16)local_start.vy << 16);
        /* approved legacy repair: define only the private matrix row R21 */
        xport_gte_write_control(1, (uint16)local_start.vz);
        xport_gte_write_control(3, (uint16)local_end.vx | (uint32)(uint16)local_end.vy << 16);
        xport_gte_write_control(4, (uint16)local_end.vz);
        y = (uint16)plane->n.y;
        z = (uint16)plane->n.z;
        xport_gte_write_data(9, ((uint16)plane->n.x));
        xport_gte_write_data(10, y);
        xport_gte_write_data(11, z);
        xport_gte_execute(0x41E012);
        start_dot = xport_gte_read_data(25);
        end_dot = xport_gte_read_data(27);
        start_distance = (uint32)((sint32)start_dot >> 15) - (uint32)(sint32)plane->distance;
        distances[idx * 2] = start_distance;
        end_distance = (uint32)((sint32)end_dot >> 15) - (uint32)(sint32)plane->distance;
        distances[idx * 2 + 1] = end_distance;
        if ((sint32)((uint32)start_distance ^ (uint32)end_distance) < 0)
            crossings |= (uint32)1 << (idx & 31);
    }
    prepared = idx;
    for (idx = 0, plane = planes; idx < registered_actor_slot(owner)->plane_count; ++idx, ++plane)
    {
        if (!(plane->flags & 3))
            continue;
        if (!(crossings & (uint32)1 << (idx & 31)))
            continue;
        if (idx >= prepared)
            runtime_error("segment plane count grew beyond produced distances", query_address);
        start_distance = distances[idx * 2];
        if (start_distance < 0)
            continue;
        best_distance = *best;
        abs_start_distance = start_distance;
        if (abs_start_distance < 0)
            abs_start_distance = -abs_start_distance;
        if (abs_start_distance >= (sint32)best_distance)
            continue;
        abs_end_distance = distances[idx * 2 + 1];
        if (abs_end_distance < 0)
            abs_end_distance = -abs_end_distance;
        denominator = abs_start_distance + abs_end_distance;
        numerator = (uint32)abs_start_distance << 12;
        if (!denominator || denominator == -1 && numerator == 0x80000000)
            runtime_error("segment interpolation signed division trap", query_address);
        xport_gte_write_data(8, (uint32)((sint32)numerator / denominator));
        y = (uint16)delta.vy;
        z = (uint16)delta.vz;
        xport_gte_write_data(9, ((uint16)delta.vx));
        xport_gte_write_data(10, y);
        xport_gte_write_data(11, z);
        xport_gte_execute(0x198003D);
        x = xport_gte_read_data(9);
        y = xport_gte_read_data(10);
        z = xport_gte_read_data(11);
        candidate_point.vx = (sint16)x;
        candidate_point.vy = (sint16)y;
        candidate_point.vz = (sint16)z;
        candidate_point.vx = (sint16)((uint16)candidate_point.vx + (uint16)local_start.vx);
        candidate_point.vy = (sint16)((uint16)candidate_point.vy + (uint16)local_start.vy);
        candidate_point.vz = (sint16)((uint16)candidate_point.vz + (uint16)local_start.vz);
        inner_count = registered_actor_slot(owner)->plane_count;
        rejected = 0;
        for (inner_idx = 0, inner = planes; inner_idx < inner_count; ++inner_idx, ++inner)
        {
            if (inner_idx == idx)
                continue;
            bit = (uint32)1 << (inner_idx & 31);
            if (!(plane->inside_mask & bit))
            {
                if (!(plane->near_mask & bit))
                    continue;
            }
            plane_z_distance = ((uint16)inner->n.z) | (uint32)(uint16)inner->distance << 16;
            xport_gte_write_control(0, ((uint16)inner->n.x) | (uint32)(uint16)inner->n.y << 16);
            xport_gte_write_control(1, plane_z_distance);
            y = (uint16)candidate_point.vy;
            z = (uint16)candidate_point.vz;
            xport_gte_write_data(9, ((uint16)candidate_point.vx));
            xport_gte_write_data(10, y);
            xport_gte_write_data(11, z);
            xport_gte_execute(0x41E012);
            candidate_dot = xport_gte_read_data(25);
            if (((sint32)((uint32)((sint32)candidate_dot >> 15) - (uint32)(sint32)inner->distance)) >= 0)
            {
                rejected = 1;
                break;
            }
        }
        if (rejected && inner_idx < registered_actor_slot(owner)->plane_count)
            continue;
        hit_distance = distances[idx * 2];
        if ((sint32)hit_distance < 0)
            hit_distance = 0 - hit_distance;
        *best = hit_distance;
        /* legacy repair: write produced XYZ only, preserving the destination point padding */
        point->vx = candidate_point.vx;
        point->vy = candidate_point.vy;
        point->vz = candidate_point.vz;
        n->vx = plane->n.x;
        n->vy = plane->n.y;
        n->vz = plane->n.z;
        n->pad = plane->distance;
        plane_flags = plane->flags;
        hit = 1;
        *flags = plane_flags;
    }
    if (hit)
    {
        SetRotMatrix(&registered_actor_slot(owner)->matrix);
        SetTransMatrix(&registered_actor_slot(owner)->matrix);
        xport_gte_write_data(0, (uint16)point->vx | (uint32)(uint16)point->vy << 16);
        xport_gte_write_data(1, (uint16)point->vz);
        xport_gte_execute(0x480012);
        pos[0] = xport_gte_read_data(25);
        pos[1] = xport_gte_read_data(26);
        pos[2] = xport_gte_read_data(27);
        xport_gte_write_data(0, (uint16)n->vx | (uint32)(uint16)n->vy << 16);
        xport_gte_write_data(1, (uint16)n->vz | (uint32)(uint16)n->pad << 16);
        xport_gte_execute(0x486012);
        point->vx = (sint16)pos[0];
        point->vy = (sint16)pos[1];
        point->vz = (sint16)pos[2];
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        n->vx = (sint16)x;
        n->vy = (sint16)y;
        n->vz = (sint16)z;
    }
    free(distances);
    return hit;
}

uint32 intersect_actor_shapes(uint32 owner, uint32 *owner_shape_output, uint32 target, uint32 *target_shape_output)
{
    uint32 owner_idx = 0, found = 0, target_idx;
    ACTOR_SHAPE *shape, *target_shape;
    uint32 count, radius, combined_radius, dx_sq, dy_sq, dz_sq, x, y, z, metric;
    count = registered_actor_slot(owner)->shape_count;
    if (!count)
        return 0;
    do
    {
        shape = &registered_actor_slot(owner)->shapes[owner_idx];
        if (shape->kind != 7)
        {
            target_idx = 0;
            count = registered_actor_slot(target)->shape_count;
            radius = shape->radius;
            if (count)
                do
                {
                    target_shape = &registered_actor_slot(target)->shapes[target_idx];
                    if (target_shape->kind != 7)
                    {
                        x = target_shape->center.wrap.x;
                        x -= shape->center.wrap.x;
                        y = target_shape->center.wrap.y;
                        z = target_shape->center.wrap.z;
                        y -= shape->center.wrap.y;
                        z -= shape->center.wrap.z;
                        xport_gte_write_data(9, x);
                        xport_gte_write_data(10, y);
                        xport_gte_write_data(11, z);
                        xport_gte_execute(0xA00428);
                        combined_radius = target_shape->radius;
                        combined_radius += radius;
                        metric = combined_radius * combined_radius;
                        dx_sq = xport_gte_read_data(25);
                        dy_sq = xport_gte_read_data(26);
                        dz_sq = xport_gte_read_data(27);
                        metric -= dx_sq + dy_sq + dz_sq;
                        if ((sint32)metric > 0)
                        {
                            shape->contact = 1;
                            target_shape->contact = 1;
                            registered_actor_slot(owner)->shape_bounds.hit_metric = metric;
                            registered_actor_slot(target)->shape_bounds.hit_metric = metric;
                            if (!found)
                            {
                                found = 1;
                                *owner_shape_output = owner_idx;
                                *target_shape_output = target_idx;
                            }
                        }
                    }
                    count = registered_actor_slot(target)->shape_count;
                    target_idx += 1;
                } while ((sint32)target_idx < (sint32)count);
        }
        count = registered_actor_slot(owner)->shape_count;
        owner_idx += 1;
    } while ((sint32)owner_idx < (sint32)count);
    return found;
}

uint32 intersect_actor_sphere(const uint32 point[3], uint32 target, const SVECTOR *dir, uint32 *distance_output)
{
    sint32 px, py, pz, dx, dy, dz, x, y, z, largest, prev_largest;
    uint32 radius, cross_x, cross_x_sq, cross_y, cross_y_sq, cross_z, sum;
    if (!registered_actor_slot(target)->bounds_radius)
        return 0;
    px = (sint16)(point[0] >> 16);
    py = (sint16)(point[1] >> 16);
    pz = (sint16)(point[2] >> 16);
    x = (sint16)(uint16)registered_actor_slot(target)->centers.world.x;
    y = (sint16)(uint16)registered_actor_slot(target)->centers.world.y;
    z = (sint16)(uint16)registered_actor_slot(target)->centers.world.z;
    dx = x - px;
    dy = y - py;
    dz = z - pz;
    xport_gte_write_control(0, (sint16)dx);
    xport_gte_write_control(2, (sint16)dy);
    xport_gte_write_control(4, (sint16)dz);
    y = dir->vy;
    z = dir->vz;
    xport_gte_write_data(9, dir->vx);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x178000C);
    cross_x = xport_gte_read_data(9);
    cross_y = xport_gte_read_data(10);
    cross_z = xport_gte_read_data(11);
    xport_gte_write_data(9, cross_x & 0xFFFF);
    xport_gte_write_data(10, cross_y & 0xFFFF);
    xport_gte_write_data(11, cross_z & 0xFFFF);
    xport_gte_execute(0xA00428);
    radius = registered_actor_slot(target)->bounds_radius;
    radius *= radius;
    cross_x_sq = xport_gte_read_data(25);
    cross_y_sq = xport_gte_read_data(26);
    sum = cross_x_sq + cross_y_sq + xport_gte_read_data(27);
    if ((sint32)radius < (sint32)sum)
        return 0;
    if (distance_output)
    {
        if (dx < 0)
            dx = -dx;
        if (dz < 0)
            dz = -dz;
        if (dy < 0)
            dy = -dy;
        largest = dx;
        if (largest < dy)
        {
            prev_largest = largest;
            largest = dy;
            dy = prev_largest;
        }
        if (largest < dz)
        {
            prev_largest = largest;
            largest = dz;
            dz = prev_largest;
        }
        sum = largest + ((dy + dz) >> 2);
        *distance_output = sum;
    }
    return 1;
}

static uint32 contact_plane_dot(const ACTOR_PLANE *plane, const SVECTOR *vector)
{
    uint32 plane_z_distance, y, z;
    plane_z_distance = ((uint16)plane->n.z) | (uint32)(uint16)plane->distance << 16;
    xport_gte_write_control(0, ((uint16)plane->n.x) | (uint32)(uint16)plane->n.y << 16);
    xport_gte_write_control(1, plane_z_distance);
    y = (uint16)vector->vy;
    z = (uint16)vector->vz;
    xport_gte_write_data(9, ((uint16)vector->vx));
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x41E012);
    return xport_gte_read_data(25);
}

static void contact_transform_vector(const SVECTOR *vector)
{
    xport_gte_write_data(0, (uint16)vector->vx | (uint32)(uint16)vector->vy << 16);
    xport_gte_write_data(1, (uint16)vector->vz);
    xport_gte_execute(0x486012);
}

uint32 test_convex_contact(uint32 object, uint32 other, SVECTOR *n_out, uint32 mode, uint32 peer_overlay)
{
    const ACTOR_PLANE *planes, *plane;
    SVECTOR center, top, bottom, movement, work;
    MATRIX matrix;
    uint32 rot[3], correction[3], predicted[3];
    sint32 distances[16], edges[16];
    uint32 idx, bit, near_mask = 0, inside_mask = 0, edge_mask = 0, contact_events = 0;
    uint32 center_x, center_z, forward_speed, center_dot, edge_dot, radius, support_y, other_support_flags, support_flags, nx, nz, pos_x_bits, pos_z_bits, frame_flags, contact_damage, delta_y, vel_x, vel_y, speed, pos_x, pos_y, pos_z, near_plane, grounded, threshold, height, damage_delay, step_x, step_y, vel_z, prev_x, prev_y, prev_z, pos_y_fixed, step_z, matching_planes, x, y, z, product, numerator, actor_flags;
    uint32 original_address = peer_overlay ? 0x8004C134 : 0x8004B6DC;
    sint32 top_y, plane_distance, movement_x, contact_threshold, vel_y_fixed, corner_y, ny, col_height, movement_z, largest, lower, last, penetration, divisor, quotient;
    if (!registered_actor_slot(other)->plane_count)
        return 0;
    center_x = (uint16)registered_actor_slot(object)->centers.world.x;
    planes = registered_actor_slot(other)->planes;
    center.vx = (sint16)center_x;
    bottom.vx = (sint16)center_x;
    top.vx = (sint16)center_x;
    top_y = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    top.vy = (sint16)top_y;
    center.vy = (sint16)(uint16)registered_actor_slot(object)->centers.world.y;
    col_height = (sint16)(registered_actor_slot(object)->col_height >> 16);
    bottom.vy = (sint16)(top_y - col_height);
    center_z = (uint16)registered_actor_slot(object)->centers.world.z;
    center.vz = (sint16)center_z;
    bottom.vz = (sint16)center_z;
    top.vz = (sint16)center_z;
    vel_x = (sint16)(registered_actor_slot(object)->motion.vel.wrap.x >> 16);
    step_x = registered_actor_slot(object)->motion.step.wrap.x;
    movement.vx = (sint16)(vel_x + step_x);
    vel_y = (sint16)(registered_actor_slot(object)->motion.vel.wrap.y >> 16);
    step_y = registered_actor_slot(object)->motion.step.wrap.y;
    movement.vy = (sint16)(vel_y + step_y);
    speed = registered_actor_slot(object)->motion.speed;
    vel_z = registered_actor_slot(object)->motion.vel.wrap.z;
    forward_speed = speed + vel_z;
    step_z = registered_actor_slot(object)->motion.step.wrap.z;
    movement.vz = (sint16)(step_z + ((sint32)forward_speed >> 16));
    inverse_actor_points(other, &center, &center, &top, &top, &bottom, &bottom);
    if (!movement.vx && !movement.vy && !movement.vz)
    {
        pos_x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
        prev_x = (sint16)(registered_actor_slot(object)->motion.frame_pos.wrap.x >> 16);
        movement.vx = (sint16)(pos_x - prev_x);
        pos_y = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
        prev_y = (sint16)(registered_actor_slot(object)->motion.frame_pos.wrap.y >> 16);
        movement.vy = (sint16)(pos_y - prev_y);
        pos_z = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
        prev_z = (sint16)(registered_actor_slot(object)->motion.frame_pos.wrap.z >> 16);
        movement.vz = (sint16)(pos_z - prev_z);
    }
    else
    {
        actor_flags = registered_actor_slot(object)->flags;
        if (actor_flags & 1)
        {
            rot[0] = 0;
            rot[1] = registered_actor_slot(object)->motion.rot.wrap.y;
            rot[2] = registered_actor_slot(object)->motion.rot.wrap.z;
            build_scaled_transform(registered_actor_slot(object)->motion.pos.axis, rot, registered_actor_slot(object)->scale.axis, &matrix);
            gte_SetRotMatrix(&matrix);
            gte_SetTransMatrix(&matrix);
        }
        else
        {
            SetRotMatrix(&registered_actor_slot(object)->matrix);
            SetTransMatrix(&registered_actor_slot(object)->matrix);
        }
        contact_transform_vector(&movement);
        x = xport_gte_read_data(9);
        y = xport_gte_read_data(10);
        z = xport_gte_read_data(11);
        movement.vx = (sint16)x;
        movement.vy = (sint16)y;
        movement.vz = (sint16)z;
    }
    inverse_actor_vector(other, &movement, &movement);
    if (registered_actor_slot(object)->support_flags & 1)
        return 0;
    for (idx = 0, plane = planes; idx < registered_actor_slot(other)->plane_count; ++idx, ++plane)
    {
        /* legacy repair: reject the original fixed-array overflow */
        if (idx >= 16)
            runtime_error("contact plane count exceeds native capacity16", original_address);
        center_dot = contact_plane_dot(plane, &center);
        plane_distance = plane->distance;
        distances[idx] = (uint32)((sint32)center_dot >> 15) - (uint32)plane_distance;
        if (plane->n.y < 0)
            edge_dot = contact_plane_dot(plane, &bottom);
        else
            edge_dot = contact_plane_dot(plane, &top);
        plane_distance = plane->distance;
        edges[idx] = (uint32)((sint32)edge_dot >> 15) - (uint32)plane_distance;
        bit = 1 << idx;
        if (distances[idx] < 0)
        {
            near_mask |= bit;
            inside_mask |= bit;
        }
        else
        {
            radius = registered_actor_slot(object)->bounds_radius;
            near_plane = 1;
            if ((sint32)radius < distances[idx])
            {
                movement_x = movement.vx;
                movement_z = movement.vz;
                if (movement_x < 0)
                    movement_x = -movement_x;
                if (movement_z < 0)
                    movement_z = -movement_z;
                lower = movement.vy;
                if (lower < 0)
                    lower = -lower;
                largest = movement_x;
                if (largest < lower)
                {
                    largest = lower;
                    lower = movement_x;
                }
                last = movement_z;
                if (largest < movement_z)
                {
                    last = largest;
                    largest = movement_z;
                }
                largest += (lower + last) >> 2;
                if (distances[idx] - largest > 0)
                    near_plane = 0;
            }
            if (near_plane)
                near_mask |= bit;
        }
        contact_threshold = (sint16)registered_actor_slot(object)->motion.contact_threshold;
        if (edges[idx] <= contact_threshold)
            edge_mask |= bit;
    }
    for (idx = 0, plane = planes; idx < registered_actor_slot(other)->plane_count; ++idx, ++plane)
    {
        if (idx >= 16)
            runtime_error("contact plane count exceeds native capacity16", original_address);
        bit = 1 << idx;
        vel_y_fixed = registered_actor_slot(object)->motion.vel.y;
        if (vel_y_fixed >= 0)
        {
            if (plane->flags & 1 && near_mask & bit)
            {
                if ((inside_mask & plane->inside_mask) == plane->inside_value)
                {
                    if ((near_mask & plane->near_mask) == plane->near_value)
                    {
                        product = plane->n.x * center.vx;
                        numerator = ((uint32)plane->distance << 15) - (product + plane->n.z * center.vz);
                        divisor = plane->n.y;
                        if (!divisor || divisor == -1 && numerator == 0x80000000)
                            runtime_error("contact plane signed division trap", original_address);
                        quotient = (sint32)numerator / divisor;
                        support_y = registered_actor_slot(other)->motion.pos.wrap.y;
                        registered_actor_slot(object)->motion.pos.wrap.y = support_y + ((uint32)quotient << 16);
                        other_support_flags = registered_actor_slot(other)->support_flags;
                        registered_actor_slot(other)->support_flags = other_support_flags | 8;
                        support_flags = registered_actor_slot(object)->support_flags;
                        registered_actor_slot(object)->motion.vel.wrap.y = 0;
                        registered_actor_slot(object)->support_flags = support_flags | 1;
                        registered_actor_slot(object)->parent_handle = other ? actor_slot_handle(registered_actor_slot(other)) : 0;
                        support_flags = registered_actor_slot(object)->support_flags;
                        grounded = registered_actor_slot(object)->motion.grounded;
                        registered_actor_slot(object)->support_flags = support_flags | 4;
                        if (!grounded)
                            contact_events |= 1;
                        registered_actor_slot(object)->motion.grounded = 1;
                    }
                }
            }
        }
        if (!mode && !(movement.vx || movement.vy || movement.vz))
            continue;
        if (!(plane->flags & 2) || !(near_mask & bit))
            continue;
        if (distances[idx] < 0)
            continue;

        if ((inside_mask & plane->inside_mask) != plane->inside_value)
            continue;
        matching_planes = near_mask & plane->near_mask;
        if (matching_planes != plane->near_value || (edge_mask & plane->near_mask) != matching_planes)
            continue;
        contact_threshold = (sint16)registered_actor_slot(object)->motion.contact_threshold;
        penetration = contact_threshold - edges[idx];
        if (penetration <= 0 && !mode)
            continue;
        corner_y = registered_actor_slot(other)->box_corners[0][1];
        if (center.vy < corner_y)
            continue;
        product = (uint32)plane->n.x * penetration;
        work.vy = 0;
        work.vx = (sint16)((sint32)((product << 1) + 0x8000) >> 16);
        product = (uint32)plane->n.z * penetration;
        work.vz = (sint16)((sint32)((product << 1) + 0x8000) >> 16);
        SetRotMatrix(&registered_actor_slot(other)->matrix);
        contact_transform_vector(&work);
        nx = plane->n.x;
        threshold = (sint16)registered_actor_slot(object)->motion.contact_threshold;
        product = (0 - nx) * threshold;
        work.vx = (sint16)((sint32)((product << 1) + 0x8000) >> 16);
        nz = plane->n.z;
        threshold = (sint16)registered_actor_slot(object)->motion.contact_threshold;
        product = (0 - nz) * threshold;
        work.vz = (sint16)((sint32)((product << 1) + 0x8000) >> 16);
        correction[0] = xport_gte_read_data(25);
        correction[1] = xport_gte_read_data(26);
        correction[2] = xport_gte_read_data(27);
        contact_transform_vector(&work);
        if (!mode)
        {
            pos_x_bits = registered_actor_slot(object)->motion.pos.wrap.x;
            registered_actor_slot(object)->motion.pos.wrap.x = pos_x_bits + (correction[0] << 16);
            pos_z_bits = registered_actor_slot(object)->motion.pos.wrap.z;
            registered_actor_slot(object)->motion.pos.wrap.z = pos_z_bits + (correction[2] << 16);
        }
        correction[0] = xport_gte_read_data(25);
        correction[1] = xport_gte_read_data(26);
        correction[2] = xport_gte_read_data(27);
        pos_x_bits = registered_actor_slot(object)->motion.pos.wrap.x;
        predicted[0] = pos_x_bits + (correction[0] << 16);
        height = registered_actor_slot(object)->col_height;
        pos_y_fixed = registered_actor_slot(object)->motion.pos.wrap.y;
        predicted[1] = pos_y_fixed - ((sint32)height >> 1);
        pos_z_bits = registered_actor_slot(object)->motion.pos.wrap.z;
        predicted[2] = pos_z_bits + (correction[2] << 16);
        if (!mode)
        {
            xport_gte_write_control(0, (uint16)movement.vx | (uint32)(uint16)movement.vy << 16);
            /* approved legacy repair: define only the private matrix row R21 */
            xport_gte_write_control(1, (uint16)movement.vz);
            y = (uint16)plane->n.y;
            z = (uint16)plane->n.z;
            xport_gte_write_data(9, ((uint16)plane->n.x));
            xport_gte_write_data(10, y);
            xport_gte_write_data(11, z);
            xport_gte_execute(0x41E012);
            if ((sint32)xport_gte_read_data(25) >= 0)
                continue;
        }
        if (!(plane->flags & 8))
        {
            frame_flags = registered_actor_slot(object)->frame_flags;
            registered_actor_slot(object)->frame_flags = frame_flags | 0x8000;
        }
        else
        {
            frame_flags = registered_actor_slot(object)->frame_flags;
            damage_delay = registered_actor_slot(object)->damage_delay;
            registered_actor_slot(object)->frame_flags = frame_flags | 0x40;
            if ((sint32)damage_delay <= 0)
            {
                actor_flags = registered_actor_slot(object)->flags;
                if (actor_flags & 5)
                {
                    contact_damage = registered_actor_slot(other)->contact_damage;
                    if (peer_overlay)
                        multiplayer_apply_damage(object, contact_damage, other);
                    else
                        level_apply_damage(object, contact_damage, other);
                }
            }
        }
        ny = plane->n.y;
        if (ny > 0 && registered_actor_slot(object)->motion.vel.y <= 0)
        {
            if (!registered_actor_slot(object)->motion.grounded)
            {
                product = (uint32)ny * penetration;
                delta_y = registered_actor_slot(object)->motion.delta.wrap.y;
                registered_actor_slot(object)->motion.delta.wrap.y = delta_y + ((product << 1) + 0x8000 & 0xFFFF0000);
            }
            registered_actor_slot(object)->motion.vel.wrap.y = 0;
            other_support_flags = registered_actor_slot(other)->support_flags;
            registered_actor_slot(other)->support_flags = other_support_flags | 0x10;
        }
        contact_events |= 2;
        registered_actor_slot(object)->motion.speed = 0;
        registered_actor_slot(object)->motion.vel.wrap.x = 0;
        registered_actor_slot(object)->motion.vel.wrap.z = 0;
        SetRotMatrix(&registered_actor_slot(other)->matrix);
        xport_gte_write_data(0, ((uint16)plane->n.x) | (uint32)(uint16)plane->n.y << 16);
        xport_gte_write_data(1, ((uint16)plane->n.z) | (uint32)(uint16)plane->distance << 16);
        xport_gte_execute(0x486012);
        x = xport_gte_read_data(9);
        y = xport_gte_read_data(10);
        z = xport_gte_read_data(11);
        n_out->vx = (sint16)x;
        n_out->vy = (sint16)y;
        n_out->vz = (sint16)z;
    }
    (void)predicted;
    return contact_events;
}

void col_floor_n(const COLLISION_GROUP *grp, uint32 idx, uint32 *n_out)
{
    const COLLISION_FACE *face = &grp->faces[idx];
    const SVECTOR *n = &grp->normals[face->n];
    sint32 x = n->vx;
    sint32 y = n->vy;
    sint32 z = n->vz;
    sint32 divisor;

    n_out[0] = (uint16)x | (uint32)(uint16)y << 16;
    n_out[1] = (uint16)z;
    if (y >= 0)
        return;
    if (x < 0)
        x = -x;
    if (z < 0)
        z = -z;
    divisor = (sint16)(z > x ? z : x);
    if (divisor > 0 && -y * 16 / divisor < 28)
        n_out[1] |= 0x10000;
}

uint32 contact_response(uint32 moving, uint32 other, uint32 peer_overlay)
{
    PROJECTILE_STATE *shot;
    SVECTOR point, n;
    uint32 moving_roles, effect_roles, best, hit_flags, hit, contact_hit = 0, query_moving, n_valid;
    uint32 other_kind, hit_x, hit_y, hit_z, nx, ny, nz, other_flags, other_roles, effect;
    sint32 count, smoke_count, sample;
    shot = actor_projectile(moving);
    if (projectile_shooter(shot) == other)
        return 0;
    other_kind = registered_actor_slot(other)->kind;
    if (other_kind - 0x13F0 < 10)
        return 0;
    moving_roles = registered_actor_slot(moving)->roles;
    best = 0x7FFF;
    query_moving = (moving_roles & 4) != 0;
    if (query_moving)
    {
        hit = test_motion_planes(moving, other, &best, &point, &n, &hit_flags, peer_overlay ? 0x8004BB48 : 0x8004B0F0);
    }
    else
        hit = test_convex_contact(moving, other, &n, 0, peer_overlay);
    if (!hit)
        return 0;
    n_valid = query_moving || hit & 2;
    other_kind = registered_actor_slot(other)->kind;
    if (other_kind != 0x1777)
    {
        contact_hit = 1;
        moving_roles = registered_actor_slot(moving)->roles;
        if (moving_roles & 4)
        {
            /* legacy repair: preserve position when the selected query produced no point */
            if (query_moving)
            {
                hit_x = point.vx;
                registered_actor_slot(moving)->motion.pos.wrap.x = hit_x << 16;
                hit_y = point.vy;
                registered_actor_slot(moving)->motion.pos.wrap.y = hit_y << 16;
                hit_z = point.vz;
                registered_actor_slot(moving)->motion.pos.wrap.z = hit_z << 16;
            }
            if (n_valid)
            {
                nx = (uint16)n.vx;
                registered_actor_slot(moving)->contact_n.vx = (sint16)(0 - nx);
                ny = (uint16)n.vy;
                registered_actor_slot(moving)->contact_n.vy = (sint16)(0 - ny);
                nz = (uint16)n.vz;
                registered_actor_slot(moving)->contact_n.vz = (sint16)(0 - nz);
            }
        }
        else if (n_valid)
        {
            if (query_moving)
            {
                registered_actor_slot(moving)->contact_n = n;
            }
            else
            {
                /* keep the original padding when the query returns only xyz */
                SVECTOR *hit_n = &registered_actor_slot(moving)->contact_n;
                hit_n->vx = n.vx;
                hit_n->vy = n.vy;
                hit_n->vz = n.vz;
            }
        }
        if (shot->flags & 0x100)
        {
            registered_actor_slot(moving)->contact_n.vz = (sint16)0;
            registered_actor_slot(moving)->contact_n.vy = (sint16)0;
            registered_actor_slot(moving)->contact_n.vx = (sint16)0;
            if (peer_overlay)
                effect = multiplayer_create_explosion(moving, 6, 6, 0x4B, 0x10000, 0x1000, 0x40000, 5, 0);
            else
                effect = level_create_explosion(moving, 6, 6, 0x4B, 0x10000, 0x1000, 0x40000, 5, 0);
            if (effect)
            {
                other_flags = registered_actor_slot(other)->flags;
                if (other_flags & 0x10000000)
                {
                    effect_roles = registered_actor_slot(effect)->roles;
                    registered_actor_slot(effect)->roles = effect_roles | 0x100000;
                }
            }
            if (peer_overlay)
            {
                multiplayer_play_projectile_sounds(moving);
                multiplayer_remove_actor(moving);
            }
            else
            {
                level_play_projectile_sounds(moving);
                level_remove_actor(moving);
            }
            return contact_hit;
        }
        other_roles = registered_actor_slot(other)->roles;
        if (other_roles & 0x4000)
        {
            if (peer_overlay)
                multiplayer_play_impact_sparks(moving);
            else
                level_play_impact_sparks(moving);
            count = ((sint32)(random_next() * 3) >> 15) + 2;
            smoke_count = ((sint32)(random_next() << 2) >> 15) + 6;
            if (peer_overlay)
                multiplayer_create_particle_burst(registered_actor_slot(moving)->motion.pos.axis, 1, count, 0x1E, 0x19, 15, 100, 0x3F4, 0xE0, 0x3E0, 0xFE, 15, 0x10000, 1, smoke_count);
            else
                level_create_particle_burst(registered_actor_slot(moving)->motion.pos.axis, 1, count, 0x1E, 0x19, 15, 100, 0x3F4, 0xE0, 0x3E0, 0xFE, 15, 0x10000, 1, smoke_count);
        }
        other_kind = registered_actor_slot(other)->kind;
        if (other_kind == 0x1402)
        {
            sample = ((sint32)random_next() >> 15) + 12;
            if (peer_overlay)
                multiplayer_play_voice(0, sample, moving, 0x20000, 0, 0x10000, 0x4CCD, 0, 0, 0, 0);
            else
                level_play_voice(0, sample, moving, 0x20000, 0, 0x10000, 0x4CCD, 0, 0, 0, 0);
        }
        if (peer_overlay)
            multiplayer_remove_actor(moving);
        else
            level_remove_actor(moving);
    }
    moving_roles = registered_actor_slot(moving)->roles;
    if (moving_roles & 4)
    {
        if (peer_overlay)
            multiplayer_object_touch(other, moving);
        else
            level_object_touch(other, moving);
    }
    return contact_hit;
}

static uint32 contact_corner(uint32 first_axis, uint32 first_other, uint32 second_axis, uint32 second_other, uint32 point_axis, uint32 point_other, uint32 radius_axis, uint32 radius_other, uint32 nonnegative)
{
    return ((uint32)((sint32)first_other > (sint32)second_other) == nonnegative ? point_axis + radius_axis : point_axis - radius_axis) & 0xFFFF | ((uint32)((sint32)first_axis > (sint32)second_axis) == nonnegative ? point_other - radius_other : point_other + radius_other) << 16;
}

static void contact_edge(uint32 edge_start, uint32 edge_end, uint32 corner)
{
    xport_gte_write_data(12, edge_start);
    xport_gte_write_data(13, edge_end);
    xport_gte_write_data(14, corner);
    xport_gte_execute(0x1400006);
}

uint32 test_vertical_contact(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *vertex_a, const SVECTOR *vertex_b, const SVECTOR *vertex_c, const SVECTOR *plane)
{
    uint32 half_height, middle, axis, nonnegative, point_axis;
    uint32 first_axis, first_other, second_axis, second_other, proj_a, proj_b, proj_c, corner, signed_area;
    half_height = (sint32)height >> 1;
    middle = point->vy + half_height;

    axis = (plane->vx < 0 ? -plane->vx : (sint32)plane->vx) < (plane->vz < 0 ? -plane->vz : (sint32)plane->vz) ? 0 : 4;
    nonnegative = !axis ? plane->vz < 0 : plane->vx > 0;
    /* keep full32 radius and half-height until the original short packing */
    first_axis = (axis ? vertex_a->vz : vertex_a->vx);
    first_other = vertex_a->vy;
    point_axis = axis ? point->vz : point->vx;
    second_axis = (axis ? vertex_b->vz : vertex_b->vx);
    second_other = vertex_b->vy;
    proj_a = first_axis & 0xFFFF | first_other << 16;
    proj_b = second_axis & 0xFFFF | second_other << 16;
    contact_edge(proj_a, proj_b, contact_corner(first_axis, first_other, second_axis, second_other, point_axis, middle, radius, half_height, nonnegative));

    proj_c = (axis ? vertex_c->vz : vertex_c->vx) & 0xFFFF | (uint32)vertex_c->vy << 16;
    signed_area = xport_gte_read_data(24);
    if (nonnegative ? (sint32)signed_area < 0 : (sint32)signed_area > 0)
        return 0;

    contact_edge(proj_b, proj_c, contact_corner(second_axis, second_other, (axis ? vertex_c->vz : vertex_c->vx), vertex_c->vy, point_axis, middle, radius, half_height, nonnegative));

    corner = contact_corner((axis ? vertex_c->vz : vertex_c->vx), vertex_c->vy, (axis ? vertex_a->vz : vertex_a->vx), vertex_a->vy, point_axis, middle, radius, half_height, nonnegative);
    signed_area = xport_gte_read_data(24);
    if (nonnegative ? (sint32)signed_area < 0 : (sint32)signed_area > 0)
        return 0;
    contact_edge(proj_c, proj_a, corner);
    signed_area = xport_gte_read_data(24);
    return nonnegative ? (sint32)signed_area >= 0 : (sint32)signed_area <= 0;
}

uint32 intersect_cylinder_triangle(const SVECTOR *point, uint32 radius, uint32 height, uint32 mode, const SVECTOR *vertex_a, const SVECTOR *vertex_b, const SVECTOR *vertex_c, const SVECTOR *plane)
{
    uint16 work_x, work_y;
    const SVECTOR *sel[3], *vertex;
    uint32 px, pz, y;
    uint32 minimum, maximum, bottom, top, nx, ny, nz, wall, mag, sq, dx_sq, proj_a, proj_b, proj_c, distance_sq, signed_area;
    uint32 idx, count = 0, mask = 0, nonnegative, corner;
    px = point->vx;
    pz = point->vz;
    if ((sint32)(px + radius) < (sint32)(uint32)vertex_a->vx || (sint32)((sint32)(uint32)vertex_b->vx < (sint32)(uint32)vertex_c->vx ? (uint32)vertex_c->vx : (uint32)vertex_b->vx) < (sint32)(px - radius))
        return 0;

    minimum = (sint32)(uint32)vertex_a->vz < (sint32)(uint32)vertex_b->vz ? (uint32)vertex_a->vz : (uint32)vertex_b->vz;
    if ((sint32)(uint32)vertex_c->vz < (sint32)minimum)
        minimum = vertex_c->vz;
    if ((sint32)(pz + radius) < (sint32)minimum)
        return 0;
    maximum = (sint32)(uint32)vertex_a->vz < (sint32)(uint32)vertex_b->vz ? (uint32)vertex_b->vz : (uint32)vertex_a->vz;
    if ((sint32)maximum < (sint32)(uint32)vertex_c->vz)
        maximum = vertex_c->vz;
    if ((sint32)maximum < (sint32)(pz - radius))
        return 0;

    bottom = point->vy;
    minimum = (sint32)(uint32)vertex_a->vy < (sint32)(uint32)vertex_b->vy ? (uint32)vertex_a->vy : (uint32)vertex_b->vy;
    maximum = (sint32)(uint32)vertex_a->vy < (sint32)(uint32)vertex_b->vy ? (uint32)vertex_b->vy : (uint32)vertex_a->vy;
    if ((sint32)(uint32)vertex_c->vy < (sint32)minimum)
        minimum = vertex_c->vy;
    if ((sint32)maximum < (sint32)(uint32)vertex_c->vy)
        maximum = vertex_c->vy;
    if ((sint32)maximum < (sint32)bottom)
        return 0;
    top = bottom + height;
    if ((sint32)top < (sint32)minimum)
        return 0;
    mag = (sint32)radius < 0 ? 0 - radius : radius;

    y = (uint16)(mag >> 16);
    /* legacy repair: define only the unproduced third SQR input */
    xport_gte_write_data(9, ((uint16)mag));
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, 0);
    xport_gte_execute(0xA00428);
    sq = xport_gte_read_data(25);
    nz = plane->vz;
    nx = plane->vx;
    if ((sint32)nz < 0)
        nz = 0 - nz;
    ny = plane->vy;
    if ((sint32)nx < 0)
        nx = 0 - nx;
    if ((sint32)ny < 0)
        ny = 0 - ny;
    wall = (sint32)ny < (sint32)((sint32)nx < (sint32)nz ? nz : nx);
    if ((sint32)(uint32)vertex_a->vy < (sint32)top && (sint32)bottom < (sint32)(uint32)vertex_a->vy)
        mask |= 1;
    if ((sint32)(uint32)vertex_b->vy < (sint32)top && (sint32)bottom < (sint32)(uint32)vertex_b->vy)
        mask |= 2;
    if ((sint32)(uint32)vertex_c->vy < (sint32)top && (sint32)bottom < (sint32)(uint32)vertex_c->vy)
        mask |= 4;
    /* the seven original targets visit admitted vertices in first/second/third order */
    if (mask & 1)
        sel[count++] = vertex_a;
    if (mask & 2)
        sel[count++] = vertex_b;
    if (mask & 4)
        sel[count++] = vertex_c;
    if (count)
    {
        work_x = sel[0]->vx - px;
        work_y = sel[0]->vz - pz;
        for (idx = 0; idx < count; ++idx)
        {
            y = work_y;
            xport_gte_write_data(9, work_x);
            xport_gte_write_data(10, y);
            xport_gte_write_data(11, 0);
            xport_gte_execute(0xA00428);
            if (idx + 1 < count)
            {
                vertex = sel[idx + 1];
                work_x = vertex->vx - px;
                work_y = vertex->vz - pz;
            }
            dx_sq = xport_gte_read_data(25);
            distance_sq = dx_sq + xport_gte_read_data(26);
            if (distance_sq < sq)
            {
                if (wall || !mode)
                    return 1;
                return (sint32)(uint32)plane->vy >= 0;
            }
        }
    }
    if (wall)
        return test_vertical_contact(point, radius, height, vertex_a, vertex_b, vertex_c, plane);
    if (mode)
    {
        if ((sint32)(uint32)plane->vy < 0)
            return 0;
    }

    proj_a = vertex_a->vx & 0xFFFF | (uint32)vertex_a->vz << 16;
    proj_b = vertex_b->vx & 0xFFFF | (uint32)vertex_b->vz << 16;
    nonnegative = (sint32)(uint32)plane->vy >= 0;

    contact_edge(proj_a, proj_b, contact_corner(vertex_a->vx, vertex_a->vz, vertex_b->vx, vertex_b->vz, px, pz, radius, radius, nonnegative));

    proj_c = vertex_c->vx & 0xFFFF | (uint32)vertex_c->vz << 16;
    signed_area = xport_gte_read_data(24);
    if (nonnegative ? (sint32)signed_area < 0 : (sint32)signed_area > 0)
        return 0;

    contact_edge(proj_b, proj_c, contact_corner(vertex_b->vx, vertex_b->vz, vertex_c->vx, vertex_c->vz, px, pz, radius, radius, nonnegative));

    corner = contact_corner(vertex_c->vx, vertex_c->vz, vertex_a->vx, vertex_a->vz, px, pz, radius, radius, nonnegative);
    signed_area = xport_gte_read_data(24);
    if (nonnegative ? (sint32)signed_area < 0 : (sint32)signed_area > 0)
        return 0;
    contact_edge(proj_c, proj_a, corner);
    signed_area = xport_gte_read_data(24);
    return nonnegative ? (sint32)signed_area >= 0 : (sint32)signed_area <= 0;
}

sint32 col_select_contact(uint32 peer_overlay, uint32 start_idx, uint32 count, const uint32 prev[3], const uint32 pos[3], uint32 radius, uint32 lower_height, SVECTOR **planes, uint16 *distances)
{
    uint32 sel = 0xFFFFFFFF, closest = 0x7FFFFFFF, cur_distance, prev_distance;
    SVECTOR *plane;
    if (count > 32 || start_idx > count)
        runtime_error("Native collision selector array bounds", count);
    if (peer_overlay > 1)
        runtime_error("Unknown native collision selector image", peer_overlay);
    while ((sint32)start_idx < (sint32)count)
    {
        plane = planes[start_idx];
        if (plane)
        {
            plane->pad = (sint16)(uint32)distances[start_idx];
            cur_distance = peer_overlay ? multiplayer_contact_distance(plane, pos, lower_height, radius) : level_contact_distance(plane, pos, lower_height, radius);
            if ((sint32)cur_distance < 0)
            {
                prev_distance = peer_overlay ? multiplayer_contact_distance(plane, prev, lower_height, 0) : level_contact_distance(plane, prev, lower_height, 0);
                if ((sint32)prev_distance < (sint32)closest)
                {
                    closest = prev_distance;
                    sel = start_idx;
                }
            }
        }
        ++start_idx;
    }
    return (sint32)sel;
}

uint32 collect_region_contacts(uint32 peer_overlay, const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *n, uint16 *auxiliary, SVECTOR **planes, uint16 *distances, uint32 capacity, uint32 filter, uint32 mode, uint32 output_base)
{
    struct
    {
        sint16 node, left, right, near_z, far_z;
    } pending[8];

    COLLISION_GROUP *grp;
    const COLLISION_NODE *nodes, *node;
    const sint16 *idx;
    const COLLISION_FACE *faces;
    uint32 count = 0, depth = 0;
    sint32 x, z, left, right, near_z, far_z, split, child, added;
    if (peer_overlay > 1)
        runtime_error("Unknown native collision region image", peer_overlay);
    x = point->vx;
    grp = col_world.contact.sel;
    z = point->vz;
    left = grp->min_x;
    right = grp->max_x;
    near_z = grp->min_z;
    far_z = grp->max_z;
    nodes = grp->nodes;
    faces = grp->faces;
    node = nodes;
    for (;;)
    {
        if (node->left < 0)
        {
            idx = col_world.contact.sel->indices + (uint32)node->right;
            added = collect_leaf_contacts(peer_overlay, point, radius, height, faces, idx, (sint32)((sint16) ~(uint16)node->left), n, filter, auxiliary, planes, distances, capacity, count, mode, output_base);
            if (added > 0)
            {
                count += added;
                if ((sint32)count >= (sint32)capacity)
                    return count;
            }
            if (!depth)
                return count;
            --depth;
            left = pending[depth].left;
            right = pending[depth].right;
            near_z = pending[depth].near_z;
            far_z = pending[depth].far_z;
            child = pending[depth].node;
        }
        else
        {
            child = node->right;
            if (child >= 0)
            {
                split = (uint32)left + node->split;
                if ((sint32)(x - radius) < split)
                {
                    if (split < (sint32)(x + radius) && depth < 8)
                    {
                        pending[depth].left = (sint16)split;
                        pending[depth].right = (sint16)right;
                        pending[depth].near_z = (sint16)near_z;
                        pending[depth].far_z = (sint16)far_z;
                        pending[depth].node = node->right;
                        ++depth;
                    }
                    child = node->left;
                    right = split - 1u;
                }
                else
                    left = split;
            }
            else
            {
                split = (uint32)near_z + node->split;
                if ((sint32)(z - radius) < split)
                {
                    if (split < (sint32)(z + radius) && depth < 8)
                    {
                        pending[depth].left = (sint16)left;
                        pending[depth].right = (sint16)right;
                        pending[depth].near_z = (sint16)split;
                        pending[depth].far_z = (sint16)far_z;
                        pending[depth].node = (sint16) ~(uint16)node->right;
                        ++depth;
                    }
                    child = node->left;
                    far_z = split - 1u;
                }
                else
                {
                    near_z = split;
                    child = ~child;
                }
            }
        }
        node = nodes + child;
    }
}

uint32 collect_contact_candidates(uint32 peer_overlay, const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *n, uint16 *auxiliary, SVECTOR **planes, uint16 *distances, uint32 capacity, uint32 filter, uint32 mode)
{
    COLLISION_GROUP *grp;
    uint32 total = 0, idx = 0, count, x, z, added;
    if (peer_overlay > 1)
        runtime_error("Unknown native collision collection image", peer_overlay);
    if (capacity > 32)
        runtime_error("Native collision candidate capacity", capacity);
    if ((sint32)col_world.contact.count <= 0)
        return 0;
    do
    {
        x = point->vx;
        z = point->vz;
        grp = peer_overlay ? multiplayer_contact_grp_near(x, z, radius, idx) : level_contact_grp_near(x, z, radius, idx);
        col_world.contact.sel = grp;
        if (grp)
        {
            added = collect_region_contacts(peer_overlay, point, radius, height, n, auxiliary, planes, distances, capacity - total, filter, mode, total);
            if (added)
                total += added;
        }
        if ((sint32)total >= (sint32)capacity)
            break;
        count = col_world.contact.count;
        ++idx;
    } while ((sint32)idx < (sint32)count);
    return total;
}

uint32 cylinder_crosses_plane(uint32 peer_overlay, const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *plane)
{
    uint32 point_z_pad, n_y, n_z;
    uint32 mac, first_distance, second_distance, x, z;
    if (peer_overlay > 1)
        runtime_error("Unknown native collision plane image", peer_overlay);
    point_z_pad = (uint16)point->vz | (uint32)(uint16)point->pad << 16;
    xport_gte_write_control(0, (uint16)point->vx | (uint32)(uint16)point->vy << 16);
    xport_gte_write_control(1, point_z_pad);
    n_y = (uint16)plane->vy;
    n_z = (uint16)plane->vz;
    xport_gte_write_data(9, ((uint16)plane->vx));
    xport_gte_write_data(10, n_y);
    xport_gte_write_data(11, n_z);
    xport_gte_execute(0x41E012);
    mac = xport_gte_read_data(25);
    first_distance = (uint32)((sint32)mac >> 15) + ((uint32)(sint32)plane->pad);
    if ((sint32)(first_distance ^ first_distance + ((sint32)(height * plane->vy) >> 15)) < 0)
        return 1;
    if ((sint32)first_distance < 0)
        return 0;
    x = point->vx;
    x = plane->vx > 0 ? x - radius : x + radius;
    z = point->vz;
    z = plane->vz > 0 ? z - radius : z + radius;
    xport_gte_write_control(0, (uint32)((uint16)point->vy) << 16 | (uint16)x);
    /* approved legacy repair: only unproduced private R21 is zero; first input row remains intact */
    xport_gte_write_control(1, (uint16)z);
    n_y = (uint16)plane->vy;
    n_z = (uint16)plane->vz;
    xport_gte_write_data(9, ((uint16)plane->vx));
    xport_gte_write_data(10, n_y);
    xport_gte_write_data(11, n_z);
    xport_gte_execute(0x41E012);
    mac = xport_gte_read_data(25);
    second_distance = (uint32)((sint32)mac >> 15) + ((uint32)(sint32)plane->pad);
    return (sint32)(second_distance ^ second_distance + ((sint32)(height * plane->vy) >> 15)) < 0 || (sint32)(second_distance ^ first_distance) < 0;
}

uint32 collect_leaf_contacts(uint32 peer_overlay, const SVECTOR *point, uint32 radius, uint32 height, const COLLISION_FACE *triangles, const sint16 *indices, uint32 idx_count, const SVECTOR *n, uint32 mode, uint16 *auxiliary, SVECTOR **planes, uint16 *distances, uint32 capacity, uint32 prev_count, uint32 filter, uint32 output_base)
{
    const COLLISION_FACE *triangle;
    COLLISION_GROUP *region;
    uint32 total = prev_count, face_idx = 0, idx, plane_idx, plane_distance;
    SVECTOR *plane;
    const SVECTOR *vertices, *vertex_a, *vertex_b, *vertex_c;
    uint32 first_index, second_index, third_index, approaching, found, cursor;
    CONTACT_GEOMETRY *geometry;
    if (peer_overlay > 1)
        runtime_error("Unknown native collision leaf image", peer_overlay);
    if (output_base > 32 || capacity > 32 - output_base || prev_count > capacity)
        runtime_error("Native collision leaf array bounds", prev_count);
    idx_count = (sint16)idx_count;
    while ((sint32)face_idx < (sint32)idx_count)
    {
        idx = *indices;
        triangle = triangles + idx;
        plane_idx = triangle->n;
        region = col_world.contact.sel;
        first_index = triangle->vertices[0];
        second_index = triangle->vertices[1];
        third_index = triangle->vertices[2];
        plane_distance = (uint16)triangle->distance;
        vertices = region->vertices;
        plane = &region->normals[plane_idx];
        vertex_a = vertices + first_index;
        vertex_b = vertices + second_index;
        vertex_c = vertices + third_index;
        plane->pad = (sint16)plane_distance;
        if (!intersect_cylinder_triangle(point, radius, height, mode, vertex_a, vertex_b, vertex_c, plane))
            goto next_leaf_triangle;
        approaching = 1;
        if (filter)
        {
            approaching = movement_dot_product(n, plane) >> 31;
        }
        if (!approaching)
            goto next_leaf_triangle;
        if (!cylinder_crosses_plane(peer_overlay, point, radius, height, plane))
            goto next_leaf_triangle;
        found = 0;
        if ((sint32)total > 0)
        {
            idx = *indices;
            while ((sint32)found < (sint32)total)
            {
                if ((uint32)((sint16)auxiliary[(output_base + found)]) == idx)
                    break;
                ++found;
            }
            if ((sint32)found < (sint32)total)
                goto next_leaf_triangle;
        }
        /* keep every accepted write within the remaining regional capacity */
        if (total >= capacity || output_base > 0xFFFFFFFF - total)
            runtime_error("Collision candidate capacity before write", total);
        cursor = output_base + total;
        if (cursor >= 32)
            runtime_error("Native collision geometry slot before write", cursor);
        if (!filter)
        {
            geometry = &col_world.contacts[cursor];
            geometry->vertices[0] = *vertex_a;
            geometry->vertices[1] = *vertex_b;
            geometry->vertices[2] = *vertex_c;
            geometry->plane = *plane;
        }
        planes[cursor] = plane;
        ++total;
        distances[cursor] = triangle->distance;
        auxiliary[cursor] = (uint16)*indices;
        if ((sint32)total >= (sint32)capacity)
            return total - prev_count;
    next_leaf_triangle:
        ++indices;
        ++face_idx;
    }
    return total - prev_count;
}

static uint32 movement_dot_product(const SVECTOR *point, const SVECTOR *plane)
{
    uint32 point_words[2], y, z;
    memcpy(point_words, point, sizeof(point_words));
    xport_gte_write_control(0, point_words[0]);
    xport_gte_write_control(1, point_words[1]);
    y = (uint16)plane->vy;
    z = (uint16)plane->vz;
    xport_gte_write_data(9, ((uint16)plane->vx));
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x41E012);
    return xport_gte_read_data(25);
}

uint32 check_actor_movement(uint32 peer_overlay, uint32 owner, const SVECTOR *n, const uint32 prev_pos[3], uint32 *contact_output)
{
    SVECTOR point, facing, movement;
    const SVECTOR *vertices;
    uint16 auxiliary[32], distances[32];
    SVECTOR *planes[32], *plane;
    uint32 *pos;
    uint32 radius, height, steering_reservation, lower_height, query_height, pos_y, contact_mode, steering_modes, reverse_facing, point_dot, contact_flags, mode, offset, bound;
    uint32 count, idx, plane_distance, x, y, z, cross_y, mag, distance;
    uint32 best[3] = {0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF};
    uint32 category, applied, remaining, sel, facing_produced = 0;
    uint32 query_address = peer_overlay ? 0x80073B10 : 0x80078F60;
    radius = (sint16)registered_actor_slot(owner)->col_radius;
    height = (sint16)(registered_actor_slot(owner)->col_height >> 16);
    steering_reservation = registered_actor_slot(owner)->steering.allocation;
    lower_height = height - 16;
    query_height = height - 20;
    /* legacy repair: define only the private fourth halfwords */
    point.pad = 0;
    facing.pad = 0;
    movement.pad = 0;
    point.vx = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    pos_y = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
    point.vy = (sint16)(pos_y - lower_height);
    point.vz = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    contact_mode = 0;
    *contact_output = contact_mode;
    if (peer_overlay)
        multiplayer_collect_contact_groups();
    else
        level_collect_contact_groups();
    mode = 1;
    bound = radius;
    if (steering_reservation)
    {
        contact_flags = registered_actor_slot(owner)->steering.contact_flags;
        steering_modes = registered_actor_slot(owner)->steering.modes;
        registered_actor_slot(owner)->steering.contact_flags = contact_flags & 0xFFFFFFE3;
        if (steering_modes & 4)
        {
            offset = registered_actor_slot(owner)->steering.limit_idx;
            reverse_facing = registered_actor_slot(owner)->steering.reverse_facing;
            if (offset >= 2)
                runtime_error("Invalid steering limit", offset);
            bound = registered_actor_slot(owner)->steering.limit[offset];
            x = (uint16)registered_actor_slot(owner)->matrix.m[0][2];
            facing.vy = 0;
            if (reverse_facing)
                x = 0 - x;
            facing.vx = (sint16)x;
            z = (uint16)registered_actor_slot(owner)->matrix.m[2][2];
            if (reverse_facing)
                z = 0 - z;
            facing.vz = (sint16)z;
            facing_produced = 1;
            registered_actor_slot(owner)->steering.limit[offset] = registered_actor_slot(owner)->steering.default_limit[offset];
            if ((sint32)bound < (sint32)radius)
                bound = radius;
            mode = 0;
        }
    }
    count = collect_contact_candidates(peer_overlay, &point, bound, query_height, n, auxiliary, planes, distances, 32, 1, mode);
    if (count > 32)
        runtime_error("native collision candidate capacity", query_address);
    if (!count)
        return 0;
    if (steering_reservation && registered_actor_slot(owner)->steering.modes & 4)
    {
        if (!facing_produced)
            runtime_error("collision facing has no producer", query_address);
        for (idx = 0; idx < count; ++idx)
        {
            plane = planes[idx];
            if (!plane)
                continue;

            mag = (sint32)(uint32)plane->vy < 0 ? 0 - (uint32)plane->vy : (uint32)plane->vy;
            plane->pad = (sint16)(uint32)distances[idx];
            if ((sint32)mag < 0x5A80)
            {
                if ((sint32)movement_dot_product(&facing, plane) >> 12 < 12000)
                {
                    y = facing.vy;
                    xport_gte_write_control(0, facing.vx);
                    z = facing.vz;
                    xport_gte_write_control(2, y);
                    xport_gte_write_control(4, z);
                    y = plane->vy;
                    z = plane->vz;
                    xport_gte_write_data(9, plane->vx);
                    xport_gte_write_data(10, y);
                    xport_gte_write_data(11, z);
                    xport_gte_execute(0x178000C);
                    xport_gte_read_data(25);
                    cross_y = xport_gte_read_data(26);
                    xport_gte_read_data(27);
                    point_dot = movement_dot_product(&point, plane);
                    plane_distance = (sint16)distances[idx];
                    distance = movement_dot_product(&point, plane) + plane_distance;
                    if ((sint32)(point_dot + plane_distance) < 0)
                        distance = 0 - distance;
                    category = 3;
                    if ((sint32)((sint32)cross_y < 0 ? 0 - cross_y : cross_y) < 0x5001)
                        category = 0;
                    else if ((sint32)cross_y >= 0x5001)
                        category = 1;
                    else if ((sint32)cross_y < -0x5000)
                        category = 2;
                    if (category < 3 && (sint32)distance < (sint32)best[category])
                    {
                        ACTOR_STEERING *steering = &registered_actor_slot(owner)->steering;
                        STEERING_CONTACT *contact = &steering->contacts[category];
                        steering->facing = facing;
                        contact->n = *plane;
                        contact->distance = distance;
                        contact_flags = steering->contact_flags;
                        best[category] = distance;
                        contact->cross_y = cross_y;
                        registered_actor_slot(owner)->steering.contact_flags = contact_flags | 4u << category;
                    }
                }
            }
            vertices = col_world.contacts[idx].vertices;
            if (intersect_cylinder_triangle(&point, radius, query_height, 1, &vertices[0], &vertices[1], &vertices[2], plane))
            {
                if ((sint32)movement_dot_product(n, plane) < 0)
                {
                    if (cylinder_crosses_plane(peer_overlay, &point, radius, query_height, plane))
                        continue;
                }
            }
            planes[idx] = NULL;
        }
    }
    pos = registered_actor_slot(owner)->motion.pos.axis;
    applied = 0;
    remaining = count;
    for (;;)
    {
        sel = col_select_contact(peer_overlay, 0, count, prev_pos, pos, radius, lower_height, planes, distances);
        if ((sint32)sel < 0)
            break;
        if (sel >= count)
            runtime_error("native collision selected index", query_address);
        applied = 1;
        remaining -= 1;
        plane = planes[sel];
        plane->pad = (sint16)(uint32)distances[sel];
        if (peer_overlay)
            multiplayer_resolve_contact(plane, pos, prev_pos, lower_height, radius + 4);
        else
            level_resolve_contact(plane, pos, prev_pos, lower_height, radius + 4);
        if ((sint32)remaining < 0)
            break;
    }
    movement.vx = (sint16)((uint32)((sint16)(pos[0] >> 16)) - (uint32)((sint16)(prev_pos[0] >> 16)));
    movement.vy = (sint16)((uint32)((sint16)(pos[1] >> 16)) - (uint32)((sint16)(prev_pos[1] >> 16)));
    movement.vz = (sint16)((uint32)((sint16)(pos[2] >> 16)) - (uint32)((sint16)(prev_pos[2] >> 16)));
    if (!applied)
    {
        contact_mode = 2;
        *contact_output = contact_mode;
        return 0;
    }
    point.vx = (sint16)(pos[0] >> 16);
    point.vy = (sint16)(pos[1] >> 16);
    point.vz = (sint16)(pos[2] >> 16);
    count = collect_contact_candidates(peer_overlay, &point, radius, query_height, &movement, auxiliary, planes, distances, 32, 1, 1);
    if (count > 32)
        runtime_error("native collision candidate capacity", query_address);
    contact_mode = 2;
    if (count)
    {
        sel = col_select_contact(peer_overlay, 0, count, prev_pos, pos, radius, lower_height, planes, distances);
        if ((sint32)sel >= 0 && sel >= count)
            runtime_error("native collision selected index", query_address);
        contact_mode = (sint32)sel < 0 ? 2 : 1;
    }
    *contact_output = contact_mode;
    return count;
}
