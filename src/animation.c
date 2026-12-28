#include "animation.h"

#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "heap.h"
#include "level2p_actors.h"
#include "level2p_animation.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_models.h"
#include "level2p_scene.h"
#include "level2p_steering.h"
#include "level_actors.h"
#include "level_animation.h"
#include "level_collision.h"
#include "level_contacts.h"
#include "level_controls.h"
#include "level_models.h"
#include "level_scene.h"
#include "level_steering.h"
#include "models.h"

ANIMATION_COMMAND_CONTEXT anim_command;

static const uint8 anim_condition_words[74] = {
    2, 2, 5, 2, 3, 3, 3, 1, 1, 1, 1, 1, 5, 7, 7, 1, 2, 2, 1, 2, 1, 2, 1, 1, 4, 4, 4, 1, 1, 1, 2, 4, 1, 3, 3, 3, 3, 3, 1, 10, 3, 3, 3, 3, 3, 3, 4, 4, 3, 3, 3, 6, 3, 3, 4, 6, 1, 1, 4, 1, 1, 1, 2, 3, 3, 1, 7, 1, 1, 3, 3, 1, 2, 2,
};

const uint32 *execute_anim_command(uint32 opcode, uint32 owner, const uint32 *command, uint32 flags, uint32 peer_overlay)
{
    if (peer_overlay)
    {
        switch (opcode)
        {
            case 0:
                return multiplayer_anim_play_clip(owner, command);
            case 1:
                return multiplayer_anim_select_mask(owner, command, flags);
            case 2:
                return multiplayer_anim_play_sound(owner, command, flags);
            case 3:
                return multiplayer_set_acceleration(owner, command, flags);
            case 4:
                return multiplayer_set_vel(owner, command, flags);
            case 5:
                return multiplayer_add_vel(owner, command, flags);
            case 6:
                return multiplayer_anim_move_xy(owner, command, flags);
            case 7:
                return multiplayer_anim_jump(command);
            case 8:
                return multiplayer_anim_switch(owner, command, flags);
            case 9:
                return multiplayer_anim_retain_cursor(command);
            case 10:
                return multiplayer_turn_actor_around(owner, command);
            case 11:
                return multiplayer_anim_retain_cursor_alternate(command);
            case 12:
                return multiplayer_anim_configure_shapes(owner, command, flags);
            case 13:
                return multiplayer_set_stream_condition(owner, command);
            case 14:
                return multiplayer_register_anim_condition(owner, command);
            case 15:
                return multiplayer_anim_skip_word(command);
            case 16:
                return multiplayer_anim_set_actor_bits(owner, command, flags);
            case 17:
                return multiplayer_anim_clear_actor_bits(owner, command, flags);
            case 18:
                return multiplayer_anim_clear_grounded(owner, command);
            case 19:
                return multiplayer_anim_assign_property(owner, command, flags);
            case 20:
                return multiplayer_anim_set_choice_threshold(owner, command, flags);
            case 21:
                return multiplayer_anim_spawn_actor(owner, command, flags);
            case 22:
                return multiplayer_anim_wait(owner, command, flags);
            case 23:
                return multiplayer_anim_remove_actor(owner, command);
            case 24:
                return multiplayer_set_anim_vector0(owner, command, flags);
            case 25:
                return multiplayer_set_anim_vector1(owner, command, flags);
            case 26:
                return multiplayer_set_anim_byte_vector(owner, command, flags);
            case 27:
                return multiplayer_anim_invoke_empty_hook(owner, command);
            case 28:
                return multiplayer_anim_set_blend(owner, command, flags);
            case 29:
                return multiplayer_anim_force_switch(owner, command, flags);
            case 30:
                return multiplayer_anim_roll_property(owner, command, flags);
            case 31:
                return multiplayer_write_actor_attribute(owner, command, flags);
            case 32:
                return multiplayer_anim_clear_button_history(command);
            case 33:
                return multiplayer_anim_roll_timed_property(owner, command, flags);
            case 34:
                return multiplayer_set_angular_vel(owner, command, flags);
            case 35:
                return multiplayer_add_angular_vel(owner, command, flags);
            case 36:
                return multiplayer_set_rot(owner, command, flags);
            case 37:
                return multiplayer_add_rot(owner, command, flags);
            case 38:
                return multiplayer_anim_jump_alternate(command);
            case 39:
                return multiplayer_anim_branch(owner, command, flags);
            case 40:
                return multiplayer_anim_xor_property(owner, command, flags);
            case 41:
                return multiplayer_anim_or_property(owner, command, flags);
            case 42:
                return multiplayer_anim_and_property(owner, command, flags);
            case 43:
                return multiplayer_anim_skip_three_words(command);
            case 44:
                return multiplayer_anim_add(owner, command, flags);
            case 45:
                return multiplayer_anim_subtract(owner, command, flags);
            case 46:
                return multiplayer_read_actor_attribute(owner, command, flags);
            case 47:
                return multiplayer_command_steering(owner, command, flags);
            case 48:
                return multiplayer_anim_multiply(owner, command, flags);
            case 49:
                return multiplayer_anim_null_cursor();
            case 50:
                return multiplayer_anim_find_actor(owner, command, flags);
            case 51:
                return multiplayer_anim_find_scene_point(owner, command, flags);
            case 52:
                return multiplayer_read_scene_point(owner, command, flags);
            case 53:
                return multiplayer_write_scene_point(owner, command, flags);
            case 54:
                return multiplayer_apply_scene_point(owner, command, flags);
            case 55:
                return multiplayer_anim_actor_bearing(owner, command, flags);
            case 56:
                return multiplayer_anim_call(owner, command, flags);
            case 57:
                return multiplayer_anim_return(command);
            case 58:
                return multiplayer_scene_point_bearing(owner, command, flags);
            case 59:
                return multiplayer_anim_start_secondary(owner, command, flags);
            case 60:
                return multiplayer_anim_stop_secondary(owner, command);
            case 61:
                return multiplayer_anim_store_secondary(owner, command, flags);
            case 62:
                return multiplayer_anim_probe_step(owner, command, flags);
            case 63:
                return multiplayer_anim_set_target_actions(owner, command, flags);
            case 64:
                return multiplayer_anim_set_target_frame_flags(owner, command, flags);
            case 65:
                return multiplayer_anim_set_tint(owner, command, flags);
            case 66:
                return multiplayer_anim_register_condition_alias(owner, command);
            case 67:
                return multiplayer_anim_send_message(owner, command, flags);
            case 68:
                return multiplayer_restore_script_transform(owner, command, flags);
            case 69:
                return multiplayer_anim_test_model_entry(owner, command, flags);
            case 70:
                return multiplayer_anim_pos_relative_to_target(owner, command, flags);
            case 71:
                return multiplayer_clear_anim_conditions(owner, command);
            case 72:
                return multiplayer_anim_send_target_event(owner, command, flags);
            case 73:
                return multiplayer_anim_retain_voice_cursor(command);
        }
    }
    else
    {
        switch (opcode)
        {
            case 0:
                return level_anim_play_clip(owner, command);
            case 1:
                return level_anim_select_mask(owner, command, flags);
            case 2:
                return level_anim_play_sound(owner, command, flags);
            case 3:
                return level_set_acceleration(owner, command, flags);
            case 4:
                return level_set_vel(owner, command, flags);
            case 5:
                return level_add_vel(owner, command, flags);
            case 6:
                return level_anim_move_xy(owner, command, flags);
            case 7:
                return level_anim_jump(command);
            case 8:
                return level_anim_switch(owner, command, flags);
            case 9:
                return level_anim_retain_cursor(command);
            case 10:
                return level_turn_actor_around(owner, command);
            case 11:
                return level_anim_retain_cursor_alternate(command);
            case 12:
                return level_anim_configure_shapes(owner, command, flags);
            case 13:
                return level_set_stream_condition(owner, command);
            case 14:
                return level_register_anim_condition(owner, command);
            case 15:
                return level_anim_skip_word(command);
            case 16:
                return level_anim_set_actor_bits(owner, command, flags);
            case 17:
                return level_anim_clear_actor_bits(owner, command, flags);
            case 18:
                return level_anim_clear_grounded(owner, command);
            case 19:
                return level_anim_assign_property(owner, command, flags);
            case 20:
                return level_anim_set_choice_threshold(owner, command, flags);
            case 21:
                return level_anim_spawn_actor(owner, command, flags);
            case 22:
                return level_anim_wait(owner, command, flags);
            case 23:
                return level_anim_remove_actor(owner, command);
            case 24:
                return level_set_anim_vector0(owner, command, flags);
            case 25:
                return level_set_anim_vector1(owner, command, flags);
            case 26:
                return level_set_anim_byte_vector(owner, command, flags);
            case 27:
                return level_anim_invoke_empty_hook(owner, command);
            case 28:
                return level_anim_set_blend(owner, command, flags);
            case 29:
                return level_anim_force_switch(owner, command, flags);
            case 30:
                return level_anim_roll_property(owner, command, flags);
            case 31:
                return level_write_actor_attribute(owner, command, flags);
            case 32:
                return level_anim_clear_button_history(command);
            case 33:
                return level_anim_roll_timed_property(owner, command, flags);
            case 34:
                return level_set_angular_vel(owner, command, flags);
            case 35:
                return level_add_angular_vel(owner, command, flags);
            case 36:
                return level_set_rot(owner, command, flags);
            case 37:
                return level_add_rot(owner, command, flags);
            case 38:
                return level_anim_jump_alternate(command);
            case 39:
                return level_anim_branch(owner, command, flags);
            case 40:
                return level_anim_xor_property(owner, command, flags);
            case 41:
                return level_anim_or_property(owner, command, flags);
            case 42:
                return level_anim_and_property(owner, command, flags);
            case 43:
                return level_anim_skip_three_words(command);
            case 44:
                return level_anim_add(owner, command, flags);
            case 45:
                return level_anim_subtract(owner, command, flags);
            case 46:
                return level_read_actor_attribute(owner, command, flags);
            case 47:
                return level_command_steering(owner, command, flags);
            case 48:
                return level_anim_multiply(owner, command, flags);
            case 49:
                return level_anim_null_cursor();
            case 50:
                return level_anim_find_actor(owner, command, flags);
            case 51:
                return level_anim_find_scene_point(owner, command, flags);
            case 52:
                return level_read_scene_point(owner, command, flags);
            case 53:
                return level_write_scene_point(owner, command, flags);
            case 54:
                return level_apply_scene_point(owner, command, flags);
            case 55:
                return level_anim_actor_bearing(owner, command, flags);
            case 56:
                return level_anim_call(owner, command, flags);
            case 57:
                return level_anim_return(command);
            case 58:
                return level_scene_point_bearing(owner, command, flags);
            case 59:
                return level_anim_start_secondary(owner, command, flags);
            case 60:
                return level_anim_stop_secondary(owner, command);
            case 61:
                return level_anim_store_secondary(owner, command, flags);
            case 62:
                return level_anim_probe_step(owner, command, flags);
            case 63:
                return level_anim_set_target_actions(owner, command, flags);
            case 64:
                return level_anim_set_target_frame_flags(owner, command, flags);
            case 65:
                return level_anim_set_tint(owner, command, flags);
            case 66:
                return level_anim_register_condition_alias(owner, command);
            case 67:
                return level_anim_send_message(owner, command, flags);
            case 68:
                return level_restore_script_transform(owner, command, flags);
            case 69:
                return level_anim_test_model_entry(owner, command, flags);
            case 70:
                return level_anim_pos_relative_to_target(owner, command, flags);
            case 71:
                return level_clear_anim_conditions(owner, command);
            case 72:
                return level_anim_send_target_event(owner, command, flags);
            case 73:
                return level_anim_create_voice_actor(owner, command, flags);
        }
    }
    runtime_error("Unknown animation opcode", opcode);
    return 0;
}

const uint32 *anim_play_clip(uint32 owner, const uint32 *command, uint32 multiplayer)
{
    ANIMATION_STREAM *stream;
    uint32 clip_options, clip_idx, frame_count, transition, variant, material_id, end_frame, start_frame;
    sint32 material_idx;
    const SCENE_MATERIAL *mesh;
    sint32 transition_mode, countdown;
    clip_options = (uint16)command[0];
    transition_mode = (sint16)clip_options >> 12;
    clip_idx = clip_options & 0xFFF;
    const MODEL_CLIP_SET *clips = registered_actor_slot(owner)->playback.clips;
    const MODEL_CLIP *clip = clips && clip_idx < clips->count ? clips->entries[clip_idx] : NULL;
    if (!clip)
    {
        if (multiplayer)
            multiplayer_fatal_gradient(1, 0x100);
        else
            level_fatal_gradient(1, 0x100);
    }
    anim_command.playback->clip = (uint16)clip_idx;
    start_frame = (uint16)command[1];
    anim_command.playback->frame = (uint16)start_frame;
    if ((sint16)start_frame < 3)
        start_frame = 3;
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    anim_command.playback->prev_frame = (uint16)start_frame;
    end_frame = (sint32)(sint16)(command[1] >> 16);
    stream->threshold = (uint16)end_frame;
    if (end_frame == 0xFFFFFFFF)
    {
        if (clips)
        {
            frame_count = clip->frame_count;
        }
        else
        {
            frame_count = vertex_clip(registered_actor_slot(owner)->playback.material, clip_idx)->count;
        }
        stream->threshold = (uint16)(frame_count - 1);
    }
    else if (end_frame == (uint32)(sint32)(sint16)anim_command.playback->frame)
        stream->threshold = (uint16)0xFFFF;
    if (!anim_command.mode)
    {
        if (transition_mode == 1)
        {
            if (clips)
            {
                save_model_pose(&registered_actor_slot(owner)->playback);
            }
            else
            {
                snapshot_model_points(&registered_actor_slot(owner)->playback);
            }
            registered_actor_slot(owner)->playback.transition = (uint16)4;
            registered_actor_slot(owner)->playback.override_frame = (uint16)0xFFFF;
        }
        else if (transition_mode == 2)
            registered_actor_slot(owner)->playback.transition = (uint16)0;
        else
        {
            countdown = (sint16)registered_actor_slot(owner)->playback.transition;
            transition = registered_actor_slot(owner)->playback.transition;
            if (countdown > 0)
                registered_actor_slot(owner)->playback.transition = (uint16)(transition - 1);
        }
    }
    if (clips)
    {
        variant = clip->variant;
        if (variant)
        {
            if (variant > 4)
                runtime_error("Animation material variant", variant);
            material_id = registered_actor_slot(owner)->playback.material->variants[variant - 1];
            material_idx = multiplayer ? multiplayer_find_material(material_id) : level_find_material(material_id);
            if (material_idx < 0)
            {
                if (multiplayer)
                    multiplayer_fatal_gradient(2, 0x18);
                else
                    level_fatal_gradient(2, 0x18);
            }
            mesh = multiplayer ? multiplayer_material_at(material_idx) : level_material_at(material_idx);
            registered_actor_slot(owner)->playback.mesh_polygons = mesh->mesh_polygons;
            registered_actor_slot(owner)->playback.mesh_vertices = mesh->mesh_vertices;
        }
        else
        {
            mesh = registered_actor_slot(owner)->playback.material;
            registered_actor_slot(owner)->playback.mesh_polygons = mesh->mesh_polygons;
            registered_actor_slot(owner)->playback.mesh_vertices = mesh->mesh_vertices;
        }
    }
    else
    {
        frame_count = vertex_clip(registered_actor_slot(owner)->playback.material, clip_idx)->count;
        if (!frame_count)
        {
            if (multiplayer)
                multiplayer_fatal_gradient(1, 0x100);
            else
                level_fatal_gradient(1, 0x100);
        }
    }
    if (multiplayer)
        multiplayer_apply_root_motion(owner);
    else
        level_apply_root_motion(owner);
    stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    stream->countdown = (uint16)0;
    registered_actor_slot(owner)->motion.camera_rot.wrap.z = 0;
    registered_actor_slot(owner)->motion.camera_rot.wrap.y = 0;
    registered_actor_slot(owner)->motion.camera_rot.wrap.x = 0;
    anim_command.stop = 1;
    return command + 2;
}

const uint32 *clear_anim_conditions(uint32 owner, const uint32 *command)
{
    ANIMATION_STREAM *stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
    uint32 condition_capacity = registered_actor_slot(owner)->condition_capacity;
    for (uint32 i = 0; i < condition_capacity; ++i)
    {
        stream->conditions[i].mask = 0;
    }
    return command + 1;
}

uint32 check_anim_conditions(uint32 player, uint32 multiplayer)
{
    ANIMATION_STREAM *anim_stream;
    uint32 matched = 0, pad_idx = 0, anim_delay, damage_delay, frame_flags, action_flags, script_flags, jump_offset, delayed_frame_flags, layer, idx;
    const ANIMATION_CONDITION *condition;
    const uint32 *cursor, *target;
    uint32 conditions, edge, mask, opcode;
    if (registered_actor_slot(player)->flags & 1)
        pad_idx = registered_actor_slot(player)->player.port;
    if ((sint32)registered_actor_slot(player)->anim_delay > 0)
    {
        delayed_frame_flags = registered_actor_slot(player)->frame_flags;
        anim_delay = registered_actor_slot(player)->anim_delay;
        registered_actor_slot(player)->frame_flags = delayed_frame_flags & 0xFFFFF9FF;
        registered_actor_slot(player)->anim_delay = anim_delay - 1;
    }
    if ((sint32)registered_actor_slot(player)->damage_delay > 0)
    {
        delayed_frame_flags = registered_actor_slot(player)->frame_flags;
        damage_delay = registered_actor_slot(player)->damage_delay;
        registered_actor_slot(player)->frame_flags = delayed_frame_flags & 0xFFE7FE1F;
        registered_actor_slot(player)->damage_delay = damage_delay - 1;
    }
    for (layer = 0; layer < 2; ++layer)
    {
        anim_stream = &registered_actor_slot(player)->streams[layer];
        if (!anim_stream->desc)
            continue;
        for (idx = 0; idx < registered_actor_slot(player)->condition_capacity; ++idx)
        {
            condition = &anim_stream->conditions[idx];
            conditions = condition->mask;
            if (!conditions)
            {
                if (matched)
                    break;
                continue;
            }
            edge = (condition->flags & 0xC0) != 0;
            if (conditions & 1 && !(multiplayer ? multiplayer_check_buttons(pad_idx, condition->arguments[0], edge, 0) : level_check_buttons(pad_idx, condition->arguments[0], edge, 0)))
                continue;
            if (conditions & 2 && edge)
            {
                mask = condition->arguments[1];
                if (level_input.ports[pad_idx].buttons & mask)
                    continue;
                if (!(level_input.ports[pad_idx].prev_buttons & mask))
                    continue;
            }
            if (conditions & 4)
            {
                mask = condition->arguments[2];
                frame_flags = registered_actor_slot(player)->frame_flags;
                if ((mask & frame_flags) != mask)
                    continue;
            }
            if (conditions & 8)
            {
                frame_flags = registered_actor_slot(player)->frame_flags;
                if (condition->arguments[3] & frame_flags)
                    continue;
            }
            if (conditions & 0x10)
            {
                mask = condition->arguments[4];
                action_flags = registered_actor_slot(player)->action_flags;
                if ((mask & action_flags) != mask)
                    continue;
            }
            if (conditions & 0x20)
            {
                action_flags = registered_actor_slot(player)->action_flags;
                if (condition->arguments[5] & action_flags)
                    continue;
            }
            if (conditions & 0x40)
            {
                mask = condition->arguments[6];
                script_flags = registered_actor_slot(player)->script_flags;
                if ((mask & script_flags) != mask)
                    continue;
            }
            if (conditions & 0x80)
            {
                script_flags = registered_actor_slot(player)->script_flags;
                if (condition->arguments[7] & script_flags)
                    continue;
            }
            cursor = condition->command;
            opcode = *cursor >> 24;
            if (opcode == 0x26)
            {
                jump_offset = (uint16)*cursor;
                target = anim_stream->desc->commands;
                anim_stream->threshold = (uint16)0xFFFF;
                anim_stream->countdown = (uint16)0;
                anim_stream->depth = (uint16)0;
                anim_stream->cursor = target + jump_offset;
            }
            else if (opcode != 0x38)
            {
                if (multiplayer)
                    multiplayer_step_anim_command(&cursor, player, 0, layer);
                else
                    level_step_anim_command(&cursor, player, 0, layer);
            }
            matched = 1;
            break;
        }
    }
    return matched;
}

const uint32 *register_anim_condition(uint32 owner, const uint32 *command)
{
    static const uint32 match_order[8] = {0, 1, 2, 4, 3, 5, 7, 6};
    ANIMATION_STREAM *stream;
    uint32 arguments[8] = {0}, payload_offset = 1, condition_idx = 0xFFFFFFFF, header, count, idx, condition_mask, row;
    ANIMATION_CONDITION *conditions, *condition;
    const uint32 *payload;
    uint32 initial_anim, argument_idx, payload_type, payload_words;
    header = command[0];
    count = registered_actor_slot(owner)->condition_capacity;
    condition_mask = header & 255;
    for (idx = 0; idx < 8; ++idx)
    {
        if (header & 1U << idx)
        {
            arguments[idx] = command[payload_offset];
            ++payload_offset;
        }
    }
    const SCENE_MATERIAL *material = registered_actor_slot(owner)->playback.material;
    initial_anim = 0;
    if (material)
    {
        stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
        initial_anim = ((uint32)(sint32)(sint16)stream->anim) == ((uint32)(sint32)material->initial_anim);
    }
    if (initial_anim)
    {
        conditions = material->conditions;
        count = material->condition_count;
    }
    else if ((uint8)(command[0] >> 24) == 14)
        conditions = registered_actor_slot(owner)->streams[0].conditions;
    else
    {
        stream = &registered_actor_slot(anim_command.owner)->streams[anim_command.layer];
        conditions = stream->conditions;
    }
    condition = conditions;
    for (row = 0; row < count; ++row, ++condition)
    {
        if (!condition->mask && condition_idx == 0xFFFFFFFF)
        {
            condition_idx = row;
            continue;
        }
        if (condition->mask != condition_mask)
            continue;
        for (idx = 0; idx < 8; ++idx)
        {
            argument_idx = match_order[idx];
            if (condition->arguments[argument_idx] != arguments[argument_idx])
                break;
        }
        if (idx == 8)
        {
            condition_idx = row;
            break;
        }
    }
    payload = command + payload_offset;
    payload_type = *payload >> 24;
    if (payload_type >= 74)
        runtime_error("Invalid animation condition opcode", payload_type);
    payload_words = anim_condition_words[payload_type];
    if ((sint32)condition_idx >= 0)
    {
        condition = &conditions[condition_idx];
        condition->mask = payload_type == 15 ? 0 : condition_mask;
        for (idx = 0; idx < 8; ++idx)
        {
            condition->arguments[idx] = arguments[idx];
        }
        condition->flags = (uint8)(command[0] >> 8);
        condition->command = payload;
    }
    return command + payload_offset + payload_words;
}

sint32 prepare_anim_table(SCENE_MATERIAL *material)
{
    if (!material->anims)
        return -1;
    for (uint32 i = 0; (sint32)i < (sint32)material->condition_count; ++i)
    {
        material->conditions[i].mask = 0;
    }
    return 0;
}

uint32 start_anim_stream(uint32 object, sint32 anim, uint32 force, uint32 channel, uint32 multiplayer)
{
    ANIMATION_STREAM *stream;
    const SCENE_MATERIAL *material;
    const MODEL_ANIMATION *desc;
    uint32 accepted = 0;
    uint32 condition_count, capacity, idx;
    sint32 anim_idx = (sint16)anim;
    material = registered_actor_slot(object)->playback.material;
    if (anim_idx < 0)
        return 0;
    /* static pickups can request animation zero without a command table */
    if (material && !anim_idx && !material->anim_count && !material->anims)
        desc = NULL;
    else
    {
        if (!material || !material->anims || anim_idx >= material->anim_count)
            runtime_error("Invalid model animation", anim_idx);
        desc = &material->anims[anim_idx];
    }
    if (channel >= 2)
        runtime_error("Animation layer", channel);
    stream = &registered_actor_slot(object)->streams[channel];
    if (!force && !desc && stream->desc)
        return 0;
    if (!force && desc)
    {
        if (desc->mask & stream->masks[1])
        {
            stream->desc = desc;
            stream->anim = (uint16)anim;
            stream->cursor = desc->commands;
            accepted = 1;
            if (!registered_actor_slot(object)->playback.clips)
            {
                snapshot_model_points(&registered_actor_slot(object)->playback);
            }
            else
            {
                save_model_pose(&registered_actor_slot(object)->playback);
            }
            registered_actor_slot(object)->playback.transition = (uint16)4;
            registered_actor_slot(object)->playback.override_frame = (uint16)0xFFFF;
        }
        else if (!(desc->mask & stream->masks[0]) && (desc->mask & stream->masks[2] || desc->mask & stream->masks[3] || stream->desc))
        {
            return 0;
        }
    }
    if (!accepted)
    {
        stream->desc = desc;
        stream->anim = (uint16)anim;
        stream->cursor = desc ? desc->commands : NULL;
        registered_actor_slot(object)->playback.transition = (uint16)0;
    }
    registered_actor_slot(object)->motion.acceleration = 0;
    stream->masks[0] = 0;
    stream->masks[1] = 0xFFFFFFFF;
    stream->masks[2] = 0;
    stream->masks[3] = 0;
    registered_actor_slot(object)->motion.prev_dir = registered_actor_slot(object)->motion.dir;
    idx = 0;
    if (!channel)
    {
        if (multiplayer)
            multiplayer_configure_hit_shapes(object, 0xFFFFFFFF, -1, -1, -1);
        else
            level_configure_hit_shapes(object, 0xFFFFFFFF, -1, -1, -1);
        material = registered_actor_slot(object)->playback.material;
        condition_count = material->condition_count;
        capacity = registered_actor_slot(object)->condition_capacity;
        if (condition_count > capacity)
            condition_count = capacity;
        for (; idx < condition_count; ++idx)
        {
            stream->conditions[idx] = material->conditions[idx];
        }
    }
    while (idx < registered_actor_slot(object)->condition_capacity)
    {
        stream->conditions[idx++].mask = 0;
    }
    stream->threshold = (uint16)0xFFFF;
    stream->countdown = (uint16)0;
    stream->depth = (uint16)0;
    return 1;
}

void apply_root_motion(uint32 object, uint32 multiplayer)
{
    uint32 frame, anim, packed_motion, packed_root, world_dx, world_dy, world_dz, scale;
    uint32 motion_delta;
    sint16 x, y, z;
    SVECTOR local_motion;
    VECTOR world_motion;
    const MODEL_INSTANCE *model = &registered_actor_slot(object)->playback;
    if (!(registered_actor_slot(object)->flags & 0x1000))
        return;
    frame = (uint32)(sint16)registered_actor_slot(object)->playback.frame;
    if ((sint32)frame < 0)
        return;
    if (!model->clips)
    {
        anim = (uint32)(sint16)registered_actor_slot(object)->playback.clip;
        packed_motion = vertex_frame(model->material, anim, frame)->root;
    }
    else
    {
        anim = (uint32)(sint16)registered_actor_slot(object)->playback.clip;
        const MODEL_FRAME *sample = model_frame(model_clip(model, anim), frame);
        packed_root = sample->root;
        registered_actor_slot(object)->playback.root.wrap.x = (uint16)((uint16)((sint32)(packed_root << 22) >> 22));
        registered_actor_slot(object)->playback.root.wrap.y = (uint16)((uint16)((sint32)(packed_root << 11) >> 21));
        registered_actor_slot(object)->playback.root.wrap.z = (uint16)((uint16)((sint32)(packed_root << 1) >> 22));
        packed_motion = sample->motion;
    }
    x = (sint32)(packed_motion << 22) >> 22;
    y = (sint32)(packed_motion << 11) >> 21;
    z = (sint32)(packed_motion << 1) >> 22;
    if (y < 0)
    {
        if (multiplayer)
            multiplayer_clear_grounded(object);
        else
            level_clear_grounded(object);
    }
    SetRotMatrix(&registered_actor_slot(object)->matrix);
    scale = registered_actor_slot(object)->motion.stride_scale;
    if (scale != 0x10000)
    {
        x = (sint32)((uint32)x * scale) >> 16;
        y = (sint32)((uint32)y * scale) >> 16;
        z = (sint32)((uint32)z * scale) >> 16;
    }
    local_motion.vx = x;
    registered_actor_slot(object)->motion.step.wrap.x = x;
    local_motion.vy = y;
    registered_actor_slot(object)->motion.step.wrap.y = y;
    local_motion.vz = z;
    registered_actor_slot(object)->motion.step.wrap.z = z;
    /* padding is ignored by VZ0 and the native rotation API */
    local_motion.pad = 0;
    ApplyRotMatrix(&local_motion, &world_motion);
    world_dx = world_motion.vx;
    motion_delta = registered_actor_slot(object)->motion.delta.wrap.x;
    registered_actor_slot(object)->motion.delta.wrap.x = motion_delta + (world_dx << 16);
    world_dy = world_motion.vy;
    motion_delta = registered_actor_slot(object)->motion.delta.wrap.y;
    registered_actor_slot(object)->motion.delta.wrap.y = motion_delta + (world_dy << 16);
    world_dz = world_motion.vz;
    motion_delta = registered_actor_slot(object)->motion.delta.wrap.z;
    registered_actor_slot(object)->motion.delta.wrap.z = motion_delta + (world_dz << 16);
}

void update_anim_streams(uint32 owner, uint32 multiplayer)
{
    ANIMATION_STREAM *anim_stream;
    const uint32 *cursor, *command_base;
    uint32 layer, done, depth, len;
    MODEL_INSTANCE *playback;
    const SCENE_MATERIAL *material;
    uint32 product, choices, idx, chose_anim;
    sint32 percentage;
    sint16 prev_anim;
    playback = &registered_actor_slot(owner)->playback;
    for (layer = 0; layer < 2; ++layer)
    {
        anim_stream = &registered_actor_slot(owner)->streams[layer];
        if (!anim_stream->desc)
        {
            if (!layer)
                (multiplayer ? multiplayer_start_anim_stream(owner, 0, 0, 0) : level_start_anim_stream(owner, 0, 0, 0));
            continue;
        }
        cursor = anim_stream->cursor;
        if (((sint16)anim_stream->countdown) > 0)
        {
            anim_stream->countdown = (uint16)(anim_stream->countdown - 1);
            continue;
        }
        if (((sint16)playback->frame) < ((sint16)anim_stream->threshold))
        {
            playback->frame = (uint16)(playback->frame + 1);
            if (((sint16)playback->transition) > 0)
                playback->transition = (uint16)(playback->transition - 1);
            anim_stream->countdown = (uint16)0;
            if (multiplayer)
                multiplayer_apply_root_motion(owner);
            else
                level_apply_root_motion(owner);
            continue;
        }
        anim_stream->threshold = (uint16)0xFFFF;
        done = 0;
        while (!done)
        {
            depth = (sint16)anim_stream->depth;
            if (!depth)
                command_base = anim_stream->desc->commands;
            else
                command_base = anim_stream->calls[depth - 1].base;
            depth = (sint16)anim_stream->depth;
            if (!depth)
                len = anim_stream->desc->len;
            else
                len = anim_stream->calls[depth - 1].len;
            if (cursor - command_base >= (sint32)len)
            {
                anim_stream->desc = 0;
                anim_stream->anim = (uint16)0xFFFF;
                playback->clip = (uint16)0xFFFF;
                playback->frame = (uint16)0;
                if (layer)
                    break;
                chose_anim = 0;
                product = random_next() * 100;
                material = registered_actor_slot(owner)->playback.material;
                choices = material->anim_count;
                percentage = ((sint32)((uint32)((uint64)((sint64)(sint32)product * -2147418109) >> 32) + product) >> 14) - ((sint32)product >> 31);
                if (choices)
                {
                    for (idx = 0; idx < choices; ++idx)
                    {
                        if (percentage < material->anims[idx].threshold)
                        {
                            if (multiplayer)
                                multiplayer_start_anim_stream(owner, (sint16)idx, 0, 0);
                            else
                                level_start_anim_stream(owner, (sint16)idx, 0, 0);
                            chose_anim = 1;
                            break;
                        }
                    }
                }
                anim_stream = &registered_actor_slot(owner)->streams[layer];
                if (!chose_anim)
                {
                    (multiplayer ? multiplayer_start_anim_stream(owner, 0, 0, 0) : level_start_anim_stream(owner, 0, 0, 0));
                    anim_stream = &registered_actor_slot(owner)->streams[layer];
                }
                cursor = anim_stream->cursor;
            }
            prev_anim = anim_stream->anim;
            done = multiplayer ? multiplayer_step_anim_command(&cursor, owner, 0, layer) : level_step_anim_command(&cursor, owner, 0, layer);
            if ((sint16)anim_stream->anim != prev_anim)
            {
                anim_stream = &registered_actor_slot(owner)->streams[layer];
            }
            anim_stream->cursor = cursor;
        }
    }
}

sint32 prepare_vertex_anim(SCENE_MATERIAL *material)
{
    VERTEX_ANIMATION *anim = material->vertex_anim;
    if (anim)
    {
        material->vertex_count = anim->point_count;
        memcpy(material->depth_scale, anim->depth_scale, sizeof(material->depth_scale));
        for (uint32 i = 0; i < 8; ++i)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 product = anim->corners[i][axis] * material->scale.axis[axis];
                material->corners[i][axis] = (sint16)((sint32)product >> 16);
            }
            material->corners[i][3] = anim->corners[i][3];
        }
        if (!anim->count)
            return 0;
        anim->allocation = game_heap_allocate(anim->count * 16);
        if (anim->allocation)
            return 0;
    }
    material->identity = 0xFFFFFFFF;
    return -1;
}

void snapshot_model_points(MODEL_INSTANCE *playback)
{
    const SCENE_MATERIAL *material = playback->material;
    if (material && material->vertex_count)
    {
        memcpy(playback->prev_points, material->points, material->vertex_count * sizeof(MODEL_POINT));
    }
}

void release_vertex_animations(void)
{
    for (uint32 i = 0; i < SCENE_MATERIAL_LIMIT + EXTRA_MATERIAL_LIMIT; ++i)
    {
        SCENE_MATERIAL *material = i < SCENE_MATERIAL_LIMIT ? &level_scene.materials[i] : &level_scene.extra_materials[i - SCENE_MATERIAL_LIMIT];
        VERTEX_ANIMATION *anim = material->owned_anim;
        if (anim)
        {
            for (uint32 j = 0; j < anim->count; ++j)
            {
                free(anim->clips[j].frames);
            }
            free(anim->clips);
            free(anim);
        }
        material->owned_anim = NULL;
        material->vertex_anim = NULL;
    }
}

const VERTEX_CLIP *vertex_clip(const SCENE_MATERIAL *material, uint32 idx)
{
    const VERTEX_ANIMATION *anim = material->vertex_anim;
    if (!anim || !anim->allocation || idx >= anim->count)
        runtime_error("Invalid vertex clip", idx);
    return &anim->clips[idx];
}

const VERTEX_FRAME *vertex_frame(const SCENE_MATERIAL *material, uint32 clip, uint32 frame)
{
    const VERTEX_CLIP *sequence = vertex_clip(material, clip);
    if (frame >= sequence->count)
        runtime_error("Invalid vertex frame", frame);
    return &sequence->frames[frame];
}

void bone_rot(uint32 quat_xy, uint32 quat_zw, uint32 matrix[5])
{
    uint32 a = (sint16)quat_xy, b = (sint32)quat_xy >> 16;
    uint32 c = (sint16)quat_zw, d = (sint32)quat_zw >> 16;
    uint32 packed, axis, pass1[3], pass2[3], pass3[2];
    xport_gte_write_control(0, d << 16 | a & 0xFFFF);
    packed = b << 16 | c & 0xFFFF;
    xport_gte_write_control(1, packed);
    xport_gte_write_control(3, packed);
    xport_gte_write_control(2, (0 - c) & 0xFFFF | d << 16);
    xport_gte_write_control(4, 0 - a);
    xport_gte_write_data(0, d << 17 | a << 1 & 0xFFFF);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x486012);
    for (axis = 0; axis < 3; axis++)
    {
        pass1[axis] = xport_gte_read_data(25 + axis);
    }
    xport_gte_write_data(0, b << 1 & 0xFFFF);
    xport_gte_write_data(1, d << 1);
    xport_gte_execute(0x486012);
    for (axis = 0; axis < 3; axis++)
    {
        pass2[axis] = xport_gte_read_data(25 + axis);
    }
    xport_gte_write_data(0, (0 - (b << 1)) << 16);
    xport_gte_write_data(1, a << 1);
    xport_gte_execute(0x486012);
    pass3[0] = xport_gte_read_data(25);
    pass3[1] = xport_gte_read_data(26);
    matrix[0] = (pass2[0] & 0xFFFF) << 16 | pass1[0] - 4096 & 0xFFFF;
    matrix[1] = (pass1[1] & 0xFFFF) << 16 | pass3[0] & 0xFFFF;
    matrix[2] = (pass3[1] & 0xFFFF) << 16 | pass2[1] - 4096 & 0xFFFF;
    matrix[3] = (pass2[2] & 0xFFFF) << 16 | pass1[2] & 0xFFFF;
    matrix[4] = (sint16)((((c * c) >> 12) + ((d * d) >> 12)) * 2 - 4096);
}

void save_model_pose(MODEL_INSTANCE *model)
{
    model->prev_root = model->root;
    if (model->cur_pose && model->cur_pose != model->prev_pose)
        memcpy(model->prev_pose, model->cur_pose, model->joint_count * sizeof(MODEL_ROTATION));
}

uint32 rot_xy(const MODEL_ROTATION *pose, uint32 bone)
{
    if (bone >= MODEL_JOINT_LIMIT)
        runtime_error("Invalid rotation index", bone);
    return (uint16)pose[bone].x | (uint32)(uint16)pose[bone].y << 16;
}

uint32 rot_zw(const MODEL_ROTATION *pose, uint32 bone)
{
    if (bone >= MODEL_JOINT_LIMIT)
        runtime_error("Invalid rotation index", bone);
    return (uint16)pose[bone].z | (uint32)(uint16)pose[bone].w << 16;
}

static void model_unpack_quat0(uint32 a, uint32 b, MODEL_ROTATION *output)
{
    uint32 combined = (sint32)((uint32)((sint32)b >> 12) << 28) >> 20 | a >> 12 & 0xF0 | a & 15;
    output[0].w = (sint16)((uint16)((uint32)((sint32)a >> 20) << 1));
    output[0].x = (sint16)((uint16)((uint32)((sint32)(a << 16) >> 20) << 1));
    output[0].y = (sint16)((uint16)((sint32)(b << 20) >> 19));
    output[0].z = (sint16)((uint16)(combined << 1));
}

MODEL_ROTATION *unpack_model_rotations(const uint32 *input, MODEL_ROTATION *output, uint32 count)
{
    sint32 pairs;
    uint32 a, b, c, combined;
    pairs = (sint32)count >> 1;
    while (pairs > 0)
    {
        count -= 2;
        b = input[1];
        c = input[2];
        a = input[0];
        input += 3;
        --pairs;
        model_unpack_quat0(a, b, output);
        combined = (uint32)((sint32)c >> 28) << 8 | (c & 15) << 4 | b >> 16 & 15;
        output[1].w = (sint16)((uint16)((uint32)((sint32)(c << 16) >> 20) << 1));
        output[1].x = (sint16)((uint16)((uint32)((sint32)b >> 20) << 1));
        output[1].y = (sint16)((uint16)((uint32)((sint32)(c << 4) >> 20) << 1));
        output[1].z = (sint16)((uint16)(combined << 1));
        output += 2;
    }
    if (count & 1)
    {
        model_unpack_quat0(input[0], input[1], output);
        ++output;
    }
    return output;
}
