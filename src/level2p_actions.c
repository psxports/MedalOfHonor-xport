#include "level2p_actions.h"

#include <stdio.h>
#include <stdlib.h>

#include "actors.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_explosions.h"
#include "level2p_hud.h"
#include "level2p_messages.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "level2p_particles.h"
#include "level2p_scene.h"
#include "models.h"
#include "render.h"
#include "scripts.h"

static void multiplayer_update_trigger_mask(uint32 owner);
static void multiplayer_dispatch_trigger_changes(uint32 owner);
static void multiplayer_enter_trigger(uint32 owner, SCENE_DESCRIPTOR *desc);
static void multiplayer_leave_trigger(uint32 owner, SCENE_DESCRIPTOR *desc);

typedef struct
{
    uint32 kind;
    uint32 other_owner;
    SCENE_DESCRIPTOR *other_instance;
    uint32 category;
    uint32 handler_idx;
} CALLBACK_FILTER;

uint32 multiplayer_script_has_category(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 category)
{
    FUNCTION_MARKER(0x8005309C, "LEVEL2P.BIN");
    if (owner)
        instance = registered_actor_slot(owner)->desc;
    if (!instance)
        return 0;
    for (uint32 i = 0; i < instance->category_count; ++i)
    {
        if ((uint8)instance->categories[i] == category)
            return 1;
    }
    return 0;
}

uint32 multiplayer_script_share_category(uint32 left_owner, SCENE_DESCRIPTOR *left_instance, uint32 right_owner, SCENE_DESCRIPTOR *right_instance, uint32 category)
{
    uint32 left = 0, right = 0;
    FUNCTION_MARKER(0x8005311C, "LEVEL2P.BIN");
    if (left_owner)
        left_instance = registered_actor_slot(left_owner)->desc;
    if (right_owner)
        right_instance = registered_actor_slot(right_owner)->desc;
    if (!left_instance || !right_instance)
        return 0;
    while (left < left_instance->category_count && left_instance->categories[left] >> 16 < category)
    {
        ++left;
    }
    while (right < right_instance->category_count && right_instance->categories[right] >> 16 < category)
    {
        ++right;
    }
    while (left < left_instance->category_count && right < right_instance->category_count)
    {
        uint32 a = left_instance->categories[left];
        uint32 b = right_instance->categories[right];
        if (a >> 16 != category || b >> 16 != category)
            return 0;
        if (a == b)
            return 1;
        if (a < b)
            ++left;
        else
            ++right;
    }
    return 0;
}

void multiplayer_script_set_object_flags(uint32 flags, uint32 object)
{
    FUNCTION_MARKER(0x8006123C, "LEVEL2P.BIN");
    if (object)
        registered_actor_slot(object)->script_flags |= flags;
}

void multiplayer_script_activate_instance(SCENE_DESCRIPTOR *instance)
{
    FUNCTION_MARKER(0x800529C8, "LEVEL2P.BIN");
    if (!(instance->flags & 1))
    {
        instance->flags |= 1;
        multiplayer_spawn_desc(instance);
    }
}

void multiplayer_script_remove_actor(uint32 owner)
{
    FUNCTION_MARKER(0x800529FC, "LEVEL2P.BIN");
    multiplayer_remove_actor(owner);
}

void multiplayer_apply_mission_command(uint32 command, uint32 operand)
{
    FUNCTION_MARKER(0x80052A1C, "LEVEL2P.BIN");
    if (!command)
    {
        level_scene.lighting.fog_depth = (sint16)operand;
        SetFogNear((sint32)(sint16)operand, 400);
    }
    else if (command == 2)
        level_text.primary_complete = operand;
    else if (command == 3)
        level_disp.scene_flags |= 0x24;
}

void multiplayer_script_spawn_effect(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 command)
{
    uint32 origin[3], *pos, axis, count, variation, billboard, x, y, z;
    FUNCTION_MARKER(0x80052A94, "LEVEL2P.BIN");
    if (owner)
        pos = registered_actor_slot(owner)->motion.pos.axis;
    else
    {
        pos = origin;
        for (axis = 0; axis < 3; ++axis)
        {
            sint16 coord = instance->placement.pos.axis[axis];
            pos[axis] = (uint32)coord << 16;
        }
    }
    switch (command)
    {
        case 0:
        case 5:
            multiplayer_create_explosion(owner, 4, 4, 60, 0x10000, 0x1000, 0x40000, 7, instance ? &instance->placement : NULL);
            count = ((random_next() * 5) >> 15) + 15;
            multiplayer_create_particle_burst(pos, 5, count, 40, 25, 80, 30, 0x3FF, 0x3F, 0x3E0, 255, 1, 0x17FFF, 0, 0);
            if (!command)
                multiplayer_play_projectile_sounds(owner);
            break;
        case 1:
        case 6:
            count = ((random_next() * 3) >> 15) + 2;
            variation = ((random_next() * 4) >> 15) + 6;
            multiplayer_create_particle_burst(pos, 1, count, 30, 25, 15, 100, 0x3F4, 0xE0, 0x3E0, 254, 15, 0x10000, 1, variation);
            if (command == 1)
            {
                if ((random_next() * 100) >> 15 < 50)
                {
                    variation = random_next() % 4;
                    multiplayer_play_voice(0, variation, owner, 0xCCCC, 0, 0x8000, 0x2000, 0, 0, 0, 0);
                }
            }
            break;
        case 2:
            billboard = multiplayer_create_repeating_billboards();
            if (!billboard)
                break;
            x = pos[0];
            y = pos[1];
            z = pos[2];
            registered_actor_slot(billboard)->motion.pos.wrap.x = x;
            registered_actor_slot(billboard)->motion.pos.wrap.y = y;
            registered_actor_slot(billboard)->motion.pos.wrap.z = z;
            multiplayer_insert_after_cameras(billboard);
            break;
        case 3:
            count = ((random_next() * 5) >> 15) + 15;
            multiplayer_create_particle_burst(pos, 5, count, 40, 25, 15, 100, 0x3F4, 0xE0, 0x3E0, 254, 15, 0x17FFF, 0, 0);
            break;
        case 4:
            billboard = multiplayer_create_explosion(owner, 18, 30, 800, 0x40000, 0x5000, 0x140000, 3, instance ? &instance->placement : NULL);
            if (billboard)
                registered_actor_slot(billboard)->col_mask = 0x88004450;
            multiplayer_play_projectile_sounds(owner);
            multiplayer_create_scr_flash(1, 1, 2, 2, 192, 192, 192, 128, 128, 128);
            break;
        case 7:
        case 8:
            multiplayer_create_explosion(owner, 6, 10, 15, 0x3000, 0x200, 0x20000, 5, instance ? &instance->placement : NULL);
            count = ((random_next() * 3) >> 15) + 2;
            variation = ((random_next() * 4) >> 15) + 6;
            multiplayer_create_particle_burst(pos, 1, count, 30, 25, 15, 100, 0x3F4, 0xE0, 0x3E0, 254, 15, 0x10000, 1, variation);
            if (command == 7)
                multiplayer_play_projectile_sounds(owner);
            break;
    }
}

uint32 multiplayer_script_play_voice(uint32 owner, SCENE_DESCRIPTOR *unused, uint32 command, uint32 bank, uint32 sample, uint32 pitch, uint32 pitch_random, uint32 volume, uint32 volume_random)
{
    FUNCTION_MARKER(0x80052F54, "LEVEL2P.BIN");

    if (bank)
        --bank;
    return multiplayer_play_voice((sint16)bank, sample, owner, volume, volume_random, pitch, pitch_random, 0, command == 3, 0, 0);
}

void multiplayer_script_stop_voice(uint32 channel)
{
    FUNCTION_MARKER(0x80052FC4, "LEVEL2P.BIN");
    multiplayer_stop_voice(channel);
}

void multiplayer_show_message(SCENE_DESCRIPTOR *unused_instance, uint32 unused_owner, uint32 text_id)
{
    uint32 y;
    const char *text;
    FUNCTION_MARKER(0x80052FE4, "LEVEL2P.BIN");
    if ((sint32)level_text.count >= 50)
        return;
    if (text_id != level_text.last_message)
    {
        y = level_text.message_y;
        level_text.last_message = text_id;
        y += 12;
        level_text.message_y = y;
        if ((sint32)y > 156)
            level_text.message_y = 120;
    }
    text = hud_message(text_id);
    multiplayer_add_text(text, 20, level_text.message_y, 128, 128, 128, 1, 100, 255, 3, 0);
}

uint32 multiplayer_script_query_actor_flag(uint32 owner, uint32 instance, uint32 selector)
{
    FUNCTION_MARKER(0x80053274, "LEVEL2P.BIN");
    return script_test_actor_flag(selector, owner, 1);
}

void multiplayer_set_objective(uint32 id, uint32 text_id)
{
    uint32 count, idx;
    FUNCTION_MARKER(0x800532AC, "LEVEL2P.BIN");
    count = level_text.objective_count;
    for (idx = 0; idx < count; ++idx)
    {
        if (level_text.objectives[idx].id == id)
            break;
    }
    if (idx >= 10)
        runtime_error("Invalid objective slot", idx);
    if (idx == count)
        ++level_text.objective_count;
    level_text.objectives[idx].complete = 0;
    level_text.objectives[idx].text_id = text_id;
    level_text.objectives[idx].text = hud_message(text_id);
    level_text.objectives[idx].id = id;
}

void multiplayer_remove_objective(uint32 id)
{
    uint32 count, idx = 0, last;
    FUNCTION_MARKER(0x8005338C, "LEVEL2P.BIN");
    count = level_text.objective_count;
    if ((sint32)count <= 0)
        return;
    for (; (sint32)idx < (sint32)count; ++idx)
    {
        if (level_text.objectives[idx].id == id)
            break;
    }
    if (idx == count)
        return;
    last = level_text.objective_count - 1;
    level_text.objective_count = last;
    level_text.objectives[idx] = level_text.objectives[last];
}

void multiplayer_complete_objective(uint32 id)
{
    uint32 count, idx;
    FUNCTION_MARKER(0x80053430, "LEVEL2P.BIN");
    count = level_text.objective_count;
    if ((sint32)count <= 0)
        return;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx)
    {
        if (level_text.objectives[idx].id == id)
        {
            level_text.objectives[idx].complete = 1;
            return;
        }
    }
}

void multiplayer_script_advance_face(uint32 id)
{
    FUNCTION_MARKER(0x8005348C, "LEVEL2P.BIN");
    multiplayer_advance_face_anim(id);
}

void multiplayer_script_set_face_frame(uint32 face_id, uint32 frame)
{
    FUNCTION_MARKER(0x800534AC, "LEVEL2P.BIN");
    multiplayer_set_face_frame(face_id, frame);
}

uint32 multiplayer_objective_complete(uint32 id)
{
    uint32 count, idx;
    FUNCTION_MARKER(0x800534CC, "LEVEL2P.BIN");
    count = level_text.objective_count;
    if ((sint32)count <= 0)
        return 1;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx)
    {
        if (level_text.objectives[idx].id == id)
            return level_text.objectives[idx].complete;
    }
    return 1;
}

uint32 multiplayer_script_test_actor_flag_zero(uint32 owner)
{
    FUNCTION_MARKER(0x80053528, "LEVEL2P.BIN");
    return registered_actor_slot(owner)->flags & 1;
}

uint32 multiplayer_script_test_actor_flag_29(uint32 owner)
{
    FUNCTION_MARKER(0x80053534, "LEVEL2P.BIN");
    return (registered_actor_slot(owner)->flags & 0x20000000) != 0;
}

static uint32 script_stack_operand(uint32 idx)
{
    return script_operand(idx)->value;
}

static void script_stack_push(uint32 operand)
{
    uint32 idx = script_stack.top + 1;
    script_stack.top = idx;
    script_operand(idx)->value = operand;
}

static uint32 callback_filter(CALLBACK_FILTER *filter, const char *diagnostic)
{
    uint32 idx = script_stack.top, remaining;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    filter->kind = script_stack_operand(idx - 1);
    filter->handler_idx = script_stack_operand(idx);
    filter->other_owner = 0;
    filter->other_instance = 0;
    filter->category = 0xFFFFFFFF;
    switch (filter->kind)
    {
        case 0:
            return 1;
        case 1:
        case 2:
            remaining = script_stack.top;
            filter->category = script_stack_operand(remaining);
            script_stack.top = remaining - 1;
            return 1;
        case 3:
        case 4:
            remaining = script_stack.top;
            filter->other_instance = script_desc(script_stack_operand(remaining));
            filter->other_owner = script_stack_operand(remaining - 1);
            script_stack.top = remaining - 1;
            script_stack.top = remaining - 2;
            return 1;
        case 5:
            remaining = script_stack.top;
            filter->other_instance = script_desc(script_stack_operand(remaining));
            filter->other_owner = script_stack_operand(remaining - 1);
            filter->category = script_stack_operand(remaining - 2);
            script_stack.top = remaining - 1;
            script_stack.top = remaining - 2;
            script_stack.top = remaining - 3;
            return 1;
        default:
            printf(diagnostic, (sint32)filter->kind);
            return 0;
    }
}

void multiplayer_command_register(const SCRIPT_MESSAGE *message, const SCRIPT_PROGRAM *handlers, uint32 handler_id)
{
    const SCRIPT_EVENT *handler;
    FUNCTION_MARKER(0x80064658, "LEVEL2P.BIN");
    CALLBACK_FILTER filter;
    SCENE_DESCRIPTOR *instance;
    uint32 owner;
    if (!callback_filter(&filter, "Fatal Error: Unhandled FilterType(%d) for Func_RegisterMsg.\n"))
        return;
    handler = multiplayer_script_handler_rec(filter.handler_idx, handlers);
    if (!handler)
        return;
    owner = resolve_actor_handle(message->handles[0]);
    instance = message->instances[0];
    multiplayer_register_message(handler->event, owner, instance, filter.kind, filter.other_owner, filter.other_instance, filter.category, handlers->file_offset + handler->offset, handler_id);
}

void multiplayer_command_unregister(const SCRIPT_MESSAGE *message, const SCRIPT_PROGRAM *handlers)
{
    const SCRIPT_EVENT *handler;
    FUNCTION_MARKER(0x80064858, "LEVEL2P.BIN");
    CALLBACK_FILTER filter;
    SCENE_DESCRIPTOR *instance;
    uint32 owner;
    if (!callback_filter(&filter, "Fatal Error: Unhandled FilterType(%d) for Func_UnregisterMsg.\n"))
        return;
    handler = multiplayer_script_handler_rec(filter.handler_idx, handlers);
    if (!handler)
        return;
    owner = resolve_actor_handle(message->handles[0]);
    instance = message->instances[0];
    multiplayer_unregister_message(handler->event, owner, instance, filter.kind, filter.other_owner, filter.other_instance, filter.category);
}

void multiplayer_command_send(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80064A34, "LEVEL2P.BIN");
    SCENE_DESCRIPTOR *instance;
    uint32 idx, handle, event, owner;
    idx = script_stack.top;
    script_stack.top = idx - 1;
    handle = message->handles[0];
    event = script_operand(idx)->value;
    owner = resolve_actor_handle(handle);
    instance = message->instances[0];
    multiplayer_send_message(event, owner, instance, 0, 0);
}

void multiplayer_command_send_to_receiver(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80064AAC, "LEVEL2P.BIN");
    SCENE_DESCRIPTOR *receiver = 0, *instance;
    uint32 idx, sel, event, owner;
    idx = script_stack.top;
    script_stack.top = idx - 2;
    script_stack.top = idx - 3;
    sel = script_operand(idx - 2)->value;
    event = script_operand(idx)->value;
    if (sel)
        receiver = registered_actor_slot(sel)->desc;
    owner = resolve_actor_handle(message->handles[0]);
    instance = message->instances[0];
    multiplayer_send_message(event, owner, instance, 0, receiver);
}

void multiplayer_command_set_object_flags(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80064B4C, "LEVEL2P.BIN");
    uint32 idx, handle, flags;
    idx = script_stack.top;
    script_stack.top = idx - 1;
    handle = message->handles[0];
    flags = script_operand(idx)->value;
    multiplayer_script_set_object_flags(flags, resolve_actor_handle(handle));
}

void multiplayer_command_activate_instance(void)
{
    SCENE_DESCRIPTOR *trigger;
    uint32 idx, unused_operand;
    FUNCTION_MARKER(0x80064BB8, "LEVEL2P.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    trigger = script_desc(script_operand(idx)->value);
    unused_operand = script_operand(idx - 1)->value;
    (void)unused_operand;
    multiplayer_script_activate_instance(trigger);
}

void multiplayer_command_remove_actor(void)
{
    uint32 idx, owner;
    FUNCTION_MARKER(0x80064C10, "LEVEL2P.BIN");
    idx = script_stack.top;
    owner = script_operand(idx)->value;
    script_stack.top = idx - 1;
    if (owner)
        multiplayer_script_remove_actor(owner);
}

void multiplayer_command_spawn_effect(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80064C58, "LEVEL2P.BIN");
    SCENE_DESCRIPTOR *instance;
    uint32 idx, handle, command, owner;
    idx = script_stack.top;
    script_stack.top = idx - 1;
    handle = message->handles[0];
    command = script_operand(idx)->value;
    owner = resolve_actor_handle(handle);
    instance = message->instances[0];
    multiplayer_script_spawn_effect(owner, instance, command);
}

void multiplayer_command_play_voice(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80064CCC, "LEVEL2P.BIN");
    uint32 idx, command, bank, sample, pitch, pitch_random, volume, volume_random;
    SCENE_DESCRIPTOR *instance;
    uint32 handle, owner, channel;
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    script_stack.top = idx - 3;
    script_stack.top = idx - 4;
    script_stack.top = idx - 5;
    script_stack.top = idx - 6;
    script_stack.top = idx - 7;
    command = script_operand(idx)->value;
    bank = script_operand(idx - 1)->value;
    sample = script_operand(idx - 2)->value;
    pitch = script_operand(idx - 3)->value;
    pitch_random = script_operand(idx - 4)->value;
    volume = script_operand(idx - 5)->value;
    handle = message->handles[0];
    volume_random = script_operand(idx - 6)->value;
    owner = resolve_actor_handle(handle);
    instance = message->instances[0];
    channel = multiplayer_script_play_voice(owner, instance, command, bank, sample, pitch, pitch_random, volume, volume_random);
    if (command == 3)
    {
        idx = script_stack.top + 1;
        script_stack.top = idx;
        script_operand(idx)->value = channel;
    }
}

void multiplayer_command_stop_voice(void)
{
    uint32 idx, channel;
    FUNCTION_MARKER(0x80064E08, "LEVEL2P.BIN");
    idx = script_stack.top;
    channel = script_operand(idx)->value;
    script_stack.top = idx - 1;
    multiplayer_script_stop_voice(channel);
}

void multiplayer_command_mission_command(void)
{
    uint32 idx, operation, operand;
    FUNCTION_MARKER(0x80064E48, "LEVEL2P.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    operation = script_operand(idx - 1)->value;
    operand = script_operand(idx)->value;
    multiplayer_apply_mission_command(operation, operand);
}

void multiplayer_command_query_actor_flag(void)
{
    uint32 idx, owner, instance, selector;
    FUNCTION_MARKER(0x80064EA0, "LEVEL2P.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    owner = script_stack_operand(idx - 2);
    instance = script_stack_operand(idx - 1);
    selector = script_stack_operand(idx);
    script_stack.top = idx - 3;
    script_stack_push(multiplayer_script_query_actor_flag(owner, instance, selector));
}

void multiplayer_command_set_objective(void)
{
    uint32 idx, objective_id, text_id;
    FUNCTION_MARKER(0x80064F30, "LEVEL2P.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    objective_id = script_operand(idx)->value;
    text_id = script_operand(idx - 1)->value;
    multiplayer_set_objective(objective_id, text_id);
}

void multiplayer_command_remove_objective(void)
{
    uint32 idx, id;
    FUNCTION_MARKER(0x80064F88, "LEVEL2P.BIN");
    idx = script_stack.top;
    id = script_stack_operand(idx);
    script_stack.top = idx - 1;
    multiplayer_remove_objective(id);
}

void multiplayer_command_complete_objective(void)
{
    uint32 idx, id;
    FUNCTION_MARKER(0x80064FC8, "LEVEL2P.BIN");
    idx = script_stack.top;
    id = script_stack_operand(idx);
    script_stack.top = idx - 1;
    multiplayer_complete_objective(id);
}

void multiplayer_command_objective_complete(void)
{
    uint32 idx, id;
    FUNCTION_MARKER(0x80065008, "LEVEL2P.BIN");
    idx = script_stack.top;
    id = script_stack_operand(idx);
    script_stack.top = idx - 1;
    script_stack_push(multiplayer_objective_complete(id));
}

void multiplayer_command_advance_face(void)
{
    uint32 idx, id;
    FUNCTION_MARKER(0x80065070, "LEVEL2P.BIN");
    idx = script_stack.top;
    id = script_stack_operand(idx);
    script_stack.top = idx - 1;
    multiplayer_script_advance_face(id);
}

void multiplayer_command_set_face_frame(void)
{
    uint32 idx, face_id, frame;
    FUNCTION_MARKER(0x800650B0, "LEVEL2P.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    face_id = script_operand(idx - 1)->value;
    frame = script_operand(idx)->value;
    multiplayer_script_set_face_frame(face_id, frame);
}

void multiplayer_command_show_message(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80065108, "LEVEL2P.BIN");
    SCENE_DESCRIPTOR *instance;
    uint32 idx, handle, text_id, owner;
    idx = script_stack.top;
    script_stack.top = idx - 1;
    handle = message->handles[0];
    text_id = script_operand(idx)->value;
    owner = resolve_actor_handle(handle);
    instance = message->instances[0];
    multiplayer_show_message(instance, owner, text_id);
}

void multiplayer_command_has_category(void)
{
    SCENE_DESCRIPTOR *instance;
    uint32 idx, owner, category;
    FUNCTION_MARKER(0x8006517C, "LEVEL2P.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    owner = script_stack_operand(idx - 2);
    instance = script_desc(script_stack_operand(idx - 1));
    category = script_stack_operand(idx);
    script_stack.top = idx - 3;
    script_stack_push(multiplayer_script_has_category(owner, instance, category));
}

void multiplayer_command_share_category(void)
{
    SCENE_DESCRIPTOR *left_instance, *right_instance;
    uint32 idx, category, left_owner, right_owner;
    FUNCTION_MARKER(0x8006520C, "LEVEL2P.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    script_stack.top = idx - 3;
    script_stack.top = idx - 4;
    category = script_stack_operand(idx);
    left_instance = script_desc(script_stack_operand(idx - 1));
    left_owner = script_stack_operand(idx - 2);
    right_instance = script_desc(script_stack_operand(idx - 3));
    right_owner = script_stack_operand(idx - 4);
    script_stack.top = idx - 5;
    script_stack_push(multiplayer_script_share_category(left_owner, left_instance, right_owner, right_instance, category));
}

static void multiplayer_send_active_trigger_events(uint32 owner, SCENE_DESCRIPTOR *trigger)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x80083584, "LEVEL2P.BIN");
    list = &trigger->messages.active;
    for (idx = 0; idx < list->count; ++idx)
    {
        multiplayer_send_without_receiver(list->events[idx], 0, trigger, owner);
    }
}

void multiplayer_notify_active_triggers(uint32 owner)
{
    ACTOR_TRIGGERS *triggers;
    const sint16 *cursor;
    uint32 mask, idx;
    FUNCTION_MARKER(0x80083618, "LEVEL2P.BIN");
    triggers = actor_triggers(owner);
    mask = triggers->mask;
    idx = triggers->current;
    if (idx == 0xFFFF)
        return;
    cursor = scene_trigger_list(idx)->indices;
    while (mask)
    {
        if (mask & 1)
        {
            sint32 trigger_idx = *cursor;
            multiplayer_send_active_trigger_events(owner, scene_desc(trigger_idx));
        }
        mask >>= 1;
        ++cursor;
    }
}

void multiplayer_check_actor_triggers(uint32 owner)
{
    uint32 flags;
    FUNCTION_MARKER(0x80083550, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->flags;
    if (flags & 0x51)
        multiplayer_update_trigger_mask(owner);
}

static void multiplayer_update_trigger_mask(uint32 owner)
{
    ACTOR_TRIGGERS *triggers;
    sint16 point[3], first_coordinate;
    SCENE_DESCRIPTOR *desc;
    uint32 published_mask, idx, flags, bit, mask = 0, check;
    FUNCTION_MARKER(0x800833A8, "LEVEL2P.BIN");
    triggers = actor_triggers(owner);
    first_coordinate = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    idx = triggers->current;
    flags = registered_actor_slot(owner)->flags;
    point[0] = first_coordinate;
    point[1] = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
    point[2] = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    if (idx != 0xFFFF)
    {
        const TRIGGER_LIST *list = scene_trigger_list(idx);
        const sint16 *entry = list->indices, *end = entry + list->count;
        if (entry != end)
        {
            bit = 1u << (list->count & 31);
            do
            {
                desc = scene_desc((uint32)*entry);
                if (flags & 1)
                {
                    check = !desc->kind || desc->messages.player_enter.count || desc->messages.player_exit.count || desc->messages.active.count;
                }
                else
                {
                    check = desc->kind && (desc->messages.actor_enter.count || desc->messages.actor_exit.count);
                }
                if (check)
                {
                    if (trigger_contains_point(point, 0, desc))
                        mask |= bit;
                }
                ++entry;
                mask >>= 1;
            } while (entry != end);
        }
    }
    triggers->mask = mask;
    multiplayer_dispatch_trigger_changes(owner);
    published_mask = triggers->mask;
    triggers->prev = triggers->current;
    triggers->prev_mask = published_mask;
}

static void multiplayer_dispatch_trigger_changes(uint32 owner)
{
    ACTOR_TRIGGERS *triggers;
    uint32 current, prev, entering, leaving, changed, bit, old_bit, trigger_idx, prev_trigger_idx;
    const TRIGGER_LIST *list, *old_list;
    const sint16 *cursor, *old_cursor, *end, *old_end;
    FUNCTION_MARKER(0x80083088, "LEVEL2P.BIN");
    triggers = actor_triggers(owner);
    current = triggers->current;
    prev = triggers->prev;
    if (current == 0xFFFF && prev == current)
        return;
    if (current == 0xFFFF || prev == 0xFFFF || current == prev)
    {
        entering = current == 0xFFFF ? 0 : triggers->mask;
        leaving = prev == 0xFFFF ? 0 : triggers->prev_mask;
        changed = entering ^ leaving;
        entering &= changed;
        leaving &= changed;
        list = scene_trigger_list(current == 0xFFFF ? prev : current);
        cursor = list->indices;
        while (leaving)
        {
            if (leaving & 1)
                multiplayer_leave_trigger(owner, scene_desc((uint32)*cursor));
            leaving >>= 1;
            ++cursor;
        }
        cursor = list->indices;
        while (entering)
        {
            if (entering & 1)
                multiplayer_enter_trigger(owner, scene_desc((uint32)*cursor));
            entering >>= 1;
            ++cursor;
        }
        return;
    }
    list = scene_trigger_list(current);
    old_list = scene_trigger_list(prev);
    cursor = list->indices;
    old_cursor = old_list->indices;
    end = cursor + list->count;
    old_end = old_cursor + old_list->count;
    bit = old_bit = 1;
    while (cursor != end && old_cursor != old_end)
    {
        trigger_idx = (uint32)*cursor;
        prev_trigger_idx = (uint32)*old_cursor;
        if (trigger_idx == prev_trigger_idx)
        {
            leaving = (triggers->prev_mask & old_bit) != 0;
            if ((triggers->mask & bit) != 0 != leaving)
            {
                if (leaving)
                    multiplayer_leave_trigger(owner, scene_desc(trigger_idx));
                else
                    multiplayer_enter_trigger(owner, scene_desc(trigger_idx));
            }
        }
        if (trigger_idx <= prev_trigger_idx)
        {
            ++cursor;
            bit <<= 1;
        }
        if (prev_trigger_idx <= trigger_idx)
        {
            ++old_cursor;
            old_bit <<= 1;
        }
    }
    while (old_cursor != old_end)
    {
        if (triggers->prev_mask & old_bit)
            multiplayer_leave_trigger(owner, scene_desc((uint32)*old_cursor));
        ++old_cursor;
        old_bit <<= 1;
    }
    while (cursor != end)
    {
        if (triggers->mask & bit)
            multiplayer_enter_trigger(owner, scene_desc((uint32)*cursor));
        ++cursor;
        bit <<= 1;
    }
}

static uint32 multiplayer_test_trigger_sphere(const sint16 *point, uint32 radius, const sint16 *center, uint32 shape_radius)
{
    sint32 y, z, center_y, center_z;
    uint32 mac_x, mac_y, sq;
    FUNCTION_MARKER(0x80082930, "LEVEL2P.BIN");

    y = point[1];
    z = point[2];
    center_y = center[1];
    center_z = center[2];
    xport_gte_write_data(9, point[0] - center[0]);
    xport_gte_write_data(10, (uint32)(y - center_y));
    xport_gte_write_data(11, (uint32)(z - center_z));
    xport_gte_execute(0xA00428);
    radius += shape_radius;
    sq = radius * radius;
    mac_x = xport_gte_read_data(25);
    mac_y = xport_gte_read_data(26);
    return (sint32)(sq - (mac_x + mac_y + xport_gte_read_data(27))) > 0;
}

static uint32 multiplayer_test_trigger_cylinder(const sint16 *point, const sint16 *center, uint32 radius, uint32 first_height, uint32 second_height)
{
    uint32 lower, upper, swap_limit, x, z;
    sint32 dy;
    FUNCTION_MARKER(0x80082998, "LEVEL2P.BIN");
    lower = 0 - first_height;
    upper = 0 - second_height;
    if ((sint32)upper < (sint32)lower)
    {
        swap_limit = lower;
        lower = upper;
        upper = swap_limit;
    }
    dy = point[1] - center[1];
    if (dy < (sint32)lower || dy > (sint32)upper)
        return 0;

    x = point[0] - center[0];
    z = point[2] - center[2];
    if ((sint32)(0 - x) > (sint32)radius || (sint32)x > (sint32)radius || (sint32)(0 - z) > (sint32)radius || (sint32)z > (sint32)radius)
        return 0;
    return (sint32)(radius * radius - (x * x + z * z)) > 0;
}

static uint32 multiplayer_test_trigger_box(const sint16 *point, SCENE_DESCRIPTOR *desc)
{
    SVECTOR angles = {0};
    MATRIX matrix = {0};
    PsxGteContext context;
    uint32 local_x, local_y, local_z;
    uint16 center_x, center_y, center_z, angle_x, angle_y, angle_z, z_word;
    sint32 extent_x, extent_y, extent_z, point_y, point_z, x, y, z;
    FUNCTION_MARKER(0x80082A60, "LEVEL2P.BIN");
    extent_x = desc->placement.extents.x;
    extent_y = desc->placement.extents.y;
    extent_z = desc->placement.extents.z;
    center_x = desc->placement.pos.x;
    center_y = desc->placement.pos.y;
    center_z = desc->placement.pos.z;
    point_y = point[1];
    point_z = point[2];
    x = abs(point[0] - (sint16)center_x);
    y = abs(point_y - (sint16)center_y);
    z = abs(point_z - (sint16)center_z);
    extent_x = abs(extent_x) >> 1;
    extent_y = abs(extent_y) >> 1;
    extent_z = abs(extent_z) >> 1;
    if (x > extent_x || y > extent_y || z > extent_z)
        return 0;
    angle_x = (uint16)-desc->placement.rot.x;
    angle_y = (uint16)-desc->placement.rot.y;
    angle_z = (uint16)-desc->placement.rot.z;
    if (!(angle_x || angle_y || angle_z))
        return 1;
    angles.vx = (sint16)angle_x;
    angles.vy = (sint16)angle_y;
    angles.vz = (sint16)angle_z;
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&context);
    SetRotMatrix(&matrix);
    z_word = (uint16)(center_z - point[2]);
    xport_gte_write_data(0, ((uint16)(center_x - (uint16)point[0])) | (uint32)((uint16)(center_y - (uint16)point[1])) << 16);
    xport_gte_write_data(1, z_word);
    xport_gte_execute(0x486012);
    local_x = xport_gte_read_data(25);
    local_y = xport_gte_read_data(26);
    local_z = xport_gte_read_data(27);
    /* sf12 bounds these MACs to786432, so abs cannot receive INT_MIN */
    x = abs((sint32)local_x);
    y = abs((sint32)local_y);
    z = abs((sint32)local_z);
    return x <= extent_x && y <= extent_y && z <= extent_z;
}

static uint32 multiplayer_test_trigger_volume(const sint16 *point, uint32 extra, SCENE_DESCRIPTOR *desc)
{
    uint32 inside;
    FUNCTION_MARKER(0x80082CD8, "LEVEL2P.BIN");
    /* the original descriptor and shape pointers are unchecked */
    if (!desc->placement.shape)
    {
        inside = multiplayer_test_trigger_sphere(point, extra, desc->placement.pos.axis, desc->placement.extents.x);
    }
    else if (desc->placement.shape == 1)
    {
        inside = multiplayer_test_trigger_cylinder(point, desc->placement.pos.axis, desc->placement.extents.x, desc->placement.extents.y, desc->placement.extents.z);
    }
    else if (desc->placement.shape == 2)
        inside = multiplayer_test_trigger_box(point, desc);
    else
        return 0;
    return inside != 0;
}

static void multiplayer_send_player_enter_events(uint32 owner, SCENE_DESCRIPTOR *desc)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x80082D90, "LEVEL2P.BIN");
    list = &desc->messages.player_enter;
    for (idx = 0; idx < list->count; ++idx)
    {
        multiplayer_send_without_receiver(list->events[idx], 0, desc, owner);
    }
}

static void multiplayer_send_actor_enter_events(uint32 owner, SCENE_DESCRIPTOR *desc)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x80082E14, "LEVEL2P.BIN");
    list = &desc->messages.actor_enter;
    for (idx = 0; idx < list->count; ++idx)
    {
        multiplayer_send_without_receiver(list->events[idx], 0, desc, owner);
    }
}

static void multiplayer_send_player_exit_events(uint32 owner, SCENE_DESCRIPTOR *desc)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x80082F0C, "LEVEL2P.BIN");
    list = &desc->messages.player_exit;
    for (idx = 0; idx < list->count; ++idx)
    {
        multiplayer_send_without_receiver(list->events[idx], 0, desc, owner);
    }
}

static void multiplayer_send_actor_exit_events(uint32 owner, SCENE_DESCRIPTOR *desc)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x80082F90, "LEVEL2P.BIN");
    list = &desc->messages.actor_exit;
    for (idx = 0; idx < list->count; ++idx)
    {
        multiplayer_send_without_receiver(list->events[idx], 0, desc, owner);
    }
}

static void multiplayer_enter_trigger(uint32 owner, SCENE_DESCRIPTOR *desc)
{
    uint32 flags;
    FUNCTION_MARKER(0x80082E98, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->flags;
    if (flags & 1)
    {
        if (!desc->kind)
            multiplayer_activate_scene_desc(desc);
        else
            multiplayer_send_player_enter_events(owner, desc);
    }
    else if (flags & 0x50)
        multiplayer_send_actor_enter_events(owner, desc);
}

static void multiplayer_leave_trigger(uint32 owner, SCENE_DESCRIPTOR *desc)
{
    uint32 flags;
    FUNCTION_MARKER(0x80083014, "LEVEL2P.BIN");
    if (!desc->kind)
        multiplayer_deactivate_scene_desc(desc);
    else
    {
        flags = registered_actor_slot(owner)->flags;
        if (flags & 1)
            multiplayer_send_player_exit_events(owner, desc);
        else if (flags & 0x50)
            multiplayer_send_actor_exit_events(owner, desc);
    }
}
