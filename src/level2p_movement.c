#include "level2p_movement.h"
#include "lan.h"

#include <stdio.h>

#include "actors.h"
#include "callbacks.h"
#include "controls.h"
#include "diagnostics.h"
#include "hud.h"
#include "level2p_actions.h"
#include "level2p_actors.h"
#include "level2p_body.h"
#include "level2p_camera.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_hud.h"
#include "level2p_match.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "level2p_pickups.h"
#include "level2p_view.h"
#include "level2p_weapons.h"
#include "models.h"
#include "transforms.h"
#include "triangles.h"

static uint32 multiplayer_apply_vertical_input(uint32 owner, uint32 pad_idx)
{
    uint32 flags, vertical_vel, shift, pos_y, ceiling, gap;
    FUNCTION_MARKER(0x8007BD98, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->motion.vel.wrap.y = 0;
    registered_actor_slot(owner)->motion.speed = 0;
    registered_actor_slot(owner)->flags = flags & 0xFFFFFFDF;
    vertical_vel = (sint32)multiplayer_read_digital_axis(pad_idx, 0, 1) >> 1;
    if (!vertical_vel && level_input.ports[pad_idx].analog)
    {
        vertical_vel = multiplayer_read_axis(pad_idx, 0, 1);
        vertical_vel = (sint32)vertical_vel >> 1;
    }
    flags = registered_actor_slot(owner)->player.effect_flags;
    if (flags & 0x800)
    {
        shift = registered_actor_slot(owner)->player.slow_shift;
        vertical_vel = (sint32)vertical_vel >> (shift & 31);
    }
    if ((sint32)vertical_vel < 0)
    {
        multiplayer_clear_grounded(owner);
        registered_actor_slot(owner)->motion.vel.wrap.y = vertical_vel;
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = flags | 4;
        return 1;
    }
    if ((sint32)vertical_vel > 0)
    {
        pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
        ceiling = registered_actor_slot(owner)->motion.floor_y;
        if ((sint32)pos_y < (sint32)ceiling)
        {
            gap = ceiling - pos_y;
            if ((sint32)vertical_vel < (sint32)gap)
                gap = vertical_vel;
            registered_actor_slot(owner)->motion.vel.wrap.y = gap;
            flags = registered_actor_slot(owner)->player.flags;
            registered_actor_slot(owner)->player.flags = flags | 8;
            return 1;
        }
    }
    registered_actor_slot(owner)->motion.vel.wrap.y = 0;
    return 0;
}

static uint32 multiplayer_control_axis(uint32 pad_idx, uint32 axis, uint32 fallback, const PLAYER_STATE *player)
{
    uint32 axis_input = multiplayer_read_digital_axis(pad_idx, axis, 1);
    if (!axis_input && level_input.ports[pad_idx].analog)
    {
        axis_input = multiplayer_read_axis(pad_idx, axis, 1);
        if (!axis_input && fallback && (fallback == 1 || player->flags & 0x20))
            axis_input = multiplayer_read_modified_axis(pad_idx, 0, 2, 1);
    }
    return axis_input;
}

static uint32 multiplayer_control_precision(uint32 axis_input, uint32 flags)
{
    uint32 half = (sint32)axis_input >> 1;
    if (flags & 0x80000)
        return half - ((sint32)axis_input >> 3);
    return half + ((sint32)axis_input >> 4);
}

static uint32 multiplayer_control_attenuate(uint32 axis_input, uint32 flags)
{
    if (flags & 0x100000)
        axis_input = (sint32)axis_input >> ((sint32)flags < 0 ? 2 : 1);
    return axis_input;
}

static uint32 multiplayer_control_scale(const PLAYER_STATE *player, uint32 mode, uint32 axis_input)
{
    if (modern_active)
        return axis_input;
    uint32 flags = player->flags;
    if (flags & 0x100)
        return (uint32)((sint32)axis_input >> 3);
    if (mode < 2)
    {
        axis_input = multiplayer_control_precision(axis_input, flags);
        flags = player->flags;
    }
    return multiplayer_control_attenuate(axis_input, flags);
}

static uint32 multiplayer_control_divide(uint32 numerator, uint32 divisor, uint32 zero_pc, uint32 overflow_pc)
{
    if (!divisor)
        runtime_error("Original input division BREAK 7", zero_pc);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        runtime_error("Original input division BREAK 6", overflow_pc);
    return (uint32)((sint32)numerator / (sint32)divisor);
}

static void multiplayer_control_pitch(PLAYER_SIGHT *sight, uint32 pitch_input)
{
    if (pitch_input)
    {
        pitch_input = sight->pitch - ((sint32)pitch_input >> 1);
        if ((sint32)pitch_input > 0x02AA0000)
            pitch_input = 0x02AA0000;
        if ((sint32)pitch_input < -0x02AA0000)
            pitch_input = 0xFD560000;
        sight->pitch = pitch_input;
    }
}

static void multiplayer_control_recenter(PLAYER_SIGHT *sight)
{
    uint32 pitch, mag;
    mag = motion_mag((uint32)((sint32)sight->pitch >> 2));
    pitch = sight->pitch;
    if ((sint32)mag > 0x27FFFF)
        pitch = (sint32)(pitch * 7 + 1) >> 3;
    else
        pitch = (sint32)(pitch * 3 + 1) >> 2;
    sight->pitch = pitch;
}

void multiplayer_apply_player_controls(uint32 owner, uint32 pad_idx)
{
    uint32 view_handle, related, player_flags, object_flags, roles, effect_flags, move_input, strafe_input, aim_speed, yaw_axis, pitch_axis, aim_x, slow_shift, vel_y, pos_x, actor_flags, aim_y, aim_z, aim_vel, yaw_input, sight_yaw, rot_y, pitch_input, sight_pitch, rot_x, aim_oy, pos_y, actor_roles, pos_x_fixed, pos_z, player_pitch, aim_oz, player_z, delta_x, delta_z, handled = 0;
    uint32 mode, divisor, accumulator, quotient, mag, raw_limit, product, half, pitch, control_mode;
    sint32 signed_limit;
    FUNCTION_MARKER(0x8007BED8, "LEVEL2P.BIN");

    view_handle = registered_actor_slot(owner)->view_handle;
    related = resolve_actor_handle(view_handle);
    player_flags = registered_actor_slot(owner)->player.flags;
    ACTOR_CAMERA *tracking = &registered_actor_slot(related)->camera;
    registered_actor_slot(owner)->player.flags = player_flags & 0xFFFFFFF3;
    if (modern_active || !(player_flags & 0x20))
    {
        if (!modern_active && (registered_actor_slot(owner)->player.prev_flags & 0x20))
        {
            aim_x = registered_actor_slot(owner)->player.aim_origin.wrap.x;
            aim_oy = registered_actor_slot(owner)->player.aim_origin.wrap.y;
            aim_oz = registered_actor_slot(owner)->player.aim_origin.wrap.z;
            registered_actor_slot(owner)->motion.pos.wrap.x = aim_x;
            registered_actor_slot(owner)->motion.pos.wrap.y = aim_oy;
            registered_actor_slot(owner)->motion.pos.wrap.z = aim_oz;
            registered_actor_slot(owner)->player.aim_vel = 0;
            object_flags = registered_actor_slot(owner)->flags;
            registered_actor_slot(owner)->flags = object_flags | 0x20;
            roles = registered_actor_slot(owner)->roles;
            registered_actor_slot(owner)->roles = roles & 0xFFFFFFEF;
        }
        if (registered_actor_slot(owner)->player.height_limit)
            handled = multiplayer_apply_vertical_input(owner, pad_idx);
        if (!handled)
        {
            move_input = multiplayer_control_axis(pad_idx, 0, 0, &registered_actor_slot(owner)->player);
            effect_flags = registered_actor_slot(owner)->player.effect_flags;
            if (effect_flags & 0x800)
            {
                slow_shift = registered_actor_slot(owner)->player.slow_shift;
                move_input = (sint32)move_input >> (slow_shift & 31);
            }
            registered_actor_slot(owner)->motion.speed = 0 - move_input;
        }
        strafe_input = multiplayer_control_axis(pad_idx, 1, 0, &registered_actor_slot(owner)->player);
        effect_flags = registered_actor_slot(owner)->player.effect_flags;
        if (effect_flags & 0x800)
        {
            slow_shift = registered_actor_slot(owner)->player.slow_shift;
            strafe_input = (sint32)strafe_input >> (slow_shift & 31);
        }
        if (strafe_input && registered_actor_slot(owner)->player.height_limit)
        {
            vel_y = registered_actor_slot(owner)->motion.vel.wrap.y;
            registered_actor_slot(owner)->motion.vel.wrap.y = vel_y + 0x1000;
        }
        registered_actor_slot(owner)->motion.vel.wrap.x = strafe_input;
    }
    else
    {
        if (!(registered_actor_slot(owner)->player.prev_flags & 0x20))
        {
            pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
            pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
            player_z = registered_actor_slot(owner)->motion.pos.wrap.z;
            registered_actor_slot(owner)->player.aim_origin.wrap.x = pos_x;
            registered_actor_slot(owner)->player.aim_origin.wrap.y = pos_y;
            registered_actor_slot(owner)->player.aim_origin.wrap.z = player_z;
            actor_flags = registered_actor_slot(owner)->flags;
            actor_roles = registered_actor_slot(owner)->roles;
            registered_actor_slot(owner)->flags = actor_flags & 0xFFFFFFDF;
            registered_actor_slot(owner)->roles = actor_roles | 0x10;
        }
        registered_actor_slot(owner)->motion.speed = 0;
        strafe_input = multiplayer_control_axis(pad_idx, 1, 0, &registered_actor_slot(owner)->player);
        aim_x = registered_actor_slot(owner)->player.aim_origin.wrap.x;
        pos_x_fixed = registered_actor_slot(owner)->motion.pos.wrap.x;
        delta_x = registered_actor_slot(owner)->motion.delta.wrap.x;
        registered_actor_slot(owner)->motion.delta.wrap.x = delta_x + aim_x - pos_x_fixed;
        aim_y = registered_actor_slot(owner)->player.aim_origin.wrap.y;
        pos_z = registered_actor_slot(owner)->motion.pos.wrap.z;
        registered_actor_slot(owner)->motion.delta.wrap.y = 0;
        registered_actor_slot(owner)->motion.pos.wrap.y = aim_y;
        aim_z = registered_actor_slot(owner)->player.aim_origin.wrap.z;
        delta_z = registered_actor_slot(owner)->motion.delta.wrap.z;
        registered_actor_slot(owner)->motion.delta.wrap.z = delta_z + aim_z - pos_z;
        aim_vel = registered_actor_slot(owner)->player.aim_vel;
        aim_speed = (sint32)(strafe_input * 2 + aim_vel * 3) >> 2;
        registered_actor_slot(owner)->motion.vel.wrap.x = aim_speed;
        registered_actor_slot(owner)->player.aim_vel = aim_speed;
    }
    effect_flags = registered_actor_slot(owner)->player.effect_flags;
    if (effect_flags & 0x400)
    {
        registered_actor_slot(owner)->motion.vel.wrap.x = 0;
        registered_actor_slot(owner)->motion.speed = 0;
    }
    mode = registered_actor_slot(owner)->player.sight.mode;
    if (!modern_active && mode < 2)
    {
        if (mode != registered_actor_slot(owner)->player.sight.prev_mode)
        {
            player_flags = registered_actor_slot(owner)->player.flags;
            registered_actor_slot(owner)->player.sight.yaw_input = 0;
            registered_actor_slot(owner)->player.flags = player_flags & 0x7FEFFFFF;
            registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
            registered_actor_slot(owner)->player.sight.pitch_input = 0;
            registered_actor_slot(owner)->motion.angular_vel.wrap.x = 0;
        }
        if (multiplayer_action_held(pad_idx, 7))
            multiplayer_center_reticle(owner, pad_idx);
        else
        {
            divisor = multiplayer_digital_gain(pad_idx, 3);
            yaw_axis = multiplayer_control_axis(pad_idx, 3, 0, &registered_actor_slot(owner)->player);
            player_flags = registered_actor_slot(owner)->player.flags;
            yaw_axis = multiplayer_control_precision(yaw_axis, player_flags);
            player_flags = registered_actor_slot(owner)->player.flags;
            yaw_axis = multiplayer_control_attenuate(yaw_axis, player_flags);
            yaw_input = registered_actor_slot(owner)->player.sight.yaw_input;
            accumulator = yaw_input + ((sint32)yaw_axis >> 3);
            quotient = multiplayer_control_divide(accumulator << 8, divisor, 0x8007C364, 0x8007C37C);
            registered_actor_slot(owner)->player.sight.yaw_input = accumulator;
            mag = control_mag((uint32)(sint32)(sint16)quotient);
            signed_limit = (sint16)registered_actor_slot(owner)->player.sight.limit_x;
            raw_limit = registered_actor_slot(owner)->player.sight.limit_x;
            if (signed_limit < (sint32)mag)
            {
                yaw_input = registered_actor_slot(owner)->player.sight.yaw_input;
                signed_limit = (sint16)registered_actor_slot(owner)->player.sight.limit_x;
                product = signed_limit * divisor;
                if ((sint32)yaw_input > 0)
                    registered_actor_slot(owner)->player.sight.x = (uint16)(raw_limit + 256);
                else
                {
                    registered_actor_slot(owner)->player.sight.x = (uint16)(256 - raw_limit);
                    product = 0 - product;
                }
                if ((sint32)product < 0)
                    product += 255;
                registered_actor_slot(owner)->player.sight.yaw_input = (sint32)product >> 8;
                sight_yaw = registered_actor_slot(owner)->player.sight.yaw;
                registered_actor_slot(owner)->player.sight.yaw = sight_yaw + yaw_axis;
                rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
                registered_actor_slot(owner)->motion.rot.wrap.y = rot_y + yaw_axis;
            }
            else
                registered_actor_slot(owner)->player.sight.x = (uint16)(quotient + 256);
            divisor = multiplayer_digital_gain(pad_idx, 2);
            pitch_axis = multiplayer_control_axis(pad_idx, 2, 1, &registered_actor_slot(owner)->player);
            player_flags = registered_actor_slot(owner)->player.flags;
            pitch_axis = multiplayer_control_precision(pitch_axis, player_flags);
            player_flags = registered_actor_slot(owner)->player.flags;
            pitch_axis = multiplayer_control_attenuate(pitch_axis, player_flags);
            pitch_input = registered_actor_slot(owner)->player.sight.pitch_input;
            accumulator = pitch_input + ((sint32)pitch_axis >> 3);
            registered_actor_slot(owner)->player.sight.pitch_input = accumulator;
            quotient = multiplayer_control_divide(accumulator * 60, divisor, 0x8007C55C, 0x8007C574);
            half = (sint32)pitch_axis >> 1;
            mag = control_mag((uint32)(sint32)(sint16)quotient);
            signed_limit = (sint16)registered_actor_slot(owner)->player.sight.limit_y;
            raw_limit = registered_actor_slot(owner)->player.sight.limit_y;
            if (signed_limit < (sint32)mag)
            {
                pitch_input = registered_actor_slot(owner)->player.sight.pitch_input;
                signed_limit = (sint16)registered_actor_slot(owner)->player.sight.limit_y;
                product = signed_limit * divisor;
                if ((sint32)pitch_input > 0)
                    registered_actor_slot(owner)->player.sight.y = (uint16)(raw_limit + 71);
                else
                {
                    product = 0 - product;
                    registered_actor_slot(owner)->player.sight.y = (uint16)(71 - raw_limit);
                }
                registered_actor_slot(owner)->player.sight.pitch_input = (sint32)product / 60;
                sight_pitch = registered_actor_slot(owner)->player.sight.pitch;
                registered_actor_slot(owner)->player.sight.pitch = sight_pitch - half;
                rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
                pitch = rot_x - half;
                registered_actor_slot(owner)->motion.rot.wrap.x = pitch;
                sight_pitch = registered_actor_slot(owner)->player.sight.pitch;
                if ((sint32)sight_pitch > 0x02AA0000)
                {
                    registered_actor_slot(owner)->motion.rot.wrap.x = pitch + 0x02AA0000 - sight_pitch;
                    registered_actor_slot(owner)->player.sight.pitch = 0x02AA0000;
                    sight_pitch = registered_actor_slot(owner)->player.sight.pitch;
                }
                if ((sint32)sight_pitch < -0x02AA0000)
                {
                    player_pitch = registered_actor_slot(owner)->motion.rot.wrap.x;
                    registered_actor_slot(owner)->motion.rot.wrap.x = player_pitch - 0x02AA0000 - sight_pitch;
                    registered_actor_slot(owner)->player.sight.pitch = 0xFD560000;
                }
                multiplayer_apply_camera_pitch(owner, tracking);
            }
            else
                registered_actor_slot(owner)->player.sight.y = (uint16)(quotient + 71);
        }
        multiplayer_update_player_aim(owner);
        registered_actor_slot(owner)->player.sight.prev_mode = mode;
        return;
    }
    if (mode != registered_actor_slot(owner)->player.sight.prev_mode)
    {
        player_flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.sight.yaw_input = 0;
        registered_actor_slot(owner)->player.flags = player_flags & 0x7FEFFFFF;
        registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
        registered_actor_slot(owner)->player.sight.pitch_input = 0;
        registered_actor_slot(owner)->motion.angular_vel.wrap.x = 0;
        registered_actor_slot(owner)->player.sight.x = (uint16)(mode == 5 ? 270 : 256);
        registered_actor_slot(owner)->player.sight.y = (uint16)(mode == 5 ? 55 : 71);
    }
    if (modern_active && mode != 2)
    {
        registered_actor_slot(owner)->motion.angular_vel.wrap.x = 0;
        registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
        registered_actor_slot(owner)->player.sight.x = 256;
        registered_actor_slot(owner)->player.sight.y = 60;
    }
    yaw_axis = multiplayer_control_axis(pad_idx, 3, 0, &registered_actor_slot(owner)->player);
    yaw_axis = multiplayer_control_scale(&registered_actor_slot(owner)->player, registered_actor_slot(owner)->player.sight.mode, yaw_axis);
    yaw_input = registered_actor_slot(owner)->player.sight.yaw_input;
    if (yaw_axis + 0x10000 <= 0x20000)
        yaw_input = (sint32)(yaw_input + 1) >> 4;
    else
        yaw_input = (sint32)(yaw_input * 3 + yaw_axis) >> 2;
    registered_actor_slot(owner)->player.sight.yaw_input = yaw_input;
    sight_yaw = registered_actor_slot(owner)->player.sight.yaw;
    registered_actor_slot(owner)->player.sight.yaw = sight_yaw + yaw_axis;
    control_mode = multiplayer_get_control_mode(pad_idx);
    if (control_mode == 1)
    {
        if (multiplayer_action_held(pad_idx, 7))
            multiplayer_control_recenter(&registered_actor_slot(owner)->player.sight);
        else
        {
            pitch_axis = multiplayer_control_axis(pad_idx, 2, 2, &registered_actor_slot(owner)->player);
            pitch_axis = multiplayer_control_scale(&registered_actor_slot(owner)->player, registered_actor_slot(owner)->player.sight.mode, pitch_axis);
            multiplayer_control_pitch(&registered_actor_slot(owner)->player.sight, pitch_axis);
        }
    }
    else if (control_mode == 0)
    {
        if (multiplayer_action_pressed(pad_idx, 7))
        {
            player_flags = registered_actor_slot(owner)->player.flags;
            registered_actor_slot(owner)->player.flags = player_flags ^ 0x10;
        }
        player_flags = registered_actor_slot(owner)->player.flags;
        if (!(player_flags & 0x10))
        {
            pitch_axis = multiplayer_control_axis(pad_idx, 2, 2, &registered_actor_slot(owner)->player);
            sight_pitch = registered_actor_slot(owner)->player.sight.pitch;
            registered_actor_slot(owner)->player.sight.pitch = (sint32)(sight_pitch * 3 - pitch_axis) >> 2;
        }
    }
    else if (control_mode == 2)
    {
        if (multiplayer_action_pressed(pad_idx, 7))
        {
            player_flags = registered_actor_slot(owner)->player.flags;
            registered_actor_slot(owner)->player.flags = player_flags ^ 0x10;
        }
        player_flags = registered_actor_slot(owner)->player.flags;
        if (!(player_flags & 0x10))
        {
            if (player_flags & 0x20)
            {
                pitch_axis = multiplayer_control_axis(pad_idx, 2, 1, &registered_actor_slot(owner)->player);
                pitch_axis = multiplayer_control_scale(&registered_actor_slot(owner)->player, registered_actor_slot(owner)->player.sight.mode, pitch_axis);
                multiplayer_control_pitch(&registered_actor_slot(owner)->player.sight, pitch_axis);
            }
            else
                multiplayer_control_recenter(&registered_actor_slot(owner)->player.sight);
        }
    }
    if (!modern_active && mode - 7 < 2)
        multiplayer_update_player_aim(owner);
    else
    {
        sight_pitch = registered_actor_slot(owner)->player.sight.pitch;
        registered_actor_slot(owner)->motion.rot.wrap.x = sight_pitch;
        sight_yaw = registered_actor_slot(owner)->player.sight.yaw;
        registered_actor_slot(owner)->motion.rot.wrap.y = sight_yaw;
    }
    multiplayer_apply_camera_pitch(owner, tracking);
    registered_actor_slot(owner)->player.sight.prev_mode = mode;
}

void multiplayer_stand_player(uint32 owner, uint32 player)
{
    uint32 flags, height, port, denominator, quotient;
    FUNCTION_MARKER(0x800742C8, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->player.flags;
    height = registered_actor_slot(owner)->player.standing_height;
    registered_actor_slot(owner)->player.flags = flags & 0xFFFFFFED;
    registered_actor_slot(owner)->col_height = height;
    registered_actor_slot(owner)->centers.local.y = (sint16)0xFF9C;
    if ((sint32)player < 0)
        return;
    multiplayer_set_axis_gain(player, 0, 0, 2);
    multiplayer_set_axis_gain(player, 1, 0, 2);
    multiplayer_set_digital_gain(player, 0, 0, 2);
    multiplayer_set_digital_gain(player, 1, 0, 2);
    port = registered_actor_slot(owner)->player.port;
    denominator = multiplayer_digital_gain(port, 1) + 1;
    if (!denominator)
    {
        runtime_error("MIPS BREAK division by zero", 0x8007437C);
        return;
    }
    quotient = 0x10000000 / (sint32)denominator;
    port = registered_actor_slot(owner)->player.port;
    registered_actor_slot(owner)->player.body.coefficients[1] = 0;
    registered_actor_slot(owner)->player.body.coefficients[4] = 0;
    registered_actor_slot(owner)->player.body.coefficients[0] = quotient;
    registered_actor_slot(owner)->player.body.coefficients[3] = 0 - quotient;
    denominator = multiplayer_digital_gain(port, 0) + 1;
    if (!denominator)
    {
        runtime_error("MIPS BREAK division by zero", 0x800743CC);
        return;
    }
    quotient = 0x10000000 / (sint32)denominator;
    port = registered_actor_slot(owner)->player.port;
    registered_actor_slot(owner)->player.body.coefficients[6] = 0;
    registered_actor_slot(owner)->player.body.coefficients[9] = 0;
    registered_actor_slot(owner)->player.body.coefficients[2] = quotient;
    registered_actor_slot(owner)->player.body.coefficients[5] = 0 - quotient;
    denominator = multiplayer_digital_gain(port, 3) + 1;
    if (!denominator)
    {
        runtime_error("MIPS BREAK division by zero", 0x8007441C);
        return;
    }
    quotient = 0x10000000 / (sint32)denominator;
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.body.coefficients[8] = 0;
    registered_actor_slot(owner)->player.body.coefficients[11] = 0;
    registered_actor_slot(owner)->player.body.coefficients[7] = quotient;
    registered_actor_slot(owner)->player.body.coefficients[10] = 0 - quotient;
    registered_actor_slot(owner)->player.target_eye_height = flags & 2 ? 0xFFFFFF6A : 0xFFFFFF10;
}

void multiplayer_crouch_player(uint32 owner, uint32 port)
{
    uint32 flags, src, divisor, step;
    FUNCTION_MARKER(0x80074480, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = (flags | 2) & 0xFFFFFFEF;
    if (actor_handle_expired(registered_actor_slot(owner)->parent_handle))
    {
        registered_actor_slot(owner)->col_height = 0x960000;
        registered_actor_slot(owner)->centers.local.y = (sint16)0;
    }
    if ((sint32)port < 0)
        return;
    multiplayer_set_axis_gain(port, 0, 2, 4);
    multiplayer_set_axis_gain(port, 1, 2, 4);
    multiplayer_set_digital_gain(port, 0, 2, 4);
    multiplayer_set_digital_gain(port, 1, 2, 4);
    src = registered_actor_slot(owner)->player.port;
    divisor = multiplayer_digital_gain(src, 1) + 1;
    if (!divisor)
    {
        runtime_error("MIPS BREAK 0x1C00", 0x80074540);
        return;
    }
    step = 0x10000000 / (sint32)divisor;
    src = registered_actor_slot(owner)->player.port;
    registered_actor_slot(owner)->player.body.coefficients[1] = 0;
    registered_actor_slot(owner)->player.body.coefficients[4] = 0;
    registered_actor_slot(owner)->player.body.coefficients[0] = step;
    registered_actor_slot(owner)->player.body.coefficients[3] = 0 - step;
    divisor = multiplayer_digital_gain(src, 0) + 1;
    if (!divisor)
    {
        runtime_error("MIPS BREAK 0x1C00", 0x80074590);
        return;
    }
    step = 0x10000000 / (sint32)divisor;
    src = registered_actor_slot(owner)->player.port;
    registered_actor_slot(owner)->player.body.coefficients[6] = 0;
    registered_actor_slot(owner)->player.body.coefficients[9] = 0;
    registered_actor_slot(owner)->player.body.coefficients[2] = step;
    registered_actor_slot(owner)->player.body.coefficients[5] = 0 - step;
    divisor = multiplayer_digital_gain(src, 3) + 1;
    if (!divisor)
    {
        runtime_error("MIPS BREAK 0x1C00", 0x800745E0);
        return;
    }
    step = 0x10000000 / (sint32)divisor;
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.body.coefficients[8] = 0;
    registered_actor_slot(owner)->player.body.coefficients[11] = 0;
    registered_actor_slot(owner)->player.body.coefficients[7] = step;
    registered_actor_slot(owner)->player.body.coefficients[10] = 0 - step;
    registered_actor_slot(owner)->player.target_eye_height = flags & 2 ? 0xFFFFFF6A : 0xFFFFFF10;
}

uint32 multiplayer_player_events(uint32 owner, uint32 flags)
{
    uint32 frame_flags;

    FUNCTION_MARKER(0x8007774C, "LEVEL2P.BIN");
    if ((flags & 0x35) != 0)
    {
        if ((flags & 1) != 0)
        {
            if ((multiplayer_actor_property(3, owner) & 2) != 0)
            {
                frame_flags = registered_actor_slot(owner)->frame_flags;
                registered_actor_slot(owner)->frame_flags = frame_flags | 2;
            }
            registered_actor_slot(owner)->motion.vel.wrap.x = 0;
            registered_actor_slot(owner)->motion.vel.wrap.y = 0;
            registered_actor_slot(owner)->motion.vel.wrap.z = 0;
        }
        else if ((flags & 4) != 0)
        {
            registered_actor_slot(owner)->motion.vel.wrap.y = 0;
        }
    }
    return 0;
}

void multiplayer_update_player_hit_recovery(uint32 owner)
{
    uint32 view_handle, recovery_handle, target, port, action_flags, target_yaw, offset_x, offset_y, offset_z, update_stamp, yaw, height_limit, grounded, body_damage, flags, other_flags;
    uint32 x, y, z, dir_x, dir_y, dir_z;
    sint32 old_mode, mode, scaled;

    FUNCTION_MARKER(0x80076414, "LEVEL2P.BIN");
    view_handle = registered_actor_slot(owner)->view_handle;
    target = resolve_actor_handle(view_handle);
    port = registered_actor_slot(owner)->player.port;
    if (!online_present(port))
        return;
    old_mode = registered_actor_slot(owner)->player.analog_mode;
    mode = level_input.ports[port].analog;
    ACTOR_CAMERA *tracking = target ? &registered_actor_slot(target)->camera : NULL;
    if (old_mode != mode)
        multiplayer_configure_pad(owner, port);
    if (registered_actor_slot(owner)->motion.pos.y > 0x13880000)
    {
        multiplayer_apply_damage(owner, 0x27100000, 0);
        fputs("Player has fallen too far... Suicide time.\n", stdout);
    }
    if (registered_actor_slot(owner)->frame_flags & 0x4000)
    {
        (void)registered_actor_slot(owner)->player.damage_kind;
        multiplayer_begin_death_camera(owner);
        goto update;
    }
    if (actor_handle_expired(registered_actor_slot(owner)->player.recovery_handle))
    {
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = flags & 0xFFFFBFFF;
        registered_actor_slot(owner)->update = multiplayer_update_player;
        multiplayer_reset_camera_offsets(tracking);
        goto release;
    }
    if (multiplayer_action_pressed(port, 5))
    {
        if (!actor_handle_expired(registered_actor_slot(owner)->player.recovery_handle))
        {
            recovery_handle = registered_actor_slot(owner)->player.recovery_handle;
            target = resolve_actor_handle(recovery_handle);
            action_flags = registered_actor_slot(target)->action_flags;
            registered_actor_slot(target)->action_flags = action_flags | 0x400;
        }
        registered_actor_slot(owner)->player.recovery_handle = 0;
        goto release;
    }
    recovery_handle = registered_actor_slot(owner)->player.recovery_handle;
    target = resolve_actor_handle(recovery_handle);
    action_flags = registered_actor_slot(target)->action_flags;
    registered_actor_slot(target)->action_flags = action_flags | 0x4000;
    flags = registered_actor_slot(owner)->flags;
    other_flags = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->flags = (flags | 0x20000) & 0xFFFFFFDF;
    registered_actor_slot(owner)->roles = other_flags | 0x11;
    dir_x = ((uint16)registered_actor_slot(target)->matrix.m[0][2]);
    dir_y = ((uint16)registered_actor_slot(target)->matrix.m[1][2]);
    dir_z = ((uint16)registered_actor_slot(target)->matrix.m[2][2]);
    target_yaw = registered_actor_slot(target)->motion.rot.wrap.y;
    registered_actor_slot(owner)->motion.rot.wrap.y = target_yaw;
    target_yaw = registered_actor_slot(target)->motion.rot.wrap.y;
    registered_actor_slot(owner)->player.sight.yaw = target_yaw;
    scaled = (sint16)dir_x * -75;
    x = registered_actor_slot(target)->motion.pos.wrap.x;
    offset_x = scaled >> 11;
    registered_actor_slot(owner)->motion.pos.wrap.x = x + (offset_x << 16);
    scaled = (sint16)dir_y * -155;
    y = registered_actor_slot(owner)->motion.floor_y;
    offset_y = scaled >> 12;
    registered_actor_slot(owner)->motion.pos.wrap.y = y + (offset_y << 16);
    scaled = (sint16)dir_z * -75;
    z = registered_actor_slot(target)->motion.pos.wrap.z;
    offset_z = scaled >> 11;
    registered_actor_slot(owner)->motion.pos.wrap.z = z + (offset_z << 16);
    goto update;

release:
    update_stamp = registered_actor_slot(owner)->update_stamp;
    registered_actor_slot(owner)->recovery_stamp = update_stamp;
    flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->flags = flags & 0xFFFDFFFF | 0x20;
    flags = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->roles = flags & 0xFFFFFFEE;
    x = registered_actor_slot(owner)->player.recovery_pos.wrap.x;
    y = registered_actor_slot(owner)->player.recovery_pos.wrap.y;
    z = registered_actor_slot(owner)->player.recovery_pos.wrap.z;
    registered_actor_slot(owner)->motion.pos.wrap.x = x;
    registered_actor_slot(owner)->motion.pos.wrap.y = y;
    registered_actor_slot(owner)->motion.pos.wrap.z = z;
update:
    multiplayer_check_anim_conditions(owner);
    if ((sint32)registered_actor_slot(owner)->motion.dir < 0)
    {
        registered_actor_slot(owner)->motion.dir = 1;
        registered_actor_slot(owner)->motion.prev_dir = 1;
        yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
        registered_actor_slot(owner)->motion.rot.wrap.y = yaw + 0x8000000;
    }
    multiplayer_update_anim_streams(owner);
    flags = registered_actor_slot(owner)->player.flags;
    height_limit = registered_actor_slot(owner)->player.height_limit;
    registered_actor_slot(owner)->player.prev_flags = flags;
    if (height_limit)
    {
        registered_actor_slot(owner)->player.prev_limit = height_limit;
        registered_actor_slot(owner)->player.height_limit = 0;
    }
    else if (registered_actor_slot(owner)->player.prev_limit)
    {
        registered_actor_slot(owner)->motion.vel.wrap.y = 0;
        registered_actor_slot(owner)->player.prev_limit = 0;
    }
    grounded = registered_actor_slot(owner)->motion.grounded;
    registered_actor_slot(owner)->player.prev_grounded = grounded;
    flags = registered_actor_slot(owner)->player.flags;
    body_damage = registered_actor_slot(owner)->player.body.damage;
    registered_actor_slot(owner)->player.flags = flags & 0xFFFFF1FF;
    if ((sint32)body_damage > 0)
        registered_actor_slot(owner)->player.body.damage = (sint32)body_damage >> 1;
    multiplayer_tick_effects(owner, 0);
}

void multiplayer_update_player(uint32 owner)
{
    uint32 port, frame_flags, player_flags, action_flags, actor_flags, aim_mode, next_slot, new_kick, kick_decay, fire_delay, charge_ticks, vertical_vel, desired_height, shape_ticks, adjusted_x, adjusted_y, adjusted_z, hit_ticks, proj_accel, yaw, height_limit, grounded, body_damage, loaded, score, kick, eye_height, vel_x, vel_z, delta_y, delta_z, decay_x, proj, capacity, other_score, kick_step, target_height, motion_x, motion_y, motion_z, hit_x, hit_y, hit_z, decay_z, target_proj, proj_step, camera_height, vel_y, delta_x, decay_y, near_depth, slot, kind;
    uint32 edge, refresh, other, view_handle, adjust, delta;
    sint32 old_mode;

    FUNCTION_MARKER(0x800767D8, "LEVEL2P.BIN");
    port = registered_actor_slot(owner)->player.port;
    if (!online_present(port))
        return;
    old_mode = registered_actor_slot(owner)->player.analog_mode;
    if (old_mode != level_input.ports[port].analog)
        multiplayer_configure_pad(owner, port);
    if (registered_actor_slot(owner)->motion.pos.y > 0x13880000)
    {
        multiplayer_apply_damage(owner, 0x27100000, 0);
        fputs("Player has fallen too far... Suicide time.\n", stdout);
    }
    if (registered_actor_slot(owner)->frame_flags & 0x4000)
    {
        (void)registered_actor_slot(owner)->player.damage_kind;
        multiplayer_begin_death_camera(owner);
        goto update;
    }
    if (registered_actor_slot(owner)->motion.grounded)
    {
        if (multiplayer_actor_property(3, owner) & 2)
        {
            frame_flags = registered_actor_slot(owner)->frame_flags;
            registered_actor_slot(owner)->frame_flags = frame_flags | 2;
        }
        if (registered_actor_slot(owner)->motion.grounded && multiplayer_action_held(port, 8))
        {
            player_flags = registered_actor_slot(owner)->player.flags;
            kind = registered_actor_slot(owner)->inventory.selection.active.kind;
            player_flags |= 0x20;
            registered_actor_slot(owner)->player.flags = player_flags;
            if (kind == 5)
            {
                registered_actor_slot(owner)->player.flags = player_flags & 0xFFDFFFFF | 0x140;
                registered_actor_slot(owner)->player.target_proj = 0x98F;
            }
            else if (!modern_active && player_flags & 0x400000)
            {
                kind = registered_actor_slot(owner)->inventory.selection.active.kind;
                if (level_weapons[kind].can_zoom)
                {
                    registered_actor_slot(owner)->player.flags = player_flags & 0xFFFFFFBF | 0x200000;
                    registered_actor_slot(owner)->player.target_proj = 0x1DB;
                }
            }
            goto movement_ready;
        }
    }
    player_flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = player_flags & 0xFFDFFF9F;
movement_ready:
    aim_mode = multiplayer_weapon_aim_mode(owner);
    registered_actor_slot(owner)->player.sight.mode = aim_mode;
    kind = (sint16)registered_actor_slot(owner)->streams[0].anim;
    if (kind == 2 || (sint32)registered_actor_slot(owner)->player.fire_delay > 0 && kind == 8 || kind == 9 || kind == 10 || kind == 13 || kind == 16)
    {
        player_flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = player_flags | 0x800000;
    }
    else
    {
        player_flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = player_flags & 0xFF7FFFFF;
    }
    edge = 0;
    if (level_input.ports[port].buttons & 0x100)
        edge = !(level_input.ports[port].prev_buttons & 0x100);
    if (edge)
    {
        if (registered_actor_slot(owner)->player.scoreboard_visible)
            multiplayer_clear_scoreboard(owner);
        else
            multiplayer_update_scoreboard(owner);
    }
    else if (registered_actor_slot(owner)->player.scoreboard_visible && multiplayer_match.limits.time_limit != 0xFFFFFFFF && !(uint8)level_timing.ticks)
        multiplayer_update_scoreboard(owner);
    modern_weapon(port, owner, multiplayer_equip_weapon, multiplayer_reload_weapon);
    if (!registered_actor_slot(owner)->player.switching_weapon && !registered_actor_slot(owner)->player.throw_ticks && multiplayer_action_pressed(port, 2))
        multiplayer_begin_weapon_change(owner, owner);
    refresh = multiplayer_actor_property(0x11, owner) != 0;
    if (refresh)
    {
        next_slot = multiplayer_next_weapon_slot(owner);
        multiplayer_set_actor_property(owner, 0x11, 0);
        slot = (sint8)next_slot;
        registered_actor_slot(owner)->inventory.selection.active.slot = (uint8)next_slot;
    }
    else
        slot = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
    kind = equipped_weapon_kind((sint32)slot);
    if ((kind == 3 || kind == 10) && !(sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)slot) && !(sint16)*weapon_reserve(&registered_actor_slot(owner)->inventory, (sint32)slot))
    {
        next_slot = multiplayer_next_weapon_slot(owner);
        registered_actor_slot(owner)->inventory.selection.active.slot = (uint8)next_slot;
        refresh = 1;
    }
    if (refresh)
        multiplayer_equip_weapon(owner);
    if (multiplayer_action_pressed(port, 5))
    {
        slot = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
        kind = registered_actor_slot(owner)->inventory.selection.active.kind;
        loaded = (sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)slot);
        capacity = level_weapons[kind].capacity;
        if (loaded == capacity || (sint16)*weapon_reserve(&registered_actor_slot(owner)->inventory, (sint32)slot) < (sint32)capacity)
        {
            player_flags = registered_actor_slot(owner)->player.flags;
            if (player_flags & 0x8000000)
                multiplayer_queue_directional_voices(owner);
            else if (multiplayer_match.finished)
            {
                other = actors.players[0];
                if (owner == other)
                    other = actors.players[1];
                score = registered_actor_slot(owner)->player.score;
                other_score = registered_actor_slot(other)->player.score;
                if ((sint32)other_score < (sint32)score)
                    multiplayer_queue_directional_voices(owner);
            }
        }
        if (registered_actor_slot(owner)->player.effect_flags & 0x8000)
        {
            multiplayer_play_voice(0, 0x35, owner, 0x10000, 0, 0x8000, 0x1999, 0, 0, 0, 0);
            multiplayer_select_respawn_point(owner);
        }
        multiplayer_notify_active_triggers(owner);
        if (!registered_actor_slot(owner)->player.switching_weapon)
        {
            slot = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
            kind = equipped_weapon_kind((sint32)slot);
            if (!(level_weapons[kind].flags & 1) && !multiplayer_reload_weapon(owner))
                multiplayer_set_actor_property(owner, 0x10, 1);
        }
    }
    kick = registered_actor_slot(owner)->player.kick;
    kick_step = registered_actor_slot(owner)->player.kick_step;
    new_kick = kick + kick_step;
    registered_actor_slot(owner)->player.kick = new_kick;
    if ((sint32)new_kick > 0xF0000)
        registered_actor_slot(owner)->player.kick = 0xF0000;
    new_kick = registered_actor_slot(owner)->player.kick;
    if ((sint32)new_kick > 0)
        registered_actor_slot(owner)->player.kick = new_kick - 0x7FFF;
    else
        registered_actor_slot(owner)->player.kick = (sint32)new_kick < -0x2000 ? new_kick + 0x1FFF : 0;
    kick_decay = registered_actor_slot(owner)->player.kick_step;
    registered_actor_slot(owner)->player.kick_step = (sint32)kick_decay < 0x2001 ? 0 : kick_decay - 0x2000;
    player_flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = player_flags & 0xFFFBFFFF;
    kind = registered_actor_slot(owner)->inventory.selection.active.kind;
    fire_delay = registered_actor_slot(owner)->player.fire_delay;
    if (kind == 3 || kind == 10)
    {
        if ((sint32)fire_delay > 0)
        {
            registered_actor_slot(owner)->player.fire_delay = fire_delay - 1;
            registered_actor_slot(owner)->player.trigger_held = 0;
        }
        else if (!registered_actor_slot(owner)->player.throw_ticks)
        {
            edge = multiplayer_action_held(port, 0);
            if (edge)
            {
                if (!registered_actor_slot(owner)->player.trigger_held)
                {
                    registered_actor_slot(owner)->player.charge_ticks = 0;
                    registered_actor_slot(owner)->player.throw_frame = (uint16)0;
                    registered_actor_slot(owner)->player.throw_end = (uint16)0x18;
                }
                else
                {
                    charge_ticks = registered_actor_slot(owner)->player.charge_ticks;
                    if ((sint32)charge_ticks < 30)
                        registered_actor_slot(owner)->player.charge_ticks = charge_ticks + 1;
                }
            }
            else if (registered_actor_slot(owner)->player.trigger_held)
            {
                action_flags = registered_actor_slot(owner)->action_flags;
                registered_actor_slot(owner)->action_flags = action_flags | 2;
            }
            registered_actor_slot(owner)->player.trigger_held = edge;
        }
    }
    else if ((sint32)fire_delay > 0)
        registered_actor_slot(owner)->player.fire_delay = fire_delay - 1;
    else
    {
        edge = (sint32)registered_actor_slot(owner)->player.trigger_interval > 0 ? multiplayer_action_held(port, 0) : multiplayer_action_pressed(port, 0);
        if (edge)
        {
            action_flags = registered_actor_slot(owner)->action_flags;
            registered_actor_slot(owner)->action_flags = action_flags | 2;
        }
    }
    if (!(registered_actor_slot(owner)->player.flags & 0x20) && registered_actor_slot(owner)->motion.grounded && multiplayer_action_pressed(port, 1) && !(registered_actor_slot(owner)->player.flags & 2))
    {
        multiplayer_clear_grounded(owner);
        registered_actor_slot(owner)->motion.vel.wrap.y = 0xFFE60000;
        if (registered_actor_slot(owner)->player.effect_flags & 0x100)
        {
            multiplayer_play_voice(0, 0x2E, owner, 0x20000, 0, 0x8000, 0x1999, 0, 0, 0, 0);
            vertical_vel = registered_actor_slot(owner)->motion.vel.wrap.y;
            registered_actor_slot(owner)->motion.vel.wrap.y = (sint32)vertical_vel >> 2;
        }
    }
    view_handle = registered_actor_slot(owner)->view_handle;
    other = resolve_actor_handle(view_handle);
    ACTOR_CAMERA *tracking = &registered_actor_slot(other)->camera;
    if (multiplayer_action_pressed(port, 3))
    {
        player_flags = registered_actor_slot(owner)->player.flags;
        if (!(player_flags & 2))
        {
            registered_actor_slot(owner)->player.flags = player_flags | 2;
            registered_actor_slot(owner)->player.target_eye_height = 0xFFFFFF6A;
        }
        else if (!(registered_actor_slot(owner)->roles & 0x800))
            multiplayer_stand_player(owner, port);
    }
    eye_height = tracking->eye_height;
    target_height = registered_actor_slot(owner)->player.target_eye_height;
    if (eye_height != target_height)
    {
        if ((sint32)(target_height + 18) < (sint32)eye_height)
            adjust = -20;
        else if ((sint32)eye_height < (sint32)(target_height - 18))
            adjust = 20;
        else if (registered_actor_slot(owner)->player.flags & 2 && (registered_actor_slot(owner)->motion.speed || registered_actor_slot(owner)->motion.vel.wrap.x || registered_actor_slot(owner)->motion.angular_vel.wrap.y))
        {
            eye_height = tracking->eye_height;
            target_height = registered_actor_slot(owner)->player.target_eye_height;
            adjust = eye_height - target_height;
        }
        else
        {
            target_height = registered_actor_slot(owner)->player.target_eye_height;
            adjust = target_height - tracking->eye_height;
        }

        tracking->eye_height += adjust;
        tracking->focus_height += adjust;
        tracking->eye_offset.wrap.y = tracking->eye_height << 16;
        tracking->eye_target.wrap.y = tracking->eye_height << 16;
        delta = adjust << 16;
        tracking->focus_offset.wrap.y += delta;
        camera_height = tracking->eye_height;
        tracking->focus_target.wrap.y += delta;
        desired_height = registered_actor_slot(owner)->player.target_eye_height;
        if (camera_height == desired_height && registered_actor_slot(owner)->player.flags & 2)
            multiplayer_crouch_player(owner, port);
    }
    else if (registered_actor_slot(owner)->player.flags & 2 && actor_handle_expired(registered_actor_slot(owner)->parent_handle))
    {
        registered_actor_slot(owner)->col_height = 0x960000;
        registered_actor_slot(owner)->centers.local.y = (sint16)0;
    }
    if (registered_actor_slot(owner)->player.height_limit && registered_actor_slot(owner)->player.flags & 2)
        multiplayer_stand_player(owner, port);
    multiplayer_apply_player_controls(owner, port);
    if (!registered_actor_slot(owner)->player.height_limit)
    {
        actor_flags = registered_actor_slot(owner)->flags;
        registered_actor_slot(owner)->flags = actor_flags | 0x20;
    }
    if (!(registered_actor_slot(owner)->player.flags & 0x20) && (registered_actor_slot(owner)->motion.speed || registered_actor_slot(owner)->motion.vel.wrap.x))
    {
        multiplayer_set_actor_property(owner, 2, 1);
        action_flags = registered_actor_slot(owner)->action_flags;
        registered_actor_slot(owner)->action_flags = action_flags | 0x40;
    }
    else
    {
        multiplayer_set_actor_property(owner, 2, 0);
        action_flags = registered_actor_slot(owner)->action_flags;
        registered_actor_slot(owner)->action_flags = action_flags | 0x80;
    }
    slot = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
    kind = equipped_weapon_kind((sint32)slot);
    if (!(level_weapons[kind].flags & 1) && !(sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, (sint32)slot) && (sint32)registered_actor_slot(owner)->player.fire_delay <= 0 && (sint16)*weapon_reserve(&registered_actor_slot(owner)->inventory, (sint32)slot))
        multiplayer_reload_weapon(owner);
    shape_ticks = registered_actor_slot(owner)->player.shape_ticks;
    if (shape_ticks)
    {
        --shape_ticks;
        registered_actor_slot(owner)->player.shape_ticks = shape_ticks;
        if (shape_ticks)
            multiplayer_configure_hit_shapes(owner, 0xFFFF, 8, 0, 0);
        else
            multiplayer_configure_hit_shapes(owner, 0xFFFF, -1, -1, -1);
    }
    else
    {
        const MODEL_ANIMATION *active = registered_actor_slot(owner)->streams[0].desc;
        if (active->mask & 8)
        {
            if (!(sint16)registered_actor_slot(owner)->playback.frame)
            {
                registered_actor_slot(owner)->player.shape_ticks = 4;
                multiplayer_configure_hit_shapes(owner, 0xFFFF, 8, 0, 0);
            }
        }
    }
    if (registered_actor_slot(owner)->player.hit_ticks)
    {
        if (registered_actor_slot(owner)->player.flags & 2)
            registered_actor_slot(owner)->player.hit_ticks = (uint16)0;
        else
        {
            vel_x = registered_actor_slot(owner)->motion.vel.wrap.x;
            motion_x = registered_actor_slot(owner)->motion.delta.wrap.x;
            adjusted_x = motion_x - ((sint32)vel_x >> 2);
            vel_y = registered_actor_slot(owner)->motion.vel.wrap.y;
            registered_actor_slot(owner)->motion.delta.wrap.x = adjusted_x;
            motion_y = registered_actor_slot(owner)->motion.delta.wrap.y;
            adjusted_y = motion_y - ((sint32)vel_y >> 2);
            vel_z = registered_actor_slot(owner)->motion.vel.wrap.z;
            registered_actor_slot(owner)->motion.delta.wrap.y = adjusted_y;
            motion_z = registered_actor_slot(owner)->motion.delta.wrap.z;
            adjusted_z = motion_z - ((sint32)vel_z >> 2);
            delta_x = registered_actor_slot(owner)->motion.delta.wrap.x;
            registered_actor_slot(owner)->motion.delta.wrap.z = adjusted_z;
            hit_x = registered_actor_slot(owner)->player.hit_delta.wrap.x;
            registered_actor_slot(owner)->motion.delta.wrap.x = delta_x + hit_x;
            delta_y = registered_actor_slot(owner)->motion.delta.wrap.y;
            hit_y = registered_actor_slot(owner)->player.hit_delta.wrap.y;
            registered_actor_slot(owner)->motion.delta.wrap.y = delta_y + hit_y;
            delta_z = registered_actor_slot(owner)->motion.delta.wrap.z;
            hit_z = registered_actor_slot(owner)->player.hit_delta.wrap.z;
            registered_actor_slot(owner)->motion.delta.wrap.z = delta_z + hit_z;
            if (!(registered_actor_slot(owner)->player.hit_ticks & 1))
            {
                decay_x = registered_actor_slot(owner)->motion.decay.wrap.x;
                decay_z = registered_actor_slot(owner)->motion.decay.wrap.z;
                registered_actor_slot(owner)->motion.decay.wrap.x = (sint32)decay_x >> 1;
                decay_y = registered_actor_slot(owner)->motion.decay.wrap.y;
                registered_actor_slot(owner)->motion.decay.wrap.z = (sint32)decay_z >> 1;
                registered_actor_slot(owner)->motion.decay.wrap.y = (sint32)decay_y >> 1;
            }
            hit_ticks = registered_actor_slot(owner)->player.hit_ticks;
            registered_actor_slot(owner)->player.hit_ticks = (uint16)(hit_ticks - 1);
        }
    }
    if (registered_actor_slot(owner)->player.flags & 0x200040)
    {
        proj = registered_actor_slot(owner)->player.proj;
        target_proj = registered_actor_slot(owner)->player.target_proj;
        if (proj < target_proj)
        {
            proj_accel = registered_actor_slot(owner)->player.proj_step;
            if (proj_accel < 64)
                registered_actor_slot(owner)->player.proj_step = proj_accel + 2;
            proj = registered_actor_slot(owner)->player.proj;
            proj_step = registered_actor_slot(owner)->player.proj_step;
            near_depth = terrain.near_depth;
            registered_actor_slot(owner)->player.proj = proj + proj_step;
            terrain.near_depth = near_depth + proj_step;
        }
    }
    else
    {
        registered_actor_slot(owner)->player.proj = 400;
        player_flags = registered_actor_slot(owner)->player.flags;
        terrain.near_depth = player_flags & 2 ? 300 : 250;
        player_flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = player_flags & 0xFFFFFEFF;
    }
    if (registered_actor_slot(owner)->player.proj == 400)
        registered_actor_slot(owner)->player.proj_step = 1;
    multiplayer_update_body_action(owner);
update:
    multiplayer_check_anim_conditions(owner);
    if ((sint32)registered_actor_slot(owner)->motion.dir < 0)
    {
        registered_actor_slot(owner)->motion.dir = 1;
        registered_actor_slot(owner)->motion.prev_dir = 1;
        yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
        registered_actor_slot(owner)->motion.rot.wrap.y = yaw + 0x8000000;
    }
    multiplayer_update_anim_streams(owner);
    player_flags = registered_actor_slot(owner)->player.flags;
    height_limit = registered_actor_slot(owner)->player.height_limit;
    registered_actor_slot(owner)->player.prev_flags = player_flags;
    if (height_limit)
    {
        registered_actor_slot(owner)->player.prev_limit = height_limit;
        registered_actor_slot(owner)->player.height_limit = 0;
    }
    else if (registered_actor_slot(owner)->player.prev_limit)
    {
        registered_actor_slot(owner)->motion.vel.wrap.y = 0;
        registered_actor_slot(owner)->player.prev_limit = 0;
    }
    grounded = registered_actor_slot(owner)->motion.grounded;
    registered_actor_slot(owner)->player.prev_grounded = grounded;
    player_flags = registered_actor_slot(owner)->player.flags;
    body_damage = registered_actor_slot(owner)->player.body.damage;
    registered_actor_slot(owner)->player.flags = player_flags & 0xFFFFF1FF;
    if ((sint32)body_damage > 0)
        registered_actor_slot(owner)->player.body.damage = (sint32)body_damage >> 1;
    multiplayer_tick_effects(owner, 0);
}
