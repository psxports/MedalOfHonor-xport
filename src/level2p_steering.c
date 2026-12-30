#include "level2p_steering.h"

#include "actors.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_types.h"
#include "level2p_actors.h"
#include "level2p_animation.h"
#include "level2p_contacts.h"
#include "level2p_scene.h"
#include "models.h"

static void multiplayer_steer_heading(uint32 owner, const uint16 forward[3], const uint16 dir[4], uint32 step, uint32 distance);

static void multiplayer_follow_route(uint32 object)
{
    const ACTOR_ROUTE *route;
    const ROUTE_POINT *point, *prev;
    ACTOR_STEERING *steering;
    uint32 forward_x, raw_count;
    uint32 dx, dz, flags, dot;
    sint32 count, movement, distance, idx, prior_index, x, z, node_y, node_z, lower, swap;
    uint16 dir[4], forward[3];
    FUNCTION_MARKER(0x80040D1C, "LEVEL2P.BIN");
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
            multiplayer_steer_heading(object, forward, dir, 0xC0, distance);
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

static sint32 multiplayer_find_route(uint32 identifier)
{
    uint32 idx;
    FUNCTION_MARKER(0x80055660, "LEVEL2P.BIN");
    for (idx = 0; idx < level_scene.routes.count; ++idx)
    {
        if (level_scene.routes.entries[idx].id == (sint16)identifier)
            return (sint32)idx;
    }
    multiplayer_fatal_gradient(4, 0x40);
    return -1;
}

static sint32 multiplayer_nearest_route_point(uint32 owner, uint32 route_idx)
{
    SHORT_AXES separation;
    sint32 count, nearest_point = -1;
    const ACTOR_ROUTE *route;
    uint32 point_idx = 0, nearest_distance = 0x7FFF, owner_coord, distance;
    FUNCTION_MARKER(0x800556C8, "LEVEL2P.BIN");
    if (((sint32)level_scene.routes.count) < (sint32)route_idx || (sint32)route_idx < 0)
        multiplayer_fatal_gradient(4, 0x40);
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
        distance = multiplayer_approximate_distance(separation.x, separation.y, separation.z);
        if ((uint16)distance < (uint16)nearest_distance)
        {
            nearest_point = point_idx;
            nearest_distance = distance;
        }
        ++point_idx;
    }
    return nearest_point;
}

static void multiplayer_release_scene_point(uint32 owner)
{
    uint32 idx, roles;
    SCENE_POINT *point;
    FUNCTION_MARKER(0x80058540, "LEVEL2P.BIN");
    idx = registered_actor_slot(owner)->steering.bearing.idx;
    if ((sint32)idx < 0)
        return;
    point = scene_point(idx);
    if (!actor_handle_expired(point->actor_handle) && resolve_actor_handle(point->actor_handle) == owner)
    {
        point->actor_handle = 0;
        roles = registered_actor_slot(owner)->roles;
        registered_actor_slot(owner)->roles = roles & 0xFFFFFF7F;
    }
}

static void multiplayer_reset_steering_limits(uint32 owner)
{
    uint32 col_radius, bounds_radius, contact_threshold, default_limit;
    FUNCTION_MARKER(0x800585DC, "LEVEL2P.BIN");
    col_radius = (uint16)registered_actor_slot(owner)->steering.col_radius;
    registered_actor_slot(owner)->col_radius = (uint16)col_radius;
    bounds_radius = (uint16)registered_actor_slot(owner)->steering.bounds_radius;
    registered_actor_slot(owner)->bounds_radius = (uint16)bounds_radius;
    contact_threshold = (uint16)registered_actor_slot(owner)->steering.contact_threshold;
    registered_actor_slot(owner)->motion.contact_threshold = (uint16)contact_threshold;
    registered_actor_slot(owner)->steering.limit_idx = (sint16)0;
    registered_actor_slot(owner)->steering.slow_distance = (sint16)0;
    registered_actor_slot(owner)->motion.stride_scale = 0x10000;
    default_limit = (uint16)registered_actor_slot(owner)->steering.default_limit[0];
    registered_actor_slot(owner)->steering.reverse_facing = 0;
    registered_actor_slot(owner)->steering.limit[0] = (sint16)default_limit;
}

static void multiplayer_clear_steering_modes(uint32 owner)
{
    ACTOR_STEERING *steering;
    FUNCTION_MARKER(0x80058628, "LEVEL2P.BIN");
    steering = &registered_actor_slot(owner)->steering;
    steering->modes &= 0xFFFFA3FC;
}

const uint32 *multiplayer_command_steering(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 operand, operand_lo, operand_hi, mode, target_operand, route_option, nearest_point, property_operand, threshold_operand, modes, stride_ratio, mask, active_route, active_mode;
    FUNCTION_MARKER(0x8005863C, "LEVEL2P.BIN");
    ACTOR_STEERING *steering = &registered_actor_slot(owner)->steering;
    if (!steering->allocation)
        return command + 4;
    operand_lo = (uint16)command[3];
    operand_hi = (uint16)(command[3] >> 16);
    mode = multiplayer_anim_operand(1, flags, command[1], owner);
    switch (mode)
    {
        case 1:
        case 2:
        case 0x800:
        case 0x1000:
        case 0x4000:
            multiplayer_clear_steering_modes(owner);
            multiplayer_release_scene_point(owner);
            multiplayer_reset_steering_limits(owner);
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
                target_operand = multiplayer_anim_operand(2, flags, operand, owner);
            }
            if (mode == 2)
            {
                steering->route = (sint16)(uint32)multiplayer_find_route(target_operand);
                route_option = multiplayer_anim_operand(3, flags, (uint32)(sint32)(sint16)operand_lo, owner);
                active_route = steering->route;
                steering->route_mode = (sint16)route_option;
                nearest_point = multiplayer_nearest_route_point(owner, active_route);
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
            property_operand = multiplayer_anim_operand(3, flags, (uint32)(sint32)(sint16)operand_lo, owner);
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
            threshold_operand = multiplayer_anim_operand(4, flags, (uint32)(sint32)(sint16)operand_hi, owner);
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
                multiplayer_set_scene_bearing(owner, steering->point_idx);
            }
            steering->slow_distance = (sint16)multiplayer_anim_operand(5, flags, ((uint16)command[0]), owner);
            break;
        case 4:
            modes = steering->modes;
            modes |= 4;
            steering->modes = modes;
            if (modes == 4)
                multiplayer_reset_steering_limits(owner);
            stride_ratio = multiplayer_anim_operand(2, flags, command[2], owner);
            steering->stride_ratio = stride_ratio;
            steering->default_ratio = stride_ratio;
            steering->limit_idx = (sint16)multiplayer_anim_operand(3, flags, (uint32)(sint32)(sint16)operand_lo, owner);
            steering->reverse_facing = (sint32)(sint16)multiplayer_anim_operand(4, flags, (uint32)(sint32)(sint16)operand_hi, owner);
            break;
        case 0x2000:
            mask = 0xFFFFFFFD;
            goto clear_bits;
        case 0xFFFFE000:
            steering->modes |= 2;
            break;
        case 0x8000:
            steering->modes = 0;
            multiplayer_release_scene_point(owner);
            multiplayer_reset_steering_limits(owner);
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
            multiplayer_reset_steering_limits(owner);
            multiplayer_release_scene_point(owner);
            mask = 0xFFFFF7FF;
            goto clear_bits;
        reset_then_clear:
            multiplayer_reset_steering_limits(owner);
        clear_bits:;
            steering->modes &= mask;
            break;
        default:
            break;
    }
    return command + 4;
}

static uint32 scene_point_distance(uint32 object, const SCENE_POINT *point, sint16 *vector, uint32 rec_x_first)
{
    uint32 owner_x, owner_y, owner_z, point_x, x, y, z, swap_axis;
    if (rec_x_first)
    {
        point_x = (uint16)point->pos.vx;
        owner_x = (sint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    }
    else
    {
        owner_x = (sint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
        point_x = (uint16)point->pos.vx;
    }
    x = owner_x - point_x;
    vector[0] = (sint16)x;
    x = (sint32)(sint16)x;
    owner_y = (sint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    vector[1] = (sint16)(owner_y - (uint32)((uint16)point->pos.vy));
    owner_z = (sint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
    vector[2] = (sint16)(owner_z - (uint32)((uint16)point->pos.vz));
    y = vector[1];
    z = vector[2];
    if ((sint32)x < 0)
        x = 0 - x;
    if ((sint32)y < 0)
        y = 0 - y;
    if ((sint32)z < 0)
        z = 0 - z;
    if ((sint32)x < (sint32)y)
    {
        swap_axis = x;
        x = y;
        y = swap_axis;
    }
    if ((sint32)x < (sint32)z)
    {
        swap_axis = x;
        x = z;
        z = swap_axis;
    }
    return x + ((sint32)(y + z) >> 2);
}

uint32 multiplayer_nearest_scene_point(uint32 owner, uint32 range, uint32 excluded_idx, uint32 mask)
{
    sint16 vector[3];
    uint32 count, idx, sel, distance, player, first_distance, second_distance, expired, dir_x, dot, dir_z;
    FUNCTION_MARKER(0x80041258, "LEVEL2P.BIN");
    sel = 0xFFFFFFFF;
    if ((sint32)range < 0)
        range = 0 - range;
    count = level_scene.point_count;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx)
    {
        const SCENE_POINT *point = scene_point(idx);
        if (idx == excluded_idx)
            continue;
        expired = actor_handle_expired(point->actor_handle);
        if (!expired && excluded_idx != 0xFFFFFFFF)
            continue;
        distance = scene_point_distance(owner, point, vector, 0);
        if ((sint32)distance > (sint32)range)
            continue;
        if (!(point->properties[3] & mask) && mask != 0xFFFFFFFF)
            continue;
        player = actors.players[0];
        first_distance = scene_point_distance(player, point, vector, 1);
        second_distance = scene_point_distance(player, point, vector, 0);
        if ((sint32)first_distance < (sint32)second_distance)
            second_distance = first_distance;
        if ((sint32)distance >= (sint32)second_distance && mask != 8)
            continue;
        if ((sint32)second_distance >= 10000)
            continue;
        dir_x = (uint16)point->dir.vx;
        dir_z = (uint16)point->dir.vz;
        vector[1] = 0;
        xport_gte_write_control(0, (uint16)vector[0]);
        /* approved legacy repair: private R21 is zero, own dot consumes only MAC1 */
        xport_gte_write_control(1, (uint16)vector[2]);
        xport_gte_write_data(9, dir_x & 0xFFFF);
        xport_gte_write_data(10, 0);
        xport_gte_write_data(11, dir_z & 0xFFFF);
        xport_gte_execute(0x41E012);
        dot = xport_gte_read_data(25);
        if ((sint32)dot >> 12 > 100 || mask == 8)
        {
            sel = idx;
            range = distance;
        }
    }
    return sel;
}

static uint32 multiplayer_turn_from_contacts(uint32 owner)
{
    ACTOR_STEERING *steering;
    uint32 flags, mask, angle;
    FUNCTION_MARKER(0x800402B4, "LEVEL2P.BIN");
    steering = &registered_actor_slot(owner)->steering;
    flags = steering->contact_flags;
    if ((flags & 0x18) == 0x18)
    {
        flags &= steering->contacts[2].distance < steering->contacts[1].distance ? 0xFFFFFFF7 : 0xFFFFFFEF;
    }
    if (flags & 4)
    {
        registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
        if (flags & 0x10)
        {
            if (!(flags & 2))
            {
                angle = ratan2(steering->contacts[0].n.vx, steering->contacts[0].n.vz);
                registered_actor_slot(owner)->motion.rot.wrap.y = (angle + 0x400) << 16;
            }
            flags = steering->contact_flags;
            mask = 0xFFFFFFFE;
        }
        else if (flags & 8)
        {
            if (!(flags & 1))
            {
                angle = ratan2(steering->contacts[0].n.vx, steering->contacts[0].n.vz);
                registered_actor_slot(owner)->motion.rot.wrap.y = (angle - 0x400) << 16;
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
            registered_actor_slot(owner)->motion.rot.wrap.y = angle << 16;
            return 0;
        }
    }
    else if (flags & 8)
    {
        if (!(flags & 1))
        {
            angle = ratan2(steering->contacts[1].n.vx, steering->contacts[1].n.vz);
            registered_actor_slot(owner)->motion.rot.wrap.y = (angle - 0x400) << 16;
        }
        flags = steering->contact_flags;
        mask = 0xFFFFFFFD;
    }
    else if (flags & 0x10)
    {
        if (!(flags & 2))
        {
            angle = ratan2(steering->contacts[2].n.vx, steering->contacts[2].n.vz);
            registered_actor_slot(owner)->motion.rot.wrap.y = (angle + 0x400) << 16;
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

static void multiplayer_steer_heading(uint32 owner, const uint16 forward[3], const uint16 dir[4], uint32 step, uint32 distance)
{
    FUNCTION_MARKER(0x80040490, "LEVEL2P.BIN");
    steer_actor_heading(owner, forward, dir, step, distance, multiplayer_turn_from_contacts);
}

static void multiplayer_steer_to_actor(uint32 owner, uint32 target, uint32 property, uint32 reverse)
{
    uint16 forward[3], dir[4];
    uint32 step, flags;
    sint32 target_x, target_z, owner_x, owner_z, x, z;
    FUNCTION_MARKER(0x800407F8, "LEVEL2P.BIN");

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
    multiplayer_steer_heading(owner, forward, dir, (uint32)(sint32)(sint16)step, (uint32)(x < z ? z + (x >> 2) : x + (z >> 2)));
}

static void multiplayer_steer_to_scene_point(uint32 owner, uint32 idx, uint32 property, uint32 threshold)
{
    uint16 target[3], dir[4], forward[3];
    const SCENE_POINT *point;
    SCENE_BEARING *bearing;
    uint32 mode, row0, row1, flags;
    sint32 origin, x, z, distance;
    FUNCTION_MARKER(0x80040928, "LEVEL2P.BIN");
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
    multiplayer_set_actor_property(owner, property, distance);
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
        multiplayer_set_actor_property(owner, property, 0);
        flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->frame_flags = flags | 0x400000;
    }
    multiplayer_steer_heading(owner, forward, dir, 0x100, distance);
}

static void multiplayer_steer_to_coordinates(uint32 owner, const sint16 *target, uint32 property, uint32 threshold)
{
    uint16 forward[3], dir[4];
    uint32 flags;
    sint32 origin, x, z, distance;
    FUNCTION_MARKER(0x80040BC4, "LEVEL2P.BIN");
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
    multiplayer_set_actor_property(owner, property, distance);
    if (distance < (sint16)threshold)
    {
        multiplayer_set_actor_property(owner, property, 0);
        flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->frame_flags = flags | 0x400000;
    }
    multiplayer_steer_heading(owner, forward, dir, 0x100, distance);
}

void multiplayer_update_steering(uint32 owner)
{
    uint32 flags, old_flags, pos_x, pos_y, pos_z, contact_flags, movement, target, property, threshold;
    FUNCTION_MARKER(0x80041104, "LEVEL2P.BIN");
    pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    registered_actor_slot(owner)->steering.update_pos.wrap.x = pos_x;
    pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
    flags = registered_actor_slot(owner)->steering.modes;
    registered_actor_slot(owner)->steering.update_pos.wrap.y = pos_y;
    old_flags = registered_actor_slot(owner)->steering.contact_flags;
    pos_z = registered_actor_slot(owner)->motion.pos.wrap.z;
    movement = registered_actor_slot(owner)->steering.modes;
    registered_actor_slot(owner)->steering.contact_flags = old_flags & 0xFFFFFFFC;
    registered_actor_slot(owner)->steering.update_pos.wrap.z = pos_z;
    if (!(movement & 4))
        registered_actor_slot(owner)->steering.contact_flags = old_flags & 0xFFFFFFE0;
    if (flags & 1)
    {
        target = resolve_actor_handle(registered_actor_slot(owner)->steering.target_handle);
        property = registered_actor_slot(owner)->steering.actor_property;
        multiplayer_steer_to_actor(owner, target, property, 0);
    }
    if (flags & 0x4000)
    {
        target = resolve_actor_handle(registered_actor_slot(owner)->steering.target_handle);
        property = registered_actor_slot(owner)->steering.actor_property;
        multiplayer_steer_to_actor(owner, target, property, 1);
    }
    if (flags & 0x1000)
    {
        property = registered_actor_slot(owner)->steering.coord_property;
        threshold = registered_actor_slot(owner)->steering.threshold;
        multiplayer_steer_to_coordinates(owner, registered_actor_slot(owner)->steering.coord_target, property, threshold);
    }
    if (flags & 0x800)
    {
        target = registered_actor_slot(owner)->steering.point_idx;
        property = registered_actor_slot(owner)->steering.point_property;
        threshold = registered_actor_slot(owner)->steering.threshold;
        multiplayer_steer_to_scene_point(owner, target, property, threshold);
    }
    if (flags & 4 && !(flags & 0x5C03))
    {
        (void)registered_actor_slot(owner)->steering.stride_ratio;
        (void)registered_actor_slot(owner)->steering.limit_idx;
        multiplayer_turn_from_contacts(owner);
    }
    if (flags & 2)
        multiplayer_follow_route(owner);
    contact_flags = registered_actor_slot(owner)->steering.contact_flags;
    registered_actor_slot(owner)->steering.contact_flags = contact_flags & 0xFFFFFFDF;
}
