#include "level_movement.h"
#include "lan.h"

#include "actors.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "hud.h"
#include "level_actions.h"
#include "level_actors.h"
#include "level_body.h"
#include "level_camera.h"
#include "level_collision.h"
#include "level_contacts.h"
#include "level_controls.h"
#include "level_hud.h"
#include "level_models.h"
#include "level_view.h"
#include "level_weapons.h"
#include "transforms.h"
#include "triangles.h"

static uint32 level_apply_vertical_input(uint32 object, uint32 pad_idx)
{
    uint32 flags, vel, pos_y, ceiling, difference;
    FUNCTION_MARKER(0x8007F1E0, "LEVEL.BIN");
    flags = registered_actor_slot(object)->flags;
    registered_actor_slot(object)->motion.vel.wrap.y = 0;
    registered_actor_slot(object)->motion.speed = 0;
    registered_actor_slot(object)->flags = flags & 0xFFFFFFDF;
    vel = level_read_digital_axis(pad_idx, 0, 1);
    vel = (sint32)vel >> 1;
    if (!vel && level_input.ports[pad_idx].analog)
    {
        vel = level_read_axis(pad_idx, 0, 1);
        vel = (sint32)vel >> 1;
    }
    if ((sint32)vel < 0)
    {
        level_clear_grounded(object);
        registered_actor_slot(object)->motion.vel.wrap.y = vel;
        flags = registered_actor_slot(object)->player.flags;
        registered_actor_slot(object)->player.flags = flags | 4;
        return 1;
    }
    if ((sint32)vel > 0)
    {
        pos_y = registered_actor_slot(object)->motion.pos.wrap.y;
        ceiling = registered_actor_slot(object)->motion.floor_y;
        if ((sint32)pos_y < (sint32)ceiling)
        {
            difference = ceiling - pos_y;
            if ((sint32)vel < (sint32)difference)
                difference = vel;
            registered_actor_slot(object)->motion.vel.wrap.y = difference;
            flags = registered_actor_slot(object)->player.flags;
            registered_actor_slot(object)->player.flags = flags | 8;
            return 1;
        }
    }
    registered_actor_slot(object)->motion.vel.wrap.y = 0;
    return 0;
}

static uint32 player_axis(uint32 pad_idx, uint32 axis)
{
    uint32 axis_input = level_read_digital_axis(pad_idx, axis, 1);
    if (!axis_input && level_input.ports[pad_idx].analog)
        axis_input = level_read_axis(pad_idx, axis, 1);
    return axis_input;
}

static uint32 player_precision(const PLAYER_STATE *player, uint32 axis_input)
{
    axis_input = (uint32)((sint32)axis_input >> 1) + ((player->flags & 0x80000) ? 0u - ((sint32)axis_input >> 3) : (uint32)((sint32)axis_input >> 4));
    if (player->flags & 0x100000)
        axis_input = (sint32)axis_input >> ((sint32)player->flags < 0 ? 2 : 1);
    return axis_input;
}

static uint32 player_scaled_axis(const PLAYER_STATE *player, uint32 mode, uint32 axis_input)
{
    if (modern_active)
        return axis_input;
    uint32 flags = player->flags;
    if (flags & 0x100)
        return (uint32)((sint32)axis_input >> 3);
    if (mode < 2)
    {
        axis_input = (uint32)((sint32)axis_input >> 1) + ((flags & 0x80000) ? 0u - ((sint32)axis_input >> 3) : (uint32)((sint32)axis_input >> 4));
        flags = player->flags;
        if (flags & 0x100000)
            axis_input = (sint32)axis_input >> ((sint32)flags < 0 ? 2 : 1);
        return axis_input;
    }
    if (flags & 0x100000)
        axis_input = (sint32)axis_input >> ((sint32)flags < 0 ? 2 : 1);
    return axis_input;
}

static sint32 player_divide(uint32 numerator, sint32 denominator)
{
    if (!denominator)
        runtime_error("Player division by zero", 0x8007F300);
    if (denominator == -1 && numerator == 0x80000000)
        runtime_error("Player division overflow", 0x8007F300);
    return (sint32)numerator / denominator;
}

void level_apply_player_controls(uint32 object, uint32 pad_idx)
{
    uint32 camera_object, flags, roles, delta_x, delta_z, aim_speed, pitch, yaw_input, sight_pitch, mode, accumulator, pos_x, pos_y, pos_z, object_flags;
    uint32 move_input, strafe_input, yaw_axis, pitch_axis_input, new_pitch, player_x, aim_z, prev_pitch, product, absolute, quotient, limit_raw;
    sint32 handled = 0, divisor, control_mode;
    sint16 limit;
    FUNCTION_MARKER(0x8007F300, "LEVEL.BIN");

    camera_object = actors.cameras[pad_idx];
    flags = registered_actor_slot(object)->player.flags;
    ACTOR_CAMERA *tracking = &registered_actor_slot(camera_object)->camera;
    registered_actor_slot(object)->player.flags = flags & 0xFFFFFFF3;
    if (modern_active || !(flags & 0x20))
    {
        if (!modern_active && (registered_actor_slot(object)->player.prev_flags & 0x20))
        {
            pos_x = registered_actor_slot(object)->player.aim_origin.wrap.x;
            pos_y = registered_actor_slot(object)->player.aim_origin.wrap.y;
            pos_z = registered_actor_slot(object)->player.aim_origin.wrap.z;
            registered_actor_slot(object)->motion.pos.wrap.x = pos_x;
            registered_actor_slot(object)->motion.pos.wrap.y = pos_y;
            registered_actor_slot(object)->motion.pos.wrap.z = pos_z;
            registered_actor_slot(object)->player.aim_vel = 0;
            registered_actor_slot(object)->flags = registered_actor_slot(object)->flags | 0x20;
            registered_actor_slot(object)->roles = registered_actor_slot(object)->roles & 0xFFFFFFEF;
        }
        if (registered_actor_slot(object)->player.height_limit)
            handled = level_apply_vertical_input(object, pad_idx);
        if (!handled)
        {
            move_input = player_axis(pad_idx, 0);
            registered_actor_slot(object)->motion.speed = 0 - move_input;
        }
        strafe_input = player_axis(pad_idx, 1);
        registered_actor_slot(object)->motion.vel.wrap.x = strafe_input;
    }
    else
    {
        if (!(registered_actor_slot(object)->player.prev_flags & 0x20))
        {
            pos_x = registered_actor_slot(object)->motion.pos.wrap.x;
            pos_y = registered_actor_slot(object)->motion.pos.wrap.y;
            pos_z = registered_actor_slot(object)->motion.pos.wrap.z;
            registered_actor_slot(object)->player.aim_origin.wrap.x = pos_x;
            registered_actor_slot(object)->player.aim_origin.wrap.y = pos_y;
            registered_actor_slot(object)->player.aim_origin.wrap.z = pos_z;
            object_flags = registered_actor_slot(object)->flags;
            roles = registered_actor_slot(object)->roles;
            registered_actor_slot(object)->flags = object_flags & 0xFFFFFFDF;
            registered_actor_slot(object)->roles = roles | 0x10;
        }
        registered_actor_slot(object)->motion.speed = 0;
        strafe_input = player_axis(pad_idx, 1);
        pos_x = registered_actor_slot(object)->player.aim_origin.wrap.x;
        player_x = registered_actor_slot(object)->motion.pos.wrap.x;
        delta_x = registered_actor_slot(object)->motion.delta.wrap.x;
        registered_actor_slot(object)->motion.delta.wrap.x = delta_x + pos_x - player_x;
        pos_y = registered_actor_slot(object)->player.aim_origin.wrap.y;
        pos_z = registered_actor_slot(object)->motion.pos.wrap.z;
        registered_actor_slot(object)->motion.delta.wrap.y = 0;
        registered_actor_slot(object)->motion.pos.wrap.y = pos_y;
        aim_z = registered_actor_slot(object)->player.aim_origin.wrap.z;
        delta_z = registered_actor_slot(object)->motion.delta.wrap.z;
        registered_actor_slot(object)->motion.delta.wrap.z = delta_z + aim_z - pos_z;
        aim_speed = (sint32)(strafe_input * 2 + registered_actor_slot(object)->player.aim_vel * 3) >> 2;
        registered_actor_slot(object)->motion.vel.wrap.x = aim_speed;
        registered_actor_slot(object)->player.aim_vel = aim_speed;
    }
    mode = registered_actor_slot(object)->player.sight.mode;
    if (!modern_active && mode < 2)
    {
        if (mode != registered_actor_slot(object)->player.sight.prev_mode)
        {
            flags = registered_actor_slot(object)->player.flags;
            registered_actor_slot(object)->player.sight.yaw_input = 0;
            registered_actor_slot(object)->player.flags = flags & 0x7FEFFFFF;
            registered_actor_slot(object)->motion.angular_vel.wrap.y = 0;
            registered_actor_slot(object)->player.sight.pitch_input = 0;
            registered_actor_slot(object)->motion.angular_vel.wrap.x = 0;
        }
        if (level_action_held(pad_idx, 7))
            level_center_reticle(object, pad_idx);
        else
        {
            divisor = level_digital_gain(pad_idx, 3);
            yaw_axis = player_precision(&registered_actor_slot(object)->player, player_axis(pad_idx, 3));
            accumulator = registered_actor_slot(object)->player.sight.yaw_input + ((sint32)yaw_axis >> 3);
            quotient = player_divide(accumulator << 8, divisor);
            registered_actor_slot(object)->player.sight.yaw_input = accumulator;
            absolute = control_mag((uint32)(sint32)(sint16)quotient);
            limit = (sint16)registered_actor_slot(object)->player.sight.limit_x;
            limit_raw = registered_actor_slot(object)->player.sight.limit_x;
            if (limit < (sint32)absolute)
            {
                if ((sint32)registered_actor_slot(object)->player.sight.yaw_input > 0)
                {
                    product = (uint32)(sint32)(sint16)registered_actor_slot(object)->player.sight.limit_x * (uint32)divisor;
                    registered_actor_slot(object)->player.sight.x = ((uint16)(limit_raw + 0x100));
                }
                else
                {
                    product = 0 - (uint32)(sint32)(sint16)registered_actor_slot(object)->player.sight.limit_x * (uint32)divisor;
                    registered_actor_slot(object)->player.sight.x = ((uint16)(0x100 - limit_raw));
                }
                if ((sint32)product < 0)
                    product += 0xFF;
                registered_actor_slot(object)->player.sight.yaw_input = (sint32)product >> 8;
                registered_actor_slot(object)->player.sight.yaw = registered_actor_slot(object)->player.sight.yaw + yaw_axis;
                registered_actor_slot(object)->motion.rot.wrap.y = registered_actor_slot(object)->motion.rot.wrap.y + yaw_axis;
            }
            else
                registered_actor_slot(object)->player.sight.x = ((uint16)(quotient + 0x100));
            divisor = level_digital_gain(pad_idx, 2);
            pitch_axis_input = level_read_digital_axis(pad_idx, 2, 1);
            if (!pitch_axis_input && level_input.ports[pad_idx].analog)
            {
                pitch_axis_input = level_read_axis(pad_idx, 2, 1);
                if (!pitch_axis_input)
                    pitch_axis_input = level_read_modified_axis(pad_idx, 0, 2, 1);
            }
            pitch_axis_input = player_precision(&registered_actor_slot(object)->player, pitch_axis_input);
            accumulator = registered_actor_slot(object)->player.sight.pitch_input + ((sint32)pitch_axis_input >> 3);
            registered_actor_slot(object)->player.sight.pitch_input = accumulator;
            quotient = player_divide(accumulator * 120, divisor);
            pitch_axis_input = (sint32)pitch_axis_input >> 1;
            absolute = control_mag((uint32)(sint32)(sint16)quotient);
            limit = (sint16)registered_actor_slot(object)->player.sight.limit_y;
            limit_raw = registered_actor_slot(object)->player.sight.limit_y;
            if (limit < (sint32)absolute)
            {
                if ((sint32)registered_actor_slot(object)->player.sight.pitch_input > 0)
                {
                    product = (uint32)(sint32)(sint16)registered_actor_slot(object)->player.sight.limit_y * (uint32)divisor;
                    registered_actor_slot(object)->player.sight.y = ((uint16)(limit_raw + 0x83));
                }
                else
                {
                    product = 0 - (uint32)(sint32)(sint16)registered_actor_slot(object)->player.sight.limit_y * (uint32)divisor;
                    registered_actor_slot(object)->player.sight.y = ((uint16)(0x83 - limit_raw));
                }
                /* original signed multiply-high sequence divides the wrapped product by 120 */
                registered_actor_slot(object)->player.sight.pitch_input = (sint32)product / 120;
                registered_actor_slot(object)->player.sight.pitch = registered_actor_slot(object)->player.sight.pitch - pitch_axis_input;
                pitch = registered_actor_slot(object)->motion.rot.wrap.x - pitch_axis_input;
                registered_actor_slot(object)->motion.rot.wrap.x = pitch;
                prev_pitch = registered_actor_slot(object)->player.sight.pitch;
                if ((sint32)prev_pitch > 0x2AA0000)
                {
                    registered_actor_slot(object)->motion.rot.wrap.x = pitch + 0x2AA0000 - prev_pitch;
                    registered_actor_slot(object)->player.sight.pitch = 0x2AA0000;
                    prev_pitch = registered_actor_slot(object)->player.sight.pitch;
                }
                if ((sint32)prev_pitch < -0x2AA0000)
                {
                    registered_actor_slot(object)->motion.rot.wrap.x = registered_actor_slot(object)->motion.rot.wrap.x - 0x2AA0000 - prev_pitch;
                    registered_actor_slot(object)->player.sight.pitch = 0xFD560000;
                }
                level_apply_camera_pitch(object, tracking);
            }
            else
                registered_actor_slot(object)->player.sight.y = ((uint16)(quotient + 0x83));
        }
        level_update_player_aim(object);
        registered_actor_slot(object)->player.sight.prev_mode = mode;
        return;
    }
    if (mode != registered_actor_slot(object)->player.sight.prev_mode)
    {
        flags = registered_actor_slot(object)->player.flags;
        registered_actor_slot(object)->player.sight.yaw_input = 0;
        registered_actor_slot(object)->player.flags = flags & 0x7FEFFFFF;
        registered_actor_slot(object)->motion.angular_vel.wrap.y = 0;
        registered_actor_slot(object)->player.sight.pitch_input = 0;
        registered_actor_slot(object)->motion.angular_vel.wrap.x = 0;
        registered_actor_slot(object)->player.sight.x = (uint16)(mode == 5 ? 0x10E : 0x100);
        registered_actor_slot(object)->player.sight.y = (uint16)(mode == 5 ? 0x73 : 0x83);
    }
    if (modern_active && mode != 2)
    {
        registered_actor_slot(object)->motion.angular_vel.wrap.x = 0;
        registered_actor_slot(object)->motion.angular_vel.wrap.y = 0;
        registered_actor_slot(object)->player.sight.x = 256;
        registered_actor_slot(object)->player.sight.y = 120;
    }
    yaw_axis = player_scaled_axis(&registered_actor_slot(object)->player, registered_actor_slot(object)->player.sight.mode, player_axis(pad_idx, 3));
    if (yaw_axis + 0x10000 <= 0x20000)
        yaw_input = (sint32)(registered_actor_slot(object)->player.sight.yaw_input + 1) >> 4;
    else
        yaw_input = (sint32)(registered_actor_slot(object)->player.sight.yaw_input * 3 + yaw_axis) >> 2;
    registered_actor_slot(object)->player.sight.yaw_input = yaw_input;
    registered_actor_slot(object)->player.sight.yaw = registered_actor_slot(object)->player.sight.yaw + yaw_axis;
    control_mode = level_get_control_mode(pad_idx);
    if (control_mode == 1)
    {
        if (level_action_held(pad_idx, 7))
            goto recenter;
        goto pitch_axis;
    }
    if (control_mode == 0)
    {
        if (level_action_pressed(pad_idx, 7))
            registered_actor_slot(object)->player.flags = registered_actor_slot(object)->player.flags ^ 0x10;
        if (!(registered_actor_slot(object)->player.flags & 0x10))
        {
            pitch_axis_input = level_read_digital_axis(pad_idx, 2, 1);
            if (!pitch_axis_input && level_input.ports[pad_idx].analog)
            {
                pitch_axis_input = level_read_axis(pad_idx, 2, 1);
                if (!pitch_axis_input && registered_actor_slot(object)->player.flags & 0x20)
                    pitch_axis_input = level_read_modified_axis(pad_idx, 0, 2, 1);
            }
            registered_actor_slot(object)->player.sight.pitch = (sint32)(registered_actor_slot(object)->player.sight.pitch * 3 - pitch_axis_input) >> 2;
        }
        goto finish_look;
    }
    if (control_mode != 2)
        goto finish_look;
    if (level_action_pressed(pad_idx, 7))
        registered_actor_slot(object)->player.flags = registered_actor_slot(object)->player.flags ^ 0x10;
    flags = registered_actor_slot(object)->player.flags;
    if (flags & 0x10)
        goto finish_look;
    if (!(flags & 0x20))
        goto recenter;
pitch_axis:
    pitch_axis_input = level_read_digital_axis(pad_idx, 2, 1);
    if (!pitch_axis_input && level_input.ports[pad_idx].analog)
    {
        pitch_axis_input = level_read_axis(pad_idx, 2, 1);
        if (!pitch_axis_input && (control_mode == 2 || registered_actor_slot(object)->player.flags & 0x20))
            pitch_axis_input = level_read_modified_axis(pad_idx, 0, 2, 1);
    }
    pitch_axis_input = player_scaled_axis(&registered_actor_slot(object)->player, registered_actor_slot(object)->player.sight.mode, pitch_axis_input);
    if (pitch_axis_input)
    {
        new_pitch = registered_actor_slot(object)->player.sight.pitch - ((sint32)pitch_axis_input >> 1);
        if ((sint32)new_pitch > 0x2AA0000)
            new_pitch = 0x2AA0000;
        if ((sint32)new_pitch < -0x2AA0000)
            new_pitch = 0xFD560000;
        registered_actor_slot(object)->player.sight.pitch = new_pitch;
    }
    goto finish_look;
recenter:
    absolute = motion_mag((uint32)((sint32)registered_actor_slot(object)->player.sight.pitch >> 2));
    sight_pitch = registered_actor_slot(object)->player.sight.pitch;
    if ((sint32)absolute > 0x27FFFF)
        sight_pitch = (sint32)(sight_pitch * 7 + 1) >> 3;
    else
        sight_pitch = (sint32)(sight_pitch * 3 + 1) >> 2;
    registered_actor_slot(object)->player.sight.pitch = sight_pitch;
finish_look:
    if (!modern_active && mode - 7 < 2)
        level_update_player_aim(object);
    else
    {
        registered_actor_slot(object)->motion.rot.wrap.x = registered_actor_slot(object)->player.sight.pitch;
        registered_actor_slot(object)->motion.rot.wrap.y = registered_actor_slot(object)->player.sight.yaw;
    }
    level_apply_camera_pitch(object, tracking);
    registered_actor_slot(object)->player.sight.prev_mode = mode;
}

void level_crouch_player(uint32 object, uint32 pad_idx)
{
    uint32 near_depth;
    FUNCTION_MARKER(0x800798AC, "LEVEL.BIN");
    registered_actor_slot(object)->player.flags = (registered_actor_slot(object)->player.flags | 2) & 0xFFFFFFEF;
    if (actor_handle_expired(registered_actor_slot(object)->parent_handle))
    {
        registered_actor_slot(object)->col_height = 0x500000;
        registered_actor_slot(object)->centers.local.y = (sint16)0;
    }
    if ((sint32)pad_idx < 0)
        return;
    level_set_axis_gain(pad_idx, 0, 2, 4);
    level_set_axis_gain(pad_idx, 1, 2, 4);
    level_set_digital_gain(pad_idx, 0, 2, 4);
    level_set_digital_gain(pad_idx, 1, 2, 4);
    if (registered_actor_slot(object)->player.flags & 2)
    {
        if (level_parameters.mission == 5 && level_parameters.stage == 4)
        {
            registered_actor_slot(object)->player.target_eye_height = 0xFFFFFF6A;
            return;
        }
        near_depth = terrain.near_depth;
        registered_actor_slot(object)->player.target_eye_height = 0xFFFFFFB0;
        if ((sint32)near_depth < 300)
            terrain.near_depth = 300;
        if (terrain.crouch_subdiv)
            return;
        if ((sint32)terrain.subdiv_depth < 2)
            terrain.subdiv_depth = 2;
        terrain.crouch_subdiv = 1;
    }
    else
    {
        if ((sint32)terrain.near_depth >= 251)
            terrain.near_depth = 250;
        if (terrain.crouch_subdiv)
        {
            if ((sint32)terrain.subdiv_depth >= 2)
                terrain.subdiv_depth = 1;
            terrain.crouch_subdiv = 0;
        }
        registered_actor_slot(object)->player.target_eye_height = 0xFFFFFF10;
    }
}

void level_stand_player(uint32 player, sint32 mode)
{
    uint32 flags, pos;
    FUNCTION_MARKER(0x80079718, "LEVEL.BIN");

    flags = registered_actor_slot(player)->player.flags;
    pos = registered_actor_slot(player)->player.standing_height;
    registered_actor_slot(player)->player.flags = flags & 0xFFFFFFED;
    registered_actor_slot(player)->col_height = pos;
    registered_actor_slot(player)->centers.local.y = (sint16)0xFF9Cu;
    if (mode < 0)
        return;
    level_set_axis_gain(mode, 0, 0, 2);
    level_set_axis_gain(mode, 1, 0, 2);
    level_set_digital_gain(mode, 0, 0, 2);
    level_set_digital_gain(mode, 1, 0, 2);
    if (!(registered_actor_slot(player)->player.flags & 2))
    {
        if ((sint32)terrain.near_depth >= 251)
            terrain.near_depth = 250;
        if (terrain.crouch_subdiv)
        {
            if ((sint32)terrain.subdiv_depth >= 2)
                terrain.subdiv_depth = 1;
            terrain.crouch_subdiv = 0;
        }
        registered_actor_slot(player)->player.target_eye_height = 0xFFFFFF10;
        return;
    }
    if (level_parameters.mission == 5 && level_parameters.stage == 4)
    {
        registered_actor_slot(player)->player.target_eye_height = 0xFFFFFF6A;
        return;
    }
    pos = terrain.near_depth;
    registered_actor_slot(player)->player.target_eye_height = 0xFFFFFFB0;
    if ((sint32)pos < 300)
        terrain.near_depth = 300;
    if (terrain.crouch_subdiv)
        return;
    if ((sint32)terrain.subdiv_depth < 2)
        terrain.subdiv_depth = 2;
    terrain.crouch_subdiv = 1;
}

void level_update_player_hit_recovery(uint32 owner)
{
    uint32 src;
    uint32 port;
    sint32 old_mode;
    sint32 new_mode;
    uint32 player_flags, action_flags, actor_flags, roles;
    uint32 actor_roles;
    uint32 recovery_handle;
    uint32 attached;
    uint32 damage_kind, attached_yaw, attached_x, floor_y, attached_z, update_stamp, yaw, height_limit, grounded;
    uint32 recovery_x;
    uint32 recovery_y;
    uint32 recovery_z;
    uint32 delta;
    sint32 n_x;
    sint32 n_y;
    sint32 n_z;

    FUNCTION_MARKER(0x8007A32C, "LEVEL.BIN");

    src = actors.cameras[registered_actor_slot(owner)->player.port];
    port = registered_actor_slot(owner)->player.port;
    old_mode = registered_actor_slot(owner)->player.analog_mode;
    new_mode = level_input.ports[port].analog;
    ACTOR_CAMERA *tracking = src ? &registered_actor_slot(src)->camera : NULL;
    if (old_mode != new_mode)
        level_configure_pad(owner, port);
    if (registered_actor_slot(owner)->motion.pos.y > 0x13880000)
    {
        level_apply_damage(owner, 0x27100000, 0);
        log_message("Player has fallen too far... Suicide time.\n");
    }
    if ((registered_actor_slot(owner)->frame_flags & 0x4000) != 0)
    {
        damage_kind = registered_actor_slot(owner)->player.damage_kind;
        level_begin_death_camera(owner, port, damage_kind);
        goto finish;
    }
    if (actor_handle_expired(registered_actor_slot(owner)->player.recovery_handle) != 0)
    {
        player_flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = player_flags & 0xFFFFBFFF;
        registered_actor_slot(owner)->update = level_update_player;
        level_reset_camera_offsets(tracking);
    }
    else
    {
        if (level_action_pressed(port, 5) == 0)
        {
            recovery_handle = registered_actor_slot(owner)->player.recovery_handle;
            attached = resolve_actor_handle(recovery_handle);
            action_flags = registered_actor_slot(attached)->action_flags;
            registered_actor_slot(attached)->action_flags = action_flags | 0x4000;
            actor_flags = registered_actor_slot(owner)->flags;
            actor_roles = registered_actor_slot(owner)->roles;
            registered_actor_slot(owner)->flags = (actor_flags | 0x20000) & 0xFFFFFFDF;
            registered_actor_slot(owner)->roles = actor_roles | 0x11;
            n_x = registered_actor_slot(attached)->matrix.m[0][2];
            n_y = registered_actor_slot(attached)->matrix.m[1][2];
            n_z = registered_actor_slot(attached)->matrix.m[2][2];
            attached_yaw = registered_actor_slot(attached)->motion.rot.wrap.y;
            registered_actor_slot(owner)->motion.rot.wrap.y = attached_yaw;
            attached_yaw = registered_actor_slot(attached)->motion.rot.wrap.y;
            registered_actor_slot(owner)->player.sight.yaw = attached_yaw;
            delta = (uint32)((n_x * -75) >> 11) << 16;
            attached_x = registered_actor_slot(attached)->motion.pos.wrap.x;
            registered_actor_slot(owner)->motion.pos.wrap.x = attached_x + delta;
            delta = (uint32)((n_y * -155) >> 12) << 16;
            floor_y = registered_actor_slot(owner)->motion.floor_y;
            registered_actor_slot(owner)->motion.pos.wrap.y = floor_y + delta;
            delta = (uint32)((n_z * -75) >> 11) << 16;
            attached_z = registered_actor_slot(attached)->motion.pos.wrap.z;
            registered_actor_slot(owner)->motion.pos.wrap.z = attached_z + delta;
            goto finish;
        }
        if (actor_handle_expired(registered_actor_slot(owner)->player.recovery_handle) == 0)
        {
            recovery_handle = registered_actor_slot(owner)->player.recovery_handle;
            attached = resolve_actor_handle(recovery_handle);
            action_flags = registered_actor_slot(attached)->action_flags;
            registered_actor_slot(attached)->action_flags = action_flags | 0x400;
        }
        registered_actor_slot(owner)->player.recovery_handle = 0;
    }
    update_stamp = registered_actor_slot(owner)->update_stamp;
    registered_actor_slot(owner)->recovery_stamp = update_stamp;
    actor_flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->flags = actor_flags & 0xFFFDFFFF | 0x20;
    roles = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->roles = roles & 0xFFFFFFEE;
    recovery_x = registered_actor_slot(owner)->player.recovery_pos.wrap.x;
    recovery_y = registered_actor_slot(owner)->player.recovery_pos.wrap.y;
    recovery_z = registered_actor_slot(owner)->player.recovery_pos.wrap.z;
    registered_actor_slot(owner)->motion.pos.wrap.x = recovery_x;
    registered_actor_slot(owner)->motion.pos.wrap.y = recovery_y;
    registered_actor_slot(owner)->motion.pos.wrap.z = recovery_z;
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
    player_flags = registered_actor_slot(owner)->player.flags;
    height_limit = registered_actor_slot(owner)->player.height_limit;
    registered_actor_slot(owner)->player.prev_flags = player_flags;
    if (height_limit != 0)
    {
        registered_actor_slot(owner)->player.prev_limit = height_limit;
        registered_actor_slot(owner)->player.height_limit = 0;
    }
    else if (registered_actor_slot(owner)->player.prev_limit != 0)
    {
        registered_actor_slot(owner)->motion.vel.wrap.y = 0;
        registered_actor_slot(owner)->player.prev_limit = 0;
    }
    grounded = registered_actor_slot(owner)->motion.grounded;
    registered_actor_slot(owner)->player.prev_grounded = grounded;
    player_flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = player_flags & 0xFFFFF1FF;
}

uint32 level_player_events(uint32 object, uint32 flags)
{
    FUNCTION_MARKER(0x8007B4B8, "LEVEL.BIN");
    if (flags & 0x35)
    {
        if (flags & 1)
        {
            if (level_actor_property(3, object) & 2)
                registered_actor_slot(object)->frame_flags = registered_actor_slot(object)->frame_flags | 2;
            registered_actor_slot(object)->motion.vel.wrap.x = 0;
            registered_actor_slot(object)->motion.vel.wrap.y = 0;
            registered_actor_slot(object)->motion.vel.wrap.z = 0;
        }
        else if (flags & 4)
            registered_actor_slot(object)->motion.vel.wrap.y = 0;
    }
    return 0;
}

void level_update_player(uint32 object)
{
    uint32 pad_idx, flags, analog_mode, aim_mode, fire_delay, kick, kick_decay, trigger_held, trigger, near_depth, shape_ticks, vel_x, vel_y, vel_z, delta_x, delta_y, delta_z, decay_x, decay_y, proj_accel, eye_height, proj, target_height, target_proj, near_clip, height_delta, hit_x, hit_y, hit_z, proj_step, kick_step, charge_ticks, motion_x, motion_y, motion_z, decay_z, height_limit, idx, kind;
    uint32 changed, selection, camera_y, fixed;
    sint16 anim;
    FUNCTION_MARKER(0x8007A6B0, "LEVEL.BIN");
    pad_idx = registered_actor_slot(object)->player.port;
    if (!online_present(pad_idx))
        return;
    analog_mode = registered_actor_slot(object)->player.analog_mode;
    if (analog_mode != (uint32)level_input.ports[pad_idx].analog)
        level_configure_pad(object, pad_idx);
    if (registered_actor_slot(object)->motion.pos.y > 0x13880000)
    {
        level_apply_damage(object, 0x27100000, 0);
        log_message("Player has fallen too far... Suicide time.\n");
    }
    if (registered_actor_slot(object)->frame_flags & 0x4000)
    {
        level_begin_death_camera(object, pad_idx, registered_actor_slot(object)->player.damage_kind);
        goto finish;
    }
    if (!registered_actor_slot(object)->motion.grounded)
        registered_actor_slot(object)->player.flags = registered_actor_slot(object)->player.flags & 0xFFDFFF9F;
    else
    {
        if (level_actor_property(3, object) & 2)
            registered_actor_slot(object)->frame_flags = registered_actor_slot(object)->frame_flags | 2;
        if (!registered_actor_slot(object)->motion.grounded || !level_action_held(pad_idx, 8))
            registered_actor_slot(object)->player.flags = registered_actor_slot(object)->player.flags & 0xFFDFFF9F;
        else
        {
            flags = registered_actor_slot(object)->player.flags;
            kind = registered_actor_slot(object)->inventory.selection.active.kind;
            registered_actor_slot(object)->player.flags = flags | 0x20;
            if (kind == 5)
            {
                registered_actor_slot(object)->player.flags = flags & 0xFFDFFFFF | 0x160;
                registered_actor_slot(object)->player.target_proj = 0x98F;
            }
            else if (!modern_active && flags & 0x400000 && level_weapons[registered_actor_slot(object)->inventory.selection.active.kind].can_zoom)
            {
                registered_actor_slot(object)->player.flags = flags & 0xFFFFFFBF | 0x200020;
                registered_actor_slot(object)->player.target_proj = 0x1DB;
            }
        }
    }
    aim_mode = level_weapon_aim_mode(object);
    registered_actor_slot(object)->player.sight.mode = aim_mode;
    anim = (sint16)registered_actor_slot(object)->streams[0].anim;
    if (anim == 2)
        flags = registered_actor_slot(object)->player.flags | 0x800000;
    else
    {
        fire_delay = registered_actor_slot(object)->player.fire_delay;
        flags = registered_actor_slot(object)->player.flags;
        if (anim == 9 || anim == 10 || anim == 13 || anim == 16 || anim == 8 && (sint32)fire_delay > 0)
            flags |= 0x800000;
        else
            flags &= 0xFF7FFFFF;
    }
    registered_actor_slot(object)->player.flags = flags;
    modern_weapon(pad_idx, object, level_equip_weapon, level_reload_weapon);
    if (!registered_actor_slot(object)->player.switching_weapon && !registered_actor_slot(object)->player.throw_ticks && level_action_pressed(pad_idx, 2))
        level_begin_weapon_change(object);
    changed = level_actor_property(0x11, object);
    if (changed)
    {
        selection = level_next_weapon_slot(object);
        level_set_actor_property(object, 0x11, 0);
        idx = (sint8)selection;
        registered_actor_slot(object)->inventory.selection.active.slot = (uint8)selection;
    }
    else
        idx = (sint8)registered_actor_slot(object)->inventory.selection.active.slot;
    kind = equipped_weapon_kind((sint32)idx);
    if ((kind == 3 || kind == 10) && !*weapon_magazine(&registered_actor_slot(object)->inventory, (sint32)idx) && !*weapon_reserve(&registered_actor_slot(object)->inventory, (sint32)idx))
    {
        selection = level_next_weapon_slot(object);
        registered_actor_slot(object)->inventory.selection.active.slot = (uint8)selection;
        changed = 1;
    }
    if (changed)
        level_equip_weapon(object);
    if (level_action_pressed(pad_idx, 5))
    {
        level_notify_active_triggers(object);
        if (!registered_actor_slot(object)->player.switching_weapon && !(level_weapons[equipped_weapon_kind((sint32)(sint8)registered_actor_slot(object)->inventory.selection.active.slot)].flags & 1) && !level_reload_weapon(object))
            level_set_actor_property(object, 0x10, 1);
    }
    kick = registered_actor_slot(object)->player.kick;
    kick_step = registered_actor_slot(object)->player.kick_step;
    kick += kick_step;
    registered_actor_slot(object)->player.kick = kick;
    if ((sint32)kick > 0xF0000)
        registered_actor_slot(object)->player.kick = 0xF0000;
    kick = registered_actor_slot(object)->player.kick;
    registered_actor_slot(object)->player.kick = (sint32)kick > 0 ? kick - 0x7FFF : ((sint32)kick < -0x2000 ? kick + 0x1FFF : 0);
    kick_decay = registered_actor_slot(object)->player.kick_step;
    registered_actor_slot(object)->player.kick_step = (sint32)kick_decay > 0x2000 ? kick_decay - 0x2000 : 0;
    registered_actor_slot(object)->player.flags = registered_actor_slot(object)->player.flags & 0xFFFBFFFF;
    kind = registered_actor_slot(object)->inventory.selection.active.kind;
    if (kind == 3 || kind == 10)
    {
        fire_delay = registered_actor_slot(object)->player.fire_delay;
        if ((sint32)fire_delay > 0)
        {
            registered_actor_slot(object)->player.fire_delay = fire_delay - 1;
            registered_actor_slot(object)->player.trigger_held = 0;
        }
        else if (!registered_actor_slot(object)->player.throw_ticks)
        {
            trigger_held = level_action_held(pad_idx, 0);
            if (trigger_held)
            {
                if (!registered_actor_slot(object)->player.trigger_held)
                    registered_actor_slot(object)->player.charge_ticks = 0;
                else
                {
                    charge_ticks = registered_actor_slot(object)->player.charge_ticks;
                    if ((sint32)charge_ticks < 30)
                        registered_actor_slot(object)->player.charge_ticks = charge_ticks + 1;
                }
            }
            else if (registered_actor_slot(object)->player.trigger_held)
                registered_actor_slot(object)->action_flags = registered_actor_slot(object)->action_flags | 2;
            registered_actor_slot(object)->player.trigger_held = trigger_held;
        }
    }
    else
    {
        fire_delay = registered_actor_slot(object)->player.fire_delay;
        if ((sint32)fire_delay > 0)
            registered_actor_slot(object)->player.fire_delay = fire_delay - 1;
        else
        {
            trigger = (sint32)registered_actor_slot(object)->player.trigger_interval > 0 ? level_action_held(pad_idx, 0) : level_action_pressed(pad_idx, 0);
            if (trigger)
                registered_actor_slot(object)->action_flags = registered_actor_slot(object)->action_flags | 2;
        }
    }
    if (!(registered_actor_slot(object)->player.flags & 0x20) && registered_actor_slot(object)->motion.grounded && level_action_pressed(pad_idx, 1) && !(registered_actor_slot(object)->player.flags & 2))
    {
        level_clear_grounded(object);
        registered_actor_slot(object)->motion.vel.wrap.y = 0xFFE60000;
        if (registered_actor_slot(object)->player.flags & 0x10000000)
            registered_actor_slot(object)->motion.vel.wrap.y = 0xFFF98000;
    }
    ACTOR_CAMERA *tracking = &registered_actor_slot(actors.cameras[pad_idx])->camera;
    if (level_action_pressed(pad_idx, 3))
    {
        flags = registered_actor_slot(object)->player.flags;
        if (!(flags & 2))
        {
            registered_actor_slot(object)->player.flags = flags | 2;
            if (level_parameters.mission == 5 && level_parameters.stage == 4)
                registered_actor_slot(object)->player.target_eye_height = 0xFFFFFF6A;
            else
            {
                near_depth = terrain.near_depth;
                registered_actor_slot(object)->player.target_eye_height = 0xFFFFFFB0;
                if ((sint32)near_depth < 300)
                    terrain.near_depth = 300;
                if (!terrain.crouch_subdiv)
                {
                    if ((sint32)terrain.subdiv_depth < 2)
                        terrain.subdiv_depth = 2;
                    terrain.crouch_subdiv = 1;
                }
            }
        }
        else if (!(registered_actor_slot(object)->roles & 0x800))
            level_stand_player(object, (sint32)pad_idx);
    }
    eye_height = tracking->eye_height;
    target_height = registered_actor_slot(object)->player.target_eye_height;
    if (eye_height == target_height)
    {
        if (registered_actor_slot(object)->player.flags & 2 && actor_handle_expired(registered_actor_slot(object)->parent_handle))
        {
            registered_actor_slot(object)->col_height = 0x500000;
            registered_actor_slot(object)->centers.local.y = (sint16)0;
        }
    }
    else
    {
        if ((sint32)(target_height + 0x12) < (sint32)eye_height)
            height_delta = -20;
        else if ((sint32)eye_height < (sint32)(target_height - 0x12))
            height_delta = 20;
        else if (registered_actor_slot(object)->player.flags & 2 && (registered_actor_slot(object)->motion.speed || registered_actor_slot(object)->motion.vel.wrap.x || registered_actor_slot(object)->motion.angular_vel.wrap.y))
        {
            eye_height = tracking->eye_height;
            target_height = registered_actor_slot(object)->player.target_eye_height;
            height_delta = eye_height - target_height;
        }
        else
        {
            target_height = registered_actor_slot(object)->player.target_eye_height;
            height_delta = target_height - tracking->eye_height;
        }
        camera_y = tracking->eye_height;
        camera_y += height_delta;
        tracking->eye_height = camera_y;
        fixed = camera_y << 16;
        tracking->focus_height += height_delta;
        tracking->eye_offset.wrap.y = fixed;
        tracking->eye_target.wrap.y = fixed;
        tracking->focus_offset.wrap.y += height_delta << 16;
        eye_height = tracking->eye_height;
        tracking->focus_target.wrap.y += height_delta << 16;
        if (eye_height == registered_actor_slot(object)->player.target_eye_height && registered_actor_slot(object)->player.flags & 2)
            level_crouch_player(object, pad_idx);
    }
    if (registered_actor_slot(object)->player.height_limit && registered_actor_slot(object)->player.flags & 2)
        level_stand_player(object, (sint32)pad_idx);
    level_apply_player_controls(object, pad_idx);
    if (!registered_actor_slot(object)->player.height_limit)
        registered_actor_slot(object)->flags = registered_actor_slot(object)->flags | 0x20;
    if (!(registered_actor_slot(object)->player.flags & 0x20) && (registered_actor_slot(object)->motion.speed || registered_actor_slot(object)->motion.vel.wrap.x))
    {
        level_set_actor_property(object, 2, 1);
        registered_actor_slot(object)->action_flags = registered_actor_slot(object)->action_flags | 0x40;
    }
    else
    {
        level_set_actor_property(object, 2, 0);
        registered_actor_slot(object)->action_flags = registered_actor_slot(object)->action_flags | 0x80;
    }
    idx = (sint8)registered_actor_slot(object)->inventory.selection.active.slot;
    kind = equipped_weapon_kind((sint32)idx);
    if (!(level_weapons[kind].flags & 1) && !*weapon_magazine(&registered_actor_slot(object)->inventory, (sint32)idx) && (sint32)registered_actor_slot(object)->player.fire_delay <= 0 && *weapon_reserve(&registered_actor_slot(object)->inventory, (sint32)idx))
        level_reload_weapon(object);
    shape_ticks = registered_actor_slot(object)->player.shape_ticks;
    if (shape_ticks)
    {
        --shape_ticks;
        registered_actor_slot(object)->player.shape_ticks = shape_ticks;
        if (shape_ticks)
            level_configure_hit_shapes(object, 0xFFFF, 8, 0, 0);
        else
            level_configure_hit_shapes(object, 0xFFFF, -1, -1, -1);
    }
    else if (registered_actor_slot(object)->streams[0].desc->mask & 8 && !registered_actor_slot(object)->playback.frame)
    {
        registered_actor_slot(object)->player.shape_ticks = 4;
        level_configure_hit_shapes(object, 0xFFFF, 8, 0, 0);
    }
    if (registered_actor_slot(object)->player.hit_ticks)
    {
        if (registered_actor_slot(object)->player.flags & 2)
            registered_actor_slot(object)->player.hit_ticks = 0;
        else
        {
            vel_x = registered_actor_slot(object)->motion.vel.wrap.x;
            motion_x = registered_actor_slot(object)->motion.delta.wrap.x;
            motion_x -= (uint32)((sint32)vel_x >> 2);
            vel_y = registered_actor_slot(object)->motion.vel.wrap.y;
            registered_actor_slot(object)->motion.delta.wrap.x = motion_x;
            motion_y = registered_actor_slot(object)->motion.delta.wrap.y;
            motion_y -= (uint32)((sint32)vel_y >> 2);
            vel_z = registered_actor_slot(object)->motion.vel.wrap.z;
            registered_actor_slot(object)->motion.delta.wrap.y = motion_y;
            motion_z = registered_actor_slot(object)->motion.delta.wrap.z;
            motion_z -= (uint32)((sint32)vel_z >> 2);
            delta_x = registered_actor_slot(object)->motion.delta.wrap.x;
            registered_actor_slot(object)->motion.delta.wrap.z = motion_z;
            hit_x = registered_actor_slot(object)->player.hit_delta.wrap.x;
            registered_actor_slot(object)->motion.delta.wrap.x = delta_x + hit_x;
            delta_y = registered_actor_slot(object)->motion.delta.wrap.y;
            hit_y = registered_actor_slot(object)->player.hit_delta.wrap.y;
            registered_actor_slot(object)->motion.delta.wrap.y = delta_y + hit_y;
            delta_z = registered_actor_slot(object)->motion.delta.wrap.z;
            hit_z = registered_actor_slot(object)->player.hit_delta.wrap.z;
            registered_actor_slot(object)->motion.delta.wrap.z = delta_z + hit_z;
            if (!(registered_actor_slot(object)->player.hit_ticks & 1))
            {
                decay_x = registered_actor_slot(object)->motion.decay.wrap.x;
                decay_z = registered_actor_slot(object)->motion.decay.wrap.z;
                registered_actor_slot(object)->motion.decay.wrap.x = (sint32)decay_x >> 1;
                decay_y = registered_actor_slot(object)->motion.decay.wrap.y;
                registered_actor_slot(object)->motion.decay.wrap.z = (sint32)decay_z >> 1;
                registered_actor_slot(object)->motion.decay.wrap.y = (sint32)decay_y >> 1;
            }
            --registered_actor_slot(object)->player.hit_ticks;
        }
    }
    if (registered_actor_slot(object)->player.flags & 0x200040)
    {
        proj = registered_actor_slot(object)->player.proj;
        target_proj = registered_actor_slot(object)->player.target_proj;
        if (proj < target_proj)
        {
            proj_accel = registered_actor_slot(object)->player.proj_step;
            if (proj_accel < 0x40)
                registered_actor_slot(object)->player.proj_step = proj_accel + 2;
            proj = registered_actor_slot(object)->player.proj;
            proj_step = registered_actor_slot(object)->player.proj_step;
            near_clip = terrain.near_depth;
            registered_actor_slot(object)->player.proj = proj + proj_step;
            terrain.near_depth = near_clip + proj_step;
        }
    }
    else
    {
        registered_actor_slot(object)->player.proj = 400;
        terrain.near_depth = (registered_actor_slot(object)->player.flags & 2) ? 300 : 250;
        registered_actor_slot(object)->player.flags = registered_actor_slot(object)->player.flags & 0xFFFFFEFF;
    }
    if (registered_actor_slot(object)->player.proj == 400)
        registered_actor_slot(object)->player.proj_step = 1;
finish:
    level_check_anim_conditions(object);
    if ((sint32)registered_actor_slot(object)->motion.dir < 0)
    {
        registered_actor_slot(object)->motion.dir = 1;
        registered_actor_slot(object)->motion.prev_dir = 1;
        registered_actor_slot(object)->motion.rot.wrap.y = registered_actor_slot(object)->motion.rot.wrap.y + 0x08000000;
    }
    level_update_anim_streams(object);
    flags = registered_actor_slot(object)->player.flags;
    height_limit = registered_actor_slot(object)->player.height_limit;
    registered_actor_slot(object)->player.prev_flags = flags;
    if (height_limit)
    {
        registered_actor_slot(object)->player.prev_limit = height_limit;
        registered_actor_slot(object)->player.height_limit = 0;
    }
    else if (registered_actor_slot(object)->player.prev_limit)
    {
        registered_actor_slot(object)->motion.vel.wrap.y = 0;
        registered_actor_slot(object)->player.prev_limit = 0;
    }
    registered_actor_slot(object)->player.prev_grounded = registered_actor_slot(object)->motion.grounded;
    registered_actor_slot(object)->player.flags = registered_actor_slot(object)->player.flags & 0xFFFFF1FF;
}
