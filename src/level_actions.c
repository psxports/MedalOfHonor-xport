#include "level_actions.h"

#include <stdio.h>
#include <string.h>

#include "actors.h"
#include "audio.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "graphics.h"
#include "hud.h"
#include "level_actors.h"
#include "level_combat.h"
#include "level_explosions.h"
#include "level_hud.h"
#include "level_messages.h"
#include "level_models.h"
#include "level_music.h"
#include "level_particles.h"
#include "level_scene.h"
#include "models.h"
#include "render.h"
#include "scripts.h"
#include "sound.h"

static void level_mark_script_pos_change(uint32 owner);
static void level_enter_trigger(uint32 object, SCENE_DESCRIPTOR *desc);
static void level_send_player_enter_events(uint32 object, SCENE_DESCRIPTOR *desc);

uint32 level_script_query_actor_flag(uint32 owner, uint32 instance, uint32 selector)
{
    FUNCTION_MARKER(0x800536F4, "LEVEL.BIN");
    return script_test_actor_flag(selector, owner, 0);
}

static void level_apply_script_pos_by_kind(uint32 owner)
{
    uint32 kind;
    FUNCTION_MARKER(0x8006D788, "LEVEL.BIN");
    kind = registered_actor_slot(owner)->kind;
    if (kind == 0x1402)
        level_mark_script_pos_change(owner);
    else if (kind == 0x1774)
        level_aim_from_mirrored_pos(owner);
}

void level_script_remove_actor(uint32 owner)
{
    FUNCTION_MARKER(0x80052DA4, "LEVEL.BIN");
    level_remove_actor(owner);
}

void level_script_spawn_effect(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 command)
{
    uint32 origin[3], *pos, axis, count, variation, billboard, x, y, z;
    FUNCTION_MARKER(0x80052F14, "LEVEL.BIN");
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
            level_create_explosion(owner, 4, 4, 60, 0x10000, 0x1000, 0x40000, 7, instance ? &instance->placement : NULL);
            count = ((random_next() * 5) >> 15) + 15;
            level_create_particle_burst(pos, 5, count, 40, 25, 80, 30, 0x3FF, 0x3F, 0x3E0, 255, 1, 0x17FFF, 0, 0);
            if (!command)
                level_play_projectile_sounds(owner);
            break;
        case 1:
        case 6:
            count = ((random_next() * 3) >> 15) + 2;
            variation = ((random_next() * 4) >> 15) + 6;
            level_create_particle_burst(pos, 1, count, 30, 25, 15, 100, 0x3F4, 0xE0, 0x3E0, 254, 15, 0x10000, 1, variation);
            if (command == 1)
            {
                if ((random_next() * 100) >> 15 < 50)
                {
                    variation = random_next() % 4;
                    level_play_voice(0, variation, owner, 0xCCCC, 0, 0x8000, 0x2000, 0, 0, 0, 0);
                }
            }
            break;
        case 2:
            billboard = level_create_repeating_billboards();
            if (!billboard)
                break;
            x = pos[0];
            y = pos[1];
            z = pos[2];
            registered_actor_slot(billboard)->motion.pos.wrap.x = x;
            registered_actor_slot(billboard)->motion.pos.wrap.y = y;
            registered_actor_slot(billboard)->motion.pos.wrap.z = z;
            level_insert_after_cameras(billboard);
            break;
        case 3:
            count = ((random_next() * 5) >> 15) + 15;
            level_create_particle_burst(pos, 5, count, 40, 25, 15, 100, 0x3F4, 0xE0, 0x3E0, 254, 15, 0x17FFF, 0, 0);
            break;
        case 4:
            billboard = level_create_explosion(owner, 18, 30, 800, 0x40000, 0x5000, 0x140000, 3, instance ? &instance->placement : NULL);
            if (billboard)
                registered_actor_slot(billboard)->col_mask = 0x88004450;
            level_play_projectile_sounds(owner);
            level_create_scr_flash(1, 1, 2, 2, 192, 192, 192, 128, 128, 128);
            break;
        case 7:
        case 8:
            level_create_explosion(owner, 6, 10, 15, 0x3000, 0x200, 0x20000, 5, instance ? &instance->placement : NULL);
            count = ((random_next() * 3) >> 15) + 2;
            variation = ((random_next() * 4) >> 15) + 6;
            level_create_particle_burst(pos, 1, count, 30, 25, 15, 100, 0x3F4, 0xE0, 0x3E0, 254, 15, 0x10000, 1, variation);
            if (command == 7)
                level_play_projectile_sounds(owner);
            break;
    }
}

uint32 level_script_play_voice(uint32 owner, SCENE_DESCRIPTOR *unused, uint32 command, uint32 bank, uint32 sample, uint32 pitch, uint32 pitch_random, uint32 volume, uint32 volume_random)
{
    FUNCTION_MARKER(0x800533D4, "LEVEL.BIN");

    if (bank)
        --bank;
    return level_play_voice((sint16)bank, sample, owner, volume, volume_random, pitch, pitch_random, 0, command == 3, 0, 0);
}

void level_script_stop_voice(uint32 channel)
{
    FUNCTION_MARKER(0x80053444, "LEVEL.BIN");
    level_stop_voice(channel);
}

void level_show_message(SCENE_DESCRIPTOR *unused_instance, uint32 unused_owner, uint32 text_id)
{
    uint32 y;
    const char *text;
    FUNCTION_MARKER(0x80053464, "LEVEL.BIN");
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
    level_add_text(text, 20, level_text.message_y, 128, 128, 128, 1, 100, 255, 3, 0);
}

uint32 level_script_has_category(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 category)
{
    FUNCTION_MARKER(0x8005351C, "LEVEL.BIN");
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

uint32 level_script_test_actor_flag_zero(uint32 owner)
{
    FUNCTION_MARKER(0x800539A8, "LEVEL.BIN");
    return registered_actor_slot(owner)->flags & 1;
}

uint32 level_script_test_actor_flag_29(uint32 owner)
{
    FUNCTION_MARKER(0x800539B4, "LEVEL.BIN");
    return (registered_actor_slot(owner)->flags & 0x20000000) != 0;
}

void level_remove_objective(uint32 id)
{
    uint32 count, idx = 0, last;
    FUNCTION_MARKER(0x8005380C, "LEVEL.BIN");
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

void level_complete_objective(uint32 id)
{
    uint32 count, idx;
    FUNCTION_MARKER(0x800538B0, "LEVEL.BIN");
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

void level_script_advance_face(uint32 id)
{
    FUNCTION_MARKER(0x8005390C, "LEVEL.BIN");
    level_advance_face_anim(id);
}

void level_script_set_face_frame(uint32 face_id, uint32 frame)
{
    FUNCTION_MARKER(0x8005392C, "LEVEL.BIN");
    level_set_face_frame(face_id, frame);
}

uint32 level_objective_complete(uint32 id)
{
    uint32 count, idx;
    FUNCTION_MARKER(0x8005394C, "LEVEL.BIN");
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

void level_copy_script_transform(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 src)
{
    uint32 idx, component;
    FUNCTION_MARKER(0x800539C8, "LEVEL.BIN");
    if (src)
    {
        for (idx = 0; idx < 6; ++idx)
        {
            component = idx < 3 ? registered_actor_slot(src)->motion.pos.axis[idx] : registered_actor_slot(src)->motion.rot.axis[idx - 3];
            component = (component + 1) >> 1;
            registered_actor_slot(owner)->script_pos.axis[idx % 3] = (sint16)component;
        }
        return;
    }
    if (!instance)
        return;
    memcpy(registered_actor_slot(owner)->script_pos.axis, instance->placement.pos.axis, sizeof(instance->placement.pos.axis));
    memcpy(registered_actor_slot(owner)->script_rot.axis, instance->placement.rot.axis, sizeof(instance->placement.rot.axis));
    level_apply_script_pos_by_kind(owner);
}

static void level_mark_script_pos_change(uint32 owner)
{
    uint32 flags;
    FUNCTION_MARKER(0x80056AEC, "LEVEL.BIN");
    flags = registered_actor_slot(owner)->action_flags;
    registered_actor_slot(owner)->action_flags = flags | 0x8000;
}

void level_script_set_object_flags(uint32 flags, uint32 object)
{
    FUNCTION_MARKER(0x800660F4, "LEVEL.BIN");
    if (object)
        registered_actor_slot(object)->script_flags |= flags;
}

void level_apply_mission_command(uint32 operation, uint32 operand)
{
    uint32 active;
    FUNCTION_MARKER(0x80052DC4, "LEVEL.BIN");
    switch (operation)
    {
        case 0:
            level_scene.lighting.fog_depth = (sint16)operand;
            level_set_fog_near((sint16)operand, 400);
            return;
        case 1:
            if (level_audio.starting_life)
            {
                level_audio.music_deferred = 1;
                return;
            }
            active = level_audio.music_started;
            level_audio.music_requested = 1;
            if (active)
            {
                printf("\nWARNING: Tried to reactivate music a second time. Ayo needs to know...\n");
                return;
            }
            level_audio.music_started = 1;
            sound_set_irq_callback(spu_level_irq_callback);
            music_start_cur_path();
            return;
        case 2:
            level_text.primary_complete = operand;
            return;
        case 3:
            level_disp.scene_flags |= 0x24;
            return;
        case 4:
            level_select_voice_point(operand);
            return;
        default:
            return;
    }
}

void level_set_objective(uint32 id, uint32 text_id)
{
    uint32 count, idx;
    FUNCTION_MARKER(0x8005372C, "LEVEL.BIN");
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

void level_script_activate_instance(SCENE_DESCRIPTOR *trigger)
{
    FUNCTION_MARKER(0x80052D70, "LEVEL.BIN");
    if (!(trigger->flags & 1))
    {
        trigger->flags |= 1;
        level_spawn_desc(trigger);
    }
}

uint32 level_script_share_category(uint32 left_owner, SCENE_DESCRIPTOR *left_instance, uint32 right_owner, SCENE_DESCRIPTOR *right_instance, uint32 category)
{
    uint32 left = 0, right = 0;
    FUNCTION_MARKER(0x8005359C, "LEVEL.BIN");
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

void level_command_remove_actor(void)
{
    uint32 idx, owner;
    FUNCTION_MARKER(0x80069ACC, "LEVEL.BIN");
    idx = script_stack.top;
    owner = script_operand(idx)->value;
    script_stack.top = idx - 1;
    if (owner)
        level_script_remove_actor(owner);
}

void level_command_spawn_effect(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80069B14, "LEVEL.BIN");
    SCENE_DESCRIPTOR *instance;
    uint32 idx, handle, command, owner;
    idx = script_stack.top;
    script_stack.top = idx - 1;
    handle = message->handles[0];
    command = script_operand(idx)->value;
    owner = resolve_actor_handle(handle);
    instance = message->instances[0];
    level_script_spawn_effect(owner, instance, command);
}

void level_command_play_voice(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80069B88, "LEVEL.BIN");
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
    channel = level_script_play_voice(owner, instance, command, bank, sample, pitch, pitch_random, volume, volume_random);
    if (command == 3)
    {
        idx = script_stack.top + 1;
        script_stack.top = idx;
        script_operand(idx)->value = channel;
    }
}

void level_command_stop_voice(void)
{
    uint32 idx, channel;
    FUNCTION_MARKER(0x80069CC4, "LEVEL.BIN");
    idx = script_stack.top;
    channel = script_operand(idx)->value;
    script_stack.top = idx - 1;
    level_script_stop_voice(channel);
}

void level_command_show_message(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80069FC4, "LEVEL.BIN");
    SCENE_DESCRIPTOR *instance;
    uint32 idx, handle, text_id, owner;
    idx = script_stack.top;
    script_stack.top = idx - 1;
    handle = message->handles[0];
    text_id = script_operand(idx)->value;
    owner = resolve_actor_handle(handle);
    instance = message->instances[0];
    level_show_message(instance, owner, text_id);
}

void level_command_query_actor_flag(void)
{
    uint32 idx, owner, instance, selector, flag_set;
    FUNCTION_MARKER(0x80069D5C, "LEVEL.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    owner = script_operand(idx - 2)->value;
    instance = script_operand(idx - 1)->value;
    selector = script_operand(idx)->value;
    script_stack.top = idx - 3;
    flag_set = level_script_query_actor_flag(owner, instance, selector);
    idx = script_stack.top + 1;
    script_stack.top = idx;
    script_operand(idx)->value = flag_set;
}

void level_command_remove_objective(void)
{
    uint32 idx, objective_id;
    FUNCTION_MARKER(0x80069E44, "LEVEL.BIN");
    idx = script_stack.top;
    objective_id = script_operand(idx)->value;
    script_stack.top = idx - 1;
    level_remove_objective(objective_id);
}

void level_command_complete_objective(void)
{
    uint32 idx, objective_id;
    FUNCTION_MARKER(0x80069E84, "LEVEL.BIN");
    idx = script_stack.top;
    objective_id = script_operand(idx)->value;
    script_stack.top = idx - 1;
    level_complete_objective(objective_id);
}

void level_command_objective_complete(void)
{
    uint32 idx, objective_id, complete;
    FUNCTION_MARKER(0x80069EC4, "LEVEL.BIN");
    idx = script_stack.top;
    objective_id = script_operand(idx)->value;
    script_stack.top = idx - 1;
    complete = level_objective_complete(objective_id);
    idx = script_stack.top + 1;
    script_stack.top = idx;
    script_operand(idx)->value = complete;
}

void level_command_advance_face(void)
{
    uint32 idx, face_id;
    FUNCTION_MARKER(0x80069F2C, "LEVEL.BIN");
    idx = script_stack.top;
    face_id = script_operand(idx)->value;
    script_stack.top = idx - 1;
    level_script_advance_face(face_id);
}

void level_command_has_category(void)
{
    SCENE_DESCRIPTOR *instance;
    uint32 idx, owner, category, matched;
    FUNCTION_MARKER(0x8006A038, "LEVEL.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    owner = script_operand(idx - 2)->value;
    instance = script_desc(script_operand(idx - 1)->value);
    category = script_operand(idx)->value;
    script_stack.top = idx - 3;
    matched = level_script_has_category(owner, instance, category);
    idx = script_stack.top + 1;
    script_stack.top = idx;
    script_operand(idx)->value = matched;
}

void level_command_share_category(void)
{
    SCENE_DESCRIPTOR *left_instance, *right_instance;
    uint32 idx, category, left_owner, right_owner, matched;
    FUNCTION_MARKER(0x8006A0C8, "LEVEL.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    script_stack.top = idx - 3;
    script_stack.top = idx - 4;
    category = script_operand(idx)->value;
    left_instance = script_desc(script_operand(idx - 1)->value);
    left_owner = script_operand(idx - 2)->value;
    right_instance = script_desc(script_operand(idx - 3)->value);
    right_owner = script_operand(idx - 4)->value;
    script_stack.top = idx - 5;
    matched = level_script_share_category(left_owner, left_instance, right_owner, right_instance, category);
    idx = script_stack.top + 1;
    script_stack.top = idx;
    script_operand(idx)->value = matched;
}

void level_command_copy_transform(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x8006A184, "LEVEL.BIN");
    SCENE_DESCRIPTOR *instance;
    uint32 idx, handle, src;
    idx = script_stack.top;
    handle = message->handles[0];
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    instance = script_desc(script_operand(idx)->value);
    src = script_operand(idx - 1)->value;
    level_copy_script_transform(resolve_actor_handle(handle), instance, src);
}

void level_command_send(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x800698F0, "LEVEL.BIN");
    SCENE_DESCRIPTOR *instance;
    uint32 idx, handle, event, owner;
    idx = script_stack.top;
    script_stack.top = idx - 1;
    handle = message->handles[0];
    event = script_operand(idx)->value;
    owner = resolve_actor_handle(handle);
    instance = message->instances[0];
    level_send_message(event, owner, instance, 0, 0);
}

void level_command_send_to_receiver(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80069968, "LEVEL.BIN");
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
    level_send_message(event, owner, instance, 0, receiver);
}

void level_command_set_object_flags(const SCRIPT_MESSAGE *message)
{
    FUNCTION_MARKER(0x80069A08, "LEVEL.BIN");
    uint32 idx, handle, flags;
    idx = script_stack.top;
    script_stack.top = idx - 1;
    handle = message->handles[0];
    flags = script_operand(idx)->value;
    level_script_set_object_flags(flags, resolve_actor_handle(handle));
}

void level_command_set_face_frame(void)
{
    uint32 idx, face_id, frame;
    FUNCTION_MARKER(0x80069F6C, "LEVEL.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    face_id = script_operand(idx - 1)->value;
    frame = script_operand(idx)->value;
    level_script_set_face_frame(face_id, frame);
}

void level_command_mission_command(void)
{
    uint32 idx, operation, operand;
    FUNCTION_MARKER(0x80069D04, "LEVEL.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    operation = script_operand(idx - 1)->value;
    operand = script_operand(idx)->value;
    level_apply_mission_command(operation, operand);
}

void level_command_set_objective(void)
{
    uint32 idx, objective_id, text_id;
    FUNCTION_MARKER(0x80069DEC, "LEVEL.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    objective_id = script_operand(idx)->value;
    text_id = script_operand(idx - 1)->value;
    level_set_objective(objective_id, text_id);
}

void level_command_activate_instance(void)
{
    SCENE_DESCRIPTOR *trigger;
    uint32 idx, unused_operand;
    FUNCTION_MARKER(0x80069A74, "LEVEL.BIN");
    idx = script_stack.top;
    script_stack.top = idx - 1;
    script_stack.top = idx - 2;
    trigger = script_desc(script_operand(idx)->value);
    unused_operand = script_operand(idx - 1)->value;
    (void)unused_operand;
    level_script_activate_instance(trigger);
}

void level_command_unregister(const SCRIPT_MESSAGE *message, const SCRIPT_PROGRAM *script)
{
    const SCRIPT_EVENT *handler;
    FUNCTION_MARKER(0x80069714, "LEVEL.BIN");
    SCENE_DESCRIPTOR *other_instance = 0;
    uint32 top, stack, filter, rec_id, other_owner = 0;
    SCENE_DESCRIPTOR *instance;
    uint32 category = 0xFFFFFFFF, owner, handle;
    top = script_stack.top;
    script_stack.top = top - 1;
    script_stack.top = top - 2;
    filter = script_operand(top - 1)->value;
    rec_id = script_operand(top)->value;
    switch (filter)
    {
        case 0:
            break;
        case 1:
        case 2:
            stack = script_stack.top;
            category = script_operand(stack)->value;
            script_stack.top = stack - 1;
            break;
        case 3:
        case 4:
            stack = script_stack.top;
            other_instance = script_desc(script_operand(stack)->value);
            other_owner = script_operand(stack - 1)->value;
            script_stack.top = stack - 1;
            script_stack.top = stack - 2;
            break;
        case 5:
            stack = script_stack.top;
            other_instance = script_desc(script_operand(stack)->value);
            other_owner = script_operand(stack - 1)->value;
            category = script_operand(stack - 2)->value;
            script_stack.top = stack - 1;
            script_stack.top = stack - 2;
            script_stack.top = stack - 3;
            break;
        default:
            printf("Fatal Error: Unhandled FilterType(%d) for Func_UnregisterMsg.\n", (sint32)filter);
            return;
    }
    handler = level_script_handler_rec(rec_id, script);
    if (!handler)
        return;
    handle = message->handles[0];
    owner = resolve_actor_handle(handle);
    instance = message->instances[0];
    level_unregister_message(handler->event, owner, instance, filter, other_owner, other_instance, category);
}

void level_command_register(const SCRIPT_MESSAGE *message, const SCRIPT_PROGRAM *script, uint32 sel)
{
    const SCRIPT_EVENT *handler;
    FUNCTION_MARKER(0x80069514, "LEVEL.BIN");
    SCENE_DESCRIPTOR *other_instance = 0;
    uint32 top, stack, filter, rec_id, other_owner = 0;
    SCENE_DESCRIPTOR *instance;
    uint32 category = 0xFFFFFFFF, owner;
    top = script_stack.top;
    script_stack.top = top - 1;
    script_stack.top = top - 2;
    filter = script_operand(top - 1)->value;
    rec_id = script_operand(top)->value;
    switch (filter)
    {
        case 0:
            break;
        case 1:
        case 2:
            stack = script_stack.top;
            category = script_operand(stack)->value;
            script_stack.top = stack - 1;
            break;
        case 3:
        case 4:
            stack = script_stack.top;
            other_instance = script_desc(script_operand(stack)->value);
            other_owner = script_operand(stack - 1)->value;
            script_stack.top = stack - 1;
            script_stack.top = stack - 2;
            break;
        case 5:
            stack = script_stack.top;
            other_instance = script_desc(script_operand(stack)->value);
            other_owner = script_operand(stack - 1)->value;
            category = script_operand(stack - 2)->value;
            script_stack.top = stack - 1;
            script_stack.top = stack - 2;
            script_stack.top = stack - 3;
            break;
        default:
            printf("Fatal Error: Unhandled FilterType(%d) for Func_RegisterMsg.\n", (sint32)filter);
            return;
    }
    handler = level_script_handler_rec(rec_id, script);
    if (!handler)
        return;
    owner = resolve_actor_handle(message->handles[0]);
    instance = message->instances[0];
    level_register_message(handler->event, owner, instance, filter, other_owner, other_instance, category, script->file_offset + handler->offset, sel);
}

static uint32 level_test_trigger_box(const sint16 *point, SCENE_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x80083AB8, "LEVEL.BIN");
    return trigger_box_contains(point, desc);
}

static void level_send_active_trigger_events(uint32 owner, SCENE_DESCRIPTOR *trigger)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x800845DC, "LEVEL.BIN");
    list = &trigger->messages.active;
    for (idx = 0; idx < list->count; ++idx)
    {
        level_send_without_receiver(list->events[idx], 0, trigger, owner);
    }
}

void level_notify_active_triggers(uint32 owner)
{
    ACTOR_TRIGGERS *triggers;
    const sint16 *cursor;
    uint32 mask, idx;
    FUNCTION_MARKER(0x80084670, "LEVEL.BIN");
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
            level_send_active_trigger_events(owner, scene_desc(trigger_idx));
        }
        mask >>= 1;
        ++cursor;
    }
}

static void level_send_actor_enter_events(uint32 owner, SCENE_DESCRIPTOR *desc)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x80083E6C, "LEVEL.BIN");
    list = &desc->messages.actor_enter;
    for (idx = 0; idx < list->count; ++idx)
    {
        level_send_without_receiver(list->events[idx], 0, desc, owner);
    }
}

static void level_send_player_exit_events(uint32 object, SCENE_DESCRIPTOR *packet)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x80083F64, "LEVEL.BIN");
    list = &packet->messages.player_exit;
    for (idx = 0; idx < list->count; ++idx)
    {
        level_send_without_receiver(list->events[idx], 0, packet, object);
    }
}

static void level_send_actor_exit_events(uint32 object, SCENE_DESCRIPTOR *packet)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x80083FE8, "LEVEL.BIN");
    list = &packet->messages.actor_exit;
    for (idx = 0; idx < list->count; ++idx)
    {
        level_send_without_receiver(list->events[idx], 0, packet, object);
    }
}

static void level_leave_trigger(uint32 object, SCENE_DESCRIPTOR *packet)
{
    uint32 flags;
    FUNCTION_MARKER(0x8008406C, "LEVEL.BIN");
    if (!packet->kind)
    {
        level_deactivate_scene_desc(packet);
        return;
    }
    flags = registered_actor_slot(object)->flags;
    if (flags & 1)
        level_send_player_exit_events(object, packet);
    else if (flags & 0x50)
        level_send_actor_exit_events(object, packet);
}

static uint32 level_test_trigger_sphere(const sint16 *point, uint32 extra, const sint16 *center, uint32 radius)
{
    FUNCTION_MARKER(0x80083988, "LEVEL.BIN");
    return trigger_sphere_contains(point, extra, center, radius);
}

static uint32 level_test_trigger_cylinder(const sint16 *point, const sint16 *center, uint32 radius, uint32 lower, uint32 upper)
{
    FUNCTION_MARKER(0x800839F0, "LEVEL.BIN");
    return trigger_cylinder_contains(point, center, radius, lower, upper);
}

static uint32 level_test_trigger_volume(const sint16 *point, uint32 extra, SCENE_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x80083D30, "LEVEL.BIN");
    return trigger_contains_point(point, extra, desc);
}

static void level_dispatch_trigger_changes(uint32 object)
{
    ACTOR_TRIGGERS *triggers;
    uint32 current, prev, entering, leaving, changed, bit, old_bit, trigger_idx, prev_trigger_idx;
    const TRIGGER_LIST *list, *old_list;
    const sint16 *cursor, *old_cursor, *end, *old_end;
    FUNCTION_MARKER(0x800840E0, "LEVEL.BIN");
    triggers = actor_triggers(object);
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
                level_leave_trigger(object, scene_desc((uint32)*cursor));
            leaving >>= 1;
            ++cursor;
        }
        cursor = list->indices;
        while (entering)
        {
            if (entering & 1)
                level_enter_trigger(object, scene_desc((uint32)*cursor));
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
                    level_leave_trigger(object, scene_desc(trigger_idx));
                else
                    level_enter_trigger(object, scene_desc(trigger_idx));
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
            level_leave_trigger(object, scene_desc((uint32)*old_cursor));
        ++old_cursor;
        old_bit <<= 1;
    }
    while (cursor != end)
    {
        if (triggers->mask & bit)
            level_enter_trigger(object, scene_desc((uint32)*cursor));
        ++cursor;
        bit <<= 1;
    }
}

static void level_enter_trigger(uint32 object, SCENE_DESCRIPTOR *desc)
{
    uint32 flags;
    FUNCTION_MARKER(0x80083EF0, "LEVEL.BIN");
    flags = registered_actor_slot(object)->flags;
    if (flags & 1)
    {
        if (!desc->kind)
            level_activate_scene_desc(desc);
        else
            level_send_player_enter_events(object, desc);
    }
    else if (flags & 0x50)
        level_send_actor_enter_events(object, desc);
}

static void level_send_player_enter_events(uint32 object, SCENE_DESCRIPTOR *desc)
{
    const TRIGGER_EVENTS *list;
    uint32 idx;
    FUNCTION_MARKER(0x80083DE8, "LEVEL.BIN");
    list = &desc->messages.player_enter;
    for (idx = 0; idx < list->count; ++idx)
    {
        level_send_without_receiver(list->events[idx], 0, desc, object);
    }
}

static void level_update_trigger_mask(uint32 object)
{
    ACTOR_TRIGGERS *triggers;
    sint16 coords[3], first_coordinate;
    const sint16 *cursor, *end;
    SCENE_DESCRIPTOR *desc;
    uint32 list_idx, player, bit, mask = 0, call;
    FUNCTION_MARKER(0x80084400, "LEVEL.BIN");
    triggers = actor_triggers(object);
    first_coordinate = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    list_idx = triggers->current;
    player = registered_actor_slot(object)->flags & 1;
    coords[0] = first_coordinate;
    coords[1] = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    coords[2] = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
    if (list_idx != 0xFFFF)
    {
        const TRIGGER_LIST *list = scene_trigger_list(list_idx);
        cursor = list->indices;
        end = cursor + list->count;
        bit = 1u << (list->count & 31);
        while (cursor != end)
        {
            desc = scene_desc((uint32)*cursor);
            if (player)
            {
                call = !desc->kind || desc->messages.player_enter.count || desc->messages.player_exit.count || desc->messages.active.count;
            }
            else
            {
                call = desc->kind && (desc->messages.actor_enter.count || desc->messages.actor_exit.count);
            }
            if (call)
            {
                if (trigger_contains_point(coords, 0, desc))
                    mask |= bit;
            }
            ++cursor;
            mask >>= 1;
        }
    }
    triggers->mask = mask;
    level_dispatch_trigger_changes(object);
    mask = triggers->mask;
    triggers->prev = triggers->current;
    triggers->prev_mask = mask;
}

void level_check_actor_triggers(uint32 object)
{
    FUNCTION_MARKER(0x800845A8, "LEVEL.BIN");
    if (registered_actor_slot(object)->flags & 0x51)
        level_update_trigger_mask(object);
}
