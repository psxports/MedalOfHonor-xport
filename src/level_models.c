#include "level_models.h"

#include <stdio.h>
#include <string.h>

#include "actors.h"
#include "animation.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "graphics.h"
#include "heap.h"
#include "level_actors.h"
#include "level_scene.h"
#include "level_world.h"
#include "models.h"
#include "render.h"
#include "surfaces.h"
#include "terrain.h"
#include "transforms.h"

static void level_clear_face_animations(uint32 idx);
static uint32 level_emit_attached_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth);
static MODEL_ROTATION *level_decode_pose(const MODEL_INSTANCE *playback, uint32 anim, uint32 frame, MODEL_ROTATION *output);
static MODEL_ROTATION *level_unpack_rotations(const uint32 *input, MODEL_ROTATION *output, uint32 count);

const uint32 *level_clear_anim_conditions(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x8005C654, "LEVEL.BIN");
    return clear_anim_conditions(owner, command);
}

const uint32 *level_set_stream_condition(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80058C38, "LEVEL.BIN");
    return level_register_anim_condition(owner, command);
}

const uint32 *level_anim_register_condition_alias(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80058C58, "LEVEL.BIN");
    return level_register_anim_condition(owner, command);
}

const uint32 *level_register_anim_condition(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80058C78, "LEVEL.BIN");
    return register_anim_condition(owner, command);
}

sint32 level_prepare_anim_table(SCENE_MATERIAL *material)
{
    FUNCTION_MARKER(0x8003F788, "LEVEL.BIN");
    return prepare_anim_table(material);
}

uint32 level_check_anim_conditions(uint32 player)
{
    FUNCTION_MARKER(0x8003FBFC, "LEVEL.BIN");
    return check_anim_conditions(player, 0);
}

uint32 level_start_anim_stream(uint32 object, sint32 anim, uint32 force, uint32 channel)
{
    FUNCTION_MARKER(0x8003F454, "LEVEL.BIN");
    return start_anim_stream(object, anim, force, channel, 0);
}

void level_apply_root_motion(uint32 object)
{
    FUNCTION_MARKER(0x8003F1F8, "LEVEL.BIN");
    apply_root_motion(object, 0);
}

void level_update_anim_streams(uint32 owner)
{
    FUNCTION_MARKER(0x8003F8F0, "LEVEL.BIN");
    update_anim_streams(owner, 0);
}

static void level_apply_face_frame(const TSP_ANIMATION *anim, uint32 grp)
{
    uint32 offset, idx = 0, src_offset;
    const uint8 *src;
    uint16 face_idx;
    TSP_REGION *region = tsp_region(grp);
    TSP_FACE *face;
    FUNCTION_MARKER(0x80054498, "LEVEL.BIN");
    offset = anim->frame * anim->face_count * 10;
    while (idx < anim->face_count)
    {
        src_offset = anim->frames_offset + offset;
        if (src_offset > region->bytes || region->bytes - src_offset < 10 || anim->indices_offset > region->bytes || idx >= (region->bytes - anim->indices_offset) / 2)
            runtime_error("Animated TSP frame", anim->frame);
        src = region->file + src_offset;
        memcpy(&face_idx, region->file + anim->indices_offset + idx * 2, 2);
        if (face_idx >= region->face_count)
            runtime_error("Animated TSP face", face_idx);
        face = &region->faces[face_idx];
        memcpy(&face->uv[0], src, 2);
        memcpy(&face->uv[1], src + 4, 2);
        memcpy(&face->uv[2], src + 8, 2);
        memcpy(&face->page_flags, src + 6, 2);
        ++idx;
        memcpy(&face->clut, src + 2, 2);
        offset += 10;
    }
}

void level_advance_face_anim(uint32 anim_id)
{
    uint32 grp = 0, idx, frame, mapped_id;
    FUNCTION_MARKER(0x80054740, "LEVEL.BIN");
    while (grp < compartments.slot_count)
    {
        TSP_ANIMATIONS *anims = &compartments.anims[grp];
        if (grp != compartments.reading && anims->count)
        {
            idx = 0;
            while (idx < anims->count)
            {
                TSP_ANIMATION *anim = &anims->entries[idx];
                if (anim->id == anim_id)
                {
                    switch ((anim->mode))
                    {
                        case 0:
                            frame = anim->frame;
                            frame += anim->step;
                            anim->frame = frame;
                            if ((sint32)frame >= anim->frame_count)
                            {
                                anim->frame = anim->frame_count - 1;
                                anim->step = 0;
                            }
                            break;
                        case 1:
                            frame = anim->frame + 23;
                            anim->frame = frame;
                            if (!anim->frame_count)
                            {
                                /* TODO: permitted native boundary for the original guest BREAK */
                                runtime_error("Original animation division BREAK 0x1C00", 0x80054888);
                                return;
                            }
                            anim->frame = (sint32)frame % anim->frame_count;
                            break;
                        case 2:
                            frame = anim->frame + 1;
                            anim->frame = frame;
                            if ((sint32)frame >= anim->frame_count)
                                anim->frame = 0;
                            break;
                        case 3:
                            frame = anim->frame;
                            frame += anim->step;
                            anim->frame = frame;
                            if ((sint32)frame < 0)
                            {
                                anim->frame = 1;
                                anim->step = 1;
                            }
                            else
                            {
                                if ((sint32)frame >= anim->frame_count)
                                {
                                    anim->frame = anim->frame_count - 2;
                                    anim->step = 0xFFFFFFFF;
                                }
                            }
                            break;
                    }
                    mapped_id = anim->id;
                    if (mapped_id < 99)
                        compartments.frames[mapped_id] = (uint8)anim->frame;
                    level_apply_face_frame(anim, grp);
                }
                ++idx;
            }
        }
        ++grp;
    }
}

void level_set_face_frame(uint32 anim_id, uint32 frame)
{
    uint32 grp = 0, idx, mapped_id;
    FUNCTION_MARKER(0x80054990, "LEVEL.BIN");
    while (grp < compartments.slot_count)
    {
        TSP_ANIMATIONS *anims = &compartments.anims[grp];
        if (grp != compartments.reading && anims->count)
        {
            idx = 0;
            while (idx < anims->count)
            {
                TSP_ANIMATION *anim = &anims->entries[idx];
                if (anim->id == anim_id)
                {
                    anim->frame = frame;
                    mapped_id = anim->id;
                    if (mapped_id < 99)
                        compartments.frames[mapped_id] = (uint8)anim->frame;
                    level_apply_face_frame(anim, grp);
                }
                ++idx;
            }
        }
        ++grp;
    }
}

void level_reset_face_animations(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x80054580, "LEVEL.BIN");
    for (idx = 0; idx < 4; ++idx)
    {
        level_clear_face_animations(idx);
    }
    idx = 98;
    do
    {
        compartments.frames[idx] = 0xFF;
        --idx;
    } while ((sint32)idx >= 0);
}

static void level_clear_face_animations(uint32 idx)
{
    FUNCTION_MARKER(0x80054554, "LEVEL.BIN");
    if (idx >= 4)
        runtime_error("Invalid compartment index", idx);
    compartments.anims[idx].count = 0;
}

void level_load_face_animations(uint32 offset, uint32 count, uint32 idx)
{
    uint32 row = 0, identifier, stride;
    const uint8 *anim_header;
    uint16 frames, indices;
    const TSP_REGION *region = tsp_region(idx);
    TSP_ANIMATIONS *grp;
    FUNCTION_MARKER(0x800545D8, "LEVEL.BIN");
    if (!count)
    {
        level_clear_face_animations(idx);
        return;
    }
    if (idx >= 4)
        level_fatal_gradient(5, 0x20);
    if (count > 32)
        runtime_error("Invalid face animation count", count);
    grp = &compartments.anims[idx];
    grp->count = count;
    do
    {
        TSP_ANIMATION *anim = &grp->entries[row];
        if (offset > region->bytes || region->bytes - offset < 24)
            runtime_error("Truncated face animation", offset);
        anim_header = region->file + offset;
        memcpy(&stride, anim_header, 4);
        memcpy(&frames, anim_header + 0x16, 2);
        memcpy(&indices, anim_header + 0x14, 2);
        if (stride > region->bytes - offset || frames > stride || indices > stride)
            runtime_error("Invalid face animation span", offset);
        anim->frames_offset = offset + frames;
        anim->indices_offset = offset + indices;
        anim->step = 1;
        memcpy(&anim->mode, anim_header + 8, 4);
        memcpy(&anim->frame_count, anim_header + 0x10, 2);
        memcpy(&anim->face_count, anim_header + 0x12, 2);
        if (anim->face_count > (stride - indices) / 2 || anim->face_count && anim->frame_count > (stride - frames) / 10 / anim->face_count)
            runtime_error("Invalid face animation tables", offset);
        memcpy(&identifier, anim_header + 12, 4);
        anim->id = identifier;
        anim->frame = 0;
        if (identifier < 99)
        {
            if (compartments.frames[identifier] == 0xFF)
                compartments.frames[identifier] = 0;
            else
            {
                anim->frame = compartments.frames[identifier];
                level_apply_face_frame(anim, idx);
            }
        }
        ++row;
        offset += stride;
    } while (row < count);
}

sint32 level_prepare_vertex_anim(SCENE_MATERIAL *material)
{
    FUNCTION_MARKER(0x80086798, "LEVEL.BIN");
    return prepare_vertex_anim(material);
}

static uint32 level_emit_model_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth, uint32 direct)
{
    FUNCTION_MARKER(0x8008080C, "LEVEL.BIN");
    return emit_model_triangles(playback, ordering, packet_idx, pass, depth, direct, 0);
}

uint32 level_model_depth_range(const MODEL_INSTANCE *playback, sint32 *depth_out, uint32 direct)
{
    FUNCTION_MARKER(0x80080480, "LEVEL.BIN");
    return model_depth_range(playback, depth_out, direct, 0);
}

static uint32 level_emit_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering, uint32 direct)
{
    FUNCTION_MARKER(0x80080DD4, "LEVEL.BIN");
    return emit_skeletal_mesh(playback, ordering, direct, 0, 0);
}

static uint32 level_emit_tinted_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering, uint32 direct)
{
    FUNCTION_MARKER(0x800814C4, "LEVEL.BIN");
    return emit_skeletal_mesh(playback, ordering, direct, 0, 1);
}

static uint32 model_owner(const MODEL_INSTANCE *playback)
{
    return resolve_actor_handle(playback->owner_handle);
}

static uint32 level_draw_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 packet_idx, uint32 depth_bias, struct MODEL_ORDERING *local)
{
    uint32 owner, flags, direct = 0, visible;
    uint32 special, offset, bucket, prev, next, *last;
    sint32 range, step, base;
    uint32 *slots;
    FUNCTION_MARKER(0x80082948, "LEVEL.BIN");
    owner = resolve_actor_handle(playback->owner_handle);
    if (owner)
    {
        MODEL_INSTANCE *parent_playback = playback->parent;
        if (!parent_playback || !parent_playback->present)
        {
            owner = resolve_actor_handle(playback->owner_handle);
            parent_playback = &registered_actor_slot(owner)->playback;
        }
        local = actor_model_ordering(owner);
        flags = parent_playback->flags;
        slots = model_ordering_page(local, packet_idx);
        if (!(flags & 0x20))
        {
            ClearOTagR(slots, 512);
            parent_playback->flags |= 0x20;
        }
    }
    else
    {
        slots = (playback->flags & 16) ? NULL : model_ordering_page(local, packet_idx);
        if (!slots)
        {
            direct = 1;
            slots = ordering_table;
        }
        else
        {
            if (!(playback->flags & 0x20))
            {
                ClearOTagR(slots, 512);
                playback->flags |= 0x20;
            }
        }
    }
    if (playback->tint == 128)
        visible = level_emit_skeletal_mesh(playback, slots, direct) != 0;
    else
        visible = level_emit_tinted_skeletal_mesh(playback, slots, direct) != 0;
    if (direct || !visible)
        return visible;
    if (resolve_actor_handle(playback->owner_handle))
        return visible;
    range = ((sint16)(model_sort_word >> 16) - ((sint16)model_sort_word)) >> 4;
    step = range < 2 ? 511 : 511 / range;
    special = actors.players[0];
    base = (sint16)(uint32)((uint16)model_sort_word) >> 4;
    if (special && playback == &registered_actor_slot(special)->playback)
    {
        level_merge_primitives(ordering_table + 1, slots + 511, slots);
        return visible;
    }
    if (base < 2)
        base = 2;
    step = (sint16)step;
    offset = 0;
    while ((sint32)offset < 512)
    {
        bucket = base < 511 ? base : 511;
        prev = offset ? offset - 1 : 0;
        next = offset + step;
        if ((sint32)(next - 1) < 511)
            last = model_grp_last(slots, next);
        else
            last = slots + 511;
        level_merge_primitives(ordering_table + bucket, last, slots + prev);
        base = bucket + 1;
        offset += step;
    }
    return visible;
}

uint32 level_draw_model(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 buffer_idx, uint32 depth_bias, struct MODEL_ORDERING *local)
{
    uint32 actor, skeletal_parent = 0, direct = 0, visible = 0, submitted, scale, idx, target, start_idx;
    sint32 depth = 0xFFFF, candidate, near_depth, maximum, pass_depth;
    uint32 flags;
    uint32 *slots;
    FUNCTION_MARKER(0x800824D0, "LEVEL.BIN");
    if (playback->clips)
    {
        if (playback->flags & 0x80)
            return level_draw_cached_model(playback, ordering_table, buffer_idx, local);
        return level_draw_skeletal_mesh(playback, ordering_table, buffer_idx, depth_bias, local);
    }
    actor = model_owner(playback);
    if (actor)
    {
        MODEL_INSTANCE *parent_playback = playback->parent;
        if (!parent_playback || !parent_playback->present)
            parent_playback = &registered_actor_slot(actor)->playback;
        skeletal_parent = parent_playback->clips != NULL;
        local = actor_model_ordering(actor);
        flags = parent_playback->flags;
        slots = model_ordering_page(local, buffer_idx);
        if (!(flags & 0x20))
        {
            ClearOTagR(slots, 512);
            parent_playback->flags |= 0x20;
        }
    }
    else
    {
        slots = (playback->flags & 16) ? NULL : model_ordering_page(local, buffer_idx);
        if (!slots)
        {
            direct = 1;
            slots = ordering_table;
        }
        else if (!(playback->flags & 0x20))
        {
            ClearOTagR(slots, 512);
            playback->flags |= 0x20;
        }
    }
    if (playback->material->faces[1])
    {
        submitted = skeletal_parent ? level_emit_attached_triangles(playback, slots, buffer_idx, 1, &pass_depth) : level_emit_model_triangles(playback, slots, buffer_idx, 1, &pass_depth, direct);
        visible = submitted != 0;
        candidate = pass_depth;
        if (candidate < depth)
            depth = candidate;
    }
    if (playback->material->faces[0])
    {
        submitted = skeletal_parent ? level_emit_attached_triangles(playback, slots, buffer_idx, 0, &pass_depth) : level_emit_model_triangles(playback, slots, buffer_idx, 0, &pass_depth, direct);
        visible = submitted != 0 || visible;
        candidate = pass_depth;
        if (candidate < depth)
            depth = candidate;
    }
    if (!direct && visible && !model_owner(playback))
    {
        near_depth = (sint32)(depth - depth_bias) >> 4;
        if (near_depth < 0)
            near_depth = 0;
        else if (near_depth >= 512)
            near_depth = 511;
        maximum = model_depth_scale(playback->material);
        scale = maximum < 4 ? 0 : (uint32)(maximum - 4);
        /* the original repeats the loop when metadata yields a zero stride */
        idx = 0;
        while ((sint32)idx < 512)
        {
            if (actors.players[0] && playback == &registered_actor_slot(actors.players[0])->playback)
                target = 1;
            else
            {
                candidate = (uint32)near_depth + (uint32)((sint32)idx >> (3 - scale & 31));
                target = candidate < 511 ? (uint32)candidate : 511;
            }
            start_idx = idx ? idx - 1 : 0;
            idx += ((uint32)(8 >> (scale & 31)));
            level_merge_primitives(ordering_table + target, model_grp_last(slots, idx), slots + start_idx);
        }
    }
    return visible;
}

static uint32 level_emit_attached_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth)
{
    FUNCTION_MARKER(0x80081CDC, "LEVEL.BIN");
    return emit_attached_triangles(playback, ordering, packet_idx, pass, depth, 0);
}

uint32 level_draw_cached_model(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 packet_idx, struct MODEL_ORDERING *local)
{
    uint32 visible, offset, bucket, prev, next, *last;
    sint32 refresh_flags, range, step, base;
    uint32 *slots;
    FUNCTION_MARKER(0x80082CA8, "LEVEL.BIN");
    refresh_flags = (sint16)playback->max_depth_flags;
    slots = model_ordering_page(local, packet_idx);
    if (refresh_flags & 0x8000)
    {
        if (!(playback->flags & 0x20))
        {
            ClearOTagR(slots, 512);
            playback->flags |= 0x20;
        }
        playback->max_depth_flags = (uint16)(playback->max_depth_flags & 0x7FFF);
        visible = level_emit_skeletal_mesh(playback, slots, 0) != 0;
        cached_model_depths = model_sort_word;
        return visible;
    }
    range = (((sint16)(cached_model_depths >> 16)) - ((sint16)cached_model_depths)) >> 4;
    step = range < 2 ? 511 : 511 / range;
    base = (sint16)(uint32)((uint16)cached_model_depths) >> 4;
    if (base < 2)
        base = 2;
    step = (sint16)step;
    offset = 0;
    while ((sint32)offset < 512)
    {
        bucket = base < 511 ? base : 511;
        prev = offset ? offset - 1 : 0;
        next = offset + step;
        if ((sint32)(next - 1) < 511)
            last = model_grp_last(slots, next);
        else
            last = slots + 511;
        level_merge_primitives(ordering_table + bucket, last, slots + prev);
        base = bucket + 1;
        offset += step;
    }
    return 0;
}

void level_decode_model_clips(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086C9C, "LEVEL.BIN");
    decode_model_clips(poses, model_data, bytes);
}

void level_decode_model_frames(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086D18, "LEVEL.BIN");
    decode_model_frames(poses, model_data, bytes);
}

void level_decode_skeleton(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086D8C, "LEVEL.BIN");
    decode_skeleton(poses, model_data, bytes);
}

void level_decode_mesh_polygons(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086E34, "LEVEL.BIN");
    decode_mesh_polygons(poses, model_data, bytes);
}

void level_decode_mesh_vertices(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086EB0, "LEVEL.BIN");
    decode_mesh_vertices(poses, model_data, bytes);
}

void level_decode_mesh_groups(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086F24, "LEVEL.BIN");
    decode_mesh_groups(poses, model_data, bytes);
}

void level_relocate_material(SCENE_MATERIAL *material)
{
    FUNCTION_MARKER(0x80087080, "LEVEL.BIN");
    relocate_material(material, 0);
}

void level_release_model(MODEL_INSTANCE *playback, uint32 object, uint32 deferred)
{
    FUNCTION_MARKER(0x8006B234, "LEVEL.BIN");
    if (!playback->present)
        return;
    if (object)
    {
        ACTOR_SLOT *actor = registered_actor_slot(object);
        for (uint32 i = 0; i < actor->shape_count; ++i)
        {
            level_release_model(&actor->shapes[i].effect_playback, 0, 2);
        }
    }
    if (playback->flags & 8)
    {
        playback->flags &= ~8;
        playback->material->claimed = 0;
    }
    uint32 pooled = playback->pool_slot != NULL;
    if (object)
    {
        uint32 kind = registered_actor_slot(object)->kind;
        pooled = kind == 0x1402 || kind == 0x1405;
    }
    if (pooled)
    {
        level_release_model_storage(playback->pool_slot, deferred);
        return;
    }
    if (playback->allocation)
        level_release_after_delay(playback->allocation, deferred);
    playback->allocation = 0;
}

uint32 level_bind_model(MODEL_INSTANCE *playback, uint32 material_id, uint32 flags, uint32 object)
{
    sint32 idx;
    SCENE_MATERIAL *material;
    FUNCTION_MARKER(0x8006B1C4, "LEVEL.BIN");
    idx = level_find_material(material_id);
    if (idx < 0)
    {
        playback->allocation = 0;
        playback->pool_slot = NULL;
        return 0;
    }
    material = level_material_at(idx);
    return level_initialize_model(playback, material, flags, object);
}

uint32 level_initialize_model(MODEL_INSTANCE *playback, SCENE_MATERIAL *material, uint32 flags, uint32 object)
{
    FUNCTION_MARKER(0x8006A96C, "LEVEL.BIN");
    return initialize_scene_model(playback, material, flags, object, 0);
}

SCENE_MATERIAL *level_material_at(uint32 idx)
{
    FUNCTION_MARKER(0x8006A8FC, "LEVEL.BIN");
    if (idx >= level_scene.material_count)
        runtime_error("Scene material index", idx);
    return &level_scene.materials[idx];
}

sint32 level_find_material(uint32 material_id)
{
    uint32 count, idx;
    FUNCTION_MARKER(0x8006A910, "LEVEL.BIN");
    if (material_id == 0xFFFFFFFF)
        return -1;
    count = level_scene.material_count;
    for (idx = 0; idx < count; ++idx)
    {
        if (level_material_at(idx)->identity == material_id)
            return idx;
    }
    return -1;
}

void level_missing_clips(void)
{
    FUNCTION_MARKER(0x8008DA98, "LEVEL.BIN");
}

static void level_decode_desc_lists(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x80075120, "LEVEL.BIN");
    desc->category_count = decode_desc_list(desc->categories, 15, bsd, bytes, 0x48);
    desc->extra_count = decode_desc_list(&desc->extra_entry, 1, bsd, bytes, 0x50);
}

static void level_decode_optional_model(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x800751B4, "LEVEL.BIN");
    desc->model_count = decode_desc_list(desc->models, 1, bsd, bytes, 0x60);
}

static void level_decode_actor_model(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x800751D0, "LEVEL.BIN");
    desc->model_count = decode_desc_list(desc->models, 1, bsd, bytes, 0x60);
}

static void level_decode_part_models(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x800751EC, "LEVEL.BIN");
    desc->model_count = decode_desc_list(desc->models, 4, bsd, bytes, 0x74);
}

void level_reset_desc_flags(void)
{
    SCENE_DESCRIPTOR *desc;
    uint32 idx;
    sint32 count;
    FUNCTION_MARKER(0x80075684, "LEVEL.BIN");
    count = level_scene.desc_count;
    desc = level_scene.descs;
    for (idx = 0; (sint32)idx < count; ++idx, ++desc)
    {
        desc->flags &= 0xFFFFFFFC;
    }
}

void level_reserve_trigger_lists(void)
{
    FUNCTION_MARKER(0x80086F98, "LEVEL.BIN");
    if (!level_scene.triggers.count)
    {
        fputs("WARNING: Property Set File has no property sets\n", stdout);
        return;
    }
    if (!game_heap_allocate(level_scene.triggers.count * 4))
    {
        fputs("FATAL ERROR: Unable to allocate memory for Property Set pointer Array\n", stdout);
        xport_mips_break(0);
    }
}

sint32 level_reserve_routes(void)
{
    FUNCTION_MARKER(0x8007540C, "LEVEL.BIN");
    if (!game_heap_allocate(level_scene.routes.count * 8))
    {
        level_scene.routes.count = 0;
        return -1;
    }
    return 0;
}

void level_decode_spawn_lists(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x8007529C, "LEVEL.BIN");
    level_decode_desc_lists(desc, bsd, bytes);
    switch (desc->kind)
    {
        case 2:
            level_decode_optional_model(desc, bsd, bytes);
            break;
        case 3:
            level_decode_part_models(desc, bsd, bytes);
            break;
        case 6:
            level_decode_actor_model(desc, bsd, bytes);
            break;
        case 4:
            memcpy(desc->models, bsd + 0x60, 4);
            desc->model_count = 1;
            break;
        default:
            break;
    }
}

static sint32 model_divide(uint32 numerator, sint32 denominator)
{
    if (!denominator)
        xport_mips_break(7);
    if (denominator == -1 && numerator == 0x80000000)
        xport_mips_break(6);
    return (sint32)numerator / denominator;
}

static void model_blend(const MODEL_ROTATION *prev, const MODEL_ROTATION *current, MODEL_ROTATION *output, uint32 count, uint32 mode, uint32 transition_blend)
{
    uint32 idx, axis, sum, word, negative, angle, portion, weight_prev, weight_cur;
    sint32 a[4], b[4], dot, root, component;
    for (idx = 0; idx < count; ++idx, ++prev, ++current, ++output)
    {
        for (axis = 0; axis < 4; ++axis)
        {
            a[axis] = prev->axis[axis];
            b[axis] = current->axis[axis];
        }
        if (!transition_blend && idx == 2)
            ray_point_padding = (uint16)a[3];
        sum = 0x800;
        for (axis = 0; axis < 4; ++axis)
        {
            sum += a[axis] * (uint32)b[axis];
        }
        dot = (sint32)sum >> 12;
        negative = (uint32)dot >> 31;
        if (dot >= (sint32)(0x1000 - (uint32)POSE_DOT_TOLERANCE) && dot <= (sint32)(0x1000 + (uint32)POSE_DOT_TOLERANCE))
        {
            for (axis = 0; axis < 4; ++axis)
            {
                output->axis[axis] = (sint16)((uint16)(mode == 1 ? a[axis] : b[axis]));
            }
            continue;
        }
        if (negative)
            dot = 0 - (uint32)dot;
        if ((sint32)(0x1000 - (uint32)dot) < POSE_LINEAR_THRESHOLD)
        {
            for (axis = 0; axis < 4; ++axis)
            {
                if (mode == 1)
                {
                    component = (uint32)a[axis] + (uint32)((sint32)((negative ? 0 - (uint32)a[axis] - (uint32)b[axis] : (uint32)b[axis] - (uint32)a[axis]) + 2) >> 2);
                }
                else if (mode == 2)
                {
                    component = (sint32)((negative ? (uint32)a[axis] - (uint32)b[axis] : (uint32)a[axis] + (uint32)b[axis]) + 1) >> 1;
                }
                else if (negative)
                    component = ((sint32)((uint32)a[axis] + (uint32)b[axis] + 2) >> 2) - b[axis];
                else
                    component = b[axis] + ((a[axis] - b[axis] + 2) >> 2);
                output->axis[axis] = (sint16)((uint16)component);
            }
            continue;
        }
        root = SquareRoot12((sint32)(0x1000800 - (uint32)dot * (uint32)dot) >> 12);
        angle = ratan2(root, dot);
        portion = (sint32)(angle + (mode == 2 ? 1 : 2)) >> (mode == 2 ? 1 : 2);
        word = rsin((sint32)(angle - portion));
        weight_prev = model_divide(word << 17, root);
        word = rsin((sint32)portion);
        weight_cur = model_divide(word << 17, root);
        if (negative)
            weight_cur = 0 - weight_cur;
        for (axis = 0; axis < 4; ++axis)
        {
            word = mode == 3 ? weight_cur * a[axis] + weight_prev * b[axis] : weight_prev * a[axis] + weight_cur * b[axis];
            output->axis[axis] = (sint16)((uint16)((sint32)(word + 0x10000) >> 17));
        }
    }
}

static void level_update_model_pose(MODEL_INSTANCE *playback)
{
    sint32 frame, anim, prev_frame, transition, override_frame, elapsed, pos[3], old;
    MODEL_ROTATION target_pose[MODEL_JOINT_LIMIT], *current, *prev, *output;
    uint32 count, packed, axis, old_bits;
    FUNCTION_MARKER(0x80085648, "LEVEL.BIN");

    frame = (sint16)playback->frame;
    anim = (sint16)playback->clip;
    prev_frame = (sint16)playback->prev_frame;
    transition = (sint16)playback->transition;
    if (anim < 0)
    {
        playback->cached_clip = (uint16)0xFFFF;
        playback->cached_frame = (uint16)0xFFFF;
        return;
    }
    if (!transition && anim == (sint16)playback->cached_clip && frame == (sint16)playback->cached_frame)
        return;
    if (transition > 0 && (sint16)playback->cached_clip != -1)
    {
        current = playback->cur_pose;
        count = model_frame(model_clip(playback, anim), frame)->joint_count;
        if (!current)
        {
            current = level_decode_pose(playback, anim, frame, playback->next_pose);
            playback->cur_pose = current;
            return;
        }
        override_frame = (sint16)playback->override_frame;
        frame = override_frame >= 0 ? override_frame : prev_frame;
        playback->blend_clip = anim;
        playback->blend_frame = frame;
        current = level_decode_pose(playback, anim, frame, target_pose);
        for (axis = 0; axis < 3; ++axis)
        {
            packed = model_frame(model_clip(playback, anim), frame)->root;
            pos[axis] = axis == 0 ? (sint32)(packed << 22) >> 22 : axis == 1 ? (sint32)(packed << 11) >> 21 : (sint32)(packed << 1) >> 22;
        }
        elapsed = 4 - transition;
        if (!elapsed)
        {
            prev = playback->prev_pose;
            playback->cur_pose = prev;
            for (axis = 0; axis < 3; ++axis)
            {
                playback->root.axis[axis] = playback->prev_root.axis[axis];
            }
        }
        else if (elapsed >= 1 && elapsed <= 3)
        {
            prev = playback->prev_pose;
            output = playback->next_pose;
            model_blend(prev, current, output, count, elapsed, 1);
            playback->cur_pose = playback->next_pose;
            for (axis = 0; axis < 3; ++axis)
            {
                old = (sint16)playback->prev_root.axis[axis];
                if (elapsed == 3)
                {
                    playback->root.axis[axis] = (uint16)((uint16)(pos[axis] - ((pos[axis] - old) >> 2)));
                }
                else
                {
                    old_bits = playback->prev_root.axis[axis];
                    playback->root.axis[axis] = (uint16)((uint16)(old_bits + ((pos[axis] - old) >> (elapsed == 2 ? 1 : 2))));
                }
            }
        }
    }
    else
    {
        if (transition > 0)
            playback->transition = (uint16)0;
        current = level_decode_pose(playback, anim, frame, playback->next_pose);
        playback->cur_pose = current;
    }
    playback->cached_clip = ((uint16)anim);
    playback->cached_frame = ((uint16)frame);
}

static MODEL_ROTATION *level_decode_pose(const MODEL_INSTANCE *playback, uint32 anim, uint32 frame, MODEL_ROTATION *output)
{
    FUNCTION_MARKER(0x8008492C, "LEVEL.BIN");
    const MODEL_CLIP *clip = model_clip(playback, anim);
    const MODEL_FRAME *frame_desc = model_frame(clip, frame);
    uint32 start_frame = frame - (frame_desc->offsets & 15);
    uint32 end_frame = frame + (frame_desc->offsets >> 4);
    uint32 count = frame_desc->joint_count;
    uint32 mode = 0;
    if (!frame_desc->samples)
    {
        sint32 distance = end_frame - start_frame;
        mode = distance == 2 || distance == -2 ? 2 : frame - start_frame;
    }
    if (!mode)
        level_unpack_rotations(frame_desc->samples, output, count);
    else
    {
        MODEL_ROTATION pair[2 * MODEL_JOINT_LIMIT];
        MODEL_ROTATION *end_pose = level_unpack_rotations(model_frame(clip, start_frame)->samples, pair, count);
        level_unpack_rotations(model_frame(clip, end_frame)->samples, end_pose, count);
        if (mode <= 3)
            model_blend(pair, end_pose, output, count, mode, 0);
    }
    return output;
}

static MODEL_ROTATION *level_unpack_rotations(const uint32 *input, MODEL_ROTATION *output, uint32 count)
{
    FUNCTION_MARKER(0x800847CC, "LEVEL.BIN");
    return unpack_model_rotations(input, output, count);
}

void level_refresh_pose_once(uint32 object)
{
    uint32 prev, frame;
    FUNCTION_MARKER(0x80086634, "LEVEL.BIN");
    prev = registered_actor_slot(object)->pose_stamp;
    frame = level_timing.frames;
    if (prev != frame)
    {
        registered_actor_slot(object)->pose_stamp = frame;
        level_update_model_pose(&registered_actor_slot(object)->playback);
    }
}

void level_transform_skeleton(MODEL_INSTANCE *playback, MODEL_WORK *work)
{
    MATRIX matrix;
    uint32 x, z, kind;
    FUNCTION_MARKER(0x80084718, "LEVEL.BIN");
    work->playback = playback;
    matrix.m[0][0] = 0x1000;
    matrix.m[0][1] = 0;
    matrix.m[0][2] = 0;
    matrix.m[1][0] = 0;
    matrix.m[1][1] = 0x1000;
    matrix.m[1][2] = 0;
    matrix.m[2][0] = 0;
    matrix.m[2][1] = 0;
    matrix.m[2][2] = 0x1000;
    x = (uint32)(sint16)playback->root.wrap.x << 19;
    z = (uint32)(sint16)playback->root.wrap.z << 19;
    kind = playback->clips->entries[0]->frames->joint_count;
    work->grp_limit = playback->mesh_vertices->count;
    matrix.t[1] = (uint32)(sint16)playback->root.wrap.y << 19;
    work->count = 0;
    matrix.t[0] = x;
    matrix.t[2] = z;
    work->joint_limit = kind;
    level_transform_joint(playback->skeleton, &matrix, work);
    model_sort_word = work->count;
}
