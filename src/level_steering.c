#include "level_steering.h"

#include "actors.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_types.h"
#include "heap.h"
#include "level_actors.h"
#include "level_animation.h"
#include "level_collision.h"
#include "level_contacts.h"
#include "level_scene.h"
#include "models.h"

static uint32 level_turn_from_contacts(uint32 object);
static void level_steer_heading(uint32 object, const uint16 forward[3], const uint16 dir[4], uint32 turn, uint32 distance);

static void level_steer_to_actor(uint32 owner, uint32 target, uint32 property, uint32 reverse)
{
    uint16 forward[3], dir[4];
    uint32 step, flags;
    sint32 target_x, target_z, owner_x, owner_z, x, z;
    FUNCTION_MARKER(0x800404E8, "LEVEL.BIN");

    target = level_aim_target(owner, target);
    step = (uint16)registered_actor_slot(owner)->steering.turn_step;
    if (!target || registered_actor_slot(target)->flags & 0x180000)
    {
        flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->frame_flags = flags | 0x10;
        return;
    }
    forward[0] = registered_actor_slot(owner)->matrix.m[0][2];
    forward[1] = 0;
    forward[2] = registered_actor_slot(owner)->matrix.m[2][2];
    if (reverse)
    {
        forward[0] = (uint16)-forward[0];
        forward[2] = (uint16)-forward[2];
    }
    target_x = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.x >> 16));
    owner_x = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    dir[0] = (uint16)(target_x - owner_x);
    dir[1] = 0;
    target_z = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.z >> 16));
    owner_z = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    dir[2] = (uint16)(target_z - owner_z);
    /* approved legacy repair: private direction R21 is zero; later GTE observers remain unverified */
    dir[3] = 0;
    x = (sint16)dir[0];
    z = (sint16)dir[2];
    if (x < 0)
        x = -x;
    if (z < 0)
        z = -z;
    level_steer_heading(owner, forward, dir, (uint32)(sint32)(sint16)step, (uint32)(x < z ? z + (x >> 2) : x + (z >> 2)));
}

static void level_steer_to_coordinates(uint32 owner, const sint16 *target, uint32 property, uint32 threshold)
{
    uint16 forward[3], dir[4];
    uint32 flags;
    sint32 origin, x, z, distance;
    FUNCTION_MARKER(0x800408B4, "LEVEL.BIN");
    origin = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    dir[0] = (uint16)(target[0] - (uint32)origin);
    dir[1] = 0;
    origin = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    dir[2] = (uint16)(target[2] - (uint32)origin);
    forward[0] = registered_actor_slot(owner)->matrix.m[0][2];
    forward[1] = 0;
    forward[2] = registered_actor_slot(owner)->matrix.m[2][2];
    /* approved legacy repair: private direction R21 is zero; later GTE observers remain unverified */
    dir[3] = 0;
    x = (sint16)dir[0];
    z = (sint16)dir[2];
    if (x < 0)
        x = -x;
    if (z < 0)
        z = -z;
    distance = x < z ? z + (x >> 2) : x + (z >> 2);
    level_set_actor_property(owner, property, distance);
    if (distance < (sint16)threshold)
    {
        level_set_actor_property(owner, property, 0);
        flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->frame_flags = flags | 0x400000;
    }
    level_steer_heading(owner, forward, dir, 0x100, distance);
}

static void level_steer_to_scene_point(uint32 owner, uint32 idx, uint32 property, uint32 threshold)
{
    uint16 target[3], dir[4], forward[3];
    const SCENE_POINT *point;
    SCENE_BEARING *bearing;
    uint32 mode, row0, row1, flags;
    sint32 origin, x, z, distance;
    FUNCTION_MARKER(0x80040618, "LEVEL.BIN");
    bearing = &registered_actor_slot(owner)->steering.bearing;
    mode = bearing->use_offset;
    point = scene_point(idx);
    if (mode)
    {
        target[0] = bearing->offset_x;
        target[1] = point->pos.vy;
        target[2] = bearing->offset_z;
    }
    else
    {
        target[0] = bearing->pos.vx;
        target[1] = bearing->pos.vy;
        target[2] = bearing->pos.vz;
    }
    origin = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    dir[0] = (uint16)(target[0] - origin);
    dir[1] = 0;
    origin = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    dir[2] = (uint16)(target[2] - origin);
    forward[0] = registered_actor_slot(owner)->matrix.m[0][2];
    forward[1] = 0;
    forward[2] = registered_actor_slot(owner)->matrix.m[2][2];
    /* approved legacy repair: private steering direction R21 is zero; copied record R21 remains intact */
    dir[3] = 0;
    x = (sint16)dir[0];
    z = (sint16)dir[2];
    if (x < 0)
        x = -x;
    if (z < 0)
        z = -z;
    distance = x < z ? z + (x >> 2) : x + (z >> 2);
    level_set_actor_property(owner, property, distance);
    row0 = (uint16)point->dir.vx;
    row1 = (uint16)point->dir.vz | (uint32)(uint16)point->dir.pad << 16;
    if (bearing->use_offset)
    {
        if (distance < (sint16)threshold)
        {
            bearing->use_offset = 0;
        }
        else
        {
            xport_gte_write_control(0, row0);
            xport_gte_write_control(1, row1);
            xport_gte_write_data(9, (uint16)-dir[0]);
            xport_gte_write_data(10, 0);
            xport_gte_write_data(11, (uint16)-dir[2]);
            xport_gte_execute(0x41E012);
            if ((sint32)xport_gte_read_data(25) < 0)
                bearing->use_offset = 0;
        }
    }
    else if (distance < (sint16)threshold)
    {
        level_set_actor_property(owner, property, 0);
        flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->frame_flags = flags | 0x400000;
    }
    level_steer_heading(owner, forward, dir, 0x100, distance);
}

uint32 level_update_contact_flags(uint32 owner, uint32 target)
{
    SVECTOR n;
    sint16 facing_x, facing_z, relative_x, relative_z, cross_y;
    uint32 contact_mask, frame_flags, action_flags, modes, contact_flags, target_x, target_z, owner_x, owner_z, y, angle;
    FUNCTION_MARKER(0x8005291C, "LEVEL.BIN");
    contact_mask = level_test_convex_contact(owner, target, &n, 0);
    if (!contact_mask)
        return 0;
    if (contact_mask & 1)
    {
        frame_flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->motion.speed = 0;
        registered_actor_slot(owner)->frame_flags = frame_flags | 2;
    }
    else if (contact_mask & 2)
    {
        action_flags = registered_actor_slot(owner)->action_flags;
        registered_actor_slot(owner)->action_flags = action_flags | 2;
    }
    modes = registered_actor_slot(owner)->steering.modes;
    /* legacy repair: ground-only contact does not produce a normal */
    if (!(modes & 4) || !(contact_mask & 2))
        return 1;
    facing_x = (sint16)(uint16)registered_actor_slot(owner)->matrix.m[0][2];
    facing_z = (sint16)(uint16)registered_actor_slot(owner)->matrix.m[2][2];
    target_x = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.x >> 16));
    owner_x = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    relative_x = (sint16)(target_x - owner_x);
    target_z = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.z >> 16));
    owner_z = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    relative_z = (sint16)(target_z - owner_z);
    xport_gte_write_control(0, facing_x);
    xport_gte_write_control(2, 0);
    xport_gte_write_control(4, facing_z);
    xport_gte_write_data(9, relative_x);
    xport_gte_write_data(10, 0);
    xport_gte_write_data(11, relative_z);
    xport_gte_execute(0x178000C);
    xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    xport_gte_read_data(11);
    cross_y = (sint16)y;
    angle = ratan2(n.vx, n.vz);
    contact_flags = registered_actor_slot(owner)->steering.contact_flags;
    if (cross_y < 0)
    {
        if (contact_flags & 0x10)
            angle += 0x400;
        else
            angle -= 0x400;
    }
    else
    {
        if (contact_flags & 8)
            angle -= 0x400;
        else
            angle += 0x400;
    }
    registered_actor_slot(owner)->motion.rot.wrap.y = angle << 16;
    level_build_actor_matrix(owner);
    contact_flags = registered_actor_slot(owner)->steering.contact_flags;
    registered_actor_slot(owner)->steering.contact_flags = contact_flags | 0x20;
    return 1;
}

static sint32 first2_actor_distance(sint32 x, sint32 y, sint32 z)
{
    sint32 swap_axis;
    if (x < 0)
        x = -x;
    if (y < 0)
        y = -y;
    if (z < 0)
        z = -z;
    if (x < y)
    {
        swap_axis = x;
        x = y;
        y = swap_axis;
    }
    if (x < z)
    {
        swap_axis = x;
        x = z;
        z = swap_axis;
    }
    return x + ((y + z) >> 2);
}

uint32 level_nearest_scene_point(uint32 object, uint32 radius, uint32 excluded, uint32 mask)
{
    uint32 count, idx = 0, sel = 0xFFFFFFFF;
    sint32 best_radius = radius;
    FUNCTION_MARKER(0x80040F48, "LEVEL.BIN");
    if (best_radius < 0)
        best_radius = 0u - best_radius;
    count = level_scene.point_count;
    while ((sint32)idx < (sint32)count)
    {
        if (idx != excluded)
        {
            const SCENE_POINT *candidate = scene_point(idx);
            uint32 invalid = actor_handle_expired(candidate->actor_handle);
            if (invalid || excluded == 0xFFFFFFFF)
            {
                uint32 actor_x, actor_y, actor_z, point_x;
                sint32 dx, dy, dz;
                actor_x = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
                dx = (sint16)(actor_x - (uint32)((uint16)candidate->pos.vx));
                actor_y = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
                dy = (sint16)(actor_y - (uint32)((uint16)candidate->pos.vy));
                actor_z = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
                sint32 distance = first2_actor_distance(dx, dy, (sint32)((sint16)(actor_z - (uint32)((uint16)candidate->pos.vz))));
                if (distance <= best_radius && (candidate->properties[3] & mask || mask == 0xFFFFFFFF))
                {
                    uint32 player = level_closest_player(object);
                    sint32 player_distance;
                    point_x = (uint16)candidate->pos.vx;
                    actor_x = (uint32)(sint16)(registered_actor_slot(player)->motion.pos.wrap.x >> 16);
                    dx = (sint16)(actor_x - point_x);
                    actor_y = (uint32)(sint16)(registered_actor_slot(player)->motion.pos.wrap.y >> 16);
                    dy = (sint16)(actor_y - (uint32)((uint16)candidate->pos.vy));
                    actor_z = (uint32)(sint16)(registered_actor_slot(player)->motion.pos.wrap.z >> 16);
                    dz = (sint16)(actor_z - (uint32)((uint16)candidate->pos.vz));
                    player_distance = first2_actor_distance(dx, dy, dz);
                    if ((distance < player_distance || mask == 8) && player_distance < 10000)
                    {
                        uint32 vector_xy = (uint16)candidate->dir.vx;
                        uint32 vector_zpad = (uint16)candidate->dir.vz;
                        sint32 dot;
                        /* approved legacy repair: private R21 is zero, own dot consumes only MAC1 */
                        xport_gte_write_control(0, (uint16)dx);
                        xport_gte_write_control(1, (uint16)dz);
                        xport_gte_write_data(9, vector_xy & 0xFFFF);
                        xport_gte_write_data(10, 0);
                        xport_gte_write_data(11, vector_zpad & 0xFFFF);
                        xport_gte_execute(0x41E012);
                        dot = xport_gte_read_data(25);
                        if (dot >> 12 > 100 || mask == 8)
                        {
                            sel = idx;
                            best_radius = distance;
                        }
                    }
                }
            }
        }
        idx += 1;
    }
    return sel;
}

static sint32 level_nearest_route_point(uint32 owner, uint32 route_idx)
{
    SHORT_AXES separation;
    sint32 count, nearest_point = -1;
    const ACTOR_ROUTE *route;
    uint32 point_idx = 0, nearest_distance = 0x7FFF, owner_coord, distance;
    FUNCTION_MARKER(0x80057C8C, "LEVEL.BIN");
    if (((sint32)level_scene.routes.count) < (sint32)route_idx || (sint32)route_idx < 0)
        level_fatal_gradient(4, 0x40);
    if (route_idx >= level_scene.routes.count)
        runtime_error("Invalid actor route", route_idx);
    route = &level_scene.routes.entries[route_idx];
    count = route->count;
    while ((sint32)point_idx < count)
    {
        const ROUTE_POINT *point = &route->points[point_idx];
        owner_coord = (sint32)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        separation.x = owner_coord - (uint32)((uint16)point->x);
        owner_coord = (sint32)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
        separation.y = owner_coord - (uint32)((uint16)point->y);
        owner_coord = (sint32)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        separation.z = owner_coord - (uint32)((uint16)point->z);
        distance = level_approximate_distance(separation.x, separation.y, separation.z);
        if ((uint16)distance < (uint16)nearest_distance)
        {
            nearest_point = point_idx;
            nearest_distance = distance;
        }
        ++point_idx;
    }
    return nearest_point;
}

static sint32 level_find_route(uint32 identifier)
{
    uint32 idx;
    FUNCTION_MARKER(0x80057C24, "LEVEL.BIN");
    for (idx = 0; idx < level_scene.routes.count; ++idx)
    {
        if (level_scene.routes.entries[idx].id == (sint16)identifier)
            return (sint32)idx;
    }
    level_fatal_gradient(4, 0x40);
    return -1;
}

static void level_clear_steering_modes(uint32 owner)
{
    ACTOR_STEERING *steering;
    FUNCTION_MARKER(0x8005ABEC, "LEVEL.BIN");
    steering = &registered_actor_slot(owner)->steering;
    steering->modes &= 0xFFFFA3FC;
}

static void level_reset_steering_limits(uint32 object)
{
    uint32 speed;
    FUNCTION_MARKER(0x8005ABA0, "LEVEL.BIN");
    registered_actor_slot(object)->col_radius = registered_actor_slot(object)->steering.col_radius;
    registered_actor_slot(object)->bounds_radius = registered_actor_slot(object)->steering.bounds_radius;
    registered_actor_slot(object)->motion.contact_threshold = registered_actor_slot(object)->steering.contact_threshold;
    registered_actor_slot(object)->steering.limit_idx = (sint16)0;
    registered_actor_slot(object)->steering.slow_distance = (sint16)0;
    registered_actor_slot(object)->motion.stride_scale = 0x10000;
    speed = (uint16)registered_actor_slot(object)->steering.default_limit[0];
    registered_actor_slot(object)->steering.reverse_facing = 0;
    registered_actor_slot(object)->steering.limit[0] = (sint16)speed;
}

static void level_release_scene_point(uint32 owner)
{
    uint32 roles;
    SCENE_POINT *point;
    sint32 idx;
    FUNCTION_MARKER(0x8005AB04, "LEVEL.BIN");
    idx = registered_actor_slot(owner)->steering.bearing.idx;
    if (idx < 0)
        return;
    point = scene_point(idx);
    if (!actor_handle_expired(point->actor_handle) && resolve_actor_handle(point->actor_handle) == owner)
    {
        point->actor_handle = 0;
        roles = registered_actor_slot(owner)->roles;
        registered_actor_slot(owner)->roles = roles & 0xFFFFFF7F;
    }
}

const uint32 *level_command_steering(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 operand, operand_lo, operand_hi, mode, target_operand, route_option, nearest_point, property_operand, threshold_operand, modes, stride_ratio, mask, active_route, active_mode;
    FUNCTION_MARKER(0x8005AC00, "LEVEL.BIN");
    ACTOR_STEERING *steering = &registered_actor_slot(owner)->steering;
    if (!steering->allocation)
        return command + 4;
    operand_lo = (uint16)command[3];
    operand_hi = (uint16)(command[3] >> 16);
    mode = level_anim_operand(1, flags, command[1], owner);
    switch (mode)
    {
        case 1:
        case 2:
        case 0x800:
        case 0x1000:
        case 0x4000:
            level_clear_steering_modes(owner);
            level_release_scene_point(owner);
            level_reset_steering_limits(owner);
            steering->modes |= mode;
            operand = command[2];
            if (mode == 0x1000)
            {
                if (!(flags & 2) || operand != 0x62 && operand != 0x6E)
                    runtime_error("Invalid steering coordinates", operand);
                steering->coord_target = operand == 0x62 ? registered_actor_slot(owner)->script_pos.axis : actors.alerts.pos.axis;
            }
            else
            {
                target_operand = level_anim_operand(2, flags, operand, owner);
            }
            if (mode == 2)
            {
                steering->route = (sint16)(uint32)level_find_route(target_operand);
                route_option = level_anim_operand(3, flags, (uint32)(sint32)(sint16)operand_lo, owner);
                active_route = steering->route;
                steering->route_mode = (sint16)route_option;
                nearest_point = level_nearest_route_point(owner, active_route);
                active_mode = steering->route_mode;
                steering->route_point = (sint16)nearest_point;
                if (active_mode == 0 || active_mode == 2)
                    steering->route_step = (sint16)1;
                else if (active_mode == 1)
                    steering->route_step = (sint16)0xFFFF;
                else if (active_mode == 0xFFFFFFFF)
                    steering->route_mode = (sint16)2;
                break;
            }
            if (mode == 0x800)
                steering->point_idx = target_operand;
            else if (mode != 0x1000)
            {
                steering->target_handle = animation_actor_handle(target_operand);
            }
            property_operand = level_anim_operand(3, flags, (uint32)(sint32)(sint16)operand_lo, owner);
            if (mode == 0x4000)
            {
                steering->actor_property = property_operand;
                break;
            }
            if (mode == 1)
                steering->slow_distance = (sint16)property_operand;
            else if (mode == 0x800)
                steering->point_property = property_operand;
            else
                steering->coord_property = property_operand;
            threshold_operand = level_anim_operand(4, flags, (uint32)(sint32)(sint16)operand_hi, owner);
            if (mode == 1)
            {
                steering->turn_step = (sint16)threshold_operand;
                if ((sint16)threshold_operand <= 0)
                    steering->turn_step = (sint16)0x100;
                break;
            }
            steering->threshold = (sint16)threshold_operand;
            if (mode == 0x800)
            {
                level_set_scene_bearing(owner, steering->point_idx);
            }
            steering->slow_distance = (sint16)level_anim_operand(5, flags, ((uint16)command[0]), owner);
            break;
        case 4:
            modes = steering->modes;
            modes |= 4;
            steering->modes = modes;
            if (modes == 4)
                level_reset_steering_limits(owner);
            stride_ratio = level_anim_operand(2, flags, command[2], owner);
            steering->stride_ratio = stride_ratio;
            steering->default_ratio = stride_ratio;
            steering->limit_idx = (sint16)level_anim_operand(3, flags, (uint32)(sint32)(sint16)operand_lo, owner);
            steering->reverse_facing = (sint32)(sint16)level_anim_operand(4, flags, (uint32)(sint32)(sint16)operand_hi, owner);
            break;
        case 0x2000:
            mask = 0xFFFFFFFD;
            goto clear_bits;
        case 0xFFFFE000:
            steering->modes |= 2;
            break;
        case 0x8000:
            steering->modes = 0;
            level_release_scene_point(owner);
            level_reset_steering_limits(owner);
            break;
        case 0xFFFFFFFF:
            mask = 0xFFFFFFFE;
            goto reset_then_clear;
        case 0xFFFFFFFE:
            mask = 0xFFFFFFFD;
            goto reset_then_clear;
        case 0xFFFFC000:
            mask = 0xFFFFBFFF;
            goto reset_then_clear;
        case 0xFFFFF000:
            mask = 0xFFFFEFFF;
            goto reset_then_clear;
        case 0xFFFFFFFC:
            mask = 0xFFFFFFFB;
            goto clear_bits;
        case 0xFFFFFC00:
            mask = 0xFFFFFBFF;
            goto clear_bits;
        case 0xFFFFF800:
            level_reset_steering_limits(owner);
            level_release_scene_point(owner);
            mask = 0xFFFFF7FF;
            goto clear_bits;
        reset_then_clear:
            level_reset_steering_limits(owner);
        clear_bits:;
            steering->modes &= mask;
            break;
        default:
            break;
    }
    return command + 4;
}

uint32 level_allocate_steering_state(void)
{
    FUNCTION_MARKER(0x8006D670, "LEVEL.BIN");
    return game_heap_calloc(0x124, 1);
}

static void level_follow_route(uint32 object)
{
    const ACTOR_ROUTE *route;
    const ROUTE_POINT *point, *prev;
    ACTOR_STEERING *steering;
    uint32 forward_x, raw_count;
    uint32 dx, dz, flags, dot;
    sint32 count, movement, distance, idx, prior_index, x, z, node_y, node_z, lower, swap;
    uint16 dir[4], forward[3];
    FUNCTION_MARKER(0x80040A0C, "LEVEL.BIN");
    steering = &registered_actor_slot(object)->steering;
    idx = steering->route;
    x = (sint16)(registered_actor_slot(object)->motion.frame_pos.wrap.x >> 16);
    if ((uint32)idx >= level_scene.routes.count)
        runtime_error("Invalid route index", idx);
    route = &level_scene.routes.entries[idx];
    z = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    raw_count = (uint16)route->count;
    dx = (uint16)(z - x);
    x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
    z = (sint16)(registered_actor_slot(object)->motion.frame_pos.wrap.z >> 16);
    movement = route_planar_distance(dx, (uint32)((uint16)(x - z)));
    count = (sint16)raw_count;
    for (;;)
    {
        idx = steering->route_point;
        if ((uint32)idx >= (uint32)count)
            runtime_error("Invalid route point", (uint32)idx);
        point = &route->points[idx];
        x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
        dx = (uint16)(((uint16)point->x) - (uint32)x);
        distance = (sint16)dx;
        if (distance < 0)
            distance = -distance;
        x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
        dz = (uint16)(((uint16)point->z) - (uint32)x);
        /* the original metric uses node Y/Z, not the planar delta components */
        node_y = (sint16)(uint32)((uint16)point->y);
        node_z = (sint16)(uint32)((uint16)point->z);
        if (node_y < 0)
            node_y = -node_y;
        if (node_z < 0)
            node_z = -node_z;
        lower = node_y;
        if (distance < node_y)
        {
            lower = distance;
            distance = node_y;
        }
        if (distance < node_z)
        {
            swap = distance;
            distance = node_z;
            node_z = swap;
        }
        distance += (lower + node_z) >> 2;
        prior_index = idx - steering->route_step;
        if (prior_index < 0)
            prior_index = 1;
        else if (prior_index >= count)
            prior_index = count - 2;
        prev = &route->points[prior_index];

        forward[0] = (sint16)((uint32)((uint16)point->x) - (uint32)((uint16)prev->x));
        forward[1] = 0;

        forward[2] = (sint16)((uint32)((uint16)point->z) - (uint32)((uint16)prev->z));
        dir[0] = (sint16)dx;
        dir[1] = 0;
        dir[2] = (sint16)dz;
        /* approved legacy repair: define only the unproduced private R21 halfword */
        dir[3] = 0;
        xport_gte_write_control(0, dx);
        xport_gte_write_control(1, dz);
        xport_gte_write_data(9, forward[0]);
        xport_gte_write_data(10, 0);
        xport_gte_write_data(11, forward[2]);
        xport_gte_execute(0x41E012);
        dot = xport_gte_read_data(25);
        if (movement < distance && distance >= 76 && (sint32)dot > 0)
        {
            forward_x = (uint16)registered_actor_slot(object)->matrix.m[0][2];
            forward[1] = 0;
            forward[0] = (sint16)forward_x;
            forward[2] = (sint16)(uint16)registered_actor_slot(object)->matrix.m[2][2];
            level_steer_heading(object, forward, dir, 0xC0, distance);
            return;
        }
        if (steering->route_mode == 0)
        {
            if (steering->route_point < count - 1)
            {
                flags = registered_actor_slot(object)->frame_flags;
                registered_actor_slot(object)->frame_flags = flags | 0x400000;
                steering->route_point = (sint16)((uint16)((uint32)((uint16)steering->route_point) + 1));
            }
            else
            {
                flags = registered_actor_slot(object)->frame_flags;
                registered_actor_slot(object)->frame_flags = flags | 0x1000000;
                steering->route_point = (sint16)0;
            }
        }
        else if (steering->route_mode == 1)
        {
            if (steering->route_point > 0)
            {
                flags = registered_actor_slot(object)->frame_flags;
                registered_actor_slot(object)->frame_flags = flags | 0x400000;
                steering->route_point = (sint16)((uint16)((uint32)((uint16)steering->route_point) - 1));
            }
            else
            {
                flags = registered_actor_slot(object)->frame_flags;
                registered_actor_slot(object)->frame_flags = flags | 0x800000;
                steering->route_point = (sint16)((uint16)(raw_count - 1));
            }
        }
        else if (steering->route_mode == 2)
        {
            idx = steering->route_point;
            if (idx <= 0)
            {
                flags = registered_actor_slot(object)->frame_flags;
                registered_actor_slot(object)->frame_flags = flags | 0x800000;
                steering->route_point = (sint16)1;
                steering->route_step = (sint16)1;
            }
            else if (idx < count - 1)
            {
                flags = registered_actor_slot(object)->frame_flags;
                registered_actor_slot(object)->frame_flags = flags | 0x400000;
                steering->route_point = (sint16)((uint16)((uint32)((uint16)steering->route_point) + (uint32)((uint16)steering->route_step)));
            }
            else
            {
                flags = registered_actor_slot(object)->frame_flags;
                registered_actor_slot(object)->frame_flags = flags | 0x1000000;
                steering->route_point = (sint16)((uint16)(raw_count - 2));
                steering->route_step = (sint16)0xFFFF;
            }
        }
    }
}

void level_update_steering(uint32 object)
{
    uint32 flags, old_flags, pos_x, pos_y, pos_z, contact_flags, movement, target, property, threshold;
    FUNCTION_MARKER(0x80040DF4, "LEVEL.BIN");
    pos_x = registered_actor_slot(object)->motion.pos.wrap.x;
    registered_actor_slot(object)->steering.update_pos.wrap.x = pos_x;
    pos_y = registered_actor_slot(object)->motion.pos.wrap.y;
    flags = registered_actor_slot(object)->steering.modes;
    registered_actor_slot(object)->steering.update_pos.wrap.y = pos_y;
    old_flags = registered_actor_slot(object)->steering.contact_flags;
    pos_z = registered_actor_slot(object)->motion.pos.wrap.z;
    movement = registered_actor_slot(object)->steering.modes;
    registered_actor_slot(object)->steering.contact_flags = old_flags & 0xFFFFFFFC;
    registered_actor_slot(object)->steering.update_pos.wrap.z = pos_z;
    if (!(movement & 4))
        registered_actor_slot(object)->steering.contact_flags = old_flags & 0xFFFFFFE0;
    if (flags & 1)
    {
        target = resolve_actor_handle(registered_actor_slot(object)->steering.target_handle);
        property = registered_actor_slot(object)->steering.actor_property;
        level_steer_to_actor(object, target, property, 0);
    }
    if (flags & 0x4000)
    {
        target = resolve_actor_handle(registered_actor_slot(object)->steering.target_handle);
        property = registered_actor_slot(object)->steering.actor_property;
        level_steer_to_actor(object, target, property, 1);
    }
    if (flags & 0x1000)
    {
        property = registered_actor_slot(object)->steering.coord_property;
        threshold = registered_actor_slot(object)->steering.threshold;
        level_steer_to_coordinates(object, registered_actor_slot(object)->steering.coord_target, property, threshold);
    }
    if (flags & 0x800)
    {
        target = registered_actor_slot(object)->steering.point_idx;
        property = registered_actor_slot(object)->steering.point_property;
        threshold = registered_actor_slot(object)->steering.threshold;
        level_steer_to_scene_point(object, target, property, threshold);
    }
    if (flags & 4 && !(flags & 0x5C03))
    {
        (void)registered_actor_slot(object)->steering.stride_ratio;
        (void)registered_actor_slot(object)->steering.limit_idx;
        level_turn_from_contacts(object);
    }
    if (flags & 2)
        level_follow_route(object);
    contact_flags = registered_actor_slot(object)->steering.contact_flags;
    registered_actor_slot(object)->steering.contact_flags = contact_flags & 0xFFFFFFDF;
}

static uint32 level_turn_from_contacts(uint32 object)
{
    ACTOR_STEERING *steering;
    uint32 flags, mask, angle;
    FUNCTION_MARKER(0x8003FFA4, "LEVEL.BIN");
    steering = &registered_actor_slot(object)->steering;
    flags = steering->contact_flags;
    if ((flags & 0x18) == 0x18)
    {
        flags &= steering->contacts[2].distance < steering->contacts[1].distance ? 0xFFFFFFF7 : 0xFFFFFFEF;
    }
    if (flags & 4)
    {
        registered_actor_slot(object)->motion.angular_vel.wrap.y = 0;
        if (flags & 0x10)
        {
            if (!(flags & 2))
            {
                angle = ratan2(steering->contacts[0].n.vx, steering->contacts[0].n.vz);
                registered_actor_slot(object)->motion.rot.wrap.y = (angle + 0x400) << 16;
            }
            flags = steering->contact_flags;
            mask = 0xFFFFFFFE;
        }
        else if (flags & 8)
        {
            if (!(flags & 1))
            {
                angle = ratan2(steering->contacts[0].n.vx, steering->contacts[0].n.vz);
                registered_actor_slot(object)->motion.rot.wrap.y = (angle - 0x400) << 16;
            }
            flags = steering->contact_flags;
            mask = 0xFFFFFFFD;
        }
        else
        {
            angle = ratan2(steering->contacts[0].n.vx, steering->contacts[0].n.vz);
            if (steering->contacts[0].cross_y > 0)
            {
                angle -= 0x400;
                mask = 0xFFFFFFFD;
            }
            else
            {
                angle += 0x400;
                mask = 0xFFFFFFFE;
            }
            steering->contact_flags &= mask;
            registered_actor_slot(object)->motion.rot.wrap.y = angle << 16;
            return 0;
        }
    }
    else if (flags & 8)
    {
        if (!(flags & 1))
        {
            angle = ratan2(steering->contacts[1].n.vx, steering->contacts[1].n.vz);
            registered_actor_slot(object)->motion.rot.wrap.y = (angle - 0x400) << 16;
        }
        flags = steering->contact_flags;
        mask = 0xFFFFFFFD;
    }
    else if (flags & 0x10)
    {
        if (!(flags & 2))
        {
            angle = ratan2(steering->contacts[2].n.vx, steering->contacts[2].n.vz);
            registered_actor_slot(object)->motion.rot.wrap.y = (angle + 0x400) << 16;
        }
        flags = steering->contact_flags;
        mask = 0xFFFFFFFE;
    }
    else
    {
        return 1;
    }
    steering->contact_flags = flags & mask;
    return 0;
}

static void level_steer_heading(uint32 object, const uint16 forward[3], const uint16 dir[4], uint32 turn, uint32 distance)
{
    FUNCTION_MARKER(0x80040180, "LEVEL.BIN");
    steer_actor_heading(object, forward, dir, turn, distance, level_turn_from_contacts);
}
