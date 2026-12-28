#include "level_messages.h"

#include <stdio.h>
#include <stdlib.h>

#include "actors.h"
#include "diagnostics.h"
#include "heap.h"
#include "hud.h"
#include "level_actions.h"
#include "level_actors.h"
#include "models.h"
#include "scripts.h"

static uint32 level_message_is_registered(const SCRIPT_MESSAGE *message);
static void level_recycle_handler(SCRIPT_HANDLER *entry);
static uint32 level_queue_message(const SCRIPT_HANDLER *registration, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 sender, uint32 event);

uint32 level_create_handlers(void)
{
    uint32 count, idx;
    FUNCTION_MARKER(0x80066790, "LEVEL.BIN");
    count = script_handlers.active ? script_handlers.event_count : 0;
    level_release_handlers();
    if (count > 158)
        runtime_error("Invalid script event count", count);
    /* charge the original four bytes per head regardless of pointer width */
    script_handlers.heap_reservation = game_heap_allocate(count << 2);
    if (!script_handlers.heap_reservation)
    {
        printf("CreateHandlerRegData: Can't malloc memory for g_pHandlerRegTable\n");
        return 0;
    }
    for (idx = 0; idx < count; ++idx)
    {
        script_handlers.events[idx] = NULL;
    }
    script_handlers.available = script_handlers.pool;
    for (idx = 0; idx < 1023; ++idx)
    {
        script_handlers.pool[idx].next = &script_handlers.pool[idx + 1];
    }
    script_handlers.pool[1023].next = NULL;
    return 1;
}

void level_release_handlers(void)
{
    FUNCTION_MARKER(0x8006685C, "LEVEL.BIN");
    if (script_handlers.heap_reservation)
    {
        game_heap_release(script_handlers.heap_reservation);
        script_handlers.heap_reservation = 0;
    }
}

void level_initialize_desc_events(void)
{
    SCENE_DESCRIPTOR *desc;
    uint32 count, idx = 0;
    FUNCTION_MARKER(0x80075208, "LEVEL.BIN");
    count = level_scene.desc_count;
    desc = level_scene.descs;
    while ((sint32)idx < (sint32)count)
    {
        if ((sint32)desc->kind > 0 && (sint32)desc->kind < 7)
            level_send_initialize(0, desc);
        ++idx;
        count = level_scene.desc_count;
        ++desc;
    }
}

static uint32 level_queued_message_count(void)
{
    uint32 count;
    FUNCTION_MARKER(0x800662EC, "LEVEL.BIN");
    count = script_queue.tail - script_queue.head;
    if ((sint32)count < 0)
        count += 128;
    return count;
}

uint32 level_process_messages(void)
{
    uint32 count, processed = 0, read, next;
    FUNCTION_MARKER(0x800663B8, "LEVEL.BIN");
    count = level_queued_message_count();
    if ((sint32)count > 0)
    {
        do
        {
            ++processed;
            level_script_trace_disabled();
            read = script_queue.head;
            if (level_message_is_registered(&script_queue.messages[read]))
            {
                read = script_queue.head;
                level_interpret_message(&script_queue.messages[read]);
            }
            next = script_queue.head + 1;
            script_queue.head = (sint32)next < 128 ? next : 0;
        } while ((sint32)processed < (sint32)count);
    }
    return script_queue.head == script_queue.tail;
}

static uint32 level_message_is_registered(const SCRIPT_MESSAGE *message)
{
    SCENE_DESCRIPTOR *instance = 0;
    uint32 object = 0, handle, event;
    SCRIPT_HANDLER *registration;
    FUNCTION_MARKER(0x8006A204, "LEVEL.BIN");
    if (!actor_handle_expired(message->handles[0]))
    {
        handle = message->handles[0];
        if (handle)
            object = actor_id(actor_slot(handle & 0xFFFF));
    }
    if (!object)
    {
        instance = message->instances[0];
        if (!instance)
            return 0;
    }
    event = message->event;
    if (event >= 158)
        runtime_error("Invalid queued event", event);
    registration = script_handlers.events[event];
    if (!event)
        return 1;
    if (object)
    {
        while (registration)
        {
            if (actor_handle_resolves_to(registration->owner, object))
                return 1;
            registration = registration->next;
        }
    }
    else
    {
        while (registration)
        {
            if (instance == registration->instance)
                return 1;
            registration = registration->next;
        }
    }
    return 0;
}

uint32 level_process_message(void)
{
    uint32 read, next;
    FUNCTION_MARKER(0x80066318, "LEVEL.BIN");
    read = script_queue.head;
    if (read != script_queue.tail)
    {
        if (level_message_is_registered(&script_queue.messages[read]))
        {
            read = script_queue.head;
            level_interpret_message(&script_queue.messages[read]);
        }
        next = script_queue.head + 1;
        script_queue.head = (sint32)next < 128 ? next : 0;
    }
    return script_queue.head == script_queue.tail;
}

void level_send_initialize(uint32 object, SCENE_DESCRIPTOR *trigger)
{
    FUNCTION_MARKER(0x800665BC, "LEVEL.BIN");
    if (!object && !trigger)
        printf("Msg_Initialize: pObj and pTrig al NULL - Initialize failed!\n");
    else
        level_send_direct_message(object, trigger, 0);
}

uint32 level_unregister_message(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 filter, uint32 other_owner, SCENE_DESCRIPTOR *other_instance, uint32 category)
{
    uint32 removed = 0, matches, erase;
    SCRIPT_HANDLER *entry, *next, *prev = NULL;
    FUNCTION_MARKER(0x80066C14, "LEVEL.BIN");
    if ((sint32)event >= (script_handlers.active ? (sint32)script_handlers.event_count : 0))
    {
        printf("UnregisterMessage: Invalid messageID! (%d)\n", (sint32)event);
        return 0;
    }
    if (event >= 158)
        runtime_error("Invalid script event", event);
    entry = script_handlers.events[event];
    while (entry)
    {
        next = entry->next;
        matches = 0;
        if (owner)
            matches = actor_handle_resolves_to(entry->owner, owner);
        if (!matches && instance)
            matches = instance == entry->instance;
        erase = 0;
        if (matches)
        {
            if (!filter)
                erase = 1;
            else if (entry->filter == filter)
            {
                switch (filter)
                {
                    case 0:
                        break;
                    case 1:
                    case 2:
                        erase = entry->category == category;
                        break;
                    case 3:
                    case 4:
                        if (other_owner)
                            erase = actor_handle_resolves_to(entry->other_owner, other_owner);
                        if (!erase && other_instance)
                            erase = other_instance == entry->other_instance;
                        break;
                    case 5:
                        if (entry->category != category)
                            break;
                        if (other_owner)
                            erase = actor_handle_resolves_to(entry->other_owner, other_owner);
                        if (!erase && other_instance)
                            erase = other_instance == entry->other_instance;
                        break;
                    default:
                        printf("Fatal Error: Unhandled FilterType(%d) for UnregisterMessage.\n", (sint32)filter);
                        return 0;
                }
            }
        }
        if (erase)
        {
            removed = 1;
            if (!prev)
                script_handlers.events[event] = next;
            else
                prev->next = next;
            level_recycle_handler(entry);
            if (other_owner || other_instance)
                return 1;
        }
        else
            prev = entry;
        entry = next;
    }
    return removed;
}

static void level_recycle_handler(SCRIPT_HANDLER *entry)
{
    FUNCTION_MARKER(0x80066918, "LEVEL.BIN");
    SCRIPT_HANDLER *prev = script_handlers.available;
    script_handlers.available = entry;
    entry->next = prev;
}

void level_detach_handlers(uint32 owner, SCENE_DESCRIPTOR *instance)
{
    SCRIPT_HANDLER *node, *prev, *next;
    SCENE_DESCRIPTOR *desc;
    uint32 count = 0, idx, matched;
    FUNCTION_MARKER(0x800665FC, "LEVEL.BIN");
    desc = registered_actor_slot(owner)->desc;
    if (desc && desc->kind)
        level_send_direct_message(owner, 0, 0x1A);
    count = script_handlers.active ? script_handlers.event_count : 0;
    for (idx = 0; idx < count; ++idx)
    {
        prev = 0;
        node = script_handlers.events[idx];
        while (node)
        {
            matched = 0;
            if (owner)
            {
                matched = actor_handle_resolves_to(node->owner, owner);
                if (!matched)
                    matched = actor_handle_resolves_to(node->other_owner, owner);
            }
            if (!matched && instance)
            {
                matched = instance == node->instance;
                if (!matched)
                    matched = instance == node->other_instance;
            }
            if (matched)
            {
                if (!prev)
                {
                    next = node->next;
                    script_handlers.events[idx] = next;
                }
                else
                {
                    next = node->next;
                    prev->next = next;
                }
                next = node->next;
                level_recycle_handler(node);
                node = next;
            }
            else
            {
                prev = node;
                node = node->next;
            }
        }
    }
}

uint32 level_send_message(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 payload, SCENE_DESCRIPTOR *receiver)
{
    SCRIPT_HANDLER *registration;
    uint32 filter, match, other_owner;
    FUNCTION_MARKER(0x80066EA0, "LEVEL.BIN");
    if ((sint32)event >= (script_handlers.active ? (sint32)script_handlers.event_count : 0))
    {
        printf("SendMesssage: Invalid messageID! (%d)\n", (sint32)event);
        return 0;
    }
    if (event >= 158)
        runtime_error("Invalid script event", event);
    registration = script_handlers.events[event];
    while (registration)
    {
        filter = registration->filter;
        match = 0;
        switch (filter)
        {
            case 0:
                match = 1;
                break;
            case 1:
            case 4:
                if (instance)
                {
                    match = registration->category == (uint32)instance->placement.selector;
                }
                else if (owner)
                {
                    SCENE_DESCRIPTOR *sender = registered_actor_slot(owner)->desc;
                    if (sender)
                        match = registration->category == (uint32)sender->placement.selector;
                }
                break;
            case 2:
                match = level_script_has_category(owner, instance, registration->category) != 0;
                break;
            case 3:
                if (owner)
                    match = actor_handle_resolves_to(registration->other_owner, owner);
                if (!match && instance)
                    match = instance == registration->other_instance;
                break;
            case 5:
                other_owner = resolve_actor_handle(registration->other_owner);
                match = level_script_share_category(owner, instance, other_owner, registration->other_instance, registration->category) != 0;
                break;
            default:
                printf("Fatal Error: Unhandled FilterType(%d) for SendMesssage.\n", (sint32)filter);
                return 0;
        }
        if (match && (!receiver || receiver == registration->instance))
        {
            level_script_trace_disabled();
            level_queue_message(registration, owner, instance, payload, event);
        }
        registration = registration->next;
    }
    return 1;
}

uint32 level_send_without_receiver(uint32 message, uint32 actor, SCENE_DESCRIPTOR *trigger, uint32 sender)
{
    FUNCTION_MARKER(0x800662CC, "LEVEL.BIN");
    return level_send_message(message, actor, trigger, sender, 0);
}

static uint32 level_queue_message(const SCRIPT_HANDLER *registration, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 sender, uint32 event)
{
    uint32 next, handle, object = 0, idx, code, handler_id;
    SCRIPT_MESSAGE *message;
    FUNCTION_MARKER(0x800670E8, "LEVEL.BIN");
    next = script_queue.tail + 1;
    if (script_queue.head == ((sint32)next < 128 ? next : 0))
    {
        printf("QueueMessage: Event queue is full!\n");
        return 0;
    }
    handle = registration->owner;
    if (handle)
        object = actor_id(actor_slot(handle & 0xFFFF));
    if (object)
    {
        object = resolve_actor_handle(registration->owner);
        if (level_actor_missing_or_removed(object))
            return 1;
    }
    if (owner && level_actor_missing_or_removed(owner))
        owner = 0;
    if (sender && level_actor_missing_or_removed(sender))
        sender = 0;
    idx = script_queue.tail;
    code = registration->code;
    message = &script_queue.messages[idx];
    message->code = code;
    message->handles[0] = registration->owner;
    message->instances[0] = registration->instance;
    message->handles[1] = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    idx = script_queue.tail;
    message = &script_queue.messages[idx];
    message->instances[1] = instance;
    message->handles[2] = sender ? actor_slot_handle(registered_actor_slot(sender)) : 0;
    idx = script_queue.tail;
    handler_id = registration->handler_id;
    message = &script_queue.messages[idx];
    message->handler_id = handler_id;
    next = idx + 1;
    message->event = event;
    script_queue.tail = (sint32)next < 128 ? next : 0;
    return 1;
}

static SCRIPT_HANDLER *level_acquire_handler(void)
{
    FUNCTION_MARKER(0x80066894, "LEVEL.BIN");
    SCRIPT_HANDLER *entry = script_handlers.available;
    if (!entry)
    {
        printf("AllocateHandlerRegistration: The g_pHandlerRegFreeList is empty\n");
        return NULL;
    }
    script_handlers.available = entry->next;
    *entry = (SCRIPT_HANDLER){.category = 0xFFFFFFFF, .handler_id = 0xFFFFFFFF};
    return entry;
}

uint32 level_script_handler_idx(uint32 object, SCENE_DESCRIPTOR *trigger)
{
    SCENE_DESCRIPTOR *desc;
    FUNCTION_MARKER(0x8006602C, "LEVEL.BIN");
    if (trigger)
        return trigger->trigger_program;
    if (!object || level_actor_handle_expired(actor_slot_handle(registered_actor_slot(object))))
        return 4294967295;
    desc = registered_actor_slot(object)->desc;
    return desc ? desc->actor_program : 0xFFFFFFFF;
}

uint32 level_register_message(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 filter, uint32 other_owner, SCENE_DESCRIPTOR *other_instance, uint32 category, uint32 code, uint32 handler_id)
{
    uint32 matches;
    SCRIPT_HANDLER *entry;
    FUNCTION_MARKER(0x8006692C, "LEVEL.BIN");
    if ((sint32)event >= (script_handlers.active ? (sint32)script_handlers.event_count : 0))
    {
        printf("RegisterMessage: Invalid messageID! (%d)\n", (sint32)event);
        return 0;
    }
    if (event >= 158)
        runtime_error("Invalid script event", event);
    if (!filter)
        level_unregister_message(event, owner, instance, 0, 0, 0, 0);
    else
    {
        entry = script_handlers.events[event];
        while (entry)
        {
            matches = 0;
            if (owner)
                matches = actor_handle_resolves_to(entry->owner, owner);
            if (!matches && instance)
                matches = instance == entry->instance;
            if (matches)
            {
                if (!entry->filter)
                {
                    entry->filter = filter;
                    entry->other_owner = other_owner ? actor_slot_handle(registered_actor_slot(other_owner)) : 0;
                    entry->other_instance = other_instance;
                    entry->category = category;
                    entry->code = code;
                    entry->handler_id = handler_id;
                    return 1;
                }
                if (entry->filter == filter)
                {
                    switch (filter)
                    {
                        case 0:
                            break;
                        case 1:
                        case 2:
                            if (entry->category == category)
                                return 1;
                            break;
                        case 3:
                        case 4:
                            if (other_owner && actor_handle_resolves_to(entry->other_owner, other_owner))
                                return 1;
                            if (other_instance && other_instance == entry->other_instance)
                                return 1;
                            break;
                        case 5:
                            if (entry->category != category)
                                break;
                            if (other_owner && actor_handle_resolves_to(entry->other_owner, other_owner) || other_instance && other_instance == entry->other_instance)
                                return 1;
                            break;
                        default:
                            printf("Fatal Error: Unhandled FilterType(%d) for RegisterMessage.\n", (sint32)filter);
                            return 0;
                    }
                }
            }
            entry = entry->next;
        }
    }
    entry = level_acquire_handler();
    if (!entry)
    {
        printf("RegisterMessage: AllocateHandlerRegistration failed!\n");
        return 0;
    }
    entry->owner = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    entry->instance = instance;
    entry->filter = filter;
    entry->other_owner = other_owner ? actor_slot_handle(registered_actor_slot(other_owner)) : 0;
    entry->other_instance = other_instance;
    entry->category = category;
    entry->code = code;
    entry->handler_id = handler_id;
    entry->next = script_handlers.events[event];
    script_handlers.events[event] = entry;
    return 1;
}

void level_send_direct_message(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 event)
{
    FUNCTION_MARKER(0x800664A0, "LEVEL.BIN");
    message_send_direct(owner, instance, event, 0);
}

static void level_read_trigger_property(const SCENE_DESCRIPTOR *desc, uint32 property)
{
    uint32 property_shift = 0, property_mask = 0xFFFFFFFF, operand_kind = 10;
    uint32 property_bits = 0;
    SCRIPT_OPERAND *operand;
    FUNCTION_MARKER(0x8006488C, "LEVEL.BIN");
    switch (property)
    {
        case 0:
            property_bits = desc->placement.shape;
            break;
        case 1:
            property_bits = desc->placement.extents.x;
            break;
        case 2:
            property_bits = desc->placement.extents.y;
            break;
        case 3:
            property_bits = desc->placement.extents.z;
            break;
        case 4:
            property_bits = (sint32)(sint16)(desc->placement.flags >> 16);
            break;
        case 5:
            property_bits = desc->placement.selector;
            break;
        case 0xD:
            operand_kind = 11;
            property_bits = desc->trigger_program;
            break;
        case 0xE:
            property_mask = 1;
            property_bits = (uint8)desc->placement.flags;
            break;
        case 0xF:
            property_shift = 1;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x10:
            property_shift = 2;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x11:
            property_shift = 3;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x12:
            property_bits = desc->placement.pickup_parameter;
            break;
        default:
            return;
    }
    operand = script_operand(script_stack.top);
    operand->kind = operand_kind;
    operand->value = property_bits >> property_shift & property_mask;
}

static void level_read_model_property(const SCENE_DESCRIPTOR *desc, uint32 property)
{
    uint32 property_shift = 0, property_mask = 0xFFFFFFFF, operand_kind = 10;
    uint32 property_bits = 0;
    SCRIPT_OPERAND *operand;
    FUNCTION_MARKER(0x80064AE4, "LEVEL.BIN");
    switch (property)
    {
        case 0:
            property_bits = desc->placement.shape;
            break;
        case 1:
            property_bits = desc->placement.extents.x;
            break;
        case 2:
            property_bits = desc->placement.extents.y;
            break;
        case 3:
            property_bits = desc->placement.extents.z;
            break;
        case 4:
            property_bits = (sint32)(sint16)(desc->placement.flags >> 16);
            break;
        case 5:
            property_bits = desc->placement.selector;
            break;
        case 0xD:
            operand_kind = 11;
            property_bits = desc->trigger_program;
            break;
        case 0xE:
            property_mask = 1;
            property_bits = (uint8)desc->placement.flags;
            break;
        case 0xF:
            property_shift = 1;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x10:
            property_shift = 2;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x11:
            property_shift = 3;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x12:
            property_bits = desc->placement.pickup_parameter;
            break;
        case 0x13:
            property_mask = 1;
            property_bits = (uint8)desc->placement.visibility_flags;
            break;
        case 0x14:
            property_bits = desc->placement.duration;
            break;
        case 0x15:
            property_bits = (uint8)(desc->placement.visibility_flags >> 8);
            break;
        case 0x17:
            operand_kind = 11;
            property_bits = desc->actor_program;
            break;
        case 0x18:
            property_bits = (uint8)(desc->placement.visibility_flags >> 16);
            break;
        case 0x19:
            property_bits = (uint8)(desc->placement.visibility_flags >> 24);
            break;
        case 0x1A:
            property_bits = desc->placement.initial_health;
            break;
        case 0x1B:
            operand_kind = 11;
            property_bits = desc->placement.drop_identity;
            break;
        case 0x1C:
            property_bits = desc->placement.drop_amount;
            break;
        default:
            return;
    }
    operand = script_operand(script_stack.top);
    operand->kind = operand_kind;
    operand->value = property_bits >> property_shift & property_mask;
}

static void level_read_combat_property(const SCENE_DESCRIPTOR *desc, uint32 property)
{
    uint32 property_shift = 0, property_mask = 0xFFFFFFFF, operand_kind = 10;
    uint32 property_bits = 0;
    SCRIPT_OPERAND *operand;
    FUNCTION_MARKER(0x80064EC8, "LEVEL.BIN");
    switch (property)
    {
        case 0:
            property_bits = desc->placement.shape;
            break;
        case 1:
            property_bits = desc->placement.extents.x;
            break;
        case 2:
            property_bits = desc->placement.extents.y;
            break;
        case 3:
            property_bits = desc->placement.extents.z;
            break;
        case 4:
            property_bits = (sint32)(sint16)(desc->placement.flags >> 16);
            break;
        case 5:
            property_bits = desc->placement.selector;
            break;
        case 0xD:
            operand_kind = 11;
            property_bits = desc->trigger_program;
            break;
        case 0xE:
            property_mask = 1;
            property_bits = (uint8)desc->placement.flags;
            break;
        case 0xF:
            property_shift = 1;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x10:
            property_shift = 2;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x11:
            property_shift = 3;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x12:
            property_bits = desc->placement.pickup_parameter;
            break;
        case 0x13:
            property_mask = 1;
            property_bits = (uint8)desc->combat.script_flags;
            break;
        case 0x14:
            property_bits = desc->placement.duration;
            break;
        case 0x15:
            property_bits = (uint8)(desc->combat.script_flags >> 8);
            break;
        case 0x17:
            operand_kind = 11;
            property_bits = desc->actor_program;
            break;
        case 0x18:
            property_bits = desc->combat.script_options[2];
            break;
        case 0x19:
            property_bits = desc->combat.script_options[3];
            break;
        case 0x1A:
            property_bits = desc->placement.initial_health;
            break;
        case 0x1B:
            operand_kind = 11;
            property_bits = desc->placement.drop_identity;
            break;
        case 0x1C:
            property_bits = desc->placement.drop_amount;
            break;
        case 0x1D:
            property_bits = desc->combat.script_options[0];
            break;
        case 0x1E:
            property_bits = desc->combat.spread;
            break;
        case 0x1F:
            property_bits = desc->combat.percent_class;
            break;
        case 0x20:
            property_bits = desc->combat.bullet_damage;
            break;
        case 0x21:
            property_bits = desc->combat.threshold_class;
            break;
        case 0x22:
            property_bits = desc->combat.angle_degrees;
            break;
        case 0x23:
            property_bits = desc->combat.script_attribute_38;
            break;
        case 0x24:
            property_bits = desc->combat.script_attribute_11;
            break;
        case 0x25:
            property_bits = desc->combat.script_options[1];
            break;
        case 0x26:
            property_bits = desc->combat.primary_range;
            break;
        case 0x27:
            property_bits = desc->combat.script_link;
            break;
        case 0x28:
            property_bits = desc->combat.behavior_class;
            break;
        case 0x29:
            property_bits = desc->combat.range;
            break;
        default:
            return;
    }
    operand = script_operand(script_stack.top);
    operand->kind = operand_kind;
    operand->value = property_bits >> property_shift & property_mask;
}

static void level_read_pickup_property(const SCENE_DESCRIPTOR *desc, uint32 property)
{
    uint32 property_shift = 0, property_mask = 0xFFFFFFFF, operand_kind = 10;
    uint32 property_bits = 0;
    SCRIPT_OPERAND *operand;
    FUNCTION_MARKER(0x800654E8, "LEVEL.BIN");
    switch (property)
    {
        case 0:
            property_bits = desc->placement.shape;
            break;
        case 1:
            property_bits = desc->placement.extents.x;
            break;
        case 2:
            property_bits = desc->placement.extents.y;
            break;
        case 3:
            property_bits = desc->placement.extents.z;
            break;
        case 4:
            property_bits = (sint32)(sint16)(desc->placement.flags >> 16);
            break;
        case 5:
            property_bits = desc->placement.selector;
            break;
        case 0xD:
            operand_kind = 11;
            property_bits = desc->trigger_program;
            break;
        case 0xE:
            property_mask = 1;
            property_bits = (uint8)desc->placement.flags;
            break;
        case 0xF:
            property_shift = 1;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x10:
            property_shift = 2;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x11:
            property_shift = 3;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x12:
            property_bits = desc->placement.pickup_parameter;
            break;
        case 0x13:
            property_mask = 1;
            property_bits = (uint8)desc->placement.visibility_flags;
            break;
        case 0x14:
            property_bits = desc->placement.duration;
            break;
        case 0x15:
            property_bits = (uint8)(desc->placement.visibility_flags >> 8);
            break;
        case 0x16:
            operand_kind = 11;
            property_bits = desc->models[0];
            break;
        case 0x17:
            operand_kind = 11;
            property_bits = desc->actor_program;
            break;
        case 0x18:
            property_bits = (uint8)(desc->placement.visibility_flags >> 16);
            break;
        case 0x19:
            property_bits = (uint8)(desc->placement.visibility_flags >> 24);
            break;
        case 0x1A:
            property_bits = desc->placement.amount;
            break;
        default:
            return;
    }
    operand = script_operand(script_stack.top);
    operand->kind = operand_kind;
    operand->value = property_bits >> property_shift & property_mask;
}

static void level_read_reference_property(const SCENE_DESCRIPTOR *desc, uint32 property)
{
    uint32 property_shift = 0, property_mask = 0xFFFFFFFF, operand_kind = 10;
    uint32 property_bits = 0;
    SCRIPT_OPERAND *operand;
    FUNCTION_MARKER(0x800658A0, "LEVEL.BIN");
    switch (property)
    {
        case 0:
            property_bits = desc->placement.shape;
            break;
        case 1:
            property_bits = desc->placement.extents.x;
            break;
        case 2:
            property_bits = desc->placement.extents.y;
            break;
        case 3:
            property_bits = desc->placement.extents.z;
            break;
        case 4:
            property_bits = (sint32)(sint16)(desc->placement.flags >> 16);
            break;
        case 5:
            property_bits = desc->placement.selector;
            break;
        case 0xD:
            operand_kind = 11;
            property_bits = desc->trigger_program;
            break;
        case 0xE:
            property_mask = 1;
            property_bits = (uint8)desc->placement.flags;
            break;
        case 0xF:
            property_shift = 1;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x10:
            property_shift = 2;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x11:
            property_shift = 3;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x12:
            property_bits = desc->placement.pickup_parameter;
            break;
        case 0x13:
            operand_kind = 11;
            property_bits = desc->script_reference;
            break;
        default:
            return;
    }
    operand = script_operand(script_stack.top);
    operand->kind = operand_kind;
    operand->value = property_bits >> property_shift & property_mask;
}

static void level_read_visibility_property(const SCENE_DESCRIPTOR *desc, uint32 property)
{
    uint32 property_shift = 0, property_mask = 0xFFFFFFFF, operand_kind = 10;
    uint32 property_bits = 0;
    SCRIPT_OPERAND *operand;
    FUNCTION_MARKER(0x80065B24, "LEVEL.BIN");
    switch (property)
    {
        case 0:
            property_bits = desc->placement.shape;
            break;
        case 1:
            property_bits = desc->placement.extents.x;
            break;
        case 2:
            property_bits = desc->placement.extents.y;
            break;
        case 3:
            property_bits = desc->placement.extents.z;
            break;
        case 4:
            property_bits = (sint32)(sint16)(desc->placement.flags >> 16);
            break;
        case 5:
            property_bits = desc->placement.selector;
            break;
        case 0xD:
            operand_kind = 11;
            property_bits = desc->trigger_program;
            break;
        case 0xE:
            property_mask = 1;
            property_bits = (uint8)desc->placement.flags;
            break;
        case 0xF:
            property_shift = 1;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x10:
            property_shift = 2;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x11:
            property_shift = 3;
            property_mask = 1;
            property_bits = desc->placement.flags;
            break;
        case 0x12:
            property_bits = desc->placement.pickup_parameter;
            break;
        case 0x13:
            property_mask = 1;
            property_bits = (uint8)desc->placement.visibility_flags;
            break;
        case 0x14:
            property_bits = desc->placement.duration;
            break;
        case 0x15:
            property_bits = (uint8)(desc->placement.visibility_flags >> 8);
            break;
        case 0x17:
            operand_kind = 11;
            property_bits = desc->actor_program;
            break;
        case 0x18:
            property_bits = (uint8)(desc->placement.visibility_flags >> 16);
            break;
        case 0x19:
            property_bits = (uint8)(desc->placement.visibility_flags >> 24);
            break;
        case 0x1A:
            property_bits = desc->placement.initial_health;
            break;
        case 0x1B:
            operand_kind = 11;
            property_bits = desc->placement.drop_identity;
            break;
        case 0x1C:
            property_bits = desc->placement.drop_amount;
            break;
        case 0x1D:
            operand_kind = 11;
            property_bits = desc->script_reference;
            break;
        default:
            return;
    }
    operand = script_operand(script_stack.top);
    operand->kind = operand_kind;
    operand->value = property_bits >> property_shift & property_mask;
}

void level_read_desc_property(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 property)
{
    FUNCTION_MARKER(0x80065F34, "LEVEL.BIN");
    if (!instance)
    {
        if (!owner)
            return;
        instance = registered_actor_slot(owner)->desc;
        if (!instance)
            runtime_error("Script property without descriptor", property);
    }
    switch (instance->kind)
    {
        case 1:
            level_read_trigger_property(instance, property);
            break;
        case 2:
            level_read_model_property(instance, property);
            break;
        case 3:
            level_read_combat_property(instance, property);
            break;
        case 4:
            level_read_pickup_property(instance, property);
            break;
        case 5:
            level_read_reference_property(instance, property);
            break;
        case 6:
            level_read_visibility_property(instance, property);
            break;
    }
}

uint32 level_script_align_offset(uint32 offset, uint32 alignment)
{
    uint32 remainder;
    FUNCTION_MARKER(0x8006949C, "LEVEL.BIN");
    remainder = (sint32)alignment < 2 ? 0 : offset & alignment - 1;
    if (remainder)
        offset += alignment - remainder;
    return offset;
}

uint32 level_initialize_scripts(void)
{
    FUNCTION_MARKER(0x80066108, "LEVEL.BIN");
    script_handlers.active = 1;
    if (!level_create_handlers())
        return 0;
    script_queue.tail = 0;
    script_queue.head = 0;
    script_stack.commands_ready = 1;
    level_text.message_y = 120;
    return 1;
}

void level_release_scripts(void)
{
    FUNCTION_MARKER(0x80066290, "LEVEL.BIN");
    script_handlers.active = 0;
    level_release_handlers();
    script_queue.tail = 0;
    script_queue.head = 0;
}

void level_script_trace_disabled(void)
{
    FUNCTION_MARKER(0x80064858, "LEVEL.BIN");
}

uint32 level_actor_missing_or_removed(uint32 object)
{
    FUNCTION_MARKER(0x80064870, "LEVEL.BIN");
    return object ? registered_actor_slot(object)->flags & 0x80000 : 1;
}

uint8 *level_script_variable_address(uint32 object, SCENE_DESCRIPTOR *trigger, uint32 offset)
{
    FUNCTION_MARKER(0x80066000, "LEVEL.BIN");
    if (offset >= 4)
        runtime_error("Invalid script variable", offset);
    if (trigger)
        return &trigger->variables[offset];
    return object ? &registered_actor_slot(object)->script_variables[offset] : NULL;
}

const SCRIPT_EVENT *level_script_handler_rec(uint32 idx, const SCRIPT_PROGRAM *program)
{
    FUNCTION_MARKER(0x800694C8, "LEVEL.BIN");
    if (idx < program->count)
        return &program->events[idx];
    printf("GetHandlerRec: Can't find record for localMessageIndex! (%d)\n", (sint32)idx);
    return NULL;
}

void level_interpret_message(const SCRIPT_MESSAGE *packet)
{
    FUNCTION_MARKER(0x800672E0, "LEVEL.BIN");
    script_interpret_message(packet, 0);
}
