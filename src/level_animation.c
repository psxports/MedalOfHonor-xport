#include "level_animation.h"

#include "actors.h"
#include "animation.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "level_actors.h"
#include "level_body.h"
#include "level_collision.h"
#include "level_contacts.h"
#include "level_messages.h"
#include "level_models.h"
#include "level_music.h"
#include "level_scene.h"
#include "models.h"

static void level_anim_hook(void)
{
    FUNCTION_MARKER(0x8008DAA0, "LEVEL.BIN");
}

static void level_call_anim_hook(uint32 owner)
{
    FUNCTION_MARKER(0x8006D544, "LEVEL.BIN");
    /* original callee consumes none of the six argument carriers */

    level_anim_hook();
}

static void level_command_mask_update(uint32 owner, const uint32 *command, uint32 flags, uint32 mask_idx, uint32 set)
{
    ANIMATION_STREAM *stream;
    uint32 mask, prev_mask;
    mask = level_anim_operand(1, flags, command[1], owner);
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    prev_mask = stream->masks[mask_idx];
    stream->masks[mask_idx] = set ? prev_mask | mask : prev_mask & ~mask;
}

const uint32 *level_anim_select_mask(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 mask_selector, selected_mask_idx, mask_idx;
    FUNCTION_MARKER(0x800580D0, "LEVEL.BIN");
    mask_selector = (uint8)command[0];
    if (mask_selector >= 5)
        return command + 2;
    selected_mask_idx = mask_selector ? mask_selector - 1 : 0;
    level_command_mask_update(owner, command, flags, selected_mask_idx, mask_selector != 0);
    for (mask_idx = 0; mask_idx < 4; ++mask_idx)
    {
        if (mask_idx != selected_mask_idx)
            level_command_mask_update(owner, command, flags, mask_idx, 0);
    }
    return command + 2;
}

const uint32 *level_set_acceleration(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 acceleration;
    FUNCTION_MARKER(0x800586EC, "LEVEL.BIN");
    acceleration = command[1];
    acceleration = level_anim_operand(1, flags, acceleration, owner);
    registered_actor_slot(owner)->motion.acceleration = acceleration;
    return command + 2;
}

const uint32 *level_add_vel(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 delta_y, speed_delta, vel_y, speed, speed_limit;
    FUNCTION_MARKER(0x800587FC, "LEVEL.BIN");
    if (!(command[0] & 2))
        return command + 4;
    delta_y = command[2];
    delta_y = level_anim_operand(2, flags, delta_y, owner);
    vel_y = registered_actor_slot(owner)->motion.vel.wrap.y;
    registered_actor_slot(owner)->motion.vel.wrap.y = vel_y + delta_y;
    speed_delta = command[1];
    speed_delta = level_anim_operand(1, flags, speed_delta, owner);
    speed = registered_actor_slot(owner)->motion.speed;
    speed_limit = registered_actor_slot(owner)->motion.speed_limit;
    speed += speed_delta;
    if (speed_limit && (sint32)speed >= (sint32)speed_limit)
        speed = speed_limit;
    registered_actor_slot(owner)->motion.speed = speed;
    return command + 3;
}

const uint32 *level_anim_move_xy(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 subtract = 0, dx, dy, pos_x, pos_y;
    FUNCTION_MARKER(0x800588B4, "LEVEL.BIN");
    if (!(command[0] & 2))
        return command + 4;
    if (command[0] & 1)
        subtract = (sint32)registered_actor_slot(owner)->motion.dir < 0;
    dx = command[1];
    dx = level_anim_operand(1, flags, dx, owner);
    pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    registered_actor_slot(owner)->motion.pos.wrap.x = subtract ? pos_x - dx : pos_x + dx;
    dy = command[2];
    dy = level_anim_operand(2, flags, dy, owner);
    pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
    registered_actor_slot(owner)->motion.pos.wrap.y = pos_y + dy;
    return command + 3;
}

const uint32 *level_anim_configure_shapes(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 shape_kind = 0, radius = 0, power = 0, shape_mask, actor_flags;
    FUNCTION_MARKER(0x80058AB4, "LEVEL.BIN");
    if (command[0] & 2)
        shape_kind = 0xFFFFFFFF;
    else
    {
        if (command[0] & 1)
        {
            shape_kind = level_anim_operand(2, flags, command[2], owner);
        }
    }
    if (command[0] & 8)
        radius = 0xFFFFFFFF;
    else if (command[0] & 4)
    {
        radius = level_anim_operand(3, flags, command[3], owner);
    }
    if (command[0] & 0x20)
        power = 0xFFFFFFFF;
    else if (command[0] & 0x10)
    {
        power = level_anim_operand(4, flags, command[4], owner);
    }
    shape_mask = command[1];
    shape_mask = level_anim_operand(1, flags, shape_mask, owner);
    level_configure_hit_shapes(owner, shape_mask, (sint32)shape_kind, (sint32)radius, (sint32)(power << 16));
    if (registered_actor_slot(owner)->kind == 1)
    {
        if (shape_kind == 9 || shape_kind == 5 || shape_kind == 6)
            level_count_scripted_action(owner);
        else
        {
            actor_flags = registered_actor_slot(owner)->flags;
            registered_actor_slot(owner)->flags = actor_flags & 0xEFFFFFFF;
        }
    }
    return command + 5;
}

const uint32 *level_anim_retain_cursor(const uint32 *command)
{
    FUNCTION_MARKER(0x80058A84, "LEVEL.BIN");
    return command;
}

const uint32 *level_turn_actor_around(uint32 owner, const uint32 *command)
{
    uint32 angle, prev;
    FUNCTION_MARKER(0x80058A8C, "LEVEL.BIN");
    angle = registered_actor_slot(owner)->motion.rot.wrap.y;
    prev = registered_actor_slot(owner)->motion.dir;
    registered_actor_slot(owner)->motion.rot.wrap.y = angle + 0x08000000;
    registered_actor_slot(owner)->motion.prev_dir = prev;
    return command + 1;
}

const uint32 *level_anim_retain_cursor_alternate(const uint32 *command)
{
    FUNCTION_MARKER(0x80058AAC, "LEVEL.BIN");
    return command;
}

const uint32 *level_anim_skip_word(const uint32 *command)
{
    FUNCTION_MARKER(0x80058F7C, "LEVEL.BIN");
    return command + 1;
}

const uint32 *level_anim_clear_button_history(const uint32 *command)
{
    FUNCTION_MARKER(0x80059884, "LEVEL.BIN");
    level_input.ports[0].prev_buttons = 0;
    level_input.ports[1].prev_buttons = 0;
    return command + 1;
}

const uint32 *level_anim_skip_three_words(const uint32 *command)
{
    FUNCTION_MARKER(0x80059F30, "LEVEL.BIN");
    return command + 3;
}

const uint32 *level_anim_null_cursor(void)
{
    FUNCTION_MARKER(0x8005C974, "LEVEL.BIN");
    return 0;
}

const uint32 *level_anim_clear_actor_bits(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 roles, clear_mask;
    ACTOR_SLOT *actor;
    FUNCTION_MARKER(0x80059008, "LEVEL.BIN");
    roles = (uint8)command[0];
    clear_mask = command[1];
    clear_mask = level_anim_operand(1, flags, clear_mask, owner);
    actor = registered_actor_slot(owner);
    if (roles)
        actor->roles &= ~clear_mask;
    else
        actor->flags &= ~clear_mask;
    return command + 2;
}

const uint32 *level_anim_clear_grounded(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x8005908C, "LEVEL.BIN");
    level_clear_grounded(owner);
    return command + 1;
}

const uint32 *level_anim_invoke_empty_hook(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80059484, "LEVEL.BIN");
    level_call_anim_hook(owner);
    return command + 1;
}

const uint32 *level_anim_set_choice_threshold(uint32 owner, const uint32 *command, uint32 flags)
{
    const SCENE_MATERIAL *material;
    uint32 idx, threshold;
    FUNCTION_MARKER(0x8005912C, "LEVEL.BIN");
    if (registered_actor_slot(owner)->playback.material)
    {
        idx = level_anim_operand(1, flags, command[1], owner);
        threshold = (uint16)command[0];
        threshold = level_anim_operand(2, flags, threshold, owner);
        material = registered_actor_slot(owner)->playback.material;
        if (idx >= material->anim_count)
            runtime_error("Invalid animation choice", idx);
        material->anims[idx].threshold = (uint16)threshold;
    }
    return command + 2;
}

const uint32 *level_anim_spawn_actor(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 actor_type, spawned;
    FUNCTION_MARKER(0x800591C4, "LEVEL.BIN");
    actor_type = (uint8)command[0];
    actor_type = level_anim_operand(1, flags, actor_type, owner);
    spawned = level_start_typed_actor(actor_type, 0);
    if (spawned)
        level_insert_after_cameras(spawned);
    return command + 2;
}

const uint32 *level_anim_remove_actor(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x8005926C, "LEVEL.BIN");
    level_remove_actor(owner);
    anim_command.stop = 1;
    return command + 1;
}

const uint32 *level_set_anim_vector0(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 component, idx;
    uint16 *components;
    FUNCTION_MARKER(0x800592A0, "LEVEL.BIN");
    idx = level_anim_operand(1, flags, ((uint16)command[0]), owner);
    component = command[1];
    component = level_anim_operand(2, flags, component, owner);
    if (idx >= 3)
        runtime_error("Invalid animation vector pair", idx);
    components = registered_actor_slot(owner)->anim_vectors.pairs[idx][0];
    components[0] = (uint16)component;
    component = command[2];
    component = level_anim_operand(3, flags, component, owner);
    components[1] = (uint16)component;
    component = command[3];
    component = level_anim_operand(4, flags, component, owner);
    components[2] = (uint16)component;
    return command + 4;
}

const uint32 *level_set_anim_vector1(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 component, idx;
    uint16 *components;
    FUNCTION_MARKER(0x80059350, "LEVEL.BIN");
    idx = level_anim_operand(1, flags, ((uint16)command[0]), owner);
    component = command[1];
    component = level_anim_operand(2, flags, component, owner);
    if (idx >= 3)
        runtime_error("Invalid animation vector pair", idx);
    components = registered_actor_slot(owner)->anim_vectors.pairs[idx][1];
    components[0] = (uint16)component;
    component = command[2];
    component = level_anim_operand(3, flags, component, owner);
    components[1] = (uint16)component;
    component = command[3];
    component = level_anim_operand(4, flags, component, owner);
    components[2] = (uint16)component;
    return command + 4;
}

const uint32 *level_set_anim_byte_vector(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 component;
    FUNCTION_MARKER(0x80059400, "LEVEL.BIN");
    component = command[1];
    component = level_anim_operand(1, flags, component, owner);
    registered_actor_slot(owner)->anim_vectors.bytes[0] = (uint8)component;
    component = command[2];
    component = level_anim_operand(2, flags, component, owner);
    registered_actor_slot(owner)->anim_vectors.bytes[1] = (uint8)component;
    component = command[3];
    component = level_anim_operand(3, flags, component, owner);
    registered_actor_slot(owner)->anim_vectors.bytes[2] = (uint8)component;
    return command + 4;
}

const uint32 *level_write_actor_attribute(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 attribute, kind, identifier, target, attribute_id, integer_part;
    FUNCTION_MARKER(0x80059718, "LEVEL.BIN");
    attribute = level_anim_operand(1, flags, command[1], owner);
    kind = level_anim_operand(2, flags, command[2], owner);
    identifier = level_anim_operand(3, flags, ((uint8)(command[0] >> 8)), owner);
    target = level_anim_operand(4, flags, command[3], owner);
    if (!target)
    {
        target = owner;
        if (kind != 0xFFFFFFFF && (sint8)identifier != -1)
            target = level_find_actor_by_id(kind, (uint32)(sint32)(sint8)identifier);
    }
    target = animation_actor(target);
    if (!target)
        return command + 4;
    attribute_id = (uint8)command[0];
    integer_part = (sint32)attribute >> 16;
    switch (attribute_id)
    {
        case 1:
            registered_actor_slot(target)->health = attribute;
            break;
        case 2:
            registered_actor_slot(target)->scale.wrap.x = attribute;
            registered_actor_slot(target)->scale.wrap.y = attribute;
            registered_actor_slot(target)->scale.wrap.z = attribute;
            break;
        case 3:
            registered_actor_slot(target)->col_height = attribute;
            break;
        case 4:
            registered_actor_slot(target)->visibility.duration = integer_part;
            registered_actor_slot(target)->visibility.remaining = integer_part;
            break;
        case 5:
            registered_actor_slot(target)->anim_delay = integer_part;
            break;
        case 6:
            registered_actor_slot(target)->damage_delay = integer_part;
            break;
        case 19:
            registered_actor_slot(target)->bounds_radius = (uint16)integer_part;
            break;
        case 20:
            registered_actor_slot(target)->col_radius = (uint16)integer_part;
            break;
    }
    return command + 4;
}

const uint32 *level_anim_roll_timed_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 interval, divisor, random, low, high, width, property_id, rolled_property;
    FUNCTION_MARKER(0x8005989C, "LEVEL.BIN");
    interval = (uint8)(command[0] >> 8);
    interval = level_anim_operand(4, flags, interval, owner);
    divisor = interval * 480;
    random = random_next();
    if (!divisor)
        runtime_error("Original unsigned division by zero BREAK", 0x8005989C);
    if (random % divisor < 16)
    {
        low = level_anim_operand(2, flags, command[1], owner);
        high = level_anim_operand(3, flags, command[2], owner);
        property_id = level_anim_operand(1, flags, ((uint8)command[0]), owner);
        random = random_next();
        width = high - low + 1;
        if (!width || width == 0xFFFFFFFF && random == 0x80000000)
            runtime_error("Original signed range division BREAK", 0x8005989C);
        rolled_property = low + (sint32)random % (sint32)width;
    }
    else
    {
        property_id = level_anim_operand(1, flags, ((uint8)command[0]), owner);
        rolled_property = 0xFFFFFFFF;
    }
    level_set_actor_property(owner, property_id, rolled_property);
    return command + 3;
}

const uint32 *level_add_angular_vel(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 angular_delta, angular_vel;
    FUNCTION_MARKER(0x80059A68, "LEVEL.BIN");
    angular_delta = command[1];
    angular_delta = level_anim_operand(1, flags, angular_delta, owner);
    angular_vel = registered_actor_slot(owner)->motion.angular_vel.wrap.x;
    registered_actor_slot(owner)->motion.angular_vel.wrap.x = angular_vel + angular_delta;
    angular_delta = command[2];
    angular_delta = level_anim_operand(2, flags, angular_delta, owner);
    angular_vel = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
    registered_actor_slot(owner)->motion.angular_vel.wrap.y = angular_vel + angular_delta;
    angular_delta = command[3];
    angular_delta = level_anim_operand(3, flags, angular_delta, owner);
    angular_vel = registered_actor_slot(owner)->motion.angular_vel.wrap.z;
    registered_actor_slot(owner)->motion.angular_vel.wrap.z = angular_vel + angular_delta;
    return command + 4;
}

const uint32 *level_set_rot(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 angle;
    FUNCTION_MARKER(0x80059B08, "LEVEL.BIN");
    angle = command[1];
    angle = level_anim_operand(1, flags, angle, owner);
    registered_actor_slot(owner)->motion.rot.wrap.x = angle;
    angle = command[2];
    angle = level_anim_operand(2, flags, angle, owner);
    registered_actor_slot(owner)->motion.rot.wrap.y = angle;
    angle = command[3];
    angle = level_anim_operand(3, flags, angle, owner);
    registered_actor_slot(owner)->motion.rot.wrap.z = angle;
    return command + 4;
}

const uint32 *level_add_rot(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 angle_delta, angle;
    FUNCTION_MARKER(0x80059B8C, "LEVEL.BIN");
    angle_delta = command[1];
    angle_delta = level_anim_operand(1, flags, angle_delta, owner);
    angle = registered_actor_slot(owner)->motion.rot.wrap.x;
    registered_actor_slot(owner)->motion.rot.wrap.x = angle + angle_delta;
    angle_delta = command[2];
    angle_delta = level_anim_operand(2, flags, angle_delta, owner);
    angle = registered_actor_slot(owner)->motion.rot.wrap.y;
    registered_actor_slot(owner)->motion.rot.wrap.y = angle + angle_delta;
    angle_delta = command[3];
    angle_delta = level_anim_operand(3, flags, angle_delta, owner);
    angle = registered_actor_slot(owner)->motion.rot.wrap.z;
    registered_actor_slot(owner)->motion.rot.wrap.z = angle + angle_delta;
    return command + 4;
}

const uint32 *level_anim_xor_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id;
    FUNCTION_MARKER(0x80059DC8, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, command[1], owner);
    level_xor_actor_property(owner, property_id, level_anim_operand(2, flags, command[2], owner));
    return command + 3;
}

const uint32 *level_anim_and_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id;
    FUNCTION_MARKER(0x80059EB8, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, command[1], owner);
    level_and_actor_property(owner, property_id, level_anim_operand(2, flags, command[2], owner));
    return command + 3;
}

const uint32 *level_anim_subtract(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, *property_slot, operand, prev_property;
    FUNCTION_MARKER(0x80059FBC, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, command[1], owner);
    property_slot = level_actor_property_slot(property_id, owner);
    operand = level_anim_operand(2, flags, command[2], owner);
    prev_property = *property_slot;
    *property_slot = prev_property - operand;
    return command + 3;
}

const uint32 *level_anim_multiply(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, *property_slot, operand, prev_property;
    FUNCTION_MARKER(0x8005A040, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, command[1], owner);
    property_slot = level_actor_property_slot(property_id, owner);
    operand = level_anim_operand(2, flags, command[2], owner);
    prev_property = *property_slot;
    *property_slot = prev_property * operand;
    return command + 3;
}

const uint32 *level_anim_find_actor(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 actor_property_id, kind;
    FUNCTION_MARKER(0x8005B1B8, "LEVEL.BIN");
    actor_property_id = level_anim_operand(1, flags, command[1], owner);
    kind = level_anim_operand(2, flags, command[2], owner);
    level_set_actor_property(owner, actor_property_id, animation_actor_handle(level_nearest_actor_of_kind(owner, kind)));
    return command + 3;
}

const uint32 *level_anim_actor_bearing(uint32 owner, const uint32 *command, uint32 flags)
{
    SVECTOR point = {0};
    uint32 angle, kind, identifier, turn_property_id, angle_property_id, target, bearing_angle;
    sint32 signed_identifier;
    FUNCTION_MARKER(0x8005BAC4, "LEVEL.BIN");
    kind = level_anim_operand(1, flags, command[1], owner);
    identifier = level_anim_operand(2, flags, command[2], owner);
    turn_property_id = level_anim_operand(4, flags, command[4], owner);
    angle_property_id = level_anim_operand(5, flags, command[5], owner);
    if (kind == 0xFFFFFFFF)
    {
        target = animation_actor(level_anim_operand(3, flags, command[3], owner));
    }
    else
    {
        signed_identifier = (sint8)identifier;
        target = level_find_actor_by_id(kind, signed_identifier == -1 ? 0 : signed_identifier);
    }
    target = level_aim_target(owner, target);
    if (!target)
    {
        level_set_actor_property(owner, turn_property_id, 0);
        bearing_angle = 0;
    }
    else
    {
        point.vx = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.x >> 16));
        point.vy = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.y >> 16));
        point.vz = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.z >> 16));
        level_set_actor_property(owner, turn_property_id, level_relative_bearing(owner, &point, &angle));
        bearing_angle = angle;
    }
    level_set_actor_property(owner, angle_property_id, bearing_angle);
    return command + 6;
}

const uint32 *level_scene_point_bearing(uint32 owner, const uint32 *command, uint32 flags)
{
    SCENE_BEARING bearing = {0};
    SVECTOR point = {0};
    const SVECTOR *sel_point;
    uint32 angle, idx, turn_property_id, angle_property_id, point_y;
    FUNCTION_MARKER(0x8005BDC4, "LEVEL.BIN");
    idx = level_anim_operand(1, flags, command[1], owner);
    turn_property_id = level_anim_operand(2, flags, command[2], owner);
    angle_property_id = level_anim_operand(3, flags, command[3], owner);
    if (calculate_scene_bearing(owner, &bearing, idx))
    {
        point.vx = bearing.offset_x;
        point_y = (uint16)scene_point(idx)->pos.vy;
        point.vz = bearing.offset_z;
        point.vy = point_y;
        sel_point = &point;
    }
    else
    {
        /* only the produced x and z halfwords are consumed */
        sel_point = &bearing.pos;
    }
    level_set_actor_property(owner, turn_property_id, level_relative_bearing(owner, sel_point, &angle));
    level_set_actor_property(owner, angle_property_id, angle);
    return command + 4;
}

const uint32 *level_anim_store_secondary(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, secondary_anim;
    FUNCTION_MARKER(0x8005BFAC, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, ((uint16)command[0]), owner);
    secondary_anim = (sint16)registered_actor_slot(owner)->streams[1].anim;
    level_set_actor_property(owner, property_id, secondary_anim);
    return command + 1;
}

const uint32 *level_anim_probe_step(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, probe_flags, step;
    FUNCTION_MARKER(0x8005C000, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, ((uint8)command[0]), owner);
    probe_flags = (sint16)level_anim_operand(2, flags, ((uint8)(command[0] >> 8)), owner);
    step = level_anim_operand(3, flags, command[1], owner);
    level_set_actor_property(owner, property_id, level_probe_actor_step(owner, probe_flags, step));
    return command + 2;
}

const uint32 *level_anim_set_target_actions(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 target, action_mask, action_flags;
    FUNCTION_MARKER(0x8005C0AC, "LEVEL.BIN");
    target = animation_actor(level_anim_operand(1, flags, command[1], owner));
    if (target)
    {
        action_mask = level_anim_operand(2, flags, command[2], owner);
        action_flags = registered_actor_slot(target)->action_flags;
        registered_actor_slot(target)->action_flags = action_flags | action_mask;
    }
    return command + 3;
}

const uint32 *level_anim_set_target_frame_flags(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 target, frame_mask, frame_flags;
    FUNCTION_MARKER(0x8005C130, "LEVEL.BIN");
    target = animation_actor(level_anim_operand(1, flags, command[1], owner));
    if (target)
    {
        frame_mask = level_anim_operand(2, flags, command[2], owner);
        frame_flags = registered_actor_slot(target)->frame_flags;
        registered_actor_slot(target)->frame_flags = frame_flags | frame_mask;
    }
    return command + 3;
}

const uint32 *level_anim_set_tint(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x8005C1B4, "LEVEL.BIN");
    MODEL_INSTANCE *model = &registered_actor_slot(owner)->playback;
    if (model->present)
    {
        model->tint = level_anim_operand(1, flags, ((uint8)command[0]), owner);
    }
    return command + 1;
}

const uint32 *level_restore_script_transform(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 mode, x, z, angle, angle_property_id;
    FUNCTION_MARKER(0x8005C268, "LEVEL.BIN");
    mode = (uint8)(command[0] >> 8);
    if (mode < 2)
    {
        x = registered_actor_slot(owner)->script_pos.x;
        z = registered_actor_slot(owner)->script_pos.z;
        registered_actor_slot(owner)->motion.pos.wrap.x = x << 16;
        registered_actor_slot(owner)->motion.pos.wrap.z = z << 16;
    }
    if (!mode || mode == 2)
    {
        angle = registered_actor_slot(owner)->script_rot.y;
        registered_actor_slot(owner)->motion.rot.wrap.y = angle << 16;
        angle_property_id = level_anim_operand(1, flags, ((uint8)command[0]), owner);
        angle = registered_actor_slot(owner)->motion.rot.wrap.y;
        level_set_actor_property(owner, angle_property_id, angle);
    }
    return command + 1;
}

const uint32 *level_anim_test_model_entry(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 operand, property_id, *property_slot, clip_idx;
    FUNCTION_MARKER(0x8005C300, "LEVEL.BIN");
    operand = command[1];
    const MODEL_CLIP_SET *clips = registered_actor_slot(owner)->playback.clips;
    property_id = level_anim_operand(1, flags, operand, owner);
    property_slot = level_actor_property_slot(property_id, owner);
    clip_idx = level_anim_operand(2, flags, command[2], owner);
    *property_slot = clips && clip_idx < clips->count && clips->entries[clip_idx];
    return command + 3;
}

const uint32 *level_anim_pos_relative_to_target(uint32 owner, const uint32 *command, uint32 flags)
{
    SVECTOR dir, offset;
    uint32 distance, target, placement_args, lateral, yaw_property_id, mode, yaw, forward_x, forward_z, target_yaw, offset_x, offset_z, target_x, target_z, product;
    uint32 x, y, z;
    sint32 target_component, owner_component;
    FUNCTION_MARKER(0x8005C398, "LEVEL.BIN");
    distance = level_anim_operand(2, flags, ((uint16)command[0]), owner);
    target = animation_actor(level_anim_operand(1, flags, command[1], owner));
    placement_args = command[2];
    lateral = level_anim_operand(3, flags, placement_args & 0xFFFF, owner);
    yaw_property_id = level_anim_operand(4, flags, placement_args >> 16 & 0xFFF, owner);
    mode = level_anim_operand(5, flags, placement_args >> 28, owner);
    if (!target)
        return command + 3;
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = 0;
    offset.pad = 0;
    if (!mode)
    {
        target_component = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.x >> 16));
        owner_component = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        dir.vy = 0;
        dir.vx = target_component - owner_component;
        target_component = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.z >> 16));
        owner_component = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        dir.vz = target_component - owner_component;
        slot_normalize(&dir);
        yaw = ratan2(dir.vx, dir.vz);
        yaw <<= 16;
        level_set_actor_property(owner, yaw_property_id, yaw);
        registered_actor_slot(owner)->motion.rot.wrap.y = yaw;
    }
    else if (mode & 1)
    {
        forward_x = ((uint16)registered_actor_slot(target)->matrix.m[0][2]);
        dir.vy = 0;
        dir.vx = forward_x;
        forward_z = ((uint16)registered_actor_slot(target)->matrix.m[2][2]);
        dir.vz = forward_z;
        target_yaw = registered_actor_slot(target)->motion.rot.wrap.y;
        level_set_actor_property(owner, yaw_property_id, target_yaw);
        target_yaw = registered_actor_slot(target)->motion.rot.wrap.y;
        registered_actor_slot(owner)->motion.rot.wrap.y = target_yaw;
    }
    else
    {
        return command + 3;
    }
    if ((uint16)lateral)
    {
        offset.vx = lateral;
        SetRotMatrix(&registered_actor_slot(target)->matrix);
        SetTransMatrix(&registered_actor_slot(target)->matrix);
        xport_gte_write_data(0, (uint16)offset.vx);
        xport_gte_write_data(1, 0);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        offset.vx = x;
        offset.vy = y;
        offset.vz = z;
        xport_gte_read_control(31);
        product = -dir.vx * distance;
        offset_x = offset.vx;
        registered_actor_slot(owner)->motion.pos.wrap.x = ((product >> 12) + offset_x) << 16;
        product = -dir.vz * distance;
        offset_z = offset.vz;
        registered_actor_slot(owner)->motion.pos.wrap.z = ((product >> 12) + offset_z) << 16;
    }
    else
    {
        product = -dir.vx * distance;
        target_x = registered_actor_slot(target)->motion.pos.wrap.x;
        registered_actor_slot(owner)->motion.pos.wrap.x = target_x + ((product >> 12) << 16);
        product = -dir.vz * distance;
        target_z = registered_actor_slot(target)->motion.pos.wrap.z;
        registered_actor_slot(owner)->motion.pos.wrap.z = target_z + ((product >> 12) << 16);
    }
    return command + 3;
}

const uint32 *level_anim_send_target_event(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 target;
    FUNCTION_MARKER(0x8005C698, "LEVEL.BIN");
    target = animation_actor(level_anim_operand(2, flags, command[1], owner));
    if (target)
        level_send_direct_message(target, 0, level_anim_operand(1, flags, ((uint16)command[0]), owner));
    return command + 2;
}

const uint32 *level_anim_create_voice_actor(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 point_idx, kind, pitch, pitch_variation, volume, volume_variation, identifier;
    SCENE_DESCRIPTOR *sel_link;
    uint32 created, candidate, action_flags, link_idx;
    FUNCTION_MARKER(0x8005C710, "LEVEL.BIN");
    point_idx = level_anim_operand(1, flags, command[1], owner);
    kind = level_anim_operand(2, flags, command[2], owner);
    pitch = level_anim_operand(3, flags, command[3], owner);
    pitch_variation = level_anim_operand(4, flags, command[4], owner);
    volume = level_anim_operand(5, flags, command[5], owner);
    volume_variation = level_anim_operand(6, flags, command[6], owner);
    identifier = level_anim_operand(7, flags, command[7], owner);
    if ((sint32)actors.voice_rec >= 0)
        return command + 8;
    if (identifier == 0xFFFFFFFF)
    {
        const SCENE_MATERIAL *material = registered_actor_slot(owner)->playback.material;
        identifier = material ? material->sound_bank : 0;
    }
    created = level_create_voice_actor(kind, (sint32)((sint8)identifier), 10, 0, volume, volume_variation, pitch, pitch_variation, point_idx);
    if (!created)
        return command + 8;
    actors.voice_rec = point_idx;
    level_insert_after_cameras(created);
    candidate = actor_id(actors.head);
    actors.voice_actor = created;
    while (candidate)
    {
        if (registered_actor_slot(candidate)->kind == 0x1402 && !(registered_actor_slot(candidate)->flags & 0x20080000) && candidate != owner)
        {
            action_flags = registered_actor_slot(candidate)->action_flags;
            registered_actor_slot(candidate)->action_flags = action_flags | 0x100;
        }
        candidate = actor_id(registered_actor_slot(candidate)->next);
    }
    candidate = actor_id(actors.head);
    link_idx = scene_point(point_idx)->link;
    sel_link = (link_idx == 0xFFFFFFFF ? &level_scene.unlinked_voice : scene_desc(link_idx));
    while (candidate)
    {
        if (registered_actor_slot(candidate)->desc == sel_link)
            level_send_without_receiver(0x2B, candidate, 0, 0);
        candidate = actor_id(registered_actor_slot(candidate)->next);
    }
    return command + 8;
}

const uint32 *level_anim_or_property(uint32 object, const uint32 *command, uint32 flags)
{
    uint32 property_id;
    FUNCTION_MARKER(0x80059E40, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, command[1], object);
    level_or_actor_property(object, property_id, level_anim_operand(2, flags, command[2], object));
    return command + 3;
}

const uint32 *level_set_angular_vel(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 angular_vel;
    FUNCTION_MARKER(0x800599E4, "LEVEL.BIN");
    angular_vel = command[1];
    angular_vel = level_anim_operand(1, flags, angular_vel, owner);
    registered_actor_slot(owner)->motion.angular_vel.wrap.x = angular_vel;
    angular_vel = command[2];
    angular_vel = level_anim_operand(2, flags, angular_vel, owner);
    registered_actor_slot(owner)->motion.angular_vel.wrap.y = angular_vel;
    angular_vel = command[3];
    angular_vel = level_anim_operand(3, flags, angular_vel, owner);
    registered_actor_slot(owner)->motion.angular_vel.wrap.z = angular_vel;
    return command + 4;
}

const uint32 *level_anim_start_secondary(uint32 owner, const uint32 *command, uint32 flags)
{
    sint32 secondary_anim, anim_idx;
    FUNCTION_MARKER(0x8005BF2C, "LEVEL.BIN");
    secondary_anim = (sint16)registered_actor_slot(owner)->streams[1].anim;
    anim_idx = (sint16)command[0];
    if (secondary_anim != anim_idx)
    {
        level_start_anim_stream(owner, (sint32)((sint16)level_anim_operand(1, flags, anim_idx, owner)), 0, 1);
    }
    return command + 1;
}

const uint32 *level_anim_stop_secondary(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x8005BF94, "LEVEL.BIN");
    registered_actor_slot(owner)->streams[1].anim = 0xFFFF;
    registered_actor_slot(owner)->streams[1].threshold = 0xFFFF;
    registered_actor_slot(owner)->streams[1].desc = 0;
    return command + 1;
}

const uint32 *level_anim_return(const uint32 *command)
{
    ANIMATION_STREAM *stream;
    uint32 depth;
    const uint32 *target;
    FUNCTION_MARKER(0x8005BD70, "LEVEL.BIN");
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    depth = stream->depth - 1;
    stream->depth = (uint16)depth;
    if ((sint16)depth < 0)
    {
        stream->depth = (uint16)0;
        return command + 1;
    }
    depth = (sint16)depth;
    target = stream->calls[depth].resume;
    stream->cursor = target;
    return target;
}

const uint32 *level_anim_call(uint32 owner, const uint32 *command, uint32 flags)
{
    ANIMATION_STREAM *stream;
    ANIMATION_CALL *frame;
    uint32 depth, idx;
    const SCENE_MATERIAL *material;
    const MODEL_ANIMATION *target;
    FUNCTION_MARKER(0x8005BC74, "LEVEL.BIN");
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    depth = stream->depth + 1;
    stream->depth = (uint16)depth;
    if ((sint16)depth < 6)
    {
        idx = level_anim_operand(1, flags, ((uint16)command[0]), owner);
        stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
        depth = (sint16)stream->depth;
        frame = &stream->calls[depth - 1];
        material = registered_actor_slot(owner)->playback.material;
        if (idx >= material->anim_count)
            runtime_error("Invalid animation call", idx);
        target = &material->anims[idx];
        frame->resume = command + 1;
        frame->caller = anim_command.desc->commands;
        frame->base = target->commands;
        frame->len = target->len;
        stream->cursor = target->commands;
        return target->commands;
    }
    level_fatal_gradient(5, 0x140);
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    stream->depth = (uint16)5;
    return command + 1;
}

const uint32 *level_anim_roll_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 random, missed = 0, property_id, low, high, width, rolled_property;
    FUNCTION_MARKER(0x8005959C, "LEVEL.BIN");
    random = random_next();
    random = (sint32)random % 100;
    if ((sint32)level_anim_operand(4, flags, ((uint8)(command[0] >> 8)), owner) < (sint32)random)
    {
        missed = level_anim_operand(4, flags, ((uint8)(command[0] >> 8)), owner) != 0;
    }
    if (missed)
    {
        property_id = level_anim_operand(1, flags, ((uint8)command[0]), owner);
        rolled_property = 0xFFFFFFFF;
    }
    else
    {
        low = level_anim_operand(2, flags, ((uint32)(sint32)(sint16)command[1]), owner);
        high = level_anim_operand(3, flags, ((uint32)(sint32)(sint16)(command[1] >> 16)), owner);
        property_id = level_anim_operand(1, flags, ((uint8)command[0]), owner);
        random = random_next();
        width = high - low + 1;
        if (!width || width == 0xFFFFFFFF && random == 0x80000000)
            runtime_error("Original random range division BREAK", 0x8005959C);
        rolled_property = low + (sint32)random % (sint32)width;
    }
    level_set_actor_property(owner, property_id, rolled_property);
    return command + 2;
}

const uint32 *level_set_vel(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 speed, vel_y, vel_x;
    FUNCTION_MARKER(0x80058734, "LEVEL.BIN");
    if (!(command[0] & 4))
    {
        speed = command[1];
        speed = level_anim_operand(1, flags, speed, owner);
        registered_actor_slot(owner)->motion.speed = speed;
    }
    if (!(command[0] & 8))
    {
        vel_y = command[2];
        vel_y = level_anim_operand(2, flags, vel_y, owner);
        registered_actor_slot(owner)->motion.vel.wrap.y = vel_y;
    }
    if (command[0] & 2)
        return command + 3;
    if (!(command[0] & 0x10))
    {
        vel_x = command[3];
        vel_x = level_anim_operand(3, flags, vel_x, owner);
        registered_actor_slot(owner)->motion.vel.wrap.x = vel_x;
    }
    return command + 4;
}

const uint32 *level_anim_assign_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, new_property;
    FUNCTION_MARKER(0x800590B4, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, ((uint16)command[0]), owner);
    new_property = command[1];
    new_property = level_anim_operand(2, flags, new_property, owner);
    level_set_actor_property(owner, property_id, new_property);
    return command + 2;
}

const uint32 *level_anim_wait(uint32 owner, const uint32 *command, uint32 flags)
{
    ANIMATION_STREAM *stream;
    uint32 delay;
    FUNCTION_MARKER(0x80059218, "LEVEL.BIN");
    delay = (uint16)command[0];
    delay = level_anim_operand(1, flags, delay, owner);
    delay -= 1;
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    stream->countdown = (uint16)delay;
    anim_command.stop = 1;
    return command + 1;
}

const uint32 *level_anim_set_actor_bits(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 roles, set_mask;
    ACTOR_SLOT *actor;
    FUNCTION_MARKER(0x80058F84, "LEVEL.BIN");
    roles = (uint8)command[0];
    set_mask = command[1];
    set_mask = level_anim_operand(1, flags, set_mask, owner);
    actor = registered_actor_slot(owner);
    if (roles)
        actor->roles |= set_mask;
    else
        actor->flags |= set_mask;
    return command + 2;
}

const uint32 *level_anim_set_blend(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 blend;
    FUNCTION_MARKER(0x800594AC, "LEVEL.BIN");
    if (owner)
    {
        blend = (uint8)command[0];
        blend = level_anim_operand(1, flags, blend, owner);
        level_set_model_blend(&registered_actor_slot(owner)->playback, blend);
    }
    return command + 1;
}

const uint32 *level_anim_play_clip(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80057D9C, "LEVEL.BIN");
    return anim_play_clip(owner, command, 0);
}

const uint32 *level_anim_branch(uint32 owner, const uint32 *command, uint32 flags)
{
    ANIMATION_STREAM *stream;
    const uint32 *command_base;
    uint32 lhs, rhs, condition, true_offset, false_offset, branch_offset;
    sint32 depth;
    FUNCTION_MARKER(0x80059C88, "LEVEL.BIN");
    lhs = level_anim_operand(1, flags, command[1], owner);
    condition = (uint16)command[0];
    rhs = level_anim_operand(3, flags, command[2], owner);
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    true_offset = (uint16)command[3];
    depth = (sint16)stream->depth;
    false_offset = (uint16)(command[3] >> 16);
    if (depth)
        command_base = stream->calls[depth - 1].base;
    else
    {
        command_base = stream->desc->commands;
    }
    switch ((sint16)condition)
    {
        case 1:
            branch_offset = lhs == rhs ? true_offset : false_offset;
            break;
        case 2:
            branch_offset = (sint32)rhs < (sint32)lhs ? true_offset : false_offset;
            break;
        case 3:
            branch_offset = (sint32)lhs < (sint32)rhs ? true_offset : false_offset;
            break;
        case 4:
            branch_offset = lhs != rhs ? true_offset : false_offset;
            break;
        default:
            return command;
    }
    return command_base + (sint16)branch_offset;
}

uint32 level_anim_operand(uint32 operand_idx, uint32 flags, uint32 operand, uint32 owner)
{
    FUNCTION_MARKER(0x8005D148, "LEVEL.BIN");
    if (flags & 1U << (operand_idx - 1 & 31))
        return level_actor_property(operand, owner);
    return operand;
}

uint32 level_step_anim_command(const uint32 **cursor, uint32 owner, uint32 mode, uint32 layer)
{
    const MODEL_ANIMATION *desc;
    const uint32 *instruction, *next;
    uint32 word;
    FUNCTION_MARKER(0x8005D18C, "LEVEL.BIN");
    anim_command.playback = &registered_actor_slot(owner)->playback;
    anim_command.owner = owner;
    anim_command.stop = 0;
    anim_command.mode = mode;
    desc = registered_actor_slot(owner)->streams[layer].desc;
    anim_command.layer = layer;
    anim_command.desc = desc;
    instruction = *cursor;
    word = *instruction;
    next = execute_anim_command(word >> 24, owner, instruction, word >> 16 & 0xFF, 0);
    *cursor = next;
    return anim_command.stop;
}

const uint32 *level_anim_play_sound(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 pitch, pitch_variation, volume, volume_variation, bank, sound_flags, special;
    uint32 quarter, left, right;
    sint32 sound, voice;
    FUNCTION_MARKER(0x80058420, "LEVEL.BIN");
    sound = level_anim_operand(1, flags, ((uint8)command[0]), owner);
    pitch = level_anim_operand(2, flags, command[1], owner);
    pitch_variation = level_anim_operand(3, flags, command[2], owner);
    volume = level_anim_operand(4, flags, command[3], owner);
    volume_variation = level_anim_operand(5, flags, command[4], owner);
    bank = level_anim_operand(6, flags, command[5], owner);
    if (anim_command.mode || sound < 0)
        return command + 6;
    sound_flags = (uint8)(command[0] >> 8);
    special = (sound_flags & 0x20) != 0;
    if (!(sound_flags & 3))
    {
        if (bank == 0xFFFFFFFF)
        {
            const SCENE_MATERIAL *material = registered_actor_slot(owner)->playback.material;
            bank = material ? material->sound_bank : 0;
        }
        voice = level_play_voice((uint32)(sint32)(sint16)bank, sound, owner, volume, volume_variation, pitch, pitch_variation, 0, special, 0, 0);
        registered_actor_slot(owner)->voice_channel = voice;
        return command + 6;
    }
    voice = level_play_voice(0, sound, owner, volume, volume_variation, pitch, pitch_variation, 0, special, 0, 0);
    if (voice < 0)
        return command + 6;
    quarter = (sint32)volume >> 2;
    if (((uint8)(command[0] >> 8)) & 2)
    {
        left = 0;
        if (quarter)
        {
            left = (random_next() * quarter) >> 15;
        }
        right = 0;
        if (quarter)
        {
            right = (random_next() * quarter) >> 15;
        }
    }
    else
    {
        left = quarter;
        right = quarter;
    }
    if (!level_parameters.effects_volume)
    {
        left = 0;
        right = 0;
    }
    else if ((uint32)level_parameters.effects_volume == 1)
    {
        left = ((sint16)left) >> 1;
        right = ((sint16)right) >> 1;
    }
    else if ((uint32)level_parameters.effects_volume == 3)
    {
        left <<= 1;
        right <<= 1;
    }
    if ((sint16)left > 0x3FFF)
        left = 0x3FFF;
    if ((sint16)right > 0x3FFF)
        right = 0x3FFF;
    /* original SDK masks bit fifteen after the caller's signed clamps */
    SpuSetVoiceVolume(voice, (sint16)(left & 0x7FFF), (sint16)(right & 0x7FFF));
    return command + 6;
}

const uint32 *level_anim_force_switch(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 anim_idx, layer;
    FUNCTION_MARKER(0x80059500, "LEVEL.BIN");
    anim_idx = (uint16)command[0];
    anim_idx = level_anim_operand(1, flags, anim_idx, owner);
    if (!level_start_anim_stream(owner, ((sint16)anim_idx), 1, anim_command.layer))
        return command + 1;
    layer = anim_command.layer;
    return registered_actor_slot(owner)->streams[layer].cursor;
}

const uint32 *level_anim_jump(const uint32 *command)
{
    ANIMATION_STREAM *stream;
    const uint32 *command_base, *target;
    uint32 idx;
    sint32 depth;
    FUNCTION_MARKER(0x8005898C, "LEVEL.BIN");
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    depth = (sint16)stream->depth;
    if (depth)
        command_base = stream->calls[depth - 1].base;
    else
    {
        command_base = stream->desc->commands;
    }
    idx = (uint16)command[0];
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    target = command_base + idx;
    stream->cursor = target;
    return target;
}

const uint32 *level_anim_add(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, *property_slot, operand, prev_property;
    FUNCTION_MARKER(0x80059F38, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, command[1], owner);
    property_slot = level_actor_property_slot(property_id, owner);
    operand = level_anim_operand(2, flags, command[2], owner);
    prev_property = *property_slot;
    *property_slot = prev_property + operand;
    return command + 3;
}

const uint32 *level_anim_jump_alternate(const uint32 *command)
{
    ANIMATION_STREAM *stream;
    const uint32 *command_base, *target;
    uint32 idx;
    sint32 depth;
    FUNCTION_MARKER(0x80059C2C, "LEVEL.BIN");
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    depth = (sint16)stream->depth;
    if (depth)
        command_base = stream->calls[depth - 1].base;
    else
    {
        command_base = stream->desc->commands;
    }
    idx = (uint16)command[0];
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    target = command_base + idx;
    stream->cursor = target;
    return target;
}

const uint32 *level_anim_switch(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 anim_idx, layer;
    FUNCTION_MARKER(0x800589E8, "LEVEL.BIN");
    anim_idx = (uint16)command[0];
    anim_idx = level_anim_operand(1, flags, anim_idx, owner);
    if (!level_start_anim_stream(owner, (sint32)((sint16)anim_idx), 0, anim_command.layer))
        return command + 1;
    layer = anim_command.layer;
    return registered_actor_slot(owner)->streams[layer].cursor;
}

const uint32 *level_anim_send_message(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x8005C210, "LEVEL.BIN");
    level_send_without_receiver(level_anim_operand(1, flags, ((uint16)command[0]), owner), owner, 0, 0);
    return command + 1;
}
