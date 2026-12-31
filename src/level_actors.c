#include "level_actors.h"
#include "lan.h"
#include "hd.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "animation.h"
#include "audio.h"
#include "diagnostics.h"
#include "game_main.h"
#include "game_types.h"
#include "heap.h"
#include "level_actions.h"
#include "level_animation.h"
#include "level_camera.h"
#include "level_collision.h"
#include "level_combat.h"
#include "level_contacts.h"
#include "level_controls.h"
#include "level_messages.h"
#include "level_models.h"
#include "level_music.h"
#include "level_parts.h"
#include "level_steering.h"
#include "level_terrain.h"
#include "level_weapons.h"
#include "level_world.h"
#include "models.h"

static void level_unlink_actor(uint32 object);
static void level_reset_actor_slot(uint32 idx);
static void level_reset_model_slot(uint32 idx);

void level_remove_actor(uint32 object)
{
    ACTOR_DESTROY destroy;
    SCENE_DESCRIPTOR *desc;
    uint32 flags, retained;
    FUNCTION_MARKER(0x8006B8F0, "LEVEL.BIN");
    if (!live_actor(object))
        return;
    flags = registered_actor_slot(object)->flags;
    desc = registered_actor_slot(object)->desc;
    registered_actor_slot(object)->flags = flags | 0x80000;
    if (desc)
    {
        retained = flags >> 29 & 1;
        if (retained && registered_actor_slot(object)->steering.allocation)
            online_kill_npc(object);
        if ((sint32)desc->kind == 2 || (sint32)desc->kind == 3 || (sint32)desc->kind == 6)
        {
            if (desc->placement.flags & 8)
                retained = 0;
        }
        else
            retained = 0;
        if (retained)
        {
            desc = registered_actor_slot(object)->desc;
            desc->flags |= 2;
        }
        desc = registered_actor_slot(object)->desc;
        desc->flags &= 0xFFFFFFFE;
    }
    hd_keep_body(object);
    level_detach_object_voices(object);
    level_unlink_actor(object);
    level_defer_actor_removal(object);
    destroy = registered_actor_slot(object)->destroy;
    if (destroy)
        destroy(object);
}

// keep perception, steering and weapon aim on one target during the update
static uint32 aim_targets[256];

void level_update_actor_list(uint32 object)
{
    ACTOR_UPDATE update;
    uint32 pending[16], depth = 0, next, parent, update_stamp, slot_handle, actor_stamp, parent_stamp, support_flags, contact_events, attached_actor;
    uint32 axis, rot_delta[3], rotated_offset[3], parent_rot_z, actor_rot_z, motion_delta, actor_rot_x, actor_rot_y, parent_pos, parent_rot_x, prev_rot_y, actor_pos, prev_parent_pos, prev_rot_x, prev_rot_z, parent_rot_y;
    MATRIX matrix;
    uint32 matrix_words[8];
    SVECTOR angles, point = {0};
    sint32 bone;
    sint32 relative[3];
    FUNCTION_MARKER(0x8006BA20, "LEVEL.BIN");
    actors.update_stamp += 1;
    if (lan_coop())
        memset(aim_targets, 0, sizeof(aim_targets));
    level_process_alert_check();
    while (object)
    {
        update_stamp = actors.update_stamp;
        next = object <= actors.count ? actor_id(actor_slot(object - 1)->next) : 0;
        if (!live_actor(object))
            goto next_actor;
        actor_stamp = registered_actor_slot(object)->update_stamp;
        if (actor_stamp != update_stamp)
        {
            for (;;)
            {
                ACTOR_SLOT *child = registered_actor_slot(object);
                if (!child->parent_handle)
                    break;
                parent = resolve_actor_handle(child->parent_handle);
                /* detach expired or cyclic supports before pushing another dependency */
                if (!live_actor(parent) || parent == object || depth >= 16)
                {
                    child->parent_handle = 0;
                    child->support_flags = 0;
                    break;
                }
                parent_stamp = registered_actor_slot(parent)->update_stamp;
                update_stamp = actors.update_stamp;
                if (parent_stamp == update_stamp)
                    break;
                pending[depth++] = object;
                object = parent;
            }
            registered_actor_slot(object)->update_stamp = update_stamp;
            level_clear_contact_records(object);
            parent = resolve_actor_handle(registered_actor_slot(object)->parent_handle);
            if (parent)
            {
                parent = resolve_actor_handle(registered_actor_slot(object)->parent_handle);
                support_flags = registered_actor_slot(object)->support_flags;
                if (!(support_flags & 1) || registered_actor_slot(parent)->flags & 0x80000)
                {
                    registered_actor_slot(object)->support_flags = 0;
                    registered_actor_slot(object)->parent_handle = 0;
                }
                else if (!(support_flags & 32))
                {
                    parent = resolve_actor_handle(registered_actor_slot(object)->parent_handle);
                    for (axis = 0; axis < 3; ++axis)
                    {
                        parent_pos = registered_actor_slot(parent)->motion.pos.axis[axis];
                        prev_parent_pos = registered_actor_slot(parent)->motion.frame_pos.axis[axis];
                        motion_delta = registered_actor_slot(object)->motion.delta.axis[axis];
                        registered_actor_slot(object)->motion.delta.axis[axis] = motion_delta + (parent_pos - prev_parent_pos);
                    }
                    parent_rot_x = registered_actor_slot(parent)->motion.rot.wrap.x;
                    prev_rot_x = registered_actor_slot(parent)->motion.frame_rot.wrap.x;
                    parent_rot_y = registered_actor_slot(parent)->motion.rot.wrap.y;
                    parent_rot_z = registered_actor_slot(parent)->motion.rot.wrap.z;
                    rot_delta[0] = parent_rot_x - prev_rot_x;
                    prev_rot_y = registered_actor_slot(parent)->motion.frame_rot.wrap.y;
                    prev_rot_z = registered_actor_slot(parent)->motion.frame_rot.wrap.z;
                    rot_delta[1] = parent_rot_y - prev_rot_y;
                    rot_delta[2] = parent_rot_z - prev_rot_z;
                    if (rot_delta[0] || rot_delta[1] || rot_delta[2])
                    {
                        angles.vx = (sint16)(rot_delta[0] >> 16);
                        angles.vy = (sint16)(rot_delta[1] >> 16);
                        angles.vz = (sint16)(rot_delta[2] >> 16);
                        angles.pad = 0;
                        memset(&matrix, 0, sizeof(matrix));
                        RotMatrix(&angles, &matrix);
                        matrix.t[2] = 0;
                        matrix.t[1] = 0;
                        matrix.t[0] = 0;
                        memcpy(matrix_words, &matrix, sizeof(matrix_words));
                        for (axis = 0; axis < 8; ++axis)
                        {
                            xport_gte_write_control(axis, matrix_words[axis]);
                        }
                        for (axis = 0; axis < 3; ++axis)
                        {
                            actor_pos = registered_actor_slot(object)->motion.pos.axis[axis];
                            prev_parent_pos = registered_actor_slot(parent)->motion.frame_pos.axis[axis];
                            relative[axis] = (sint16)((actor_pos - prev_parent_pos) >> 16);
                        }
                        xport_gte_write_data(0, (uint16)relative[0] | (uint32)(uint16)relative[1] << 16);
                        xport_gte_write_data(1, (uint16)relative[2]);
                        xport_gte_execute(0x486012);
                        for (axis = 0; axis < 3; ++axis)
                        {
                            rotated_offset[axis] = xport_gte_read_data(25 + axis);
                        }
                        actor_rot_x = registered_actor_slot(object)->motion.rot.wrap.x;
                        actor_rot_z = registered_actor_slot(object)->motion.rot.wrap.z;
                        registered_actor_slot(object)->motion.rot.wrap.x = actor_rot_x + rot_delta[0];
                        actor_rot_y = registered_actor_slot(object)->motion.rot.wrap.y;
                        registered_actor_slot(object)->motion.rot.wrap.z = actor_rot_z + rot_delta[2];
                        registered_actor_slot(object)->motion.rot.wrap.y = actor_rot_y + rot_delta[1];
                        for (axis = 0; axis < 3; ++axis)
                        {
                            registered_actor_slot(object)->motion.delta.axis[axis] = registered_actor_slot(object)->motion.delta.axis[axis] + ((rotated_offset[axis] - relative[axis]) << 16);
                        }
                    }
                    registered_actor_slot(object)->support_flags = registered_actor_slot(object)->support_flags & 0xFFFFFFFB;
                }
            }
            update = registered_actor_slot(object)->update;
            if (update)
            {
                update(object);
                if (!live_actor(object))
                    goto next_actor;
                slot_handle = registered_actor_slot(object)->slot_handle;
                registered_actor_slot(object)->frame_flags = 0;
                registered_actor_slot(object)->action_flags = 0;
                registered_actor_slot(object)->script_flags = 0;
                attached_actor = resolve_actor_handle(slot_handle);
                if (slot_handle)
                {
                    ACTOR_SLOT *attachment = registered_actor_slot(object);
                    ACTOR_SLOT *host = live_actor(attached_actor) ? registered_actor_slot(attached_actor) : NULL;
                    if (!host || !host->playback.present)
                    {
                        attachment->slot_handle = 0;
                        attached_actor = 0;
                    }
                    else
                    {
                        bone = attachment->slot_bone;
                        level_model_slot(attached_actor, &host->playback, bone, &point, 0, 0);
                        attachment->motion.pos.wrap.x = (uint32)point.vx << 16;
                        attachment->motion.pos.wrap.y = (uint32)point.vy << 16;
                        attachment->motion.pos.wrap.z = (uint32)point.vz << 16;
                    }
                }
                if (!attached_actor && !(registered_actor_slot(object)->flags & 0x20000))
                {
                    contact_events = level_step_actor_physics(object);
                    if (live_actor(object) && registered_actor_slot(object)->flags & 5)
                        level_check_actor_triggers(object);
                    if (contact_events && live_actor(object))
                    {
                        ACTOR_EVENTS events = registered_actor_slot(object)->events;
                        if (events)
                            events(object, contact_events);
                    }
                }
                if (!live_actor(object))
                    goto next_actor;
                if (registered_actor_slot(object)->steering.allocation)
                {
                    level_update_steering(object);
                    online_sync_npc(object);
                }
            }
            support_flags = registered_actor_slot(object)->support_flags;
            if (!(support_flags & 2))
                registered_actor_slot(object)->support_flags = support_flags & 0xFFFFFFFE;
            level_build_actor_matrix(object);
            if (registered_actor_slot(object)->flags & 1)
                level_dispatch_player_fire(object);
            level_refresh_col_bounds(object);
        }
        if (registered_actor_slot(object)->kind == 2)
            level_update_view_matrix(object);
    next_actor:
        object = depth ? pending[--depth] : next;
    }
}

void level_scene_tick_hook(void)
{
    FUNCTION_MARKER(0x8006B894, "LEVEL.BIN");
}

uint32 level_start_model_actor(SCENE_MATERIAL *material, SCENE_DESCRIPTOR *desc)
{
    uint32 object, has_playback;
    sint32 anim;
    FUNCTION_MARKER(0x8006D6F0, "LEVEL.BIN");
    object = level_construct_model_actor(desc, material);
    if (!object)
        return object;
    has_playback = registered_actor_slot(object)->playback.present;
    if (!has_playback || !registered_actor_slot(object)->playback.material)
        return object;
    level_build_actor_matrix(object);
    anim = registered_actor_slot(object)->playback.material->initial_anim;
    if (anim >= 0)
    {
        level_start_anim_stream(object, anim, 1, 0);
        level_update_anim_streams(object);
    }
    return object;
}

uint32 level_start_typed_actor(uint32 type, SCENE_DESCRIPTOR *desc)
{
    uint32 object, has_playback;
    sint32 anim;
    FUNCTION_MARKER(0x8006D574, "LEVEL.BIN");
    object = level_create_player_or_height_limit(type, desc);
    if (!object)
        return 0;
    has_playback = registered_actor_slot(object)->playback.present;
    if (!has_playback || !registered_actor_slot(object)->playback.material)
        return object;
    level_build_actor_matrix(object);
    anim = registered_actor_slot(object)->playback.material->initial_anim;
    if (anim >= 0)
    {
        level_start_anim_stream(object, anim, 1, 0);
        level_update_anim_streams(object);
    }
    return object;
}

static void level_unlink_actor(uint32 object)
{
    FUNCTION_MARKER(0x8006B89C, "LEVEL.BIN");
    ACTOR_SLOT **link = &actors.head;
    if (!object)
        return;
    while (*link)
    {
        if (actor_id(*link) == object)
        {
            *link = (*link)->next;
            return;
        }
        link = &(*link)->next;
    }
}

void level_release_actor(uint32 object)
{
    uint32 steering_reservation;
    FUNCTION_MARKER(0x8006A318, "LEVEL.BIN");
    level_detach_handlers(object, 0);
    steering_reservation = registered_actor_slot(object)->steering.allocation;
    if (steering_reservation)
        game_heap_release(steering_reservation);
    level_release_after_delay(registered_actor_slot(object)->heap_reservation, 2);
}

void level_release_model_actor(uint32 object)
{
    FUNCTION_MARKER(0x8006A37C, "LEVEL.BIN");
    level_release_model(&registered_actor_slot(object)->playback, object, 2);
    level_release_actor(object);
}

void level_insert_after_cameras(uint32 scene)
{
    FUNCTION_MARKER(0x8006B834, "LEVEL.BIN");
    ACTOR_SLOT *camera = registered_actor_slot(actors.cameras[lan_coop() ? online_capacity() - 1 : 0]);
    ACTOR_SLOT *actor = registered_actor_slot(scene);
    actor->next = camera->next;
    camera->next = actor;
}

static void level_initialize_actor(uint32 object)
{
    ANIMATION_STREAM *stream;
    uint32 idx, has_playback;
    FUNCTION_MARKER(0x8006B350, "LEVEL.BIN");
    registered_actor_slot(object)->kind = 0;
    registered_actor_slot(object)->flags = 0;
    registered_actor_slot(object)->roles = 0;
    registered_actor_slot(object)->support_flags = 0;
    registered_actor_slot(object)->update_stamp = 0;
    registered_actor_slot(object)->parent_handle = 0;
    registered_actor_slot(object)->slot_handle = 0;
    has_playback = registered_actor_slot(object)->playback.present;
    registered_actor_slot(object)->health = 0x640000;
    registered_actor_slot(object)->visibility.duration = 1;
    registered_actor_slot(object)->visibility.remaining = 1;
    registered_actor_slot(object)->contact_damage = 0;
    registered_actor_slot(object)->visibility.started = 0;
    registered_actor_slot(object)->update = NULL;
    registered_actor_slot(object)->draw = NULL;
    registered_actor_slot(object)->hit = NULL;
    registered_actor_slot(object)->events = NULL;
    registered_actor_slot(object)->touch = NULL;
    registered_actor_slot(object)->destroy = NULL;
    for (idx = 0; idx < 3; ++idx)
    {
        registered_actor_slot(object)->motion.pos.axis[idx] = 0;
    }
    memset(registered_actor_slot(object)->motion.rot.axis, 0, sizeof(registered_actor_slot(object)->motion.rot.axis));
    registered_actor_slot(object)->scale.wrap.x = 0x10000;
    registered_actor_slot(object)->scale.wrap.y = 0x10000;
    registered_actor_slot(object)->scale.wrap.z = 0x10000;
    for (idx = 0; idx < 3; ++idx)
    {
        registered_actor_slot(object)->motion.vel.axis[idx] = 0;
    }
    registered_actor_slot(object)->motion.speed = 0;
    registered_actor_slot(object)->motion.speed_limit = 0;
    registered_actor_slot(object)->motion.acceleration = 0;
    if (has_playback)
    {
        registered_actor_slot(object)->playback.clip = (uint16)0xFFFF;
        registered_actor_slot(object)->playback.frame = (uint16)0;
        registered_actor_slot(object)->playback.cached_clip = (uint16)0xFFFF;
        registered_actor_slot(object)->playback.cached_frame = (uint16)0;
        registered_actor_slot(object)->playback.transition = (uint16)0;
        registered_actor_slot(object)->playback.material = NULL;
    }
    for (idx = 0; idx < 2; ++idx)
    {
        stream = &registered_actor_slot(object)->streams[idx];
        stream->desc = 0;
        stream->anim = (uint16)0xFFFF;
        stream->masks[0] = 0;
        stream->masks[1] = 0;
        stream->masks[2] = 0;
        stream->masks[3] = 0;
        stream->depth = (uint16)0;
        stream->desc = 0;
        stream->countdown = (uint16)0;
        stream->threshold = (uint16)0xFFFF;
    }
    registered_actor_slot(object)->motion.dir = 1;
    registered_actor_slot(object)->motion.prev_dir = 1;
    registered_actor_slot(object)->motion.grounded = 1;
    registered_actor_slot(object)->motion.decay.wrap.x = 0;
    registered_actor_slot(object)->motion.decay.wrap.y = 0;
    registered_actor_slot(object)->motion.decay.wrap.z = 0;
    registered_actor_slot(object)->motion.delta.wrap.y = 0;
    registered_actor_slot(object)->shape_count = 0;
    for (idx = 3; idx; --idx)
    {
        registered_actor_slot(object)->centers.local.axis[idx - 1] = 0;
    }
    for (idx = 3; idx; --idx)
    {
        registered_actor_slot(object)->centers.world.axis[idx - 1] = 0;
    }
    registered_actor_slot(object)->bounds_radius = (uint16)100;
    registered_actor_slot(object)->col_radius = (uint16)0;
    registered_actor_slot(object)->col_height = 0;
    level_clear_actor_properties(object);
    registered_actor_slot(object)->anim_vectors = (ACTOR_ANIMATION_VECTORS){
        .bytes = {64, 64, 64},
          .pairs = {{{128, 128, 128}, {4096, 4096, 4096}}}
    };
    registered_actor_slot(object)->motion.stride_scale = 0x10000;
    registered_actor_slot(object)->anim_delay = 0;
    registered_actor_slot(object)->damage_delay = 0;
    registered_actor_slot(object)->action_flags = 0;
    registered_actor_slot(object)->script_flags = 0;
    registered_actor_slot(object)->frame_flags = 0;
    registered_actor_slot(object)->pose_stamp = 0;
    registered_actor_slot(object)->bounds_bone = -1;
    registered_actor_slot(object)->motion.contact_threshold = (uint16)100;
    registered_actor_slot(object)->score_weapon = (sint16)0xFFFF;
}

void level_append_actor(uint32 object)
{
    FUNCTION_MARKER(0x8006B854, "LEVEL.BIN");
    ACTOR_SLOT *tail = actors.head;
    ACTOR_SLOT *actor = registered_actor_slot(object);
    while (tail->next)
    {
        tail = tail->next;
    }
    actor->next = NULL;
    tail->next = actor;
}

uint32 level_allocate_actor(uint32 flags, uint32 extra_bytes, uint32 material_id, uint32 model_flags, uint32 shape_count, uint32 condition_capacity, uint32 plane_count, SCENE_MATERIAL *material)
{
    uint32 reservation_size, object, reservation = 0;
    LEVEL_POOL_SLOT *pool_slot = NULL;
    sint32 material_idx;
    FUNCTION_MARKER(0x8006B5B8, "LEVEL.BIN");
    if (material_id != 0xFFFFFFFF && material == 0)
    {
        material_idx = level_find_material(material_id);
        if (material_idx < 1)
            return 0;
        material = level_material_at(material_idx);
    }
    reservation_size = extra_bytes + ((flags & 5) ? 0x47C : 0x3CC);
    if (flags & 2 && material_id != 0xFFFFFFFF)
        shape_count = material->shape_count;
    reservation_size += shape_count * 72 + plane_count * 28 + condition_capacity * 120;
    if (material && (material->kind == 0x1402 || material->kind == 0x1405))
    {
        pool_slot = level_acquire_actor_storage();
        if (!pool_slot)
            return 0;
    }
    else
    {
        reservation = game_heap_calloc(reservation_size, 1);
        if (!reservation)
            return 0;
    }
    object = level_register_actor();
    if (!object)
        goto failed;
    registered_actor_slot(object)->pool_slot = pool_slot;
    registered_actor_slot(object)->heap_reservation = reservation;
    registered_actor_slot(object)->playback.present = (flags & 5) != 0;
    if (plane_count > 6)
        runtime_error("Invalid actor plane count", plane_count);
    registered_actor_slot(object)->plane_count = (uint16)plane_count;
    if (condition_capacity > ANIMATION_CONDITION_LIMIT)
        runtime_error("Invalid actor condition capacity", condition_capacity);
    registered_actor_slot(object)->condition_capacity = condition_capacity;
    level_initialize_actor(object);
    if (material_id == 0xFFFFFFFF || flags & 5 && level_initialize_model(&registered_actor_slot(object)->playback, material, model_flags, object))
    {
        registered_actor_slot(object)->steering.allocation = 0;
        return object;
    }
    level_defer_actor_removal(object);
failed:
    if (reservation)
        game_heap_release(reservation);
    else
        level_release_actor_storage(pool_slot, 0);
    return 0;
}

void level_xor_actor_property(uint32 owner, uint32 property_id, uint32 mask)
{
    FUNCTION_MARKER(0x8005CAAC, "LEVEL.BIN");
    level_set_actor_property(owner, property_id, mask ^ level_actor_property(property_id, owner));
}

void level_and_actor_property(uint32 owner, uint32 property_id, uint32 mask)
{
    FUNCTION_MARKER(0x8005CB54, "LEVEL.BIN");
    level_set_actor_property(owner, property_id, mask & level_actor_property(property_id, owner));
}

void level_or_actor_property(uint32 owner, uint32 property_id, uint32 mask)
{
    FUNCTION_MARKER(0x8005CB00, "LEVEL.BIN");
    level_set_actor_property(owner, property_id, mask | level_actor_property(property_id, owner));
}

static uint32 active_player(uint32 object)
{
    if (!object || !live_actor(object))
        return 0;
    const ACTOR_SLOT *p = registered_actor_slot(object);
    return p->health && !(p->flags & 0x20080000) && online_present(p->player.port);
}

uint32 level_closest_player(uint32 owner)
{
    if (!lan_coop() || !owner)
        return actors.players[0];
    const ACTOR_SLOT *actor = registered_actor_slot(owner);
    uint32 *cached = &aim_targets[actor - actors.slots];
    if (*cached && active_player(*cached))
        return *cached;
    uint32 best = 0;
    uint64 best_distance = 0;
    for (uint32 i = 0; i < online_capacity(); ++i)
    {
        uint32 candidate = actors.players[i];
        if (!active_player(candidate))
            continue;
        const ACTOR_SLOT *p = registered_actor_slot(candidate);
        uint64 distance = 0;
        for (uint32 k = 0; k < 3; ++k)
        {
            sint64 delta = ((sint32)p->motion.pos.axis[k] >> 8) - ((sint32)actor->motion.pos.axis[k] >> 8);
            distance += (uint64)(delta * delta);
        }
        if (!best || distance < best_distance)
        {
            best_distance = distance;
            best = candidate;
        }
    }
    if (best && actor->steering.allocation && actors.update_stamp % 30 == 1 && getenv("MOH_LAN_TRACE"))
        printf("NPC %u at %d %d %d yaw %d target P%u\n", owner, actor->motion.pos.x >> 16, actor->motion.pos.y >> 16, actor->motion.pos.z >> 16, actor->motion.rot.y >> 16, registered_actor_slot(best)->player.port + 1);
    *cached = best;
    return best ? best : actors.players[lan_slot()];
}

uint32 level_aim_target(uint32 owner, uint32 target)
{
    if (lan_coop() && owner && target && registered_actor_slot(owner)->steering.allocation && registered_actor_slot(target)->kind == 1)
        return level_closest_player(owner);
    return target;
}

const uint32 *level_read_actor_attribute(uint32 owner, const uint32 *command, uint32 flags)
{
    SHORT_AXES target_delta, sound_delta, listener_pos;
    uint16 *delta;
    uint32 property_id, kind, identifier, target, mode, attribute, owner_coord, other_coord, heading_sign, limit, check_actors;
    uint32 distance_actor, voice_idx, player_id, player_flags;
    uint32 sight_range;
    FUNCTION_MARKER(0x8005A574, "LEVEL.BIN");
    property_id = level_anim_operand(1, flags, command[1], owner);
    kind = level_anim_operand(2, flags, command[2], owner);
    identifier = level_anim_operand(3, flags, ((uint8)(command[0] >> 8)), owner);
    target = level_anim_operand(4, flags, command[3], owner);
    if (!target)
    {
        if (kind == 0xFFFFFFFF)
        {
            if ((sint8)identifier == -1)
                target = owner;
        }
        else if ((sint8)identifier == -1)
            target = level_nearest_actor_of_kind(owner, kind);
        else
            target = level_find_actor_by_id(kind, (uint32)(sint32)(sint8)identifier);
    }
    target = level_aim_target(owner, animation_actor(target));
    mode = (uint8)command[0];
    if (!target && (mode == 1 || (mode >= 3 && mode <= 6) || mode == 12))
    {
        attribute = 0;
        goto store_value;
    }
    switch (mode)
    {
        case 1:
            attribute = registered_actor_slot(target)->health;
            level_set_actor_property(owner, property_id, attribute);
            (void)registered_actor_slot(target)->health;
            break;
        case 3:
            attribute = registered_actor_slot(target)->col_height;
            goto store_value;
        case 4:
            attribute = registered_actor_slot(target)->visibility.remaining;
            goto store_value;
        case 5:
            attribute = registered_actor_slot(target)->anim_delay;
            goto store_value;
        case 6:
            attribute = registered_actor_slot(target)->damage_delay;
            goto store_value;
        case 8:
            attribute = animation_actor_handle(target);
            goto store_value;
        case 9:
        case 10:
            delta = mode == 9 ? target_delta.bits : sound_delta.bits;
            distance_actor = mode == 9 ? target : level_aim_target(owner, animation_actor(kind));
            if (!distance_actor)
            {
                attribute = 0x7FFF;
                goto store_value;
            }
            other_coord = registered_actor_slot(distance_actor)->motion.pos.wrap.x;
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.x;
            delta[0] = (uint16)((owner_coord - other_coord) >> 16);
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.y;
            other_coord = registered_actor_slot(distance_actor)->motion.pos.wrap.y;
            delta[1] = (uint16)((owner_coord - other_coord) >> 16);
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.z;
            other_coord = registered_actor_slot(distance_actor)->motion.pos.wrap.z;
            delta[2] = (uint16)((owner_coord - other_coord) >> 16);
            attribute = level_approximate_distance((sint16)delta[0], (sint16)delta[1], (sint16)delta[2]);
            goto store_value;
        case 11:
        case 16:
            player_id = level_closest_player(owner);
            player_flags = registered_actor_slot(player_id)->player.flags;

            if (player_flags & 2)
            {
                sight_range = (uint16)(mode == 11 ? registered_actor_slot(owner)->steering.primary_range : registered_actor_slot(owner)->steering.range);
                limit = (sint32)(sint16)(sight_range - ((sint32)(sight_range << 16) >> 18));
            }
            else
                limit = (mode == 11 ? registered_actor_slot(owner)->steering.primary_range : registered_actor_slot(owner)->steering.range);
            check_actors = 1;
            goto check_visibility;
        case 12:
            heading_sign = level_relative_heading(owner, target);
            attribute = (sint32)(sint16)(uint32)level_relative_heading(owner, target);
            if ((sint16)heading_sign < 0)
                attribute = 0 - attribute;
            goto store_value;
        case 13:
            attribute = animation_actor_handle(owner);
            goto store_value;
        case 14:
            attribute = (sint32)(sint16)anim_command.playback->clip;
            goto store_value;
        case 15:
            attribute = level_test_player_radius(owner);
            goto store_value;
        case 17:
            limit = 3000;
            if (registered_actor_slot(owner)->steering.allocation)
                limit = (uint16)registered_actor_slot(owner)->steering.primary_range;
            level_set_actor_property(owner, property_id, 0);
            listener_pos.wrap.x = (uint16)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
            listener_pos.wrap.y = (uint16)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
            listener_pos.wrap.z = (uint16)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
            for (voice_idx = 1; voice_idx < 24; ++voice_idx)
            {
                const LEVEL_VOICE *voice = &level_audio.voices[voice_idx];
                if (voice->repeat)
                    continue;
                if (!(level_audio.key_status[voice_idx] & 1))
                    continue;
                if ((uint32)voice->age >= 60)
                    continue;
                if (voice->flags & 3)
                    continue;
                if (!actor_handle_expired(voice->owner) && resolve_actor_handle(voice->owner) == owner)
                    continue;
                sound_delta.wrap.x = (uint16)(listener_pos.wrap.x - voice->pos.wrap.x);
                sound_delta.wrap.y = (uint16)(listener_pos.wrap.y - voice->pos.wrap.y);
                sound_delta.wrap.z = (uint16)(listener_pos.wrap.z - voice->pos.wrap.z);
                if ((sint32)((uint32)level_approximate_distance((sint16)sound_delta.wrap.x, (sint16)sound_delta.wrap.y, (sint16)sound_delta.wrap.z) & 0xFFFF) < ((sint16)limit))
                    level_set_actor_property(owner, property_id, 1);
            }
            break;
        case 18:
            limit = registered_actor_slot(owner)->steering.range;
            check_actors = 0;
        check_visibility:
            if (!target)
            {
                attribute = 0;
                goto store_value;
            }
            level_test_visibility(owner, target, property_id, limit, check_actors, 1);
            break;
        default:
            break;
        store_value:
            level_set_actor_property(owner, property_id, attribute);
            break;
    }
    return command + 4;
}

void level_clear_actor_properties(uint32 owner)
{
    ACTOR_SLOT *actor;
    FUNCTION_MARKER(0x8005D104, "LEVEL.BIN");
    actor = registered_actor_slot(owner);
    for (uint32 remaining = 40; remaining; --remaining)
    {
        actor->properties[remaining - 1] = 0;
    }
    actor->property_bits = 0;
}

uint32 *level_actor_property_slot(uint32 property_idx, uint32 owner)
{
    FUNCTION_MARKER(0x8005D138, "LEVEL.BIN");
    if (property_idx >= 40)
        runtime_error("Invalid animation property", property_idx);
    return &registered_actor_slot(owner)->properties[property_idx];
}

uint32 level_actor_property(uint32 property, uint32 object)
{
    LEVEL_VOICE *playing_voice;
    uint32 player, property_bits, bit_idx, candidate, nearby_count, voice;
    uint32 actor_coord, player_coord, candidate_coord, script_coord, oy, col_height, forward_x, forward_z, endpoints[2][3], fraction;
    SVECTOR ignored;
    SHORT_AXES separation;
    sint32 height_difference, angle, initial_angle;
    FUNCTION_MARKER(0x8005CBA8, "LEVEL.BIN");
    if (property - 0x60 > 0x1F)
    {
        if (!(property & 0x1C0))
        {
            return *actor_property_word(registered_actor_slot(object), property);
        }
        if (property & 0x100)
        {
            bit_idx = property ^ 0x100;
            property_bits = *actor_property_word(registered_actor_slot(object), 40 + (bit_idx >> 5));
        }
        else if (property & 0x40)
        {
            bit_idx = property - 0x40;
            property_bits = registered_actor_slot(object)->flags;
        }
        else if (property & 0x80)
        {
            bit_idx = property - 0x80;
            property_bits = registered_actor_slot(object)->roles;
        }
        else
            return 0;
        return (property_bits & 1u << (bit_idx & 31)) != 0;
    }
    switch (property)
    {
        case 0x60:
            player = level_closest_player(object);
            return registered_actor_slot(player)->playback.material->sound_bank;
        case 0x61:
            player = level_closest_player(object);
            return registered_actor_slot(player)->roles & 0x400;
        case 0x63:
            player = level_closest_player(object);
            actor_coord = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.x >> 16));
            separation.x = (sint16)(player_coord - actor_coord);
            separation.y = 0;
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.z >> 16));
            actor_coord = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
            separation.z = (sint16)(player_coord - actor_coord);
            forward_x = (uint16)registered_actor_slot(object)->matrix.m[0][2];
            forward_z = (uint16)registered_actor_slot(object)->matrix.m[2][2];
            xport_gte_write_control(0, (uint16)separation.x);
            /* approved legacy repair: private R21 is zero, own result uses only MAC1 */
            xport_gte_write_control(1, (uint16)separation.z);
            xport_gte_write_data(9, forward_x);
            xport_gte_write_data(10, 0);
            xport_gte_write_data(11, forward_z);
            xport_gte_execute(0x41E012);
            return xport_gte_read_data(25) >> 31;
        case 0x64:
            return registered_actor_slot(object)->visibility.draw_result;
        case 0x65:
            player = level_closest_player(object);
            return registered_actor_slot(player)->inventory.selection.active.kind;
        case 0x66:
            player = level_closest_player(object);
            return (uint32)((sint16)registered_actor_slot(player)->streams[0].anim);
        case 0x67:
            return level_action_held(lan_coop() ? registered_actor_slot(level_closest_player(object))->player.port : 0, 0);
        case 0x68:
            voice = registered_actor_slot(object)->voice_channel;
            if (voice - 1 >= 23)
                return 0;
            playing_voice = &level_audio.voices[voice];
            if (playing_voice->repeat || !(level_audio.key_status[voice] & 1) || playing_voice->age >= 120)
                return 0;
            return (playing_voice->flags & 1) == 0;
        case 0x69:
            return actors.voice_rec;
        case 0x6B:
            player = level_closest_player(object);
            return registered_actor_slot(player)->roles & 0x800;
        case 0x6C:
            player = level_closest_player(object);
            return registered_actor_slot(player)->player.flags >> 1 & 1;
        case 0x6D:
            candidate = actor_id(actors.head);
            nearby_count = 0;
            while (candidate)
            {
                if (registered_actor_slot(candidate)->kind == 0x1402 && candidate != object && !(registered_actor_slot(candidate)->flags & 0x20080000))
                {
                    actor_coord = registered_actor_slot(object)->motion.pos.wrap.x;
                    candidate_coord = registered_actor_slot(candidate)->motion.pos.wrap.x;
                    separation.x = (sint16)((sint32)(actor_coord - candidate_coord) >> 16);
                    actor_coord = registered_actor_slot(object)->motion.pos.wrap.y;
                    candidate_coord = registered_actor_slot(candidate)->motion.pos.wrap.y;
                    separation.y = (sint16)((sint32)(actor_coord - candidate_coord) >> 16);
                    actor_coord = registered_actor_slot(object)->motion.pos.wrap.z;
                    candidate_coord = registered_actor_slot(candidate)->motion.pos.wrap.z;
                    separation.z = (sint16)((sint32)(actor_coord - candidate_coord) >> 16);
                    if ((uint16)(uint32)level_approximate_distance(separation.x, separation.y, separation.z) < 3000)
                    {
                        height_difference = separation.y;
                        if (height_difference < 0)
                            height_difference = -height_difference;
                        if (height_difference < 1000)
                            ++nearby_count;
                    }
                }
                candidate = actor_id(registered_actor_slot(candidate)->next);
            }
            return nearby_count;
        case 0x6F:
            player = level_closest_player(object);
            actor_coord = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.y >> 16));
            return actor_coord - player_coord;
        case 0x70:
            if (!registered_actor_slot(object)->playback.material)
                runtime_error("Actor material property", property);
            return registered_actor_slot(object)->playback.material->identity;
        case 0x71:
            initial_angle = (sint16)level_relative_heading(level_closest_player(object), object);
            angle = (sint16)level_relative_heading(level_closest_player(object), object);
            if (initial_angle < 0)
                angle = -angle;
            if (angle >= 600)
                return 0;
            player = level_closest_player(object);
            endpoints[0][0] = registered_actor_slot(player)->motion.pos.wrap.x;
            oy = registered_actor_slot(player)->motion.pos.wrap.y;
            col_height = registered_actor_slot(player)->col_height;
            endpoints[0][1] = oy - col_height;
            endpoints[0][2] = registered_actor_slot(player)->motion.pos.wrap.z;
            endpoints[1][0] = registered_actor_slot(object)->motion.pos.wrap.x;
            oy = registered_actor_slot(object)->motion.pos.wrap.y;
            col_height = registered_actor_slot(object)->col_height;
            endpoints[1][1] = oy - col_height;
            endpoints[1][2] = registered_actor_slot(object)->motion.pos.wrap.z;
            return level_trace_world(endpoints[0], endpoints[1], &ignored, &ignored, &fraction, &registered_actor_slot(object)->impact, 0) >> 31;
        case 0x72:
            return level_parameters.mission;
        case 0x73:
            return level_parameters.stage;
        case 0x74:
            player = level_closest_player(object);
            script_coord = (uint16)registered_actor_slot(object)->script_pos.x;
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.x >> 16));
            separation.x = (sint16)(player_coord - script_coord);
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.y >> 16));
            script_coord = (uint16)registered_actor_slot(object)->script_pos.y;
            separation.y = (sint16)(player_coord - script_coord);
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.z >> 16));
            script_coord = (uint16)registered_actor_slot(object)->script_pos.z;
            separation.z = (sint16)(player_coord - script_coord);
            return level_approximate_distance(separation.x, separation.y, separation.z);
        default:
            return 0;
    }
}

void level_set_actor_property(uint32 owner, uint32 property_id, uint32 new_property)
{
    uint32 flag_mask, updated_flags, *flag_word;
    FUNCTION_MARKER(0x8005C97C, "LEVEL.BIN");
    ACTOR_SLOT *actor = registered_actor_slot(owner);
    if (property_id - 0x60 < 0x20)
    {
        if (property_id != 0x6A || !actor->steering.allocation)
            return;
        if (new_property)
        {
            memcpy(actor->motion.pos.axis, actor->steering.saved_pos.axis, 3 * sizeof(uint32));
        }
        else
        {
            memcpy(actor->steering.saved_pos.axis, actor->motion.pos.axis, 3 * sizeof(uint32));
        }
        return;
    }
    if (!(property_id & 0x1C0))
    {
        *actor_property_word(actor, property_id) = new_property;
        return;
    }
    if (property_id & 0x100)
    {
        property_id &= 0xFFFFFEFF;
        flag_word = actor_property_word(actor, 40 + (property_id >> 5));
    }
    else if (property_id & 0x40)
    {
        flag_word = &actor->flags;
    }
    else
    {
        flag_word = &actor->roles;
    }
    flag_mask = 1u << (property_id & 31);
    updated_flags = *flag_word | flag_mask;
    *flag_word = updated_flags;
    if (!new_property)
        updated_flags ^= flag_mask;
    *flag_word = updated_flags;
}

static void level_recycle_model_storage(LEVEL_POOL_SLOT *allocation)
{
    uint32 idx;
    FUNCTION_MARKER(0x8008EC4C, "LEVEL.BIN");
    for (idx = 0; idx < 5; ++idx)
    {
        if (allocation == &level_actor_pools.models[idx])
        {
            level_reset_model_slot(idx);
            return;
        }
    }
}

void level_release_model_storage(LEVEL_POOL_SLOT *allocation, uint32 deferred)
{
    uint32 idx;
    FUNCTION_MARKER(0x8008ECA0, "LEVEL.BIN");
    if (!deferred)
    {
        level_actor_pools.model_count -= 1;
        level_actor_pools.occupancy = (sint32)level_actor_pools.actor_count < (sint32)level_actor_pools.model_count ? level_actor_pools.model_count : level_actor_pools.actor_count;
        level_recycle_model_storage(allocation);
        return;
    }
    for (idx = 0; idx < 5; ++idx)
    {
        if (allocation == &level_actor_pools.models[idx])
        {
            level_actor_pools.models[idx].release_delay = deferred;
            return;
        }
    }
}

static void level_recycle_actor_storage(LEVEL_POOL_SLOT *allocation)
{
    uint32 idx;
    FUNCTION_MARKER(0x8008EE0C, "LEVEL.BIN");
    for (idx = 0; idx < 5; ++idx)
    {
        if (allocation == &level_actor_pools.actors[idx])
        {
            level_reset_actor_slot(idx);
            return;
        }
    }
}

void level_release_actor_storage(LEVEL_POOL_SLOT *allocation, uint32 release_delay)
{
    uint32 idx, model_count;
    FUNCTION_MARKER(0x8008EE60, "LEVEL.BIN");
    if (!release_delay)
    {
        model_count = level_actor_pools.model_count;
        level_actor_pools.actor_count -= 1;
        level_actor_pools.occupancy = (sint32)level_actor_pools.actor_count < (sint32)model_count ? model_count : level_actor_pools.actor_count;
        level_recycle_actor_storage(allocation);
        return;
    }
    for (idx = 0; idx < 5; ++idx)
    {
        if (allocation == &level_actor_pools.actors[idx])
        {
            level_actor_pools.actors[idx].release_delay = release_delay;
            return;
        }
    }
}

LEVEL_POOL_SLOT *level_acquire_model_storage(void)
{
    uint32 idx, actor_count, model_count;
    FUNCTION_MARKER(0x8008ED30, "LEVEL.BIN");
    for (idx = 0; idx < 5; ++idx)
    {
        if (!level_actor_pools.models[idx].available)
            continue;
        level_actor_pools.models[idx].release_delay = 0xFFFFFFBD;
        level_actor_pools.models[idx].available = 0;
        model_count = level_actor_pools.model_count;
        actor_count = level_actor_pools.actor_count;
        ++model_count;
        level_actor_pools.model_count = model_count;
        level_actor_pools.occupancy = (sint32)actor_count < (sint32)model_count ? model_count : actor_count;
        return &level_actor_pools.models[idx];
    }
    return NULL;
}

LEVEL_POOL_SLOT *level_acquire_actor_storage(void)
{
    uint32 idx, actor_count, model_count;
    FUNCTION_MARKER(0x8008EEF0, "LEVEL.BIN");
    for (idx = 0; idx < 5; ++idx)
    {
        if (!level_actor_pools.actors[idx].available)
            continue;
        level_actor_pools.actors[idx].release_delay = 0xFFFFFFBD;
        level_actor_pools.actors[idx].available = 0;
        model_count = level_actor_pools.model_count;
        actor_count = ++level_actor_pools.actor_count;
        level_actor_pools.occupancy = (sint32)actor_count < (sint32)model_count ? model_count : actor_count;
        return &level_actor_pools.actors[idx];
    }
    return NULL;
}

static void level_reset_actor_slot(uint32 idx)
{
    FUNCTION_MARKER(0x8008EDDC, "LEVEL.BIN");
    level_actor_pools.actors[idx] = (LEVEL_POOL_SLOT){.available = 1};
}

static void level_reset_model_slot(uint32 idx)
{
    FUNCTION_MARKER(0x8008EC14, "LEVEL.BIN");
    level_actor_pools.models[idx] = (LEVEL_POOL_SLOT){.available = 1};
}

void level_tick_actor_pools(void)
{
    uint32 idx, actor_delay, model_count, model_delay, actor_count;
    FUNCTION_MARKER(0x8008EAC8, "LEVEL.BIN");
    for (idx = 0; idx < 5; ++idx)
    {
        if (!level_actor_pools.actors[idx].available)
        {
            actor_delay = level_actor_pools.actors[idx].release_delay;
            if ((sint32)actor_delay > 0)
                level_actor_pools.actors[idx].release_delay = actor_delay - 1;
            if (!level_actor_pools.actors[idx].release_delay)
            {
                model_count = level_actor_pools.model_count;
                actor_count = --level_actor_pools.actor_count;
                level_actor_pools.occupancy = (sint32)model_count > (sint32)actor_count ? model_count : actor_count;
                level_reset_actor_slot(idx);
            }
        }
        if (!level_actor_pools.models[idx].available)
        {
            model_delay = level_actor_pools.models[idx].release_delay;
            if ((sint32)model_delay > 0)
                level_actor_pools.models[idx].release_delay = model_delay - 1;
            if (!level_actor_pools.models[idx].release_delay)
            {
                model_count = level_actor_pools.model_count - 1;
                actor_count = level_actor_pools.actor_count;
                level_actor_pools.model_count = model_count;
                level_actor_pools.occupancy = (sint32)model_count > (sint32)actor_count ? model_count : actor_count;
                level_reset_model_slot(idx);
            }
        }
    }
}

void level_reset_actor_pools(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x8008EA70, "LEVEL.BIN");
    level_actor_pools.occupancy = 0;
    level_actor_pools.actor_count = 0;
    level_actor_pools.model_count = 0;
    for (slot = 0; slot < 5; ++slot)
    {
        level_reset_actor_slot(slot);
        level_reset_model_slot(slot);
    }
}

static uint32 level_pack_actor_handle(uint32 slot, uint32 generation)
{
    FUNCTION_MARKER(0x8006D888, "LEVEL.BIN");
    return generation << 16 | slot & 0xFFFF;
}

uint32 level_register_actor(void)
{
    uint32 idx = actors.count;
    FUNCTION_MARKER(0x8006D930, "LEVEL.BIN");
    if (idx < 256)
    {
        actors.count = idx + 1;
    }
    else
    {
        for (idx = 0; idx < 256; ++idx)
        {
            if (!actor_slot(idx)->occupied)
                break;
        }
        if (idx == 256)
            return 0;
    }
    initialize_actor_slot(idx);
    return (level_pack_actor_handle(idx, actors.generation) & 0xFFFF) + 1;
}

static uint32 level_actor_handle_matches(uint32 handle, uint32 object)
{
    FUNCTION_MARKER(0x8006D7D0, "LEVEL.BIN");
    return actor_matches_reference(handle, object, 0);
}

void level_sweep_actor_slots(void)
{
    uint32 count, idx, object, last;
    FUNCTION_MARKER(0x8006DA88, "LEVEL.BIN");
    count = actors.count;
    for (idx = 0; idx < count; ++idx)
    {
        if (!actor_slot(idx)->pending_removal)
            continue;
        object = actor_id(actor_slot(idx));
        if (!object)
            continue;
        actor_slot(idx)->occupied = 0;
        actor_slot(idx)->generation = 0;
        actor_slot(idx)->pending_removal = 0;
        actor_slot(idx)->frustum = NULL;
        actor_slot(idx)->next = NULL;
        if (actors.cameras[0] == object)
            actors.cameras[0] = 0;
        if (actors.last_special_actor == object)
            actors.last_special_actor = 0;
        if (actors.scene == object)
            actors.scene = 0;
        if (actors.head == actor_slot(idx))
            actors.head = NULL;
        if (actors.light == object)
            actors.light = 0;
        if (actors.players[0] == object)
            actors.players[0] = 0;
        for (uint32 i = 1; i < 4; ++i)
        {
            if (actors.players[i] == object)
                actors.players[i] = 0;
            if (actors.cameras[i] == object)
                actors.cameras[i] = 0;
        }
    }
    if (!actors.count)
        return;
    do
    {
        last = actors.count - 1;
        if (actor_slot(last)->occupied)
            return;
        actors.count = last;
    } while (last);
}

uint32 level_actor_handle_expired(uint32 handle)
{
    FUNCTION_MARKER(0x8006D8AC, "LEVEL.BIN");
    return actor_handle_expired(handle);
}

static uint32 level_actor_slot_idx(uint32 object)
{
    FUNCTION_MARKER(0x8006D898, "LEVEL.BIN");
    return (uint32)(registered_actor_slot(object) - actors.slots);
}

void level_defer_actor_removal(uint32 object)
{
    uint32 idx;
    FUNCTION_MARKER(0x8006DA50, "LEVEL.BIN");
    idx = level_actor_slot_idx(object);
    actor_slot(idx)->pending_removal = 1;
}

void level_clear_actor_handle(uint32 *handle)
{
    FUNCTION_MARKER(0x8006D8A4, "LEVEL.BIN");
    *handle = 0;
}

uint32 level_copy_actor_handle(uint32 *handle_out, uint32 object)
{
    FUNCTION_MARKER(0x8006D84C, "LEVEL.BIN");
    if (object)
        *handle_out = actor_slot_handle(registered_actor_slot(object));
    else
        level_clear_actor_handle(handle_out);
    return object;
}

uint32 level_nearest_actor_of_kind(uint32 owner, uint32 kind)
{
    SHORT_AXES separation;
    sint32 height_difference;
    uint32 candidate, nearest_distance = 0x7FFF, nearest_actor = 0, owner_coord, candidate_coord, distance;
    FUNCTION_MARKER(0x80057768, "LEVEL.BIN");
    if (lan_coop() && kind == 1 && registered_actor_slot(owner)->steering.allocation)
        return level_closest_player(owner);
    candidate = actor_id(actors.head);
    while (candidate)
    {
        if (registered_actor_slot(candidate)->kind == kind && candidate != owner && !(registered_actor_slot(candidate)->flags & 0x20080000))
        {
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.x;
            candidate_coord = registered_actor_slot(candidate)->motion.pos.wrap.x;
            separation.x = (sint32)(owner_coord - candidate_coord) >> 16;
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.y;
            candidate_coord = registered_actor_slot(candidate)->motion.pos.wrap.y;
            separation.y = (sint32)(owner_coord - candidate_coord) >> 16;
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.z;
            candidate_coord = registered_actor_slot(candidate)->motion.pos.wrap.z;
            separation.z = (sint32)(owner_coord - candidate_coord) >> 16;
            distance = level_approximate_distance(separation.x, separation.y, separation.z);
            if ((uint16)distance < (uint16)nearest_distance)
            {
                height_difference = separation.y;
                if (height_difference < 0)
                    height_difference = -height_difference;
                if (height_difference < 1000)
                {
                    nearest_actor = candidate;
                    nearest_distance = distance;
                }
            }
        }
        candidate = actor_id(registered_actor_slot(candidate)->next);
    }
    return nearest_actor;
}

uint32 level_nearest_actor_by_masks(uint32 owner, uint32 flag_mask, uint32 role_mask)
{
    SHORT_AXES separation;
    sint32 height_difference;
    uint32 candidate, nearest_distance = 0x7FFF, nearest_actor = 0, owner_coord, candidate_coord, distance;
    FUNCTION_MARKER(0x8005788C, "LEVEL.BIN");
    candidate = actor_id(actors.head);
    while (candidate)
    {
        uint32 flags_match = flag_mask == 0xFFFFFFFF ? 1 : registered_actor_slot(candidate)->flags & flag_mask;
        uint32 roles_match = role_mask == 0xFFFFFFFF ? 1 : registered_actor_slot(candidate)->roles & role_mask;
        if (lan_coop() && registered_actor_slot(candidate)->kind == 1 && !active_player(candidate))
            flags_match = 0;
        if (flags_match && roles_match && candidate != owner && !(registered_actor_slot(candidate)->flags & 0x20080000))
        {
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.x;
            candidate_coord = registered_actor_slot(candidate)->motion.pos.wrap.x;
            separation.x = (sint32)(owner_coord - candidate_coord) >> 16;
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.y;
            candidate_coord = registered_actor_slot(candidate)->motion.pos.wrap.y;
            separation.y = (sint32)(owner_coord - candidate_coord) >> 16;
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.z;
            candidate_coord = registered_actor_slot(candidate)->motion.pos.wrap.z;
            separation.z = (sint32)(owner_coord - candidate_coord) >> 16;
            distance = level_approximate_distance(separation.x, separation.y, separation.z);
            if ((uint16)distance < (uint16)nearest_distance)
            {
                height_difference = separation.y;
                if (height_difference < 0)
                    height_difference = -height_difference;
                if (height_difference < 1000)
                {
                    nearest_actor = candidate;
                    nearest_distance = distance;
                }
            }
        }
        candidate = actor_id(registered_actor_slot(candidate)->next);
    }
    return nearest_actor;
}

uint32 level_probe_actor_step(uint32 owner, uint32 flags, uint32 step)
{
    SVECTOR vector = {0};
    uint32 start[3], end[3], fraction = 0;
    SVECTOR n, impact;
    uint32 height, y, z, x;
    sint32 floor;
    FUNCTION_MARKER(0x800579F4, "LEVEL.BIN");
    switch (flags & 0xF)
    {
        case 1:
            vector.vx = 0 - step;
            break;
        case 2:
            vector.vx = step;
            break;
        case 4:
            vector.vz = step;
            break;
        case 8:
            vector.vz = 0 - step;
            break;
        default:
            return 0;
    }
    SetRotMatrix(&registered_actor_slot(owner)->matrix);
    SetTransMatrix(&registered_actor_slot(owner)->matrix);
    xport_gte_write_data(0, ((uint16)vector.vx) | (uint32)(uint16)vector.vy << 16);
    xport_gte_write_data(1, (uint16)vector.vz);
    xport_gte_execute(0x480012);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    vector.vx = x;
    vector.vy = y;
    vector.vz = z;
    xport_gte_read_control(31);
    height = registered_actor_slot(owner)->col_height;
    if (!(flags & 0x10))
        height = (sint32)height >> 1;
    end[0] = registered_actor_slot(owner)->motion.pos.wrap.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    y -= height;
    end[1] = y;
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    start[0] = (uint32)vector.vx << 16;
    start[1] = y;
    start[2] = (uint32)vector.vz << 16;
    end[2] = z;
    if ((sint32)level_trace_world(start, end, &n, &impact, &fraction, &registered_actor_slot(owner)->impact, 0) >= 0)
        return 0;
    if (registered_actor_slot(owner)->roles & 0x200000)
    {
        floor = level_query_floor(start, NULL, 1, NULL, 0, 1);
        actors.probe_floor = (sint16)floor;
        if ((sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16) - (sint16)floor < -400)
            return 0;
    }
    return step + 1;
}

uint32 level_find_actor_by_id(uint32 kind, uint32 id)
{
    uint32 object;
    FUNCTION_MARKER(0x8006D600, "LEVEL.BIN");
    for (object = actor_id(actors.head); object; object = actor_id(registered_actor_slot(object)->next))
    {
        if (registered_actor_slot(object)->kind == kind && (sint8)registered_actor_slot(object)->identifier == ((sint8)id) && !(registered_actor_slot(object)->flags & 0x20080000))
            return object;
    }
    return 0;
}

void level_queue_alert_checks(uint32 object)
{
    uint32 cursor, kind;
    FUNCTION_MARKER(0x80052AF4, "LEVEL.BIN");
    if (!(registered_actor_slot(object)->frame_flags & 0x60))
        return;
    actors.alerts.src_handle = actor_slot_handle(registered_actor_slot(object));
    cursor = actor_id(actors.head);
    actors.alerts.count = 0;
    for (; cursor; cursor = actor_id(registered_actor_slot(cursor)->next))
    {
        kind = registered_actor_slot(cursor)->kind;
        if ((kind == 0x1402 || kind == 0x1405) && cursor != object && actors.alerts.count < 5 && level_actor_property(0x109, cursor))
        {
            actors.alerts.handles[actors.alerts.count] = actor_slot_handle(registered_actor_slot(cursor));
            ++actors.alerts.count;
        }
    }
    actors.alerts.pos.x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    actors.alerts.pos.y = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    actors.alerts.pos.z = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
}

void level_reset_actor_alerts(void)
{
    FUNCTION_MARKER(0x80052C18, "LEVEL.BIN");
    actors.voice_rec = 0xFFFFFFFF;
    actors.voice_actor = 0;
    actors.alerts.count = 0;
}

void level_process_alert_check(void)
{
    uint32 count, src_actor, listener;
    FUNCTION_MARKER(0x80052C38, "LEVEL.BIN");
    count = actors.alerts.count;
    if (!count)
        return;
    src_actor = resolve_actor_handle(actors.alerts.src_handle);
    listener = resolve_actor_handle(actors.alerts.handles[count - 1]);
    if (live_actor(src_actor) && live_actor(listener))
    {
        ACTOR_SLOT *src = registered_actor_slot(src_actor);
        if (src->steering.allocation && level_test_visibility(listener, src_actor, 0, src->steering.range, 1, 0))
        {
            registered_actor_slot(listener)->action_flags |= 0x10000;
        }
    }
    --actors.alerts.count;
}
