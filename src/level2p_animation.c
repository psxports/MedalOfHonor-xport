#include "level2p_animation.h"

#include "actors.h"
#include "animation.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "level2p_actors.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_match.h"
#include "level2p_messages.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "level2p_scene.h"
#include "models.h"

static void multiplayer_anim_hook(void);

const uint32 *multiplayer_anim_retain_cursor(const uint32 *command)
{
    FUNCTION_MARKER(0x800564C0, "LEVEL2P.BIN");
    return command;
}

const uint32 *multiplayer_turn_actor_around(uint32 owner, const uint32 *command)
{
    uint32 angle, prev;
    FUNCTION_MARKER(0x800564C8, "LEVEL2P.BIN");
    angle = registered_actor_slot(owner)->motion.rot.wrap.y;
    prev = registered_actor_slot(owner)->motion.dir;
    registered_actor_slot(owner)->motion.rot.wrap.y = angle + 0x08000000;
    registered_actor_slot(owner)->motion.prev_dir = prev;
    return command + 1;
}

const uint32 *multiplayer_anim_retain_cursor_alternate(const uint32 *command)
{
    FUNCTION_MARKER(0x800564E8, "LEVEL2P.BIN");
    return command;
}

const uint32 *multiplayer_anim_jump(const uint32 *command)
{
    ANIMATION_STREAM *stream;
    const uint32 *command_base, *target;
    uint32 idx;
    sint32 depth;
    FUNCTION_MARKER(0x800563C8, "LEVEL2P.BIN");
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

const uint32 *multiplayer_anim_skip_word(const uint32 *command)
{
    FUNCTION_MARKER(0x800569B8, "LEVEL2P.BIN");
    return command + 1;
}

const uint32 *multiplayer_anim_clear_button_history(const uint32 *command)
{
    FUNCTION_MARKER(0x800572C0, "LEVEL2P.BIN");
    level_input.ports[0].prev_buttons = 0;
    level_input.ports[1].prev_buttons = 0;
    return command + 1;
}

const uint32 *multiplayer_anim_jump_alternate(const uint32 *command)
{
    ANIMATION_STREAM *stream;
    const uint32 *command_base, *target;
    uint32 idx;
    sint32 depth;
    FUNCTION_MARKER(0x80057668, "LEVEL2P.BIN");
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

const uint32 *multiplayer_anim_skip_three_words(const uint32 *command)
{
    FUNCTION_MARKER(0x8005796C, "LEVEL2P.BIN");
    return command + 3;
}

const uint32 *multiplayer_anim_return(const uint32 *command)
{
    ANIMATION_STREAM *stream;
    uint32 resume_depth;
    const uint32 *target;
    sint32 depth;
    FUNCTION_MARKER(0x80059808, "LEVEL2P.BIN");
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    resume_depth = stream->depth;
    resume_depth -= 1;
    stream->depth = (uint16)resume_depth;
    depth = (sint16)resume_depth;
    if (depth < 0)
    {
        stream->depth = (uint16)0;
        return command + 1;
    }
    target = stream->calls[depth].resume;
    stream->cursor = target;
    return target;
}

const uint32 *multiplayer_anim_stop_secondary(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80059A2C, "LEVEL2P.BIN");
    registered_actor_slot(owner)->streams[1].anim = 0xFFFF;
    registered_actor_slot(owner)->streams[1].threshold = 0xFFFF;
    registered_actor_slot(owner)->streams[1].desc = 0;
    return command + 1;
}

const uint32 *multiplayer_anim_retain_voice_cursor(const uint32 *command)
{
    FUNCTION_MARKER(0x8005A1A8, "LEVEL2P.BIN");
    return command;
}

const uint32 *multiplayer_anim_null_cursor(void)
{
    FUNCTION_MARKER(0x8005A1B0, "LEVEL2P.BIN");
    return 0;
}

const uint32 *multiplayer_anim_play_clip(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x800557D8, "LEVEL2P.BIN");
    return anim_play_clip(owner, command, 1);
}

static void command_mask_update(uint32 owner, const uint32 *command, uint32 flags, uint32 mask_idx, uint32 set)
{
    ANIMATION_STREAM *stream;
    uint32 mask, prev_mask;
    mask = multiplayer_anim_operand(1, flags, command[1], owner);
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    prev_mask = stream->masks[mask_idx];
    stream->masks[mask_idx] = set ? prev_mask | mask : prev_mask & ~mask;
}

const uint32 *multiplayer_anim_select_mask(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 mask_selector, selected_mask_idx, mask_idx;
    FUNCTION_MARKER(0x80055B0C, "LEVEL2P.BIN");
    mask_selector = (uint8)command[0];
    if (mask_selector >= 5)
        return command + 2;
    selected_mask_idx = mask_selector ? mask_selector - 1 : 0;
    command_mask_update(owner, command, flags, selected_mask_idx, mask_selector != 0);
    for (mask_idx = 0; mask_idx < 4; ++mask_idx)
    {
        if (mask_idx != selected_mask_idx)
            command_mask_update(owner, command, flags, mask_idx, 0);
    }
    return command + 2;
}

const uint32 *multiplayer_anim_play_sound(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 pitch, pitch_variation, volume, volume_variation, bank, sound_flags, special;
    uint32 quarter, left, right;
    sint32 sound, voice;
    FUNCTION_MARKER(0x80055E5C, "LEVEL2P.BIN");
    sound = multiplayer_anim_operand(1, flags, ((uint8)command[0]), owner);
    pitch = multiplayer_anim_operand(2, flags, command[1], owner);
    pitch_variation = multiplayer_anim_operand(3, flags, command[2], owner);
    volume = multiplayer_anim_operand(4, flags, command[3], owner);
    volume_variation = multiplayer_anim_operand(5, flags, command[4], owner);
    bank = multiplayer_anim_operand(6, flags, command[5], owner);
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
        voice = multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, volume, volume_variation, pitch, pitch_variation, 0, special, 0, 0);
        registered_actor_slot(owner)->voice_channel = voice;
        return command + 6;
    }
    voice = multiplayer_play_voice(0, sound, owner, volume, volume_variation, pitch, pitch_variation, 0, special, 0, 0);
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

const uint32 *multiplayer_set_acceleration(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 acceleration;
    FUNCTION_MARKER(0x80056128, "LEVEL2P.BIN");
    acceleration = command[1];
    acceleration = multiplayer_anim_operand(1, flags, acceleration, owner);
    registered_actor_slot(owner)->motion.acceleration = acceleration;
    return command + 2;
}

const uint32 *multiplayer_set_vel(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 speed, vel_y, vel_x;
    FUNCTION_MARKER(0x80056170, "LEVEL2P.BIN");
    if (!(command[0] & 4))
    {
        speed = command[1];
        speed = multiplayer_anim_operand(1, flags, speed, owner);
        registered_actor_slot(owner)->motion.speed = speed;
    }
    if (!(command[0] & 8))
    {
        vel_y = command[2];
        vel_y = multiplayer_anim_operand(2, flags, vel_y, owner);
        registered_actor_slot(owner)->motion.vel.wrap.y = vel_y;
    }
    if (command[0] & 2)
        return command + 3;
    if (!(command[0] & 16))
    {
        vel_x = command[3];
        vel_x = multiplayer_anim_operand(3, flags, vel_x, owner);
        registered_actor_slot(owner)->motion.vel.wrap.x = vel_x;
    }
    return command + 4;
}

const uint32 *multiplayer_add_vel(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 delta_y, speed_delta, vel_y, speed, speed_limit;
    FUNCTION_MARKER(0x80056238, "LEVEL2P.BIN");
    if (!(command[0] & 2))
        return command + 4;
    delta_y = command[2];
    delta_y = multiplayer_anim_operand(2, flags, delta_y, owner);
    vel_y = registered_actor_slot(owner)->motion.vel.wrap.y;
    registered_actor_slot(owner)->motion.vel.wrap.y = vel_y + delta_y;
    speed_delta = command[1];
    speed_delta = multiplayer_anim_operand(1, flags, speed_delta, owner);
    speed = registered_actor_slot(owner)->motion.speed;
    speed_limit = registered_actor_slot(owner)->motion.speed_limit;
    speed += speed_delta;
    if (speed_limit && (sint32)speed >= (sint32)speed_limit)
        speed = speed_limit;
    registered_actor_slot(owner)->motion.speed = speed;
    return command + 3;
}

const uint32 *multiplayer_anim_move_xy(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 subtract = 0, dx, dy, pos_x, pos_y;
    FUNCTION_MARKER(0x800562F0, "LEVEL2P.BIN");
    if (!(command[0] & 2))
        return command + 4;
    if (command[0] & 1)
        subtract = (sint32)registered_actor_slot(owner)->motion.dir < 0;
    dx = command[1];
    dx = multiplayer_anim_operand(1, flags, dx, owner);
    pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    registered_actor_slot(owner)->motion.pos.wrap.x = subtract ? pos_x - dx : pos_x + dx;
    dy = command[2];
    dy = multiplayer_anim_operand(2, flags, dy, owner);
    pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
    registered_actor_slot(owner)->motion.pos.wrap.y = pos_y + dy;
    return command + 3;
}

const uint32 *multiplayer_anim_switch(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 anim_idx, layer;
    FUNCTION_MARKER(0x80056424, "LEVEL2P.BIN");
    anim_idx = (uint16)command[0];
    anim_idx = multiplayer_anim_operand(1, flags, anim_idx, owner);
    if (!multiplayer_start_anim_stream(owner, (uint32)(sint32)(sint16)anim_idx, 0, anim_command.layer))
        return command + 1;
    layer = anim_command.layer;
    return registered_actor_slot(owner)->streams[layer].cursor;
}

const uint32 *multiplayer_anim_configure_shapes(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 shape_kind = 0, radius = 0, power = 0, shape_mask, actor_flags;
    FUNCTION_MARKER(0x800564F0, "LEVEL2P.BIN");
    if (command[0] & 2)
        shape_kind = 0xFFFFFFFF;
    else
    {
        if (command[0] & 1)
        {
            shape_kind = multiplayer_anim_operand(2, flags, command[2], owner);
        }
    }
    if (command[0] & 8)
        radius = 0xFFFFFFFF;
    else if (command[0] & 4)
    {
        radius = multiplayer_anim_operand(3, flags, command[3], owner);
    }
    if (command[0] & 32)
        power = 0xFFFFFFFF;
    else if (command[0] & 16)
    {
        power = multiplayer_anim_operand(4, flags, command[4], owner);
    }
    shape_mask = command[1];
    shape_mask = multiplayer_anim_operand(1, flags, shape_mask, owner);
    multiplayer_configure_hit_shapes(owner, shape_mask, shape_kind, radius, power << 16);
    if (registered_actor_slot(owner)->kind == 1)
    {
        if (shape_kind == 9 || shape_kind == 5 || shape_kind == 6)
            multiplayer_mark_attack(owner);
        else
        {
            actor_flags = registered_actor_slot(owner)->flags;
            registered_actor_slot(owner)->flags = actor_flags & 0xEFFFFFFF;
        }
    }
    return command + 5;
}

const uint32 *multiplayer_anim_set_actor_bits(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 roles, set_mask;
    ACTOR_SLOT *actor;
    FUNCTION_MARKER(0x800569C0, "LEVEL2P.BIN");
    roles = (uint8)command[0];
    set_mask = command[1];
    set_mask = multiplayer_anim_operand(1, flags, set_mask, owner);
    actor = registered_actor_slot(owner);
    if (roles)
        actor->roles |= set_mask;
    else
        actor->flags |= set_mask;
    return command + 2;
}

const uint32 *multiplayer_anim_clear_actor_bits(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 roles, clear_mask;
    ACTOR_SLOT *actor;
    FUNCTION_MARKER(0x80056A44, "LEVEL2P.BIN");
    roles = (uint8)command[0];
    clear_mask = command[1];
    clear_mask = multiplayer_anim_operand(1, flags, clear_mask, owner);
    actor = registered_actor_slot(owner);
    if (roles)
        actor->roles &= ~clear_mask;
    else
        actor->flags &= ~clear_mask;
    return command + 2;
}

const uint32 *multiplayer_anim_clear_grounded(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80056AC8, "LEVEL2P.BIN");
    multiplayer_clear_grounded(owner);
    return command + 1;
}

const uint32 *multiplayer_anim_assign_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 new_property, property_id;
    FUNCTION_MARKER(0x80056AF0, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, ((uint16)command[0]), owner);
    new_property = command[1];
    new_property = multiplayer_anim_operand(2, flags, new_property, owner);
    multiplayer_set_actor_property(owner, property_id, new_property);
    return command + 2;
}

const uint32 *multiplayer_anim_set_choice_threshold(uint32 owner, const uint32 *command, uint32 flags)
{
    const SCENE_MATERIAL *material;
    uint32 idx, threshold;
    FUNCTION_MARKER(0x80056B68, "LEVEL2P.BIN");
    if (registered_actor_slot(owner)->playback.material)
    {
        idx = multiplayer_anim_operand(1, flags, command[1], owner);
        threshold = (uint16)command[0];
        threshold = multiplayer_anim_operand(2, flags, threshold, owner);
        material = registered_actor_slot(owner)->playback.material;
        if (idx >= material->anim_count)
            runtime_error("Invalid animation choice", idx);
        material->anims[idx].threshold = (uint16)threshold;
    }
    return command + 2;
}

const uint32 *multiplayer_anim_spawn_actor(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 actor_type, spawned;
    FUNCTION_MARKER(0x80056C00, "LEVEL2P.BIN");
    actor_type = (uint8)command[0];
    actor_type = multiplayer_anim_operand(1, flags, actor_type, owner);
    spawned = multiplayer_start_typed_actor(actor_type, 0);
    if (spawned)
        multiplayer_insert_after_cameras(spawned);
    return command + 2;
}

const uint32 *multiplayer_anim_wait(uint32 owner, const uint32 *command, uint32 flags)
{
    ANIMATION_STREAM *stream;
    uint32 delay;
    FUNCTION_MARKER(0x80056C54, "LEVEL2P.BIN");
    delay = (uint16)command[0];
    delay = multiplayer_anim_operand(1, flags, delay, owner);
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    stream->countdown = (uint16)(delay - 1);
    anim_command.stop = 1;
    return command + 1;
}

const uint32 *multiplayer_anim_remove_actor(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80056CA8, "LEVEL2P.BIN");
    multiplayer_remove_actor(owner);
    anim_command.stop = 1;
    return command + 1;
}

static const uint32 *command_halfword_triplet(uint32 owner, const uint32 *command, uint32 flags, uint32 vector_idx)
{
    uint32 component, idx;
    uint16 *components;
    idx = multiplayer_anim_operand(1, flags, ((uint16)command[0]), owner);
    component = command[1];
    component = multiplayer_anim_operand(2, flags, component, owner);
    if (idx >= 3)
        runtime_error("Invalid animation vector pair", idx);
    components = registered_actor_slot(owner)->anim_vectors.pairs[idx][vector_idx];
    components[0] = (uint16)component;
    component = command[2];
    component = multiplayer_anim_operand(3, flags, component, owner);
    components[1] = (uint16)component;
    component = command[3];
    component = multiplayer_anim_operand(4, flags, component, owner);
    components[2] = (uint16)component;
    return command + 4;
}

const uint32 *multiplayer_set_anim_vector0(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x80056CDC, "LEVEL2P.BIN");
    return command_halfword_triplet(owner, command, flags, 0);
}

const uint32 *multiplayer_set_anim_vector1(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x80056D8C, "LEVEL2P.BIN");
    return command_halfword_triplet(owner, command, flags, 1);
}

const uint32 *multiplayer_set_anim_byte_vector(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 component, idx;
    FUNCTION_MARKER(0x80056E3C, "LEVEL2P.BIN");
    for (idx = 0; idx < 3; ++idx)
    {
        component = command[1 + idx];
        component = multiplayer_anim_operand(idx + 1, flags, component, owner);
        registered_actor_slot(owner)->anim_vectors.bytes[idx] = (uint8)component;
    }
    return command + 4;
}

static void multiplayer_call_anim_hook(uint32 owner)
{
    FUNCTION_MARKER(0x80068710, "LEVEL2P.BIN");
    /* original callee ignores all six input carriers */
    multiplayer_anim_hook();
}

const uint32 *multiplayer_anim_invoke_empty_hook(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80056EC0, "LEVEL2P.BIN");
    multiplayer_call_anim_hook(owner);
    return command + 1;
}

const uint32 *multiplayer_anim_set_blend(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 blend;
    FUNCTION_MARKER(0x80056EE8, "LEVEL2P.BIN");
    if (owner)
    {
        blend = (uint8)command[0];
        blend = multiplayer_anim_operand(1, flags, blend, owner);
        multiplayer_set_model_blend(&registered_actor_slot(owner)->playback, blend);
    }
    return command + 1;
}

const uint32 *multiplayer_anim_force_switch(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 anim_idx, layer;
    FUNCTION_MARKER(0x80056F3C, "LEVEL2P.BIN");
    anim_idx = (uint16)command[0];
    anim_idx = multiplayer_anim_operand(1, flags, anim_idx, owner);
    if (!multiplayer_start_anim_stream(owner, (uint32)(sint32)(sint16)anim_idx, 1, anim_command.layer))
        return command + 1;
    layer = anim_command.layer;
    return registered_actor_slot(owner)->streams[layer].cursor;
}

static uint32 command_signed_remainder(uint32 value, uint32 divisor, uint32 address)
{
    /* TODO: Original BREAK exceptions terminate through the native fail-fast boundary */
    if (!divisor)
        runtime_error("Original division by zero BREAK", address);
    if (divisor == 0xFFFFFFFF && value == 0x80000000)
        runtime_error("Original signed division overflow BREAK", address);
    return (uint32)((sint32)value % (sint32)divisor);
}

const uint32 *multiplayer_anim_roll_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 random, threshold, rolled_property, missed = 0, property_id, low, high;
    FUNCTION_MARKER(0x80056FD8, "LEVEL2P.BIN");
    random = random_next();
    random = (sint32)random % 100;
    threshold = (uint8)(command[0] >> 8);
    threshold = multiplayer_anim_operand(4, flags, threshold, owner);
    if ((sint32)threshold < (sint32)random)
    {
        missed = multiplayer_anim_operand(4, flags, ((uint8)(command[0] >> 8)), owner) != 0;
    }
    if (missed)
    {
        property_id = multiplayer_anim_operand(1, flags, ((uint8)command[0]), owner);
        rolled_property = 0xFFFFFFFF;
    }
    else
    {
        low = multiplayer_anim_operand(2, flags, ((uint32)(sint32)(sint16)command[1]), owner);
        high = multiplayer_anim_operand(3, flags, ((uint32)(sint32)(sint16)(command[1] >> 16)), owner);
        property_id = multiplayer_anim_operand(1, flags, ((uint8)command[0]), owner);
        random = random_next();
        rolled_property = low + command_signed_remainder(random, high - low + 1, 0x80056FD8);
    }
    multiplayer_set_actor_property(owner, property_id, rolled_property);
    return command + 2;
}

const uint32 *multiplayer_anim_roll_timed_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 interval, rolled_property, divisor, random, low, high, property_id;
    FUNCTION_MARKER(0x800572D8, "LEVEL2P.BIN");
    interval = (uint8)(command[0] >> 8);
    interval = multiplayer_anim_operand(4, flags, interval, owner);
    divisor = interval * 480;
    random = random_next();
    if (!divisor)
        runtime_error("Original unsigned division by zero BREAK", 0x800572D8);
    if (random % divisor < 16)
    {
        low = multiplayer_anim_operand(2, flags, command[1], owner);
        high = multiplayer_anim_operand(3, flags, command[2], owner);
        property_id = multiplayer_anim_operand(1, flags, ((uint8)command[0]), owner);
        random = random_next();
        rolled_property = low + command_signed_remainder(random, high - low + 1, 0x800572D8);
    }
    else
    {
        property_id = multiplayer_anim_operand(1, flags, ((uint8)command[0]), owner);
        rolled_property = 0xFFFFFFFF;
    }
    multiplayer_set_actor_property(owner, property_id, rolled_property);
    return command + 3;
}

const uint32 *multiplayer_write_actor_attribute(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 attribute, target_kind, identifier, target, attribute_id, integer_part;
    FUNCTION_MARKER(0x80057154, "LEVEL2P.BIN");
    attribute = multiplayer_anim_operand(1, flags, command[1], owner);
    target_kind = multiplayer_anim_operand(2, flags, command[2], owner);
    identifier = multiplayer_anim_operand(3, flags, ((uint8)(command[0] >> 8)), owner);
    target = multiplayer_anim_operand(4, flags, command[3], owner);
    if (!target)
    {
        target = owner;
        if (target_kind != 0xFFFFFFFF && (sint8)identifier != -1)
            target = multiplayer_find_actor_by_id(target_kind, (uint32)(sint32)(sint8)identifier);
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

static const uint32 *command_motion_words(uint32 owner, const uint32 *command, uint32 flags, uint32 add)
{
    uint32 idx, angle, prev_angle;
    for (idx = 0; idx < 3; ++idx)
    {
        angle = command[1 + idx];
        angle = multiplayer_anim_operand(idx + 1, flags, angle, owner);
        if (add)
        {
            prev_angle = registered_actor_slot(owner)->motion.rot.axis[idx];
            angle += prev_angle;
        }
        registered_actor_slot(owner)->motion.rot.axis[idx] = angle;
    }
    return command + 4;
}

const uint32 *multiplayer_set_angular_vel(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x80057420, "LEVEL2P.BIN");
    uint32 axis, angular_vel;
    for (axis = 0; axis < 3; ++axis)
    {
        angular_vel = command[1 + axis];
        angular_vel = multiplayer_anim_operand(axis + 1, flags, angular_vel, owner);
        registered_actor_slot(owner)->motion.angular_vel.axis[axis] = angular_vel;
    }
    return command + 4;
}

const uint32 *multiplayer_add_angular_vel(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x800574A4, "LEVEL2P.BIN");
    uint32 axis, angular_delta;
    for (axis = 0; axis < 3; ++axis)
    {
        angular_delta = command[1 + axis];
        angular_delta = multiplayer_anim_operand(axis + 1, flags, angular_delta, owner);
        registered_actor_slot(owner)->motion.angular_vel.axis[axis] += angular_delta;
    }
    return command + 4;
}

const uint32 *multiplayer_set_rot(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x80057544, "LEVEL2P.BIN");
    return command_motion_words(owner, command, flags, 0);
}

const uint32 *multiplayer_add_rot(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x800575C8, "LEVEL2P.BIN");
    return command_motion_words(owner, command, flags, 1);
}

const uint32 *multiplayer_anim_find_actor(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 actor_property_id, kind;
    FUNCTION_MARKER(0x80058BF4, "LEVEL2P.BIN");
    actor_property_id = multiplayer_anim_operand(1, flags, command[1], owner);
    kind = multiplayer_anim_operand(2, flags, command[2], owner);
    multiplayer_set_actor_property(owner, actor_property_id, animation_actor_handle(multiplayer_nearest_actor_of_kind(owner, kind)));
    return command + 3;
}

const uint32 *multiplayer_anim_actor_bearing(uint32 owner, const uint32 *command, uint32 flags)
{
    SVECTOR point = {0};
    uint32 angle, kind, identifier, turn_property_id, angle_property_id, target, bearing_angle;
    sint32 signed_identifier;
    FUNCTION_MARKER(0x8005955C, "LEVEL2P.BIN");
    kind = multiplayer_anim_operand(1, flags, command[1], owner);
    identifier = multiplayer_anim_operand(2, flags, command[2], owner);
    turn_property_id = multiplayer_anim_operand(4, flags, command[4], owner);
    angle_property_id = multiplayer_anim_operand(5, flags, command[5], owner);
    if (kind == 0xFFFFFFFF)
    {
        target = animation_actor(multiplayer_anim_operand(3, flags, command[3], owner));
    }
    else
    {
        signed_identifier = (sint8)identifier;
        target = multiplayer_find_actor_by_id(kind, signed_identifier == -1 ? 0 : signed_identifier);
    }
    if (!target)
    {
        multiplayer_set_actor_property(owner, turn_property_id, 0);
        bearing_angle = 0;
    }
    else
    {
        point.vx = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.x >> 16));
        point.vy = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.y >> 16));
        point.vz = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.z >> 16));
        multiplayer_set_actor_property(owner, turn_property_id, multiplayer_relative_bearing(owner, &point, &angle));
        bearing_angle = angle;
    }
    multiplayer_set_actor_property(owner, angle_property_id, bearing_angle);
    return command + 6;
}

const uint32 *multiplayer_anim_call(uint32 owner, const uint32 *command, uint32 flags)
{
    ANIMATION_STREAM *stream;
    ANIMATION_CALL *frame;
    uint32 depth, idx;
    const SCENE_MATERIAL *material;
    const MODEL_ANIMATION *target;
    FUNCTION_MARKER(0x8005970C, "LEVEL2P.BIN");
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    depth = stream->depth + 1;
    stream->depth = (uint16)depth;
    if ((sint16)depth < 6)
    {
        idx = multiplayer_anim_operand(1, flags, ((uint16)command[0]), owner);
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
    multiplayer_fatal_gradient(5, 0x140);
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    stream->depth = (uint16)5;
    return command + 1;
}

const uint32 *multiplayer_scene_point_bearing(uint32 owner, const uint32 *command, uint32 flags)
{
    SCENE_BEARING bearing = {0};
    SVECTOR point = {0};
    const SVECTOR *sel_point;
    uint32 angle, idx, turn_property_id, angle_property_id, point_y;
    FUNCTION_MARKER(0x8005985C, "LEVEL2P.BIN");
    idx = multiplayer_anim_operand(1, flags, command[1], owner);
    turn_property_id = multiplayer_anim_operand(2, flags, command[2], owner);
    angle_property_id = multiplayer_anim_operand(3, flags, command[3], owner);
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
    multiplayer_set_actor_property(owner, turn_property_id, multiplayer_relative_bearing(owner, sel_point, &angle));
    multiplayer_set_actor_property(owner, angle_property_id, angle);
    return command + 4;
}

const uint32 *multiplayer_anim_start_secondary(uint32 owner, const uint32 *command, uint32 flags)
{
    sint32 secondary_anim, anim_idx;
    FUNCTION_MARKER(0x800599C4, "LEVEL2P.BIN");
    secondary_anim = (sint16)registered_actor_slot(owner)->streams[1].anim;
    anim_idx = (sint16)command[0];
    if (secondary_anim != anim_idx)
    {
        multiplayer_start_anim_stream(owner, (sint32)((sint16)multiplayer_anim_operand(1, flags, anim_idx, owner)), 0, 1);
    }
    return command + 1;
}

const uint32 *multiplayer_anim_store_secondary(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, secondary_anim;
    FUNCTION_MARKER(0x80059A44, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, ((uint16)command[0]), owner);
    secondary_anim = (sint16)registered_actor_slot(owner)->streams[1].anim;
    multiplayer_set_actor_property(owner, property_id, secondary_anim);
    return command + 1;
}

const uint32 *multiplayer_anim_probe_step(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, probe_flags, step;
    FUNCTION_MARKER(0x80059A98, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, ((uint8)command[0]), owner);
    probe_flags = (sint16)multiplayer_anim_operand(2, flags, ((uint8)(command[0] >> 8)), owner);
    step = multiplayer_anim_operand(3, flags, command[1], owner);
    multiplayer_set_actor_property(owner, property_id, multiplayer_probe_actor_step(owner, probe_flags, step));
    return command + 2;
}

const uint32 *multiplayer_anim_set_target_actions(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 target, action_mask, action_flags;
    FUNCTION_MARKER(0x80059B44, "LEVEL2P.BIN");
    target = animation_actor(multiplayer_anim_operand(1, flags, command[1], owner));
    if (target)
    {
        action_mask = multiplayer_anim_operand(2, flags, command[2], owner);
        action_flags = registered_actor_slot(target)->action_flags;
        registered_actor_slot(target)->action_flags = action_flags | action_mask;
    }
    return command + 3;
}

const uint32 *multiplayer_anim_set_target_frame_flags(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 target, frame_mask, frame_flags;
    FUNCTION_MARKER(0x80059BC8, "LEVEL2P.BIN");
    target = animation_actor(multiplayer_anim_operand(1, flags, command[1], owner));
    if (target)
    {
        frame_mask = multiplayer_anim_operand(2, flags, command[2], owner);
        frame_flags = registered_actor_slot(target)->frame_flags;
        registered_actor_slot(target)->frame_flags = frame_flags | frame_mask;
    }
    return command + 3;
}

const uint32 *multiplayer_anim_set_tint(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x80059C4C, "LEVEL2P.BIN");
    MODEL_INSTANCE *model = &registered_actor_slot(owner)->playback;
    if (model->present)
    {
        model->tint = multiplayer_anim_operand(1, flags, ((uint8)command[0]), owner);
    }
    return command + 1;
}

const uint32 *multiplayer_anim_send_message(uint32 owner, const uint32 *command, uint32 flags)
{
    FUNCTION_MARKER(0x80059CA8, "LEVEL2P.BIN");
    multiplayer_send_without_receiver(multiplayer_anim_operand(1, flags, ((uint16)command[0]), owner), owner, 0, 0);
    return command + 1;
}

const uint32 *multiplayer_restore_script_transform(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 mode, x, z, angle, angle_property_id;
    FUNCTION_MARKER(0x80059D00, "LEVEL2P.BIN");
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
        angle_property_id = multiplayer_anim_operand(1, flags, ((uint8)command[0]), owner);
        angle = registered_actor_slot(owner)->motion.rot.wrap.y;
        multiplayer_set_actor_property(owner, angle_property_id, angle);
    }
    return command + 1;
}

const uint32 *multiplayer_anim_test_model_entry(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 operand, property_id, *property_slot, clip_idx;
    FUNCTION_MARKER(0x80059D98, "LEVEL2P.BIN");
    operand = command[1];
    const MODEL_CLIP_SET *clips = registered_actor_slot(owner)->playback.clips;
    property_id = multiplayer_anim_operand(1, flags, operand, owner);
    property_slot = multiplayer_actor_property_slot(property_id, owner);
    clip_idx = multiplayer_anim_operand(2, flags, command[2], owner);
    *property_slot = clips && clip_idx < clips->count && clips->entries[clip_idx];
    return command + 3;
}

const uint32 *multiplayer_anim_pos_relative_to_target(uint32 owner, const uint32 *command, uint32 flags)
{
    SVECTOR dir, offset;
    uint32 distance, target, placement_args, lateral, yaw_property_id, mode, yaw, forward_x, forward_z, target_yaw, offset_x, offset_z, target_x, target_z, product;
    uint32 x, y, z;
    sint32 target_component, owner_component;
    FUNCTION_MARKER(0x80059E30, "LEVEL2P.BIN");
    distance = multiplayer_anim_operand(2, flags, ((uint16)command[0]), owner);
    target = animation_actor(multiplayer_anim_operand(1, flags, command[1], owner));
    placement_args = command[2];
    lateral = multiplayer_anim_operand(3, flags, placement_args & 0xFFFF, owner);
    yaw_property_id = multiplayer_anim_operand(4, flags, placement_args >> 16 & 0xFFF, owner);
    mode = multiplayer_anim_operand(5, flags, placement_args >> 28, owner);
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
        multiplayer_set_actor_property(owner, yaw_property_id, yaw);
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
        multiplayer_set_actor_property(owner, yaw_property_id, target_yaw);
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

const uint32 *multiplayer_anim_send_target_event(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 target;
    FUNCTION_MARKER(0x8005A130, "LEVEL2P.BIN");
    target = animation_actor(multiplayer_anim_operand(2, flags, command[1], owner));
    if (target)
        multiplayer_send_direct_message(target, 0, multiplayer_anim_operand(1, flags, ((uint16)command[0]), owner));
    return command + 2;
}

const uint32 *multiplayer_anim_branch(uint32 owner, const uint32 *command, uint32 flags)
{
    ANIMATION_STREAM *stream;
    const uint32 *command_base;
    uint32 lhs, rhs, condition, true_offset, false_offset, branch_offset;
    sint32 depth;
    FUNCTION_MARKER(0x800576C4, "LEVEL2P.BIN");
    lhs = multiplayer_anim_operand(1, flags, command[1], owner);
    condition = (uint16)command[0];
    rhs = multiplayer_anim_operand(3, flags, command[2], owner);
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    true_offset = (uint16)command[3];
    depth = (sint16)stream->depth;
    false_offset = (uint16)(command[3] >> 16);
    /* original branch depth and command offsets are unchecked */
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

uint32 multiplayer_anim_operand(uint32 operand_idx, uint32 flags, uint32 operand, uint32 owner)
{
    FUNCTION_MARKER(0x8005A984, "LEVEL2P.BIN");
    if (flags & 1U << (operand_idx - 1 & 31))
        return multiplayer_actor_property(operand, owner);
    return operand;
}

const uint32 *multiplayer_anim_xor_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id;
    FUNCTION_MARKER(0x80057804, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, command[1], owner);
    multiplayer_xor_actor_property(owner, property_id, multiplayer_anim_operand(2, flags, command[2], owner));
    return command + 3;
}

const uint32 *multiplayer_anim_or_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id;
    FUNCTION_MARKER(0x8005787C, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, command[1], owner);
    multiplayer_or_actor_property(owner, property_id, multiplayer_anim_operand(2, flags, command[2], owner));
    return command + 3;
}

const uint32 *multiplayer_anim_and_property(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id;
    FUNCTION_MARKER(0x800578F4, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, command[1], owner);
    multiplayer_and_actor_property(owner, property_id, multiplayer_anim_operand(2, flags, command[2], owner));
    return command + 3;
}

const uint32 *multiplayer_anim_add(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, *property_slot, operand, prev_property;
    FUNCTION_MARKER(0x80057974, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, command[1], owner);
    property_slot = multiplayer_actor_property_slot(property_id, owner);
    operand = multiplayer_anim_operand(2, flags, command[2], owner);
    prev_property = *property_slot;
    *property_slot = prev_property + operand;
    return command + 3;
}

const uint32 *multiplayer_anim_subtract(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, *property_slot, operand, prev_property;
    FUNCTION_MARKER(0x800579F8, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, command[1], owner);
    property_slot = multiplayer_actor_property_slot(property_id, owner);
    operand = multiplayer_anim_operand(2, flags, command[2], owner);
    prev_property = *property_slot;
    *property_slot = prev_property - operand;
    return command + 3;
}

const uint32 *multiplayer_anim_multiply(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 property_id, *property_slot, operand, prev_property;
    FUNCTION_MARKER(0x80057A7C, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, command[1], owner);
    property_slot = multiplayer_actor_property_slot(property_id, owner);
    operand = multiplayer_anim_operand(2, flags, command[2], owner);
    prev_property = *property_slot;
    *property_slot = prev_property * operand;
    return command + 3;
}

static void multiplayer_anim_hook(void)
{
    FUNCTION_MARKER(0x8008BCD4, "LEVEL2P.BIN");
}

uint32 multiplayer_step_anim_command(const uint32 **cursor, uint32 owner, uint32 mode, uint32 layer)
{
    const MODEL_ANIMATION *desc;
    const uint32 *instruction, *next;
    uint32 word;
    FUNCTION_MARKER(0x8005A9C8, "LEVEL2P.BIN");
    anim_command.playback = &registered_actor_slot(owner)->playback;
    anim_command.owner = owner;
    anim_command.stop = 0;
    anim_command.mode = mode;
    desc = registered_actor_slot(owner)->streams[layer].desc;
    anim_command.layer = layer;
    anim_command.desc = desc;
    instruction = *cursor;
    word = *instruction;
    next = execute_anim_command(word >> 24, owner, instruction, word >> 16 & 0xFF, 1);
    *cursor = next;
    return anim_command.stop;
}
