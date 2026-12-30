#include "level2p_actors.h"
#include "lan.h"

#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "animation.h"
#include "audio.h"
#include "diagnostics.h"
#include "game_main.h"
#include "game_types.h"
#include "heap.h"
#include "level2p_actions.h"
#include "level2p_animation.h"
#include "level2p_body.h"
#include "level2p_camera.h"
#include "level2p_collision.h"
#include "level2p_combat.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_messages.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "level2p_parts.h"
#include "level2p_steering.h"
#include "level2p_terrain.h"
#include "level2p_view.h"
#include "level2p_weapons.h"
#include "level2p_world.h"
#include "models.h"

static void multiplayer_unlink_actor(uint32 owner);
static void multiplayer_initialize_actor(uint32 owner);

void multiplayer_append_actor(uint32 owner)
{
    FUNCTION_MARKER(0x80066BC8, "LEVEL2P.BIN");
    ACTOR_SLOT *tail = actors.head;
    ACTOR_SLOT *actor = registered_actor_slot(owner);
    while (tail->next)
    {
        tail = tail->next;
    }
    actor->next = NULL;
    tail->next = actor;
}

uint32 multiplayer_start_typed_actor(uint32 kind, SCENE_DESCRIPTOR *desc)
{
    uint32 object, has_playback;
    sint32 anim;
    FUNCTION_MARKER(0x80068740, "LEVEL2P.BIN");
    object = multiplayer_create_player_or_height_limit(kind, desc);
    if (object)
    {
        has_playback = registered_actor_slot(object)->playback.present;
        if (has_playback && registered_actor_slot(object)->playback.material)
        {
            multiplayer_build_actor_matrix(object);
            anim = registered_actor_slot(object)->playback.material->initial_anim;
            if (anim >= 0)
            {
                multiplayer_start_anim_stream(object, anim, 1, 0);
                multiplayer_update_anim_streams(object);
            }
        }
    }
    return object;
}

void multiplayer_update_actor_list(uint32 head)
{
    uint32 object = head;
    ACTOR_UPDATE update;
    uint32 pending[16], depth = 0, next, parent, update_stamp, slot_handle, actor_stamp, parent_stamp, support_flags, contact_events, attached_actor;
    uint32 axis, rot_delta[3], rotated_offset[3], parent_rot_z, actor_rot_z, motion_delta, actor_rot_x, actor_rot_y, parent_pos, parent_rot_x, prev_rot_y, actor_pos, prev_parent_pos, prev_rot_x, prev_rot_z, parent_rot_y;
    MATRIX matrix;
    uint32 matrix_words[8];
    SVECTOR angles, point = {0};
    sint32 bone;
    sint32 relative[3];
    FUNCTION_MARKER(0x80066D94, "LEVEL2P.BIN");
    actors.update_stamp += 1;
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
            multiplayer_clear_contact_records(object);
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
                        multiplayer_model_slot(attached_actor, &host->playback, bone, &point, 0, 0);
                        attachment->motion.pos.wrap.x = (uint32)point.vx << 16;
                        attachment->motion.pos.wrap.y = (uint32)point.vy << 16;
                        attachment->motion.pos.wrap.z = (uint32)point.vz << 16;
                    }
                }
                if (!attached_actor && !(registered_actor_slot(object)->flags & 0x20000))
                {
                    contact_events = multiplayer_step_actor_physics(object);
                    if (live_actor(object) && registered_actor_slot(object)->flags & 5)
                        multiplayer_check_actor_triggers(object);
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
                    multiplayer_update_steering(object);
            }
            support_flags = registered_actor_slot(object)->support_flags;
            if (!(support_flags & 2))
                registered_actor_slot(object)->support_flags = support_flags & 0xFFFFFFFE;
            multiplayer_build_actor_matrix(object);
            if (registered_actor_slot(object)->flags & 1)
            {
                multiplayer_build_body_matrix(object);
                multiplayer_dispatch_player_fire(object);
            }
            multiplayer_track_col_center(object);
        }
        if (registered_actor_slot(object)->kind == 2)
            multiplayer_update_view_matrix(object);
    next_actor:
        object = depth ? pending[--depth] : next;
    }
}

void multiplayer_scene_tick_hook(void)
{
    FUNCTION_MARKER(0x80066C08, "LEVEL2P.BIN");
}

void multiplayer_remove_actor(uint32 owner)
{
    ACTOR_DESTROY destroy;
    SCENE_DESCRIPTOR *desc;
    uint32 flags, retained;
    FUNCTION_MARKER(0x80066C64, "LEVEL2P.BIN");
    if (!live_actor(owner))
        return;
    flags = registered_actor_slot(owner)->flags;
    desc = registered_actor_slot(owner)->desc;
    registered_actor_slot(owner)->flags = flags | 0x80000;
    if (desc)
    {
        retained = flags >> 29 & 1;
        if (desc->kind == 2 || desc->kind == 3 || desc->kind == 6)
        {
            if (desc->placement.flags & 8)
                retained = 0;
        }
        else
            retained = 0;
        if (retained)
        {
            desc = registered_actor_slot(owner)->desc;
            desc->flags |= 2;
        }
        desc = registered_actor_slot(owner)->desc;
        desc->flags &= 0xFFFFFFFE;
    }
    multiplayer_detach_object_voices(owner);
    multiplayer_unlink_actor(owner);
    multiplayer_defer_actor_removal(owner);
    destroy = registered_actor_slot(owner)->destroy;
    if (destroy)
        destroy(owner);
}

void multiplayer_insert_after_cameras(uint32 owner)
{
    FUNCTION_MARKER(0x80066BA8, "LEVEL2P.BIN");
    ACTOR_SLOT *camera = registered_actor_slot(actors.cameras[online_capacity() - 1]);
    ACTOR_SLOT *actor = registered_actor_slot(owner);
    actor->next = camera->next;
    camera->next = actor;
}

static void multiplayer_unlink_actor(uint32 owner)
{
    FUNCTION_MARKER(0x80066C10, "LEVEL2P.BIN");
    ACTOR_SLOT **link = &actors.head;
    if (!owner)
        return;
    while (*link)
    {
        if (actor_id(*link) == owner)
        {
            *link = (*link)->next;
            return;
        }
        link = &(*link)->next;
    }
}

uint32 multiplayer_allocate_actor(uint32 flags, uint32 extra_bytes, uint32 material_id, uint32 model_flags, uint32 shape_count, uint32 condition_capacity, uint32 plane_count, SCENE_MATERIAL *material)
{
    uint32 reservation_size, object, reservation = 0;
    sint32 material_idx;
    FUNCTION_MARKER(0x80066934, "LEVEL2P.BIN");
    if (material_id != 0xFFFFFFFF && material == 0)
    {
        material_idx = multiplayer_find_material(material_id);
        if (material_idx < 1)
            return 0;
        material = multiplayer_material_at(material_idx);
    }
    reservation_size = extra_bytes + ((flags & 5) ? 0x480 : 0x3D0);
    if (flags & 2 && material_id != 0xFFFFFFFF)
        shape_count = material->shape_count;
    reservation_size += shape_count * 72 + plane_count * 28 + condition_capacity * 120;
    if (material && (material->kind == 0x1402 || material->kind == 0x1405))
        return 0;
    reservation = game_heap_calloc(reservation_size, 1);
    if (!reservation)
        return 0;
    object = multiplayer_register_actor();
    if (!object)
        goto failed;
    registered_actor_slot(object)->heap_reservation = reservation;
    registered_actor_slot(object)->playback.present = (flags & 5) != 0;
    if (plane_count > 6)
        runtime_error("Invalid actor plane count", plane_count);
    registered_actor_slot(object)->plane_count = (uint16)plane_count;
    if (condition_capacity > ANIMATION_CONDITION_LIMIT)
        runtime_error("Invalid actor condition capacity", condition_capacity);
    registered_actor_slot(object)->condition_capacity = condition_capacity;
    multiplayer_initialize_actor(object);
    if (material_id == 0xFFFFFFFF || flags & 5 && multiplayer_initialize_model(&registered_actor_slot(object)->playback, material, model_flags, object))
    {
        registered_actor_slot(object)->steering.allocation = 0;
        return object;
    }
    multiplayer_defer_actor_removal(object);
failed:
    game_heap_release(reservation);
    return 0;
}

uint32 multiplayer_start_model_actor(SCENE_MATERIAL *material, SCENE_DESCRIPTOR *desc)
{
    uint32 owner, has_playback;
    sint32 anim;
    FUNCTION_MARKER(0x800688DC, "LEVEL2P.BIN");
    owner = multiplayer_construct_model_actor(desc, material);
    if (!owner)
        return 0;
    has_playback = registered_actor_slot(owner)->playback.present;
    if (has_playback && registered_actor_slot(owner)->playback.material)
    {
        multiplayer_build_actor_matrix(owner);
        anim = registered_actor_slot(owner)->playback.material->initial_anim;
        if (anim >= 0)
        {
            multiplayer_start_anim_stream(owner, anim, 1, 0);
            multiplayer_update_anim_streams(owner);
        }
    }
    return owner;
}

static void multiplayer_initialize_actor(uint32 owner)
{
    ANIMATION_STREAM *stream;
    uint32 has_playback, idx;
    FUNCTION_MARKER(0x800666C4, "LEVEL2P.BIN");
    registered_actor_slot(owner)->kind = 0;
    registered_actor_slot(owner)->flags = 0;
    registered_actor_slot(owner)->roles = 0;
    registered_actor_slot(owner)->support_flags = 0;
    registered_actor_slot(owner)->update_stamp = 0;
    registered_actor_slot(owner)->bounds_stamp = 0xFFFFFFFF;
    registered_actor_slot(owner)->parent_handle = 0;
    registered_actor_slot(owner)->slot_handle = 0;
    has_playback = registered_actor_slot(owner)->playback.present;
    registered_actor_slot(owner)->health = 0x640000;
    registered_actor_slot(owner)->visibility.duration = 1;
    registered_actor_slot(owner)->visibility.remaining = 1;
    registered_actor_slot(owner)->contact_damage = 0;
    registered_actor_slot(owner)->visibility.started = 0;
    registered_actor_slot(owner)->update = NULL;
    registered_actor_slot(owner)->draw = NULL;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->touch = NULL;
    registered_actor_slot(owner)->destroy = NULL;
    registered_actor_slot(owner)->motion.pos.wrap.x = 0;
    registered_actor_slot(owner)->motion.pos.wrap.y = 0;
    registered_actor_slot(owner)->motion.pos.wrap.z = 0;
    registered_actor_slot(owner)->motion.rot.wrap.x = 0;
    registered_actor_slot(owner)->motion.rot.wrap.y = 0;
    registered_actor_slot(owner)->motion.rot.wrap.z = 0;
    registered_actor_slot(owner)->scale.wrap.x = 0x10000;
    registered_actor_slot(owner)->scale.wrap.y = 0x10000;
    registered_actor_slot(owner)->scale.wrap.z = 0x10000;
    registered_actor_slot(owner)->motion.vel.wrap.x = 0;
    registered_actor_slot(owner)->motion.vel.wrap.y = 0;
    registered_actor_slot(owner)->motion.vel.wrap.z = 0;
    registered_actor_slot(owner)->motion.speed = 0;
    registered_actor_slot(owner)->motion.speed_limit = 0;
    registered_actor_slot(owner)->motion.acceleration = 0;
    if (has_playback)
    {
        registered_actor_slot(owner)->playback.clip = (uint16)0xFFFF;
        registered_actor_slot(owner)->playback.frame = (uint16)0;
        registered_actor_slot(owner)->playback.cached_clip = (uint16)0xFFFF;
        registered_actor_slot(owner)->playback.cached_frame = (uint16)0;
        registered_actor_slot(owner)->playback.transition = (uint16)0;
        registered_actor_slot(owner)->playback.material = NULL;
    }
    for (idx = 0; idx < 2; idx++)
    {
        stream = &registered_actor_slot(owner)->streams[idx];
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
    registered_actor_slot(owner)->motion.dir = 1;
    registered_actor_slot(owner)->motion.prev_dir = 1;
    registered_actor_slot(owner)->motion.grounded = 1;
    registered_actor_slot(owner)->motion.decay.wrap.x = 0;
    registered_actor_slot(owner)->motion.decay.wrap.y = 0;
    registered_actor_slot(owner)->motion.decay.wrap.z = 0;
    registered_actor_slot(owner)->motion.delta.wrap.y = 0;
    registered_actor_slot(owner)->shape_count = 0;
    registered_actor_slot(owner)->centers.local.z = (sint16)0;
    registered_actor_slot(owner)->centers.local.y = (sint16)0;
    registered_actor_slot(owner)->centers.local.x = (sint16)0;
    registered_actor_slot(owner)->centers.world.z = (sint16)0;
    registered_actor_slot(owner)->centers.world.y = (sint16)0;
    registered_actor_slot(owner)->centers.world.x = (sint16)0;
    registered_actor_slot(owner)->bounds_radius = (uint16)100;
    registered_actor_slot(owner)->col_radius = (uint16)0;
    registered_actor_slot(owner)->col_height = 0;
    multiplayer_clear_actor_properties(owner);
    registered_actor_slot(owner)->anim_vectors = (ACTOR_ANIMATION_VECTORS){
        .bytes = {64, 64, 64},
          .pairs = {{{128, 128, 128}, {4096, 4096, 4096}}}
    };
    registered_actor_slot(owner)->motion.stride_scale = 0x10000;
    registered_actor_slot(owner)->anim_delay = 0;
    registered_actor_slot(owner)->damage_delay = 0;
    registered_actor_slot(owner)->action_flags = 0;
    registered_actor_slot(owner)->script_flags = 0;
    registered_actor_slot(owner)->frame_flags = 0;
    registered_actor_slot(owner)->pose_stamp = 0;
    registered_actor_slot(owner)->bounds_bone = -1;
    registered_actor_slot(owner)->motion.contact_threshold = (uint16)100;
    registered_actor_slot(owner)->score_weapon = (sint16)0xFFFF;
}

void multiplayer_release_model_actor(uint32 owner)
{
    FUNCTION_MARKER(0x8006543C, "LEVEL2P.BIN");
    multiplayer_release_model(&registered_actor_slot(owner)->playback, owner, 2);
    multiplayer_release_actor(owner);
}

void multiplayer_release_actor(uint32 owner)
{
    uint32 steering_reservation;
    FUNCTION_MARKER(0x800653D8, "LEVEL2P.BIN");
    multiplayer_detach_handlers(owner, 0);
    steering_reservation = registered_actor_slot(owner)->steering.allocation;
    if (steering_reservation)
        game_heap_release(steering_reservation);
    multiplayer_release_after_delay(registered_actor_slot(owner)->heap_reservation, 2);
}

const uint32 *multiplayer_read_actor_attribute(uint32 owner, const uint32 *command, uint32 flags)
{
    SHORT_AXES target_delta, sound_delta, listener_pos;
    uint16 *delta;
    uint32 property_id, kind, identifier, target, mode, attribute, owner_coord, other_coord, heading_sign, limit, check_actors;
    uint32 distance_actor, voice_idx, player_id, player_flags;
    uint32 sight_range;
    FUNCTION_MARKER(0x80057FB0, "LEVEL2P.BIN");
    property_id = multiplayer_anim_operand(1, flags, command[1], owner);
    kind = multiplayer_anim_operand(2, flags, command[2], owner);
    identifier = multiplayer_anim_operand(3, flags, ((uint8)(command[0] >> 8)), owner);
    target = multiplayer_anim_operand(4, flags, command[3], owner);
    if (!target)
    {
        if (kind == 0xFFFFFFFF)
        {
            if ((sint8)identifier == -1)
                target = owner;
        }
        else if ((sint8)identifier == -1)
            target = multiplayer_nearest_actor_of_kind(owner, kind);
        else
            target = multiplayer_find_actor_by_id(kind, (uint32)(sint32)(sint8)identifier);
    }
    target = animation_actor(target);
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
            multiplayer_set_actor_property(owner, property_id, attribute);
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
            distance_actor = mode == 9 ? target : animation_actor(kind);
            if (!distance_actor)
            {
                attribute = 0x7FFF;
                goto store_value;
            }
            other_coord = registered_actor_slot(distance_actor)->motion.pos.wrap.x;
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.x;
            delta[0] = (uint32)((sint32)(owner_coord - other_coord) >> 16);
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.y;
            other_coord = registered_actor_slot(distance_actor)->motion.pos.wrap.y;
            delta[1] = (uint32)((sint32)(owner_coord - other_coord) >> 16);
            owner_coord = registered_actor_slot(owner)->motion.pos.wrap.z;
            other_coord = registered_actor_slot(distance_actor)->motion.pos.wrap.z;
            delta[2] = (uint32)((sint32)(owner_coord - other_coord) >> 16);
            attribute = multiplayer_approximate_distance((sint16)delta[0], (sint16)delta[1], (sint16)delta[2]);
            goto store_value;
        case 11:
        case 16:
            player_id = actors.players[0];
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
            heading_sign = multiplayer_relative_heading(owner, target);
            attribute = (sint32)(sint16)(uint32)multiplayer_relative_heading(owner, target);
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
            attribute = multiplayer_test_nearest_player_radius(owner);
            goto store_value;
        case 17:
            limit = 3000;
            if (registered_actor_slot(owner)->steering.allocation)
                limit = (uint16)registered_actor_slot(owner)->steering.primary_range;
            multiplayer_set_actor_property(owner, property_id, 0);
            owner_coord = (sint32)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
            listener_pos.wrap.x = owner_coord;
            owner_coord = (sint32)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
            listener_pos.wrap.y = owner_coord;
            owner_coord = (sint32)(sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
            listener_pos.wrap.z = owner_coord;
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
                sound_delta.wrap.x = listener_pos.wrap.x - voice->pos.wrap.x;
                sound_delta.wrap.y = listener_pos.wrap.y - voice->pos.wrap.y;
                sound_delta.wrap.z = listener_pos.wrap.z - voice->pos.wrap.z;
                if ((sint32)(multiplayer_approximate_distance((sint16)sound_delta.wrap.x, (sint16)sound_delta.wrap.y, (sint16)sound_delta.wrap.z) & 0xFFFF) < ((sint16)limit))
                    multiplayer_set_actor_property(owner, property_id, 1);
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
            multiplayer_test_visibility(owner, target, property_id, limit, check_actors, 1);
            break;
        default:
            break;
        store_value:
            multiplayer_set_actor_property(owner, property_id, attribute);
            break;
    }
    return command + 4;
}

uint32 multiplayer_actor_property(uint32 property, uint32 object)
{
    LEVEL_VOICE *playing_voice;
    uint32 player, property_bits, bit_idx, candidate, nearby_count, voice;
    uint32 actor_coord, player_coord, candidate_coord, script_coord, oy, col_height, forward_x, forward_z, endpoints[2][3], fraction;
    SVECTOR ignored;
    SHORT_AXES separation;
    sint32 height_difference, angle, initial_angle;
    FUNCTION_MARKER(0x8005A3E4, "LEVEL2P.BIN");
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
            player = actors.players[0];
            return registered_actor_slot(player)->playback.material->sound_bank;
        case 0x61:
            player = actors.players[0];
            return registered_actor_slot(player)->roles & 0x400;
        case 0x63:
            player = actors.players[0];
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
            player = actors.players[0];
            return registered_actor_slot(player)->inventory.selection.active.kind;
        case 0x66:
            player = actors.players[0];
            return (uint32)((sint16)registered_actor_slot(player)->streams[0].anim);
        case 0x67:
            return multiplayer_action_held(0, 0);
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
            player = actors.players[0];
            return registered_actor_slot(player)->roles & 0x800;
        case 0x6C:
            player = actors.players[0];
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
                    if ((uint16)multiplayer_approximate_distance(separation.x, separation.y, separation.z) < 3000)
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
            player = actors.players[0];
            actor_coord = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.y >> 16));
            return actor_coord - player_coord;
        case 0x70:
            if (!registered_actor_slot(object)->playback.material)
                runtime_error("Actor material property", property);
            return registered_actor_slot(object)->playback.material->identity;
        case 0x71:
            initial_angle = (sint16)multiplayer_relative_heading(actors.players[0], object);
            angle = (sint16)multiplayer_relative_heading(actors.players[0], object);
            if (initial_angle < 0)
                angle = -angle;
            if (angle >= 600)
                return 0;
            player = actors.players[0];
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
            return multiplayer_trace_world(endpoints[0], endpoints[1], &ignored, &ignored, &fraction, &registered_actor_slot(object)->impact, 0) >> 31;
        case 0x72:
            return level_parameters.mission;
        case 0x73:
            return level_parameters.stage;
        case 0x74:
            player = actors.players[0];
            script_coord = (uint16)registered_actor_slot(object)->script_pos.x;
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.x >> 16));
            separation.x = (sint16)(player_coord - script_coord);
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.y >> 16));
            script_coord = (uint16)registered_actor_slot(object)->script_pos.y;
            separation.y = (sint16)(player_coord - script_coord);
            player_coord = (uint32)((sint16)(registered_actor_slot(player)->motion.pos.wrap.z >> 16));
            script_coord = (uint16)registered_actor_slot(object)->script_pos.z;
            separation.z = (sint16)(player_coord - script_coord);
            return multiplayer_approximate_distance(separation.x, separation.y, separation.z);
        default:
            return 0;
    }
}

void multiplayer_xor_actor_property(uint32 owner, uint32 property_id, uint32 mask)
{
    FUNCTION_MARKER(0x8005A2E8, "LEVEL2P.BIN");
    multiplayer_set_actor_property(owner, property_id, mask ^ multiplayer_actor_property(property_id, owner));
}

void multiplayer_or_actor_property(uint32 owner, uint32 property_id, uint32 mask)
{
    FUNCTION_MARKER(0x8005A33C, "LEVEL2P.BIN");
    multiplayer_set_actor_property(owner, property_id, mask | multiplayer_actor_property(property_id, owner));
}

void multiplayer_and_actor_property(uint32 owner, uint32 property_id, uint32 mask)
{
    FUNCTION_MARKER(0x8005A390, "LEVEL2P.BIN");
    multiplayer_set_actor_property(owner, property_id, mask & multiplayer_actor_property(property_id, owner));
}

uint32 *multiplayer_actor_property_slot(uint32 property_idx, uint32 owner)
{
    FUNCTION_MARKER(0x8005A974, "LEVEL2P.BIN");
    if (property_idx >= 40)
        runtime_error("Invalid animation property", property_idx);
    return &registered_actor_slot(owner)->properties[property_idx];
}

void multiplayer_set_actor_property(uint32 owner, uint32 property_id, uint32 new_property)
{
    uint32 flag_mask, updated_flags, *flag_word;
    FUNCTION_MARKER(0x8005A1B8, "LEVEL2P.BIN");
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

void multiplayer_clear_actor_properties(uint32 owner)
{
    ACTOR_SLOT *actor;
    FUNCTION_MARKER(0x8005A940, "LEVEL2P.BIN");
    actor = registered_actor_slot(owner);
    for (uint32 remaining = 40; remaining; --remaining)
    {
        actor->properties[remaining - 1] = 0;
    }
    actor->property_bits = 0;
}

void multiplayer_sweep_actor_slots(void)
{
    uint32 count, idx, object, last;
    FUNCTION_MARKER(0x80068C40, "LEVEL2P.BIN");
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

static uint32 multiplayer_pack_actor_handle(uint32 slot, uint32 generation)
{
    FUNCTION_MARKER(0x80068A40, "LEVEL2P.BIN");

    return generation << 16 | slot & 0xFFFF;
}

static uint32 multiplayer_actor_slot_idx(uint32 object)
{
    FUNCTION_MARKER(0x80068A50, "LEVEL2P.BIN");
    return (uint32)(registered_actor_slot(object) - actors.slots);
}

void multiplayer_clear_actor_handle(uint32 *handle)
{
    FUNCTION_MARKER(0x80068A5C, "LEVEL2P.BIN");
    *handle = 0;
}

static uint32 multiplayer_actor_handle_matches(uint32 handle, uint32 object)
{
    FUNCTION_MARKER(0x80068988, "LEVEL2P.BIN");
    return actor_matches_reference(handle, object, 1);
}

uint32 multiplayer_copy_actor_handle(uint32 *dst, uint32 src)
{
    FUNCTION_MARKER(0x80068A04, "LEVEL2P.BIN");
    if (src)
        *dst = actor_slot_handle(registered_actor_slot(src));
    else
        multiplayer_clear_actor_handle(dst);
    return src;
}

uint32 multiplayer_actor_handle_expired(uint32 handle)
{
    FUNCTION_MARKER(0x80068A64, "LEVEL2P.BIN");
    return actor_handle_expired(handle);
}

void multiplayer_defer_actor_removal(uint32 owner)
{
    uint32 idx;
    FUNCTION_MARKER(0x80068C08, "LEVEL2P.BIN");
    idx = multiplayer_actor_slot_idx(owner);
    actor_slot(idx)->pending_removal = 1;
}

uint32 multiplayer_register_actor(void)
{
    uint32 idx = actors.count;
    FUNCTION_MARKER(0x80068AE8, "LEVEL2P.BIN");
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
    return (multiplayer_pack_actor_handle(idx, actors.generation) & 0xFFFF) + 1;
}

uint32 multiplayer_nearest_actor_by_masks(uint32 owner, uint32 flag_mask, uint32 role_mask)
{
    SHORT_AXES separation;
    sint32 height_difference;
    uint32 candidate, nearest_distance = 0x7FFF, nearest_actor = 0, owner_coord, candidate_coord, distance;
    FUNCTION_MARKER(0x800552C8, "LEVEL2P.BIN");
    candidate = actor_id(actors.head);
    while (candidate)
    {
        uint32 flags_match = flag_mask == 0xFFFFFFFF ? 1 : registered_actor_slot(candidate)->flags & flag_mask;
        uint32 roles_match = role_mask == 0xFFFFFFFF ? 1 : registered_actor_slot(candidate)->roles & role_mask;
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
            distance = multiplayer_approximate_distance(separation.x, separation.y, separation.z);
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

uint32 multiplayer_nearest_player(uint32 owner)
{
    uint32 player0_distance;
    FUNCTION_MARKER(0x8007D038, "LEVEL2P.BIN");
    player0_distance = 0xFFFFFFFF;
    uint32 nearest = actors.players[lan_slot()];
    for (uint32 i = 0; i < online_capacity(); ++i)
    {
        if (!online_present(i))
            continue;
        uint32 distance = multiplayer_approximate_distance_xz(owner, actors.players[i]);
        if (distance < player0_distance)
        {
            nearest = actors.players[i];
            player0_distance = distance;
        }
    }
    return nearest;
}

uint32 multiplayer_nearest_actor_of_kind(uint32 owner, uint32 kind)
{
    SHORT_AXES separation;
    sint32 height_difference;
    uint32 candidate, nearest_distance = 0x7FFF, nearest_actor = 0, owner_coord, candidate_coord, distance;
    FUNCTION_MARKER(0x800551A4, "LEVEL2P.BIN");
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
            distance = multiplayer_approximate_distance(separation.x, separation.y, separation.z);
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

uint32 multiplayer_probe_actor_step(uint32 owner, uint32 flags, uint32 step)
{
    SVECTOR vector = {0};
    uint32 start[3], end[3], fraction = 0;
    SVECTOR n, impact;
    uint32 height, y, z, x;
    sint32 floor;
    FUNCTION_MARKER(0x80055430, "LEVEL2P.BIN");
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
    if ((sint32)multiplayer_trace_world(start, end, &n, &impact, &fraction, &registered_actor_slot(owner)->impact, 0) >= 0)
        return 0;
    if (registered_actor_slot(owner)->roles & 0x200000)
    {
        floor = multiplayer_query_floor(start, NULL, 1, NULL, 0, 1);
        actors.probe_floor = (sint16)floor;
        if ((sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16) - (sint16)floor < -400)
            return 0;
    }
    return step + 1;
}

uint32 multiplayer_find_actor_by_id(uint32 kind, uint32 identifier)
{
    uint32 candidate;
    FUNCTION_MARKER(0x800687CC, "LEVEL2P.BIN");
    candidate = actor_id(actors.head);
    /* original list walk has no cycle bound */
    while (candidate)
    {
        if (registered_actor_slot(candidate)->kind == kind && (sint8)registered_actor_slot(candidate)->identifier == ((sint8)identifier) && !(registered_actor_slot(candidate)->flags & 0x20080000))
            return candidate;
        candidate = actor_id(registered_actor_slot(candidate)->next);
    }
    return 0;
}
