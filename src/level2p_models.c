#include "level2p_models.h"

#include <stdio.h>
#include <string.h>

#include "actors.h"
#include "animation.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "graphics.h"
#include "heap.h"
#include "level2p_display.h"
#include "level2p_scene.h"
#include "level2p_world.h"
#include "models.h"
#include "render.h"
#include "surfaces.h"
#include "terrain.h"
#include "transforms.h"

static void multiplayer_clear_face_animations(uint32 idx);
static void multiplayer_apply_face_frame(const TSP_ANIMATION *anim, uint32 grp);
static uint32 multiplayer_draw_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 packet_idx, uint32 depth_bias, struct MODEL_ORDERING *local);
static uint32 multiplayer_emit_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering, uint32 direct);
static uint32 multiplayer_emit_tinted_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering, uint32 direct);
static uint32 multiplayer_emit_attached_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth);
static uint32 multiplayer_emit_model_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth, uint32 direct);

const uint32 *multiplayer_clear_anim_conditions(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x8005A0EC, "LEVEL2P.BIN");
    return clear_anim_conditions(owner, command);
}

const uint32 *multiplayer_set_stream_condition(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80056674, "LEVEL2P.BIN");
    return multiplayer_register_anim_condition(owner, command);
}

const uint32 *multiplayer_anim_register_condition_alias(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x80056694, "LEVEL2P.BIN");
    return multiplayer_register_anim_condition(owner, command);
}

const uint32 *multiplayer_register_anim_condition(uint32 owner, const uint32 *command)
{
    FUNCTION_MARKER(0x800566B4, "LEVEL2P.BIN");
    return register_anim_condition(owner, command);
}

uint32 multiplayer_check_anim_conditions(uint32 owner)
{
    FUNCTION_MARKER(0x8003FF0C, "LEVEL2P.BIN");
    return check_anim_conditions(owner, 1);
}

uint32 multiplayer_start_anim_stream(uint32 owner, uint32 anim, uint32 enabled, uint32 mode)
{
    FUNCTION_MARKER(0x8003F764, "LEVEL2P.BIN");
    return start_anim_stream(owner, (sint16)anim, enabled, mode, 1);
}

void multiplayer_update_anim_streams(uint32 owner)
{
    FUNCTION_MARKER(0x8003FC00, "LEVEL2P.BIN");
    update_anim_streams(owner, 1);
}

void multiplayer_apply_root_motion(uint32 owner)
{
    FUNCTION_MARKER(0x8003F508, "LEVEL2P.BIN");
    apply_root_motion(owner, 1);
}

sint32 multiplayer_prepare_anim_table(SCENE_MATERIAL *material)
{
    FUNCTION_MARKER(0x8003FA98, "LEVEL2P.BIN");
    return prepare_anim_table(material);
}

void multiplayer_reset_face_animations(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x80053FD8, "LEVEL2P.BIN");
    for (idx = 0; idx < 4; ++idx)
    {
        multiplayer_clear_face_animations(idx);
    }
    idx = 98;
    do
    {
        compartments.frames[idx] = 0xFF;
        --idx;
    } while ((sint32)idx >= 0);
}

static void multiplayer_clear_face_animations(uint32 idx)
{
    FUNCTION_MARKER(0x80053FAC, "LEVEL2P.BIN");
    if (idx >= 4)
        runtime_error("Invalid compartment index", idx);
    compartments.anims[idx].count = 0;
}

void multiplayer_load_face_animations(uint32 offset, uint32 count, uint32 idx)
{
    uint32 row = 0, identifier, stride;
    const uint8 *anim_header;
    uint16 frames, indices;
    const TSP_REGION *region = tsp_region(idx);
    TSP_ANIMATIONS *grp;
    FUNCTION_MARKER(0x80054030, "LEVEL2P.BIN");
    if (!count)
    {
        multiplayer_clear_face_animations(idx);
        return;
    }
    if (idx >= 4)
        multiplayer_fatal_gradient(5, 0x20);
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
                multiplayer_apply_face_frame(anim, idx);
            }
        }
        ++row;
        offset += stride;
    } while (row < count);
}

void multiplayer_advance_face_anim(uint32 anim_id)
{
    uint32 grp = 0, idx, frame, mapped_id;
    FUNCTION_MARKER(0x80054198, "LEVEL2P.BIN");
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
                                runtime_error("Original animation division BREAK 0x1C00", 0x800542E0);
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
                    multiplayer_apply_face_frame(anim, grp);
                }
                ++idx;
            }
        }
        ++grp;
    }
}

void multiplayer_set_face_frame(uint32 anim_id, uint32 frame)
{
    uint32 grp = 0, idx, mapped_id;
    FUNCTION_MARKER(0x800543E8, "LEVEL2P.BIN");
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
                    multiplayer_apply_face_frame(anim, grp);
                }
                ++idx;
            }
        }
        ++grp;
    }
}

static void multiplayer_apply_face_frame(const TSP_ANIMATION *anim, uint32 grp)
{
    uint32 offset, idx = 0, src_offset;
    const uint8 *src;
    uint16 face_idx;
    TSP_REGION *region = tsp_region(grp);
    TSP_FACE *face;
    FUNCTION_MARKER(0x80053EF0, "LEVEL2P.BIN");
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

sint32 multiplayer_prepare_vertex_anim(SCENE_MATERIAL *resource)
{
    FUNCTION_MARKER(0x80085BF8, "LEVEL2P.BIN");
    return prepare_vertex_anim(resource);
}

uint32 multiplayer_draw_model(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 buffer_idx, uint32 depth_bias, struct MODEL_ORDERING *local)
{
    uint32 related, linked, skeletal_parent = 0, direct = 0, visible = 0;
    uint32 submitted, level, offset, bucket, prev;
    sint32 nearest = 65535, base, depth_scale, bucket_idx, pass_depth;
    uint32 flags;
    uint32 *slots;
    FUNCTION_MARKER(0x8007FB10, "LEVEL2P.BIN");
    if (playback->clips)
    {
        if (playback->flags & 0x80)
            return multiplayer_draw_cached_model(playback, ordering_table, buffer_idx, local);
        return multiplayer_draw_skeletal_mesh(playback, ordering_table, buffer_idx, depth_bias, local);
    }
    related = resolve_actor_handle(playback->owner_handle);
    if (related)
    {
        MODEL_INSTANCE *parent_playback = playback->parent;
        linked = parent_playback ? parent_playback->present : 0;
        local = linked ? player_body_ordering(related) : actor_model_ordering(related);
        if (!linked)
        {
            related = resolve_actor_handle(playback->owner_handle);
            parent_playback = &registered_actor_slot(related)->playback;
        }
        skeletal_parent = parent_playback && parent_playback->clips;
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
        submitted = skeletal_parent ? multiplayer_emit_attached_triangles(playback, slots, buffer_idx, 1, &pass_depth) : multiplayer_emit_model_triangles(playback, slots, buffer_idx, 1, &pass_depth, direct);
        visible = submitted != 0;
        if (pass_depth < nearest)
            nearest = pass_depth;
    }
    if (playback->material->faces[0])
    {
        submitted = skeletal_parent ? multiplayer_emit_attached_triangles(playback, slots, buffer_idx, 0, &pass_depth) : multiplayer_emit_model_triangles(playback, slots, buffer_idx, 0, &pass_depth, direct);
        visible = submitted != 0 || visible != 0;
        if (pass_depth < nearest)
            nearest = pass_depth;
    }
    if (direct || !visible)
        return visible;
    if (resolve_actor_handle(playback->owner_handle))
        return visible;
    base = (sint32)(nearest - depth_bias) >> 4;
    if (base < 0)
        base = 0;
    else if (base > 511)
        base = 511;
    depth_scale = model_depth_scale(playback->material) - 4;
    if (depth_scale < 0)
        depth_scale = 0;
    level = depth_scale;
    offset = 0;
    /* the original repeats the loop when metadata yields a zero stride */
    while ((sint32)offset < 512)
    {
        if (actors.players[0] && playback == &registered_actor_slot(actors.players[0])->playback)
            bucket = 1;
        else
        {
            bucket_idx = (uint32)base + (uint32)((sint32)offset >> (3 - level & 31));
            bucket = bucket_idx < 511 ? (uint32)bucket_idx : 511;
        }
        prev = offset ? offset - 1 : 0;
        offset += ((uint32)(8 >> (level & 31)));
        multiplayer_merge_primitives(ordering_table + bucket, model_grp_last(slots, offset), slots + prev);
    }
    return visible;
}

uint32 multiplayer_draw_cached_model(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 packet_idx, struct MODEL_ORDERING *local)
{
    uint32 visible, offset, bucket, prev, next, *last;
    sint32 refresh_flags, range, step, base;
    uint32 *slots;
    FUNCTION_MARKER(0x800802E8, "LEVEL2P.BIN");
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
        visible = multiplayer_emit_skeletal_mesh(playback, slots, 0) != 0;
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
        multiplayer_merge_primitives(ordering_table + bucket, last, slots + prev);
        base = bucket + 1;
        offset += step;
    }
    return 0;
}

static uint32 multiplayer_draw_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 packet_idx, uint32 depth_bias, struct MODEL_ORDERING *local)
{
    uint32 owner, flags, direct = 0, visible;
    uint32 special, offset, bucket, prev, next, *last;
    sint32 range, step, base;
    uint32 *slots;
    FUNCTION_MARKER(0x8007FF88, "LEVEL2P.BIN");
    owner = resolve_actor_handle(playback->owner_handle);
    if (owner)
    {
        MODEL_INSTANCE *parent_playback = playback->parent;
        local = parent_playback && parent_playback->present ? player_body_ordering(owner) : actor_model_ordering(owner);
        if (!parent_playback || !parent_playback->present)
        {
            owner = resolve_actor_handle(playback->owner_handle);
            parent_playback = &registered_actor_slot(owner)->playback;
        }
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
        visible = multiplayer_emit_skeletal_mesh(playback, slots, direct) != 0;
    else
        visible = multiplayer_emit_tinted_skeletal_mesh(playback, slots, direct) != 0;
    if (direct || !visible)
        return visible;
    if (resolve_actor_handle(playback->owner_handle))
        return visible;
    range = ((sint16)(model_sort_word >> 16) - ((sint16)model_sort_word)) >> 4;
    step = range < 2 ? 511 : 511 / range;
    special = actors.active_player;
    base = (sint16)(uint32)((uint16)model_sort_word) >> 4;
    if (special && playback == &registered_actor_slot(special)->playback)
    {
        multiplayer_merge_primitives(ordering_table + 1, slots + 511, slots);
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
        multiplayer_merge_primitives(ordering_table + bucket, last, slots + prev);
        base = bucket + 1;
        offset += step;
    }
    return visible;
}

static uint32 multiplayer_emit_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering, uint32 direct)
{
    FUNCTION_MARKER(0x8007E414, "LEVEL2P.BIN");
    return emit_skeletal_mesh(playback, ordering, direct, 1, 0);
}

static uint32 multiplayer_emit_tinted_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering, uint32 direct)
{
    FUNCTION_MARKER(0x8007EB04, "LEVEL2P.BIN");
    return emit_skeletal_mesh(playback, ordering, direct, 1, 1);
}

static uint32 multiplayer_emit_attached_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth)
{
    FUNCTION_MARKER(0x8007F31C, "LEVEL2P.BIN");
    return emit_attached_triangles(playback, ordering, packet_idx, pass, depth, 1);
}

uint32 multiplayer_model_depth_range(const MODEL_INSTANCE *playback, sint32 *minimum_output, uint32 direct)
{
    FUNCTION_MARKER(0x8007DAC0, "LEVEL2P.BIN");
    return model_depth_range(playback, minimum_output, direct, 1);
}

static uint32 multiplayer_emit_model_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth, uint32 direct)
{
    FUNCTION_MARKER(0x8007DE4C, "LEVEL2P.BIN");
    return emit_model_triangles(playback, ordering, packet_idx, pass, depth, direct, 1);
}

void multiplayer_relocate_material(SCENE_MATERIAL *material)
{
    FUNCTION_MARKER(0x800864E0, "LEVEL2P.BIN");
    relocate_material(material, 1);
}

void multiplayer_decode_model_clips(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x800860FC, "LEVEL2P.BIN");
    decode_model_clips(poses, model_data, bytes);
}

void multiplayer_decode_model_frames(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086178, "LEVEL2P.BIN");
    decode_model_frames(poses, model_data, bytes);
}

void multiplayer_decode_skeleton(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x800861EC, "LEVEL2P.BIN");
    decode_skeleton(poses, model_data, bytes);
}

void multiplayer_decode_mesh_polygons(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086294, "LEVEL2P.BIN");
    decode_mesh_polygons(poses, model_data, bytes);
}

void multiplayer_decode_mesh_vertices(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086310, "LEVEL2P.BIN");
    decode_mesh_vertices(poses, model_data, bytes);
}

void multiplayer_decode_mesh_groups(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    FUNCTION_MARKER(0x80086384, "LEVEL2P.BIN");
    decode_mesh_groups(poses, model_data, bytes);
}

void multiplayer_missing_clips(void)
{
    FUNCTION_MARKER(0x8008BCCC, "LEVEL2P.BIN");
}

SCENE_MATERIAL *multiplayer_material_at(uint32 idx)
{
    uint32 count;
    FUNCTION_MARKER(0x80065BB8, "LEVEL2P.BIN");
    count = level_scene.material_count;
    if ((sint32)idx >= (sint32)count)
    {
        if (idx - count >= level_scene.appended_count)
            runtime_error("Additional material index", idx);
        return &level_scene.extra_materials[idx - count];
    }
    if (idx >= level_scene.material_count)
        runtime_error("Scene material index", idx);
    return &level_scene.materials[idx];
}

sint32 multiplayer_find_material(uint32 material_id)
{
    uint32 count, idx;
    FUNCTION_MARKER(0x80065BF8, "LEVEL2P.BIN");
    if (material_id == 0xFFFFFFFF)
        return -1;
    count = level_scene.material_count + level_scene.appended_count;
    for (idx = 0; idx < count; ++idx)
    {
        if (multiplayer_material_at(idx)->identity == material_id)
            return idx;
    }
    return -1;
}

void multiplayer_release_model(MODEL_INSTANCE *playback, uint32 owner, uint32 mode)
{
    FUNCTION_MARKER(0x800665BC, "LEVEL2P.BIN");
    if (!playback->present)
        return;
    if (owner)
    {
        ACTOR_SLOT *actor = registered_actor_slot(owner);
        for (uint32 i = 0; i < actor->shape_count; ++i)
        {
            multiplayer_release_model(&actor->shapes[i].effect_playback, 0, 2);
        }
    }
    if (playback->flags & 8)
    {
        playback->flags &= ~8;
        playback->material->claimed = 0;
    }
    uint32 pooled = playback->pool_slot != NULL;
    if (owner)
    {
        uint32 kind = registered_actor_slot(owner)->kind;
        pooled = kind == 0x1402 || kind == 0x1405;
    }
    if (pooled)
    {
        return;
    }
    if (playback->allocation)
        multiplayer_release_after_delay(playback->allocation, mode);
    playback->allocation = 0;
}

uint32 multiplayer_initialize_model(MODEL_INSTANCE *playback, SCENE_MATERIAL *material, uint32 flags, uint32 object)
{
    FUNCTION_MARKER(0x80065C9C, "LEVEL2P.BIN");
    return initialize_scene_model(playback, material, flags, object, 1);
}

uint32 multiplayer_bind_model(MODEL_INSTANCE *playback, uint32 material_id, uint32 flags, uint32 object)
{
    sint32 idx;
    SCENE_MATERIAL *material;
    FUNCTION_MARKER(0x8006654C, "LEVEL2P.BIN");
    idx = multiplayer_find_material(material_id);
    if (idx < 0)
    {
        playback->allocation = 0;
        playback->pool_slot = NULL;
        return 0;
    }
    material = multiplayer_material_at(idx);
    return multiplayer_initialize_model(playback, material, flags, object);
}

static void multiplayer_decode_desc_lists(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x8006F454, "LEVEL2P.BIN");
    desc->category_count = decode_desc_list(desc->categories, 15, bsd, bytes, 0x48);
    desc->extra_count = decode_desc_list(&desc->extra_entry, 1, bsd, bytes, 0x50);
}

static void multiplayer_decode_optional_model(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x8006F4E8, "LEVEL2P.BIN");
    desc->model_count = decode_desc_list(desc->models, 1, bsd, bytes, 0x60);
}

static void multiplayer_decode_actor_model(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x8006F504, "LEVEL2P.BIN");
    desc->model_count = decode_desc_list(desc->models, 1, bsd, bytes, 0x60);
}

static void multiplayer_decode_part_models(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x8006F520, "LEVEL2P.BIN");
    desc->model_count = decode_desc_list(desc->models, 4, bsd, bytes, 0x74);
}

void multiplayer_decode_spawn_lists(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes)
{
    FUNCTION_MARKER(0x8006F5D0, "LEVEL2P.BIN");
    multiplayer_decode_desc_lists(desc, bsd, bytes);
    switch (desc->kind)
    {
        case 2:
            multiplayer_decode_optional_model(desc, bsd, bytes);
            break;
        case 3:
            multiplayer_decode_part_models(desc, bsd, bytes);
            break;
        case 6:
            multiplayer_decode_actor_model(desc, bsd, bytes);
            break;
        case 4:
            memcpy(desc->models, bsd + 0x60, 4);
            desc->model_count = 1;
            break;
        default:
            break;
    }
}

sint32 multiplayer_reserve_routes(void)
{
    FUNCTION_MARKER(0x8006F740, "LEVEL2P.BIN");
    if (!game_heap_allocate(level_scene.routes.count * 8))
    {
        level_scene.routes.count = 0;
        return -1;
    }
    return 0;
}

void multiplayer_reserve_trigger_lists(void)
{
    FUNCTION_MARKER(0x800863F8, "LEVEL2P.BIN");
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

void multiplayer_reset_desc_flags(void)
{
    SCENE_DESCRIPTOR *desc;
    uint32 count, idx;
    FUNCTION_MARKER(0x8006FD40, "LEVEL2P.BIN");
    count = level_scene.desc_count;
    desc = level_scene.descs;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx, ++desc)
    {
        desc->flags &= 0xFFFFFFFC;
    }
}

void multiplayer_refresh_pose_once(uint32 owner)
{
    uint32 prev, current;
    FUNCTION_MARKER(0x8008561C, "LEVEL2P.BIN");
    prev = registered_actor_slot(owner)->pose_stamp;
    current = level_timing.frames;
    if (prev != current)
    {
        registered_actor_slot(owner)->pose_stamp = current;
        multiplayer_update_model_pose(&registered_actor_slot(owner)->playback);
    }
}

static MODEL_ROTATION *multiplayer_unpack_rotations(const uint32 *input, MODEL_ROTATION *output, uint32 count)
{
    FUNCTION_MARKER(0x80083794, "LEVEL2P.BIN");
    return unpack_model_rotations(input, output, count);
}

static uint32 frame_divide(uint32 numerator, uint32 divisor, uint32 origin)
{
    if (!divisor)
        runtime_error("Original frame division BREAK 0x1C00", origin);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        runtime_error("Original frame division BREAK 0x1800", origin);
    return (uint32)((sint32)numerator / (sint32)divisor);
}

static void frame_blend(const MODEL_ROTATION *start_pose, const MODEL_ROTATION *end_pose, MODEL_ROTATION *output, uint32 count, uint32 mode, uint32 origin, uint32 transition_blend)
{
    uint32 joint = 0;
    MODEL_ROTATION *end = output + count;
    uint32 idx, dot, negative, mag;
    uint32 angle, fraction, divisor, first_weight, second_weight, component, numerator, saved_weight, weighted_sum;
    sint32 left[4], right[4], c;
    while (output != end)
    {
        dot = 0;
        for (idx = 0; idx < 4; ++idx)
        {
            left[idx] = start_pose->axis[idx];
            right[idx] = end_pose->axis[idx];
        }
        if (!transition_blend && joint == 2)
            ray_point_padding = (uint16)left[3];
        ++joint;
        for (idx = 0; idx < 4; idx++)
        {
            dot += left[idx] * (uint32)right[idx];
        }
        c = (sint32)(dot + 0x800) >> 12;
        negative = (uint32)c >> 31;
        if (c >= (sint32)(0x1000 - (uint32)POSE_DOT_TOLERANCE) && c <= (sint32)((uint32)POSE_DOT_TOLERANCE + 0x1000))
        {
            for (idx = 0; idx < 4; idx++)
            {
                output->axis[idx] = (sint16)(mode == 1 ? left[idx] : right[idx]);
            }
        }
        else
        {
            mag = negative ? 0 - (uint32)c : (uint32)c;
            if ((sint32)(0x1000 - mag) < POSE_LINEAR_THRESHOLD)
            {
                for (idx = 0; idx < 4; idx++)
                {
                    if (mode == 1)
                        component = left[idx] + (((negative ? -left[idx] - right[idx] : right[idx] - left[idx]) + 2) >> 2);
                    else if (mode == 2)
                        component = (left[idx] + (negative ? -right[idx] : right[idx]) + 1) >> 1;
                    else if (negative)
                        component = ((left[idx] + right[idx] + 2) >> 2) - right[idx];
                    else
                        component = right[idx] + ((left[idx] - right[idx] + 2) >> 2);
                    output->axis[idx] = (sint16)component;
                }
            }
            else
            {
                divisor = SquareRoot12(((uint32)((sint32)(0x1000800 - mag * mag) >> 12)));
                angle = ratan2((sint32)divisor, (sint32)mag);
                fraction = mode == 2 ? (uint32)((sint32)(angle + 1) >> 1) : (uint32)((sint32)(angle + 2) >> 2);
                numerator = (uint32)rsin((sint32)(angle - fraction)) << 17;
                first_weight = frame_divide(numerator, divisor, origin);
                numerator = (uint32)rsin((sint32)fraction) << 17;
                second_weight = frame_divide(numerator, divisor, origin);
                if (negative)
                    second_weight = 0 - second_weight;
                if (mode == 3)
                {
                    saved_weight = first_weight;
                    first_weight = second_weight;
                    second_weight = saved_weight;
                }
                for (idx = 0; idx < 4; idx++)
                {
                    weighted_sum = first_weight * left[idx] + second_weight * right[idx] + 0x10000;
                    output->axis[idx] = (sint16)((sint32)weighted_sum >> 17);
                }
            }
        }
        ++start_pose;
        ++end_pose;
        ++output;
    }
}

MODEL_ROTATION *multiplayer_decode_pose(const MODEL_INSTANCE *playback, uint32 anim, uint32 frame, MODEL_ROTATION *output)
{
    FUNCTION_MARKER(0x800838F4, "LEVEL2P.BIN");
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
        multiplayer_unpack_rotations(frame_desc->samples, output, count);
    else
    {
        MODEL_ROTATION pair[2 * MODEL_JOINT_LIMIT];
        MODEL_ROTATION *end_pose = multiplayer_unpack_rotations(model_frame(clip, start_frame)->samples, pair, count);
        multiplayer_unpack_rotations(model_frame(clip, end_frame)->samples, end_pose, count);
        if (mode <= 3)
            frame_blend(pair, end_pose, output, count, mode, 0x800838F4, 0);
    }
    return output;
}

void multiplayer_update_model_pose(MODEL_INSTANCE *playback)
{
    sint32 frame, anim, prev_frame, transition, override_frame, mode, base;
    sint16 target[3];
    MODEL_ROTATION target_pose[MODEL_JOINT_LIMIT], *pose, *prev_pose, *output, *current;
    uint32 count, packed, idx, root_coord;
    FUNCTION_MARKER(0x80084610, "LEVEL2P.BIN");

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
    if (transition > 0)
    {
        if ((sint16)playback->cached_clip != -1)
        {
            current = playback->cur_pose;
            count = model_frame(model_clip(playback, anim), frame)->joint_count;
            if (!current)
            {
                pose = multiplayer_decode_pose(playback, anim, frame, playback->next_pose);
                playback->cur_pose = pose;
                return;
            }
            frame = prev_frame;
            override_frame = (sint16)playback->override_frame;
            if (override_frame >= 0)
                frame = override_frame;
            playback->blend_clip = anim;
            playback->blend_frame = frame;
            pose = multiplayer_decode_pose(playback, anim, frame, target_pose);
            packed = model_frame(model_clip(playback, anim), frame)->root;
            target[0] = (sint16)((sint32)(packed << 22) >> 22);
            packed = model_frame(model_clip(playback, anim), frame)->root;
            target[1] = (sint16)((sint32)(packed << 11) >> 21);
            packed = model_frame(model_clip(playback, anim), frame)->root;
            target[2] = (sint16)((sint32)(packed << 1) >> 22);
            mode = 4 - transition;
            if (mode == 1 || mode == 2 || mode == 3)
            {
                prev_pose = playback->prev_pose;
                output = playback->next_pose;
                frame_blend(prev_pose, pose, output, count, mode, 0x80084610, 1);
                playback->cur_pose = playback->next_pose;
                for (idx = 0; idx < 3; idx++)
                {
                    base = (sint16)playback->prev_root.axis[idx];
                    if (mode == 3)
                        root_coord = target[idx] - ((target[idx] - base) >> 2);
                    else
                    {
                        root_coord = playback->prev_root.axis[idx];
                        root_coord += (uint32)((target[idx] - base) >> (mode == 2 ? 1 : 2));
                    }
                    playback->root.axis[idx] = (uint16)root_coord;
                }
            }
            else if (!mode)
            {
                pose = playback->prev_pose;
                playback->cur_pose = pose;
                for (idx = 0; idx < 3; ++idx)
                {
                    playback->root.axis[idx] = playback->prev_root.axis[idx];
                }
            }
            goto save_frame;
        }
        playback->transition = (uint16)0;
    }
    pose = multiplayer_decode_pose(playback, anim, frame, playback->next_pose);
    playback->cur_pose = pose;
save_frame:
    playback->cached_clip = (uint16)anim;
    playback->cached_frame = (uint16)frame;
}

void multiplayer_transform_skeleton(MODEL_INSTANCE *playback, MODEL_WORK *work)
{
    MATRIX matrix;
    uint32 x, z, kind;
    FUNCTION_MARKER(0x800836C0, "LEVEL2P.BIN");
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
    multiplayer_transform_joint(playback->skeleton, &matrix, work);
    model_sort_word = work->count;
}
