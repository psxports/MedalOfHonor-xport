#include "models.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "animation.h"
#include "assets.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "heap.h"
#include "level2p_models.h"
#include "level2p_world.h"
#include "level_actors.h"
#include "level_models.h"
#include "level_world.h"
#include "scripts.h"
#include "terrain.h"

LEVEL_SCENE level_scene;

void inherit_scene_material(SCENE_MATERIAL *material, const SCENE_MATERIAL *ancestor)
{
    uint32 idx;
    if (!material->condition_count)
    {
        material->condition_count = ancestor->condition_count;
        material->conditions = ancestor->conditions;
    }
    if (!material->col_height)
    {
        material->col_height = ancestor->col_height;
    }
    if (!material->scale.wrap.x && !material->scale.wrap.y && !material->scale.wrap.z)
    {
        for (idx = 0; idx < 3; ++idx)
        {
            material->scale.axis[idx] = ancestor->scale.axis[idx];
        }
    }
    if (!material->sound_bank)
        material->sound_bank = ancestor->sound_bank;
    if (!material->vertex_anim)
    {
        material->vertex_anim = ancestor->vertex_anim;
        for (idx = 0; idx < 4; ++idx)
        {
            material->depth_scale[idx] = ancestor->depth_scale[idx];
        }
        for (idx = 0; idx < 8; ++idx)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                material->corners[idx][axis] = ancestor->corners[idx][axis];
            }
        }
        material->points = ancestor->points;
        material->vertex_count = ancestor->vertex_count;
        material->secondary_vertex_count = ancestor->secondary_vertex_count;
        material->secondary = ancestor->secondary;
    }
    if (material->anchor_bones[0] < 0)
    {
        material->anchor_bones[0] = ancestor->anchor_bones[0];
        material->anchor_offsets[0] = ancestor->anchor_offsets[0];
        if (material->anchor_bones[0] < 0)
        {
            material->anchor_bones[1] = ancestor->anchor_bones[1];
            material->anchor_offsets[1] = ancestor->anchor_offsets[1];
        }
    }
    if (!material->shapes)
    {
        material->shapes = ancestor->shapes;
        material->shape_count = ancestor->shape_count;
    }
    if (!material->anims)
    {
        material->initial_anim = ancestor->initial_anim;
        material->anims = ancestor->anims;
        material->anim_count = ancestor->anim_count;
    }
    if (!material->mesh_polygons)
        material->mesh_polygons = ancestor->mesh_polygons;
    if (!material->mesh_vertices)
        material->mesh_vertices = ancestor->mesh_vertices;
    if (!material->skeleton)
        material->skeleton = ancestor->skeleton;
    if (!material->clips)
        material->clips = ancestor->clips;
    for (idx = 0; idx < 2; ++idx)
    {
        if (!material->faces[idx])
            material->faces[idx] = ancestor->faces[idx];
    }
    if (!material->untextured)
        material->untextured = ancestor->untextured;
    if (!material->colors)
        material->colors = ancestor->colors;
    if (material->kind == 0xFFFFFFFF)
        material->kind = ancestor->kind;
    for (idx = 0; idx < 4; ++idx)
    {
        if (material->variants[idx] == 0xFFFFFFFF)
        {
            for (idx = 0; idx < 4; ++idx)
            {
                material->variants[idx] = ancestor->variants[idx];
            }
            break;
        }
    }
}

void relocate_material(SCENE_MATERIAL *material, uint32 multiplayer)
{
    if (material->vertex_anim)
    {
        if (multiplayer)
            multiplayer_prepare_vertex_anim(material);
        else
            level_prepare_vertex_anim(material);
    }
    if (material->anims)
    {
        if (multiplayer)
            multiplayer_prepare_anim_table(material);
        else
            level_prepare_anim_table(material);
    }
}

const MODEL_CLIP *model_clip(const MODEL_INSTANCE *playback, uint32 idx)
{
    if (!playback->clips || idx >= playback->clips->count || !playback->clips->entries[idx])
        runtime_error("Invalid skeletal clip", idx);
    return playback->clips->entries[idx];
}

const MODEL_FRAME *model_frame(const MODEL_CLIP *clip, uint32 idx)
{
    if (idx >= clip->available)
        runtime_error("Invalid skeletal frame", idx);
    return &clip->frames[idx];
}

void decode_model_clips(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    uint32 start;
    memcpy(&start, model_data + 0x544, 4);
    if (poses->clip_count > MODEL_CLIP_LIMIT || poses->clip_count && (start > bytes || poses->clip_count > (bytes - start) / 8))
        runtime_error("Invalid skeletal clip directory", poses->clip_count);
    for (uint32 i = 0; i < poses->clip_count; ++i)
    {
        const uint8 *clip_desc = model_data + start + 8 * i;
        MODEL_CLIP *clip = &poses->clips[i];
        uint32 offset;
        clip->frame_count = clip_desc[0];
        clip->joint_count = clip_desc[1];
        clip->variant = clip_desc[2];
        memcpy(&offset, clip_desc + 4, 4);
        if (offset >= poses->frame_count * 20)
            xport_mips_break(0x3FF);
        if (offset % 20 || offset / 20 >= poses->frame_count || clip->frame_count > poses->frame_count - offset / 20)
            runtime_error("Invalid skeletal frame range", i);
        clip->available = poses->frame_count - offset / 20;
        clip->frames = poses->frames + offset / 20;
    }
}

void decode_model_frames(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    uint32 start, samples, limit;
    memcpy(&start, model_data + 0x54C, 4);
    memcpy(&samples, model_data + 0x554, 4);
    memcpy(&limit, model_data + 0x558, 4);
    if (poses->frame_count && (start > bytes || poses->frame_count > (bytes - start) / 20))
        runtime_error("Truncated skeletal frames", poses->frame_count);
    for (uint32 i = 0; i < poses->frame_count; ++i)
    {
        const uint8 *frame_desc = model_data + start + 20 * i;
        MODEL_FRAME *frame = &poses->frames[i];
        uint32 offset;
        memcpy(&frame->motion, frame_desc, 4);
        memcpy(&frame->root, frame_desc + 4, 4);
        memcpy(frame->angles.axis, frame_desc + 8, 6);
        frame->offsets = frame_desc[14];
        frame->joint_count = frame_desc[15];
        memcpy(&offset, frame_desc + 16, 4);
        frame->samples = NULL;
        if (frame->joint_count > MODEL_JOINT_LIMIT)
            runtime_error("Invalid joint count", i);
        if (offset != 0xFFFFFFFF)
        {
            uint32 sample_bytes = 6 * frame->joint_count + 3 & ~3;
            if (offset >= limit * 8)
                xport_mips_break(0x3FF);
            if (samples > bytes || offset > bytes - samples || sample_bytes > bytes - samples - offset)
                runtime_error("Truncated joint samples", i);
            if (offset % 4 || offset / 4 >= MODEL_SAMPLE_WORDS || sample_bytes / 4 > MODEL_SAMPLE_WORDS - offset / 4)
                runtime_error("Invalid rotation block", i);
            frame->samples = poses->samples + offset / 4;
            memcpy(poses->samples + offset / 4, model_data + samples + offset, sample_bytes);
        }
    }
}

const MODEL_JOINT *scene_joint(const SCENE_POSES *poses, uint32 offset)
{
    if (offset == 0xFFFFFFFF)
        return NULL;
    if (offset >= poses->joint_count * 20)
        xport_mips_break(0x3FF);
    if (offset % 20 || offset / 20 >= poses->joint_count)
        runtime_error("Invalid skeletal link", offset);
    return &poses->joints[offset / 20];
}

void decode_skeleton(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    uint32 start;
    memcpy(&start, model_data + 0x55C, 4);
    memcpy(&poses->joint_count, model_data + 0x560, 4);
    if (poses->joint_count > SCENE_JOINT_LIMIT || poses->joint_count && (start > bytes || poses->joint_count > (bytes - start) / 20))
        runtime_error("Invalid skeletal node directory", poses->joint_count);
    for (uint32 i = 0; i < poses->joint_count; ++i)
    {
        MODEL_JOINT *joint = &poses->joints[i];
        const uint8 *joint_desc = model_data + start + i * 20;
        uint32 child, sibling;
        memcpy(&joint->idx, joint_desc, 2);
        memcpy(joint->translation.axis, joint_desc + 2, 6);
        memcpy(&child, joint_desc + 12, 4);
        memcpy(&sibling, joint_desc + 16, 4);
        joint->child = scene_joint(poses, child);
        joint->sibling = scene_joint(poses, sibling);
    }
}

static const uint8 *mesh_directory(const uint8 *model_data, uint32 bytes, uint32 directory_offset, uint32 stride, uint32 limit, uint32 *count)
{
    uint32 offset;
    memcpy(&offset, model_data + directory_offset, 4);
    memcpy(count, model_data + directory_offset + 4, 4);
    if (!*count)
        return NULL;
    if (*count > limit || offset > bytes || *count > (bytes - offset) / stride)
        runtime_error("Invalid skeletal mesh directory", directory_offset);
    return model_data + offset;
}

static uint32 mesh_range(const uint8 *range_desc, uint32 stride, uint32 limit, uint32 *count)
{
    uint32 offset;
    memcpy(&offset, range_desc, 4);
    memcpy(count, range_desc + 4, 4);
    if (offset >= limit * stride)
        xport_mips_break(0x3FF);
    if (offset % stride || offset / stride >= limit || *count > limit - offset / stride)
        runtime_error("Invalid skeletal mesh span", offset);
    return offset / stride;
}

void decode_mesh_polygons(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    const uint8 *sets = mesh_directory(model_data, bytes, 0x564, 8, MESH_SET_LIMIT, &poses->polygon_sets);
    const uint8 *faces = mesh_directory(model_data, bytes, 0x56C, 28, MESH_FACE_LIMIT, &poses->face_count);
    for (uint32 i = 0; i < poses->polygon_sets; ++i)
    {
        MESH_POLYGONS *set = &poses->polygons[i];
        set->faces = poses->faces + mesh_range(sets + i * 8, 28, poses->face_count, &set->count);
    }
    for (uint32 i = 0; i < poses->face_count; ++i)
    {
        MESH_FACE *face = &poses->faces[i];
        const uint8 *face_desc = faces + i * 28;
        memcpy(face->color, face_desc, 12);
        memcpy(face->uv_attr, face_desc + 12, 8);
        memcpy(&face->uv, face_desc + 20, 2);
        for (uint32 j = 0; j < 3; ++j)
        {
            face->offset[j] = face_desc[22 + j * 2];
            face->grp[j] = face_desc[23 + j * 2];
        }
    }
}

void decode_mesh_vertices(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    const uint8 *sets = mesh_directory(model_data, bytes, 0x574, 8, MESH_SET_LIMIT, &poses->vertex_sets);
    mesh_directory(model_data, bytes, 0x57C, 8, MESH_GROUP_LIMIT, &poses->grp_count);
    for (uint32 i = 0; i < poses->vertex_sets; ++i)
    {
        MESH_VERTICES *set = &poses->vertices[i];
        set->grps = poses->grps + mesh_range(sets + i * 8, 8, poses->grp_count, &set->count);
    }
}

void decode_mesh_groups(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes)
{
    const uint8 *grps = mesh_directory(model_data, bytes, 0x57C, 8, MESH_GROUP_LIMIT, &poses->grp_count);
    const uint8 *points = mesh_directory(model_data, bytes, 0x584, 8, MESH_POINT_LIMIT, &poses->point_count);
    for (uint32 i = 0; i < poses->grp_count; ++i)
    {
        MESH_GROUP *grp = &poses->grps[i];
        const uint8 *grp_desc = grps + i * 8;
        uint32 offset;
        memcpy(&offset, grp_desc, 4);
        if (offset == 0xFFFFFFFF)
        {
            memcpy(&grp->count, grp_desc + 4, 4);
            if (grp->count)
                runtime_error("Missing skeletal mesh points", i);
            grp->points = NULL;
        }
        else
        {
            grp->points = poses->points + mesh_range(grp_desc, 8, poses->point_count, &grp->count);
        }
    }
    for (uint32 i = 0; i < poses->point_count; ++i)
    {
        memcpy(&poses->points[i].xy, points + 8 * i, 4);
        memcpy(&poses->points[i].z_pad, points + 8 * i + 4, 4);
    }
}

/* f2 can switch controls after the enemy has spawned */
void update_aim_scale(ACTOR_SLOT *actor)
{
    uint32 scale = 1 + classic_controls();
    if (!actor->aim_scale || actor->aim_scale == scale)
        return;
    for (uint32 i = 0; i < actor->shape_count; ++i)
    {
        ACTOR_SHAPE *shape = &actor->shapes[i];
        const ACTOR_SHAPE *base = &shape->model_instance->material->shapes[i];
        /* preserve temporary animation overrides and the original squared threshold */
        if (shape->radius == base->radius * actor->aim_scale || shape->radius == shape->default_radius)
        {
            shape->radius = base->radius * scale;
            shape->radius_sq = base->radius_sq * scale;
        }
        shape->default_radius = base->default_radius * scale;
    }
    actor->aim_scale = scale;
}

uint32 initialize_scene_model(MODEL_INSTANCE *playback, SCENE_MATERIAL *material, uint32 flags, uint32 object, uint32 multiplayer)
{
    uint32 bytes = 0, count, packed_root, idx;
    playback->tint = 128;
    playback->allocation = 0;
    playback->pool_slot = NULL;
    playback->blend = 0;
    playback->flags = flags;
    playback->material = material;
    if (!(flags & 1) && material->claimed)
    {
        for (uint32 pass = 0; pass < 2; ++pass)
        {
            if (material->faces[pass])
                bytes += material->faces[pass]->count * 16 + 20;
        }
        if (material->untextured)
            bytes += 8 + material->untextured->count * 4;
    }
    if (!(flags & 2))
        bytes += material->vertex_count * 8;
    if (!(flags & 0x40))
        bytes += material->vertex_count * 8;
    if (!(flags & 0x100))
        bytes += material->vertex_count * 4;
    if (!(flags & 4))
        bytes += material->secondary_vertex_count * 8;
    if (!(flags & 16))
        bytes += 4096;
    if ((multiplayer ? multiplayer_find_material(0x42A7A5EF) : level_find_material(0x42A7A5EF)) >= 0)
        bytes += material->shape_count * 176;
    if (material->clips)
        bytes += material->clips->entries[0]->joint_count * 24;
    else
    {
        playback->clips = NULL;
        playback->clip_count = 0;
        playback->joint_count = 0;
        playback->mesh_polygons = NULL;
        playback->skeleton = NULL;
        playback->cur_pose = NULL;
        playback->mesh_vertices = NULL;
    }
    if ((sint32)bytes > 0)
    {
        if (material->kind == 0x1402 || material->kind == 0x1405)
        {
            if (multiplayer)
                return 0;
            playback->pool_slot = level_acquire_model_storage();
            if (!playback->pool_slot)
                return 0;
        }
        else
        {
            playback->allocation = game_heap_allocate(bytes);
            if (!playback->allocation)
                return 0;
        }
    }
    if (material->clips)
    {
        playback->clips = material->clips;
        const MODEL_CLIP *initial_clip = playback->clips->entries[0];
        playback->clip_count = playback->clips->count;
        playback->joint_count = initial_clip->joint_count;
        playback->mesh_polygons = material->mesh_polygons;
        playback->mesh_vertices = material->mesh_vertices;
        count = playback->joint_count * 8;
        playback->skeleton = material->skeleton;
        memcpy(playback->prev_pose, initial_clip->frames->samples, count);
        memcpy(playback->next_pose, initial_clip->frames->samples, count);
        playback->cur_pose = NULL;
        packed_root = initial_clip->frames->root;
        playback->root.wrap.x = (uint16)((sint32)(packed_root << 22) >> 22);
        playback->root.wrap.y = (uint16)((sint32)(packed_root << 11) >> 21);
        playback->root.wrap.z = (uint16)((sint32)(packed_root << 1) >> 22);
        playback->prev_root = playback->root;
    }
    if (!(flags & 1) && material->claimed)
    {
        playback->private_indices = material->untextured != NULL;
        if (playback->private_indices)
            playback->indices = *material->untextured;
    }
    else
    {
        playback->private_indices = 0;
        if (!material->claimed)
        {
            material->claimed = 1;
            playback->flags |= 8;
        }
    }
    playback->blend_clip = playback->blend_frame = 0xFFFFFFFF;
    playback->clip = (uint16)0xFFFF;
    playback->frame = (uint16)0;
    playback->owner_handle = 0;
    playback->parent = NULL;
    if (object)
    {
        ACTOR_SLOT *actor = registered_actor_slot(object);
        actor->col_height = material->col_height;
        memcpy(actor->scale.axis, material->scale.axis, sizeof(material->scale.axis));
        actor->shape_count = material->shape_count;
        actor->aim_scale = (flags & 0x200) != 0;
        idx = 0;
        count = material->shape_count;
        if (count)
            do
            {
                ACTOR_SHAPE *shape = &actor->shapes[idx];
                const ACTOR_SHAPE *src_shape = &material->shapes[idx];
                shape->mask = src_shape->mask;
                shape->kind = src_shape->default_kind;
                shape->default_kind = src_shape->default_kind;
                shape->first_vertex = src_shape->first_vertex;
                shape->second_vertex = src_shape->second_vertex;
                shape->radius = src_shape->radius;
                shape->default_radius = src_shape->default_radius;
                shape->radius_sq = src_shape->radius_sq;
                shape->damage = src_shape->damage;
                shape->default_damage = src_shape->default_damage;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    shape->offset.bits[axis] = src_shape->offset.bits[axis];
                }
                shape->model_instance = playback;
                shape->effect_playback.present = 0;
                ++idx;
            } while (idx < count);
        update_aim_scale(actor);
    }
    else if (multiplayer)
    {
        if (material->identity == 0xB94537A4 || material->identity == 0x96FE167F)
        {
            ACTOR_SHAPE *body = material->shapes;
            for (idx = 0; idx < ACTOR_SHAPE_LIMIT; ++idx)
            {
                body[idx].model_instance = playback;
            }
        }
    }
    return 1;
}

uint32 decode_desc_list(uint32 *values, uint32 capacity, const uint8 *bsd, uint32 bytes, uint32 field)
{
    uint32 offset, count;
    if (bytes < 4 || field > bytes - 4)
        runtime_error("Missing descriptor list", field);
    memcpy(&offset, bsd + field, 4);
    if (!offset)
        return 0;
    if (offset > bytes - 4)
        runtime_error("Invalid descriptor list offset", offset);
    memcpy(&count, bsd + offset, 4);
    if (!count || count > capacity || count > (bytes - offset - 4) / 4)
        runtime_error("Invalid descriptor list length", count);
    memcpy(values, bsd + offset + 4, count * 4);
    return count;
}

SCENE_DESCRIPTOR *scene_desc(uint32 idx)
{
    if (idx >= level_scene.desc_count)
        runtime_error("Invalid scene descriptor", idx);
    return &level_scene.descs[idx];
}

SCENE_DESCRIPTOR *script_desc(uint32 id)
{
    return id ? scene_desc(id - 1) : NULL;
}

uint32 script_desc_id(const SCENE_DESCRIPTOR *desc)
{
    return desc ? (uint32)(desc - level_scene.descs) + 1 : 0;
}

static VERTEX_ANIMATION *decode_vertex_anim(const uint8 *bsd, uint32 bytes, uint32 offset)
{
    if (!offset)
        return NULL;
    if (offset > bytes || bytes - offset < 0x58)
        runtime_error("Invalid vertex animation", offset);
    VERTEX_ANIMATION *anim = calloc(1, sizeof(*anim));
    if (!anim)
        runtime_error("Vertex animation allocation", offset);
    const uint8 *header = bsd + offset;
    memcpy(&anim->count, header, 2);
    memcpy(&anim->point_count, header + 4, 2);
    memcpy(anim->depth_scale, header + 8, 8);
    memcpy(anim->bounds, header + 16, 8);
    memcpy(anim->corners, header + 24, 64);
    offset += 0x58;
    if (anim->point_count > MODEL_POINT_LIMIT || anim->count > (bytes - offset) / 8)
        runtime_error("Invalid vertex animation size", offset);
    if (!anim->count)
        return anim;
    anim->clips = calloc(anim->count, sizeof(*anim->clips));
    if (!anim->clips)
        runtime_error("Vertex clip allocation", offset);
    for (uint32 i = 0; i < anim->count; ++i)
    {
        VERTEX_CLIP *clip = &anim->clips[i];
        if (bytes - offset < 8)
            runtime_error("Truncated vertex clip", i);
        const uint8 *clip_bytes = bsd + offset;
        uint32 next;
        memcpy(&next, clip_bytes, 4);
        memcpy(&clip->count, clip_bytes + 4, 2);
        uint32 end = 8 + clip->count * 24;
        if (end > bytes - offset || i + 1 < anim->count && (next < end || next > bytes - offset))
            runtime_error("Truncated vertex frames", i);
        if (clip->count)
        {
            clip->frames = calloc(clip->count, sizeof(*clip->frames));
            if (!clip->frames)
                runtime_error("Vertex frame allocation", i);
        }
        for (uint32 j = 0; j < clip->count; ++j)
        {
            VERTEX_FRAME *frame = &clip->frames[j];
            const uint8 *sample = clip_bytes + 8 + 24 * j;
            memcpy(&frame->flags, sample, 2);
            memcpy(&frame->offset, sample + 2, 2);
            memcpy(&frame->root, sample + 4, 4);
            memcpy(frame->angles.axis, sample + 16, 6);
            if (frame->offset != 0xFFFF)
                frame->offset = (uint16)(frame->offset - end / 4);
        }
        if (i + 1 < anim->count)
            offset += next;
    }
    return anim;
}

static void decode_model_clip_set(SCENE_MATERIAL *entry, SCENE_POSES *poses, const uint8 *bsd, uint32 bytes, uint32 start)
{
    entry->clips = NULL;
    if (start == 0xFFFFFFFF)
        return;
    if (start > bytes - 4)
        runtime_error("Truncated clip set", start);
    MODEL_CLIP_SET *set = &entry->clip_storage;
    memcpy(&set->count, bsd + start, 2);
    if (!set->count || set->count > MODEL_CLIP_SLOTS || set->count > (bytes - start - 4) / 4)
        runtime_error("Invalid clip set size", set->count);
    for (uint32 i = 0; i < set->count; ++i)
    {
        uint32 offset;
        memcpy(&offset, bsd + start + 4 + 4 * i, 4);
        if (offset == 0xFFFFFFFF)
            set->entries[i] = NULL;
        else
        {
            if (offset % 8 || offset / 8 >= poses->clip_count)
                runtime_error("Invalid clip slot", i);
            set->entries[i] = &poses->clips[offset / 8];
        }
    }
    const MODEL_CLIP *first_clip = set->entries[0];
    if (!first_clip || !first_clip->frame_count || !first_clip->frames->samples || first_clip->joint_count > MODEL_JOINT_LIMIT)
        runtime_error("Invalid initial joint copy", start);
    uint32 samples;
    memcpy(&samples, bsd + 0x554, 4);
    uint32 word = (uint32)(first_clip->frames->samples - poses->samples);
    uint32 len = first_clip->joint_count * 8;
    if (len / 4 > MODEL_SAMPLE_WORDS - word || samples > bytes || word * 4 > bytes - samples || len > bytes - samples - word * 4)
        runtime_error("Truncated initial rotations", start);
    memcpy(poses->samples + word, bsd + samples + word * 4, len);
    entry->clips = set;
}

void decode_model_geometry(SCENE_MATERIAL *entry, const uint8 *bsd, uint32 bytes, uint32 i)
{
    if (bytes < 0x5A8 || i >= (bytes - 0x5A8) / 256)
        runtime_error("Invalid model index", i);
    const uint8 *material_bytes = bsd + 0x5A8 + i * 256;
    memcpy(&entry->identity, material_bytes, 4);
    memcpy(entry->depth_scale, material_bytes + 60, 8);
    memcpy(&entry->claimed, material_bytes + 0x1C, 4);
    memcpy(entry->corners, material_bytes + 0x44, sizeof(entry->corners));
    memcpy(&entry->vertex_count, material_bytes + 0x8C, 2);
    memcpy(&entry->secondary_vertex_count, material_bytes + 0x8E, 2);
    uint32 points, secondary, colors, indices, unsupported;
    memcpy(&points, material_bytes + 0x88, 4);
    memcpy(&secondary, material_bytes + 0x90, 4);
    memcpy(&colors, material_bytes + 0xC4, 4);
    memcpy(&indices, material_bytes + 0x30, 4);
    for (uint32 j = 0x10; j <= 0x18; j += 4)
    {
        memcpy(&unsupported, material_bytes + j, 4);
        if (unsupported)
            runtime_error("Unsupported vertex layout", i);
    }
    for (uint32 j = 0x20; j <= 0x28; j += 4)
    {
        memcpy(&unsupported, material_bytes + j, 4);
        if (unsupported)
            runtime_error("Unsupported model pass", i);
    }
    if (entry->vertex_count > MODEL_POINT_LIMIT || entry->secondary_vertex_count > MODEL_SECONDARY_LIMIT)
        runtime_error("Invalid model point count", i);
    entry->points = entry->point_storage;
    entry->secondary = entry->secondary_storage;
    entry->colors = NULL;
    if (entry->vertex_count)
    {
        if (!points || points > bytes || entry->vertex_count > (bytes - points) / 8 || !colors || colors > bytes || entry->vertex_count > (bytes - colors) / 4)
            runtime_error("Truncated model vertices", i);
        memcpy(entry->point_storage, bsd + points, entry->vertex_count * 8);
        memcpy(entry->color_storage, bsd + colors, entry->vertex_count * 4);
        entry->colors = entry->color_storage;
    }
    if (entry->secondary_vertex_count)
    {
        if (!secondary || secondary > bytes || entry->secondary_vertex_count > (bytes - secondary) / 8)
            runtime_error("Truncated secondary vertices", i);
        memcpy(entry->secondary_storage, bsd + secondary, entry->secondary_vertex_count * 8);
    }
    entry->untextured = NULL;
    if (indices)
    {
        if (indices > bytes - 4)
            runtime_error("Invalid triangle offset", i);
        MODEL_INDEX_LIST *list = &entry->idx_storage;
        memcpy(&list->count, bsd + indices, 4);
        if (!list->count || list->count > MODEL_INDEX_LIMIT || list->count > (bytes - indices - 4) / 4)
            runtime_error("Invalid triangle count", i);
        memcpy(list->packed, bsd + indices + 4, list->count * 4);
        for (uint32 j = 0; j < list->count; ++j)
        {
            for (uint32 corner = 0; corner < 3; ++corner)
            {
                if ((list->packed[j] >> (10 * corner) & 1023) >= entry->vertex_count)
                    runtime_error("Invalid untextured triangle vertex", j);
            }
        }
        entry->untextured = list;
    }
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        uint32 offset;
        memcpy(&offset, material_bytes + 0x2C + 8 * pass, 4);
        entry->faces[pass] = NULL;
        if (!offset)
            continue;
        if (offset > bytes - 4)
            runtime_error("Invalid model face offset", offset);
        MODEL_FACE_LIST *list = &entry->face_storage[pass];
        memcpy(&list->count, bsd + offset, 4);
        if (!list->count || list->count > MODEL_FACE_LIMIT || list->count > (bytes - offset - 4) / 16)
            runtime_error("Invalid model face count", list->count);
        for (uint32 j = 0; j < list->count; ++j)
        {
            MODEL_FACE *face = &list->faces[j];
            const uint8 *encoded = bsd + offset + 4 + 16 * j;
            memcpy(face->uv_attr, encoded, 12);
            memcpy(&face->indices, encoded + 12, 4);
            for (uint32 corner = 0; corner < 3; ++corner)
            {
                if ((face->indices >> (10 * corner) & 1023) >= entry->vertex_count)
                    runtime_error("Invalid model face vertex", j);
            }
        }
        entry->faces[pass] = list;
    }
}

void decode_scene_materials(SCENE_MATERIAL *materials, uint32 count, const uint8 *bsd, uint32 bytes)
{
    if (bytes < 0x5A8 || count > (bytes - 0x5A8) / 256)
        runtime_error("Truncated model directory", count);
    if (level_scene.pose_file_count >= SCENE_POSE_FILES)
        runtime_error("Too many skeletal directories", level_scene.pose_file_count);
    SCENE_POSES *poses = &level_scene.poses[level_scene.pose_file_count++];
    memcpy(&poses->clip_count, bsd + 0x548, 4);
    memcpy(&poses->frame_count, bsd + 0x550, 4);
    if (poses->frame_count > MODEL_FRAME_LIMIT)
        runtime_error("Invalid skeletal frame count", poses->frame_count);
    if (active_module == 2)
    {
        multiplayer_decode_model_clips(poses, bsd, bytes);
        multiplayer_decode_model_frames(poses, bsd, bytes);
        multiplayer_decode_skeleton(poses, bsd, bytes);
        multiplayer_decode_mesh_polygons(poses, bsd, bytes);
        multiplayer_decode_mesh_vertices(poses, bsd, bytes);
        multiplayer_decode_mesh_groups(poses, bsd, bytes);
    }
    else
    {
        level_decode_model_clips(poses, bsd, bytes);
        level_decode_model_frames(poses, bsd, bytes);
        level_decode_skeleton(poses, bsd, bytes);
        level_decode_mesh_polygons(poses, bsd, bytes);
        level_decode_mesh_vertices(poses, bsd, bytes);
        level_decode_mesh_groups(poses, bsd, bytes);
    }
    for (uint32 i = 0; i < count; ++i)
    {
        SCENE_MATERIAL *entry = &materials[i];
        const uint8 *material_bytes = bsd + 0x5A8 + i * 256;
        uint32 shapes, src_offset, clip_set, skeleton;
        memcpy(&clip_set, material_bytes + 8, 4);
        decode_model_clip_set(entry, poses, bsd, bytes, clip_set);
        uint32 polygons, vertices;
        memcpy(&polygons, material_bytes + 0x38, 4);
        memcpy(&vertices, material_bytes + 0x84, 4);
        if (polygons != 0xFFFFFFFF && (polygons % 8 || polygons / 8 >= poses->polygon_sets))
            runtime_error("Invalid polygon set", i);
        if (vertices != 0xFFFFFFFF && (vertices % 8 || vertices / 8 >= poses->vertex_sets))
            runtime_error("Invalid vertex set", i);
        entry->mesh_polygons = polygons == 0xFFFFFFFF ? NULL : &poses->polygons[polygons / 8];
        entry->mesh_vertices = vertices == 0xFFFFFFFF ? NULL : &poses->vertices[vertices / 8];
        memcpy(&skeleton, material_bytes + 0x9C, 4);
        entry->skeleton = scene_joint(poses, skeleton);
        uint32 anim_offset;
        memcpy(&anim_offset, material_bytes + 4, 4);
        entry->owned_anim = decode_vertex_anim(bsd, bytes, anim_offset);
        entry->vertex_anim = entry->owned_anim;
        memcpy(&src_offset, material_bytes + 12, 4);
        memcpy(&entry->initial_anim, material_bytes + 0x94, 2);
        memcpy(&entry->condition_count, material_bytes + 0xB0, 4);
        if (entry->condition_count > ANIMATION_CONDITION_LIMIT)
            runtime_error("Invalid material condition count", entry->condition_count);
        entry->conditions = entry->condition_count ? entry->condition_storage : NULL;
        entry->anims = NULL;
        entry->anim_count = 0;
        if (src_offset)
        {
            if (src_offset > bytes || bytes - src_offset < 8)
                runtime_error("Truncated animation header", src_offset);
            const uint8 *src = bsd + src_offset;
            memcpy(&entry->anim_count, src, 2);
            memcpy(&entry->initial_anim, src + 4, 2);
            if (entry->anim_count > MODEL_ANIMATION_LIMIT || entry->anim_count > (bytes - src_offset - 8) / 16)
                runtime_error("Invalid animation count", entry->anim_count);
            entry->anims = entry->anim_storage;
            for (uint32 j = 0; j < entry->anim_count; ++j)
            {
                MODEL_ANIMATION *anim = &entry->anims[j];
                const uint8 *desc = src + 8 + 16 * j;
                uint32 offset;
                memcpy(&anim->mask, desc, 4);
                memcpy(&anim->threshold, desc + 4, 2);
                memcpy(&anim->len, desc + 10, 2);
                memcpy(&offset, desc + 12, 4);
                if (offset > bytes - src_offset || anim->len > (bytes - src_offset - offset) / 4)
                    runtime_error("Truncated animation commands", j);
                if (anim->len > SCENE_ANIMATION_WORDS - level_scene.anim_word_count)
                    runtime_error("Scene animation command limit", j);
                uint32 *commands = level_scene.anim_words + level_scene.anim_word_count;
                memcpy(commands, src + offset, anim->len * sizeof(*commands));
                anim->commands = commands;
                level_scene.anim_word_count += anim->len;
            }
        }
        decode_model_geometry(entry, bsd, bytes, i);
        memcpy(&entry->col_height, material_bytes + 0xA0, 4);
        memcpy(entry->scale.axis, material_bytes + 0xA4, sizeof(entry->scale.axis));
        memcpy(&entry->shape_count, material_bytes + 0xBE, 2);
        memcpy(&shapes, material_bytes + 0xC0, 4);
        memcpy(&entry->sound_bank, material_bytes + 0xC8, 2);
        memcpy(entry->anchor_bones, material_bytes + 0xD4, sizeof(entry->anchor_bones));
        memcpy(entry->anchor_offsets, material_bytes + 0xD8, sizeof(entry->anchor_offsets));
        memcpy(&entry->parent_identity, material_bytes + 0xE8, 4);
        memcpy(entry->variants, material_bytes + 0xEC, sizeof(entry->variants));
        memcpy(&entry->kind, material_bytes + 0xFC, 4);
        if (entry->shape_count > ACTOR_SHAPE_LIMIT || !shapes && entry->shape_count || shapes > bytes || entry->shape_count > (bytes - shapes) / 72)
            runtime_error("Invalid model shapes", entry->identity);
        entry->shapes = shapes ? entry->shape_storage : NULL;
        for (uint32 j = 0; j < entry->shape_count; ++j)
        {
            ACTOR_SHAPE *shape = &entry->shapes[j];
            const uint8 *src = bsd + shapes + j * 72;
            memcpy(&shape->contact, src, 4);
            memcpy(&shape->mask, src + 4, 4);
            memcpy(&shape->kind, src + 8, 4);
            memcpy(&shape->default_kind, src + 12, 4);
            memcpy(&shape->damage, src + 16, 4);
            memcpy(&shape->default_damage, src + 20, 4);
            uint32 unsupported;
            memcpy(&unsupported, src + 24, 4);
            if (unsupported)
                runtime_error("Unexpected model reference", i);
            shape->model_instance = NULL;
            memcpy(&shape->first_vertex, src + 28, 2);
            memcpy(&shape->second_vertex, src + 30, 2);
            memcpy(shape->center.axis, src + 32, sizeof(shape->center.axis));
            memcpy(&shape->default_radius, src + 48, 4);
            memcpy(&shape->radius, src + 52, 4);
            memcpy(&shape->radius_sq, src + 56, 4);
            memcpy(shape->offset.bits, src + 64, sizeof(shape->offset.bits));
            shape->effect_playback.present = 0;
        }
    }
}

static void decode_scene_lighting(SCENE_LIGHTING *lighting, const uint8 *bsd, uint32 bytes)
{
    uint32 row;
    if (bytes < 0x598)
        runtime_error("BSD lighting header", bytes);
    memcpy(&lighting->clear_override, bsd + 0xA0, 4);
    lighting->sky_r = bsd[0x58C];
    lighting->sky_b = bsd[0x58D];
    lighting->sky_g = bsd[0x58E];
    lighting->star_bias = bsd[0x58F];
    memcpy(&lighting->far_depth, bsd + 0x590, 4);
    memcpy(&lighting->moon_y, bsd + 0x594, 2);
    memcpy(&lighting->moon_z, bsd + 0x596, 2);
    memcpy(&lighting->fog_depth, bsd + 0xCC, 2);
    memcpy(lighting->background, bsd + 0xCE, 3);
    memcpy(&lighting->fog_override, bsd + 0xD4, 2);
    memcpy(&lighting->count, bsd + 0xD8, 4);
    if (lighting->count > 40)
        runtime_error("BSD color count", lighting->count);
    for (row = 0; row < 40; ++row)
    {
        const uint8 *entry = bsd + 0xDC + row * 20;
        SCENE_COLOR *color = &lighting->colors[row];
        uint32 offset;
        memcpy(&color->count, entry, 4);
        memcpy(&offset, entry + 4, 4);
        memcpy(&color->frame, entry + 8, 4);
        memcpy(&color->color, entry + 12, 4);
        color->remaining = 0;
        if (!color->count)
            continue;
        if (color->count > 81 || offset > bytes || color->count > (bytes - offset) / 4)
            runtime_error("BSD color frames", row);
        memcpy(color->frames, bsd + offset, color->count * 4);
    }
}

static void decode_script_directory(const uint8 *bsd, uint32 bytes)
{
    uint32 offset, i, j, section_end;
    script_handlers.active = 0;
    script_handlers.event_count = 0;
    script_handlers.program_count = 0;
    if (bytes < 0x5A4)
        runtime_error("Missing script directory", bytes);
    memcpy(&offset, bsd + 0x59C, 4);
    if (!offset)
        return;
    if (offset > bytes - 8)
        runtime_error("Invalid script header", offset);
    memcpy(&script_handlers.event_count, bsd + offset, 4);
    memcpy(&script_handlers.program_count, bsd + offset + 4, 4);
    if (script_handlers.event_count > 158 || script_handlers.program_count > 167 || script_handlers.program_count > (bytes - offset - 8) / 4)
        runtime_error("Invalid script directory size", offset);
    memcpy(&section_end, bsd + 0x5A0, 4);
    /* the seven split maps have no following routes and share the same script extent */
    if (!section_end)
        section_end = offset + 1444;
    if (section_end > bytes || section_end <= offset)
        runtime_error("Invalid script extent", section_end);
    for (i = 0; i < script_handlers.program_count; ++i)
    {
        SCRIPT_PROGRAM *program = &script_handlers.programs[i];
        uint32 start, next = 0, end, locals;
        memcpy(&start, bsd + offset + 8 + i * 4, 4);
        program->file_offset = 0;
        program->count = 0;
        if (!start)
            continue;
        if (start > bytes - offset - 4)
            runtime_error("Invalid script offset", i);
        start += offset;
        for (j = i + 1; j < script_handlers.program_count && !next; ++j)
        {
            memcpy(&next, bsd + offset + 8 + j * 4, 4);
        }
        if (next > section_end - offset)
            runtime_error("Invalid next script", i);
        end = next ? offset + next : section_end;
        if (start >= end || end - start > 1712)
            runtime_error("Invalid script span", i);
        program->file_offset = start;
        memcpy(&program->count, bsd + start, 4);
        if (program->count > 27 || program->count > (bytes - start - 4) / 4)
            runtime_error("Invalid script handler count", i);
        locals = 4 + 4 * program->count;
        program->first_instruction = locals + 4;
        if (program->first_instruction >= end - start)
            runtime_error("Empty script", i);
        memcpy(program->variables, bsd + start + locals, 4);
        program->len = end - start - program->first_instruction;
        memcpy(program->instructions, bsd + start + program->first_instruction, program->len);
        for (j = 0; j < program->count; ++j)
        {
            SCRIPT_EVENT *entry = &program->events[j];
            memcpy(&entry->event, bsd + start + 4 + j * 4, 2);
            memcpy(&entry->offset, bsd + start + 6 + j * 4, 2);
            if (entry->event >= script_handlers.event_count || entry->offset < program->first_instruction || entry->offset >= end - start)
                runtime_error("Invalid script event", j);
        }
    }
}

static void decode_trigger_events(TRIGGER_EVENTS *list, const uint8 *bsd, uint32 bytes, uint32 field)
{
    uint32 offset;
    memcpy(&offset, bsd + field, 4);
    if (!offset)
        return;
    if (offset > bytes - 4)
        runtime_error("Invalid trigger event offset", offset);
    memcpy(&list->count, bsd + offset, 4);
    if (!list->count || list->count > 4 || list->count > (bytes - offset - 4) / 4)
        runtime_error("Invalid trigger event count", list->count);
    memcpy(list->events, bsd + offset + 4, list->count * 4);
}

static void decode_scene_descriptors(const uint8 *bsd, uint32 bytes)
{
    uint32 directory, recs, base, i;
    level_scene.desc_count = 0;
    if (bytes < 0x540)
        runtime_error("Missing descriptor header", bytes);
    memcpy(&directory, bsd + 0x53C, 4);
    if (!directory)
        return;
    if (directory > bytes - 16)
        runtime_error("Invalid descriptor directory", directory);
    memcpy(&level_scene.desc_count, bsd + directory, 4);
    memcpy(&level_scene.unlinked_voice.flags, bsd + directory + 8, 4);
    if (level_scene.unlinked_voice.flags & 2)
        runtime_error("Invalid voice sentinel", directory);
    recs = directory + 16;
    if (level_scene.desc_count > 302 || level_scene.desc_count > (bytes - recs) / 8)
        runtime_error("Invalid descriptor count", level_scene.desc_count);
    base = recs + level_scene.desc_count * 8;
    for (i = 0; i < level_scene.desc_count; ++i)
    {
        SCENE_DESCRIPTOR *desc = &level_scene.descs[i];
        uint32 start, required;
        memcpy(&desc->flags, bsd + recs + 8 * i, 4);
        memcpy(&start, bsd + recs + 8 * i + 4, 4);
        if (start > bytes - base || bytes - base - start < 56)
            runtime_error("Invalid descriptor offset", i);
        start += base;
        memcpy(&desc->identity, bsd + start, 4);
        desc->placement = (SCENE_PLACEMENT){0};
        memcpy(&desc->placement.selector, bsd + start + 0x34, 2);
        if (desc->identity == 0x4D078F23)
        {
            memcpy(desc->requested_pair, bsd + start + 0x30, 4);
            memcpy(&desc->requested_last, bsd + start + 0x36, 2);
        }
        memcpy(desc->placement.pos.axis, bsd + start + 0x10, 8);
        memcpy(desc->placement.rot.axis, bsd + start + 0x18, 8);
        memcpy(&desc->placement.shape, bsd + start + 0x28, 2);
        memcpy(desc->placement.extents.axis, bsd + start + 0x2A, 6);
        memcpy(&desc->kind, bsd + start + 12, 4);
        desc->trigger_program = 0xFFFFFFFF;
        desc->actor_program = 0xFFFFFFFF;
        desc->category_count = 0;
        desc->model_count = 0;
        desc->extra_count = 0;
        desc->messages = (TRIGGER_MESSAGES){0};
        if (!desc->kind)
            continue;
        required = desc->kind == 3 ? 124 : (desc->kind == 2 || desc->kind == 4 || desc->kind == 6) ? 104 : 88;
        if (required > bytes - start)
            runtime_error("Truncated descriptor", i);
        memcpy(&desc->placement.flags, bsd + start + 0x30, 4);
        SCENE_PLACEMENT *placement = &desc->placement;
        memcpy(&placement->pickup_parameter, bsd + start + 0x36, 2);
        if (desc->kind == 5 || desc->kind == 6)
        {
            uint32 field = desc->kind == 5 ? 0x58 : 0x6C;
            if (bytes - start < field + 4)
                runtime_error("Truncated script reference", i);
            memcpy(&desc->script_reference, bsd + start + field, 4);
        }
        if (desc->kind == 2 || desc->kind == 4 || desc->kind == 6)
        {
            memcpy(&placement->visibility_flags, bsd + start + 0x58, 4);
        }
        if (desc->kind == 2 || desc->kind == 6 || desc->kind == 3)
        {
            uint32 part = desc->kind == 3;
            uint32 drop = part ? 0x7C : 0x68;
            if (bytes - start < drop + 4)
                runtime_error("Truncated model settings", i);
            memcpy(&placement->duration, bsd + start + (part ? 0x68 : 0x5E), 2);
            placement->initial_health = bsd[start + (part ? 0x61 : 0x5C)];
            placement->drop_amount = bsd[start + (part ? 0x62 : 0x5D)];
            memcpy(&placement->drop_identity, bsd + start + drop, 4);
        }
        if (desc->kind == 3)
        {
            SCENE_COMBAT *combat = &desc->combat;
            memcpy(&combat->script_flags, bsd + start + 0x58, 2);
            combat->script_options[0] = bsd[start + 0x5A];
            combat->script_options[1] = bsd[start + 0x5D];
            combat->script_options[2] = bsd[start + 0x5F];
            combat->script_options[3] = bsd[start + 0x60];
            combat->percent_class = bsd[start + 0x5B];
            combat->threshold_class = bsd[start + 0x5C];
            combat->behavior_class = bsd[start + 0x5E];
            combat->spread = bsd[start + 0x63];
            combat->bullet_damage = bsd[start + 0x64];
            combat->script_attribute_38 = bsd[start + 0x65];
            combat->script_attribute_11 = bsd[start + 0x66];
            memcpy(&combat->angle_degrees, bsd + start + 0x6A, 2);
            memcpy(&combat->primary_range, bsd + start + 0x6C, 2);
            memcpy(&combat->script_link, bsd + start + 0x6E, 2);
            memcpy(&combat->range, bsd + start + 0x70, 2);
        }
        if (desc->kind == 4)
        {
            placement->amount = bsd[start + 0x5C];
            memcpy(&placement->duration, bsd + start + 0x5E, 2);
        }
        if (active_module == 1)
            level_decode_spawn_lists(desc, bsd + start, bytes - start);
        else
            multiplayer_decode_spawn_lists(desc, bsd + start, bytes - start);
        decode_trigger_events(&desc->messages.player_enter, bsd + start, bytes - start, 0x38);
        decode_trigger_events(&desc->messages.player_exit, bsd + start, bytes - start, 0x3C);
        decode_trigger_events(&desc->messages.actor_enter, bsd + start, bytes - start, 0x40);
        decode_trigger_events(&desc->messages.actor_exit, bsd + start, bytes - start, 0x44);
        decode_trigger_events(&desc->messages.active, bsd + start, bytes - start, 0x4C);
        memcpy(desc->variables, bsd + start + 0x20, 4);
        memcpy(&desc->trigger_program, bsd + start + 0x54, 4);
        if (required > 88)
            memcpy(&desc->actor_program, bsd + start + required - 4, 4);
    }
}

static void decode_scene_points(const uint8 *bsd, uint32 bytes)
{
    uint32 offset, i;
    if (bytes < 0x544)
        runtime_error("Missing point table", bytes);
    memcpy(&offset, bsd + 0x540, 4);
    level_scene.point_count = 0;
    if (!offset)
        return;
    if (offset > bytes - 8)
        runtime_error("Invalid point table", offset);
    memcpy(&level_scene.point_count, bsd + offset, 4);
    offset += 8;
    if (level_scene.point_count > 83 || level_scene.point_count > (bytes - offset) / 52)
        runtime_error("Invalid scene point count", level_scene.point_count);
    for (i = 0; i < level_scene.point_count; ++i, offset += 52)
    {
        SCENE_POINT *point = &level_scene.points[i];
        const uint8 *src = bsd + offset;
        memcpy(point->properties, src, 20);
        memcpy(&point->pos, src + 0x14, 8);
        memcpy(&point->yaw, src + 0x1E, 2);
        memcpy(&point->dir, src + 0x24, 8);
        memcpy(&point->link, src + 0x2C, 4);
        memcpy(&point->actor_handle, src + 0x30, 4);
    }
}

static void decode_scene_routes(const uint8 *bsd, uint32 bytes)
{
    SCENE_ROUTES *routes = &level_scene.routes;
    uint32 offset, used = 0, i, j;
    if (bytes < 0x5A4)
        runtime_error("Truncated route header", bytes);
    memcpy(&offset, bsd + 0x5A0, 4);
    routes->present = offset != 0;
    routes->count = 0;
    if (!offset)
        return;
    if (offset > bytes - 2 || bsd[offset] > 29)
        runtime_error("Invalid route table", offset);
    routes->count = bsd[offset];
    offset += 2;
    for (i = 0; i < routes->count; ++i)
    {
        ACTOR_ROUTE *route = &routes->entries[i];
        if (bytes - offset < 6)
            runtime_error("Truncated route", i);
        route->count = bsd[offset];
        if (route->count < 2 || route->count > 26 || used + route->count > 161 || (uint32)route->count > (bytes - offset - 6) / 20)
            runtime_error("Invalid route length", i);
        offset += 2;
        route->points = routes->points + used;
        for (j = 0; j < (uint32)route->count; ++j)
        {
            ROUTE_POINT *point = &routes->points[used++];
            memcpy(&point->x, bsd + offset, 2);
            memcpy(&point->y, bsd + offset + 2, 2);
            memcpy(&point->z, bsd + offset + 4, 2);
            offset += 20;
        }
        memcpy(&route->id, bsd + offset, 2);
        offset += 4;
    }
}

static void decode_trigger_lists(const uint8 *bsd, uint32 bytes)
{
    TRIGGER_TABLE *table = &level_scene.triggers;
    uint32 offset, descs, limit, last, i;
    if (bytes < 0x59C)
        runtime_error("Truncated scene header", bytes);
    memcpy(&offset, bsd + 0x598, 4);
    table->present = offset != 0;
    table->count = 0;
    if (!offset)
        return;
    if (offset > bytes - 4)
        runtime_error("Missing trigger list header", offset);
    memcpy(&last, bsd + offset, 4);
    if (last == 0xFFFFFFFF)
        return;
    memcpy(&descs, bsd + 0x53C, 4);
    if (last >= 279 || !descs || descs > bytes - 4)
        runtime_error("Invalid scene trigger table", last);
    memcpy(&limit, bsd + descs, 4);
    table->count = last + 1;
    offset += 4;
    for (i = 0; i < table->count; ++i)
    {
        TRIGGER_LIST *row = &table->lists[i];
        if (bytes - offset < 2)
            runtime_error("Missing trigger count", i);
        row->count = 255 - bsd[offset];
        offset += 2;
        if (row->count > 34 || row->count > (bytes - offset) / 2)
            runtime_error("Truncated trigger list", i);
        for (uint32 j = 0; j < row->count; ++j)
        {
            memcpy(&row->indices[j], bsd + offset, 2);
            offset += 2;
            if (row->indices[j] < 0 || (uint32)row->indices[j] >= limit)
                runtime_error("Invalid trigger descriptor", i);
        }
    }
}

static uint32 read_scene_file(const char *name, uint32 *count_out, uint32 image)
{
    FILE *file;
    uint8 *payload;
    uint32 header[512], asset, sel, bytes, logical_size;
    size_t received;
    long file_bytes;
    file = open_host_asset(name);
    if (!file)
        return 0;
    if (fseek(file, 0, SEEK_END) || (file_bytes = ftell(file)) < 0 || (uint64)file_bytes < sizeof(header) || (uint64)file_bytes > 0xFFFFFFFF || fseek(file, 0, SEEK_SET))
    {
        fclose(file);
        return 0;
    }
    logical_size = (uint32)file_bytes;
    if (xport_fread(header, 1, sizeof(header), file) != sizeof(header) || ferror(file))
    {
        fclose(file);
        return 0;
    }
    if ((sint32)header[0] >= 512)
    {
        fclose(file);
        return 0;
    }
    asset = image ? multiplayer_choose_bsd_variant(header, count_out) : level_choose_bsd_variant(header, count_out);
    if (!asset)
    {
        fclose(file);
        return 0;
    }
    sel = *count_out;
    bytes = header[sel] & ~2047;
    if (bytes > logical_size - sizeof(header))
        bytes = logical_size - sizeof(header);
    payload = malloc(bytes);
    if (!payload)
    {
        fclose(file);
        game_heap_release(asset);
        return 0;
    }
    received = xport_fread(payload, 1, bytes, file);
    if (received != bytes || ferror(file))
    {
        free(payload);
        fclose(file);
        game_heap_release(asset);
        return 0;
    }
    if (fclose(file))
    {
        free(payload);
        game_heap_release(asset);
        return 0;
    }
    if (bytes < 0x571 || !memchr(payload, 0, sizeof(compartments.prefix)))
        runtime_error("Invalid compartment header", bytes);
    level_scene.fallback_voice_bank = payload[0x570];
    memcpy(compartments.prefix, payload, sizeof(compartments.prefix));
    memcpy(&compartments.file_count, payload + 0x80, 4);
    memcpy(&compartments.slot_count, payload + 0x84, 4);
    memcpy(&compartments.first_file, payload + 0x88, 4);
    memcpy(&compartments.packet_bytes, payload + 0x98, 4);
    if (compartments.slot_count > 4)
        runtime_error("Invalid compartment count", compartments.slot_count);
    if (sel >= SCENE_MATERIAL_LIMIT)
        runtime_error("Primary material count", sel);
    release_vertex_animations();
    level_scene.anim_word_count = 0;
    level_scene.depth_parent = NULL;
    level_scene.pose_file_count = 0;
    decode_scene_materials(level_scene.materials, sel + 1, payload, bytes);
    decode_scene_lighting(&level_scene.lighting, payload, bytes);
    decode_trigger_lists(payload, bytes);
    decode_scene_routes(payload, bytes);
    decode_scene_points(payload, bytes);
    decode_scene_descriptors(payload, bytes);
    decode_script_directory(payload, bytes);
    free(payload);
    return asset;
}

uint32 load_scene_file(uint32 image, const char *path, uint32 path_bytes, uint32 *sel)
{
    char name[128];
    if (image > 1 || active_module != image + 1)
        runtime_error("BSD path belongs to a different overlay", image);
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) || memchr(path, 0, path_bytes) != path + path_bytes - 1)
        runtime_error("Invalid bounded native BSD path", image);
    if (!sel)
        runtime_error("Invalid native BSD selection output", image);
    *sel = 0;
    asset_name_host(path, name);
    return read_scene_file(name, sel, image);
}

SCENE_POINT *scene_point(uint32 idx)
{
    if (idx >= level_scene.point_count)
        runtime_error("Invalid scene point", idx);
    return &level_scene.points[idx];
}
