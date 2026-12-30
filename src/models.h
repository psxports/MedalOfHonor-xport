#ifndef MOH_MODELS_H
#define MOH_MODELS_H

#include "psx.h"
#include "animation.h"
#include "callbacks.h"
#include "game_types.h"

typedef struct
{
    uint32 count;
    uint32 events[4];
} TRIGGER_EVENTS;

typedef struct
{
    TRIGGER_EVENTS player_enter, player_exit, actor_enter, actor_exit, active;
} TRIGGER_MESSAGES;

typedef struct
{
    SHORT_AXES4 pos, rot;
    uint32 flags, visibility_flags;
    sint16 selector, pickup_parameter, duration;
    sint16 shape;
    SHORT_AXES extents;
    uint32 drop_identity;
    uint8 amount, initial_health, drop_amount;
} SCENE_PLACEMENT;

typedef struct
{
    sint16 angle_degrees, primary_range, script_link, range;
    uint16 script_flags;
    uint8 script_options[4];
    uint8 spread, bullet_damage;
    uint8 percent_class, threshold_class, behavior_class;
    uint8 script_attribute_38, script_attribute_11;
} SCENE_COMBAT;

typedef struct
{
    SCENE_COMBAT combat;
    SCENE_PLACEMENT placement;
    uint32 identity;
    sint16 requested_pair[2], requested_last;
    uint32 category_count, categories[15];
    uint32 extra_count, extra_entry, script_reference;
    uint32 model_count, models[4];
    TRIGGER_MESSAGES messages;
    uint32 flags, kind, trigger_program, actor_program;
    uint8 variables[4];
} SCENE_DESCRIPTOR;

typedef struct
{
    union
    {
        uint16 axis[4];

        struct
        {
            sint16 x, y, z, w;
        };

        struct
        {
            uint16 x, y, z, w;
        } wrap;
    };
} MODEL_ROOT;

enum
{
    MESH_SET_LIMIT = 8,
    MESH_FACE_LIMIT = 2320,
    MESH_GROUP_LIMIT = 189,
    MESH_POINT_LIMIT = 1230
};

typedef struct
{
    uint32 color[3], uv_attr[2];
    uint16 uv;
    uint8 grp[3], offset[3];
} MESH_FACE;

typedef struct
{
    uint32 xy, z_pad;
} MESH_POINT;

typedef struct
{
    const MESH_POINT *points;
    uint32 count;
} MESH_GROUP;

typedef struct
{
    const MESH_GROUP *grps;
    uint32 count;
} MESH_VERTICES;

typedef struct
{
    const MESH_FACE *faces;
    uint32 count;
} MESH_POLYGONS;

typedef struct MODEL_JOINT
{
    uint16 idx;
    SHORT_AXES translation;
    const struct MODEL_JOINT *child, *sibling;
} MODEL_JOINT;

enum
{
    MODEL_JOINT_LIMIT = 32,
    SCENE_JOINT_LIMIT = 158,
    MODEL_SAMPLE_WORDS = 79416
};

struct MODEL_ROTATION
{
    union
    {
        sint16 axis[4];

        struct
        {
            sint16 x, y, z, w;
        };
    };
};

enum
{
    SCENE_POSE_FILES = 8,
    MODEL_FRAME_LIMIT = 7113,
    MODEL_CLIP_LIMIT = 246,
    MODEL_CLIP_SLOTS = 335
};

typedef struct
{
    uint32 motion, root;
    const uint32 *samples;
    SHORT_AXES angles;
    uint8 offsets, joint_count;
} MODEL_FRAME;

typedef struct
{
    const MODEL_FRAME *frames;
    uint32 available;
    uint8 frame_count, joint_count, variant;
} MODEL_CLIP;

typedef struct
{
    uint16 count;
    const MODEL_CLIP *entries[MODEL_CLIP_SLOTS];
} MODEL_CLIP_SET;

typedef struct
{
    MESH_POLYGONS polygons[MESH_SET_LIMIT];
    MESH_VERTICES vertices[MESH_SET_LIMIT];
    MESH_GROUP grps[MESH_GROUP_LIMIT];
    MESH_FACE faces[MESH_FACE_LIMIT];
    MESH_POINT points[MESH_POINT_LIMIT];
    uint32 polygon_sets, vertex_sets, face_count, grp_count, point_count;
    MODEL_JOINT joints[SCENE_JOINT_LIMIT];
    uint32 joint_count;
    uint32 samples[MODEL_SAMPLE_WORDS];
    MODEL_FRAME frames[MODEL_FRAME_LIMIT];
    MODEL_CLIP clips[MODEL_CLIP_LIMIT];
    uint32 frame_count, clip_count;
} SCENE_POSES;

enum
{
    MODEL_POINT_LIMIT = 332,
    MODEL_SECONDARY_LIMIT = 34,
    MODEL_INDEX_LIMIT = 48
};

typedef struct MODEL_POINT
{
    union
    {
        sint16 axis[4];

        struct
        {
            sint16 x, y, z, w;
        };
    };
} MODEL_POINT;

typedef struct MODEL_INDEX_LIST
{
    uint32 count, packed[MODEL_INDEX_LIMIT];
} MODEL_INDEX_LIST;

struct MODEL_INSTANCE
{
    MODEL_POINT prev_points[MODEL_POINT_LIMIT];
    MODEL_INDEX_LIST indices;
    uint32 private_indices, blend_clip, blend_frame;
    uint32 owner_handle;
    uint8 present;
    struct MODEL_INSTANCE *parent;
    struct SCENE_MATERIAL *material;
    struct LEVEL_POOL_SLOT *pool_slot;
    uint32 allocation, flags;
    const MODEL_CLIP_SET *clips;
    MODEL_ROOT root, prev_root;
    uint32 blend, tint, depth_shift;
    sint16 min_depth;
    uint16 max_depth_flags;
    MODEL_ROTATION prev_pose[MODEL_JOINT_LIMIT], next_pose[MODEL_JOINT_LIMIT];
    MODEL_ROTATION *cur_pose;
    const MODEL_JOINT *skeleton;
    SHORT_AXES joint_pos[MODEL_JOINT_LIMIT];
    uint16 clip_count, joint_count;
    const MESH_POLYGONS *mesh_polygons;
    const MESH_VERTICES *mesh_vertices;
    uint16 clip, frame, prev_frame, cached_clip, cached_frame;
    uint16 transition, override_frame;
};

enum
{
    MODEL_ANIMATION_LIMIT = 317
};

struct MODEL_ANIMATION
{
    const uint32 *commands;
    uint32 mask;
    uint16 threshold, len;
};

enum
{
    ACTOR_SHAPE_LIMIT = 17
};

typedef struct ACTOR_SHAPE
{
    uint32 effect_reservation;
    MODEL_INSTANCE effect_playback;
    uint32 contact;
    uint32 mask, kind, default_kind, damage, default_damage;
    AXIS_VECTOR center;
    const MODEL_INSTANCE *model_instance;
    uint32 default_radius, radius, radius_sq;
    uint16 first_vertex, second_vertex;
    SHORT_AXES4 offset;
} ACTOR_SHAPE;

enum
{
    MODEL_FACE_LIMIT = 368
};

typedef struct MODEL_FACE
{
    uint32 uv_attr[3], indices;
} MODEL_FACE;

typedef struct MODEL_FACE_LIST
{
    uint32 count;
    MODEL_FACE faces[MODEL_FACE_LIMIT];
} MODEL_FACE_LIST;

struct VERTEX_FRAME
{
    uint16 flags, offset;
    uint32 root;
    SHORT_AXES angles;
};

struct VERTEX_CLIP
{
    uint16 count;
    VERTEX_FRAME *frames;
};

typedef struct
{
    uint16 count, point_count;
    sint16 depth_scale[4], bounds[4], corners[8][4];
    uint32 allocation;
    VERTEX_CLIP *clips;
} VERTEX_ANIMATION;

struct SCENE_MATERIAL
{
    MODEL_POINT point_storage[MODEL_POINT_LIMIT], secondary_storage[MODEL_SECONDARY_LIMIT];
    const MODEL_POINT *points, *secondary;
    uint32 color_storage[MODEL_POINT_LIMIT];
    const uint32 *colors;
    MODEL_INDEX_LIST idx_storage;
    const MODEL_INDEX_LIST *untextured;
    MODEL_FACE_LIST face_storage[2];
    const MODEL_FACE_LIST *faces[2];
    uint32 identity, kind, parent_identity, variants[4], claimed;
    sint16 depth_scale[4];
    const MESH_POLYGONS *mesh_polygons;
    const MESH_VERTICES *mesh_vertices;
    const MODEL_JOINT *skeleton;
    VERTEX_ANIMATION *owned_anim, *vertex_anim;
    MODEL_ANIMATION anim_storage[MODEL_ANIMATION_LIMIT], *anims;
    uint32 condition_count;
    ANIMATION_CONDITION condition_storage[ANIMATION_CONDITION_LIMIT], *conditions;
    uint16 anim_count;
    sint16 initial_anim;
    uint32 col_height;
    AXIS_VECTOR scale;
    ACTOR_SHAPE shape_storage[ACTOR_SHAPE_LIMIT], *shapes;
    uint16 sound_bank, shape_count, vertex_count, secondary_vertex_count;
    sint16 anchor_bones[2];
    SVECTOR anchor_offsets[2];
    sint16 corners[8][4];
    MODEL_CLIP_SET clip_storage;
    const MODEL_CLIP_SET *clips;
};

typedef struct
{
    uint32 count, frame, color, remaining;
    uint32 frames[81];
} SCENE_COLOR;

typedef struct
{
    uint32 clear_override, far_depth;
    sint16 moon_y, moon_z;
    uint8 sky_r, sky_g, sky_b, star_bias;
    sint16 fog_depth, fog_override;
    uint8 background[3];
    uint32 count;
    SCENE_COLOR colors[40];
} SCENE_LIGHTING;

typedef struct
{
    uint32 count;
    sint16 indices[34];
} TRIGGER_LIST;

typedef struct
{
    uint32 present, count;
    TRIGGER_LIST lists[279];
} TRIGGER_TABLE;

typedef struct
{
    uint32 head, tail, count;
    SCENE_DESCRIPTOR *descs[64];
} SPAWN_QUEUE;

typedef struct
{
    sint16 x, y, z;
} ROUTE_POINT;

typedef struct
{
    sint16 id, count;
    const ROUTE_POINT *points;
} ACTOR_ROUTE;

typedef struct
{
    uint32 present, count;
    ACTOR_ROUTE entries[29];
    ROUTE_POINT points[161];
} SCENE_ROUTES;

typedef struct
{
    uint32 properties[5];
    SVECTOR pos, dir;
    sint16 yaw;
    uint32 link, actor_handle;
} SCENE_POINT;

enum
{
    SCENE_MATERIAL_LIMIT = 42,
    EXTRA_MATERIAL_LIMIT = 22,
    SCENE_ANIMATION_WORDS = 4 * 18247
};

typedef struct
{
    const MODEL_INSTANCE *depth_parent;
    SCENE_POSES poses[SCENE_POSE_FILES];
    uint32 pose_file_count;
    uint32 anim_words[SCENE_ANIMATION_WORDS], anim_word_count;
    SCENE_POINT points[83];
    uint32 point_count;
    uint32 desc_count;
    SCENE_DESCRIPTOR descs[302], unlinked_voice;
    SCENE_DESCRIPTOR *pending_height_limit;
    SCENE_ROUTES routes;
    SPAWN_QUEUE spawns;
    TRIGGER_TABLE triggers;
    SCENE_LIGHTING lighting;
    SCENE_MATERIAL materials[SCENE_MATERIAL_LIMIT];
    SCENE_MATERIAL extra_materials[EXTRA_MATERIAL_LIMIT];
    uint32 loaded, material_count, appended_count;
    uint8 fallback_voice_bank;
    uint32 pending_count;
    DEFERRED_RELEASE pending[275];
} LEVEL_SCENE;

extern LEVEL_SCENE level_scene;

void inherit_scene_material(SCENE_MATERIAL *material, const SCENE_MATERIAL *ancestor);
void relocate_material(SCENE_MATERIAL *material, uint32 multiplayer);
const MODEL_CLIP *model_clip(const MODEL_INSTANCE *playback, uint32 idx);
const MODEL_FRAME *model_frame(const MODEL_CLIP *clip, uint32 idx);
void decode_model_clips(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void decode_model_frames(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
const MODEL_JOINT *scene_joint(const SCENE_POSES *poses, uint32 offset);
void decode_skeleton(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void decode_mesh_polygons(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void decode_mesh_vertices(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void decode_mesh_groups(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
uint32 initialize_scene_model(MODEL_INSTANCE *playback, SCENE_MATERIAL *material, uint32 flags, uint32 object, uint32 multiplayer);
uint32 decode_desc_list(uint32 *values, uint32 capacity, const uint8 *bsd, uint32 bytes, uint32 field);
SCENE_DESCRIPTOR *scene_desc(uint32 idx);
SCENE_DESCRIPTOR *script_desc(uint32 id);
uint32 script_desc_id(const SCENE_DESCRIPTOR *desc);
void decode_model_geometry(SCENE_MATERIAL *entry, const uint8 *bsd, uint32 bytes, uint32 i);
void decode_scene_materials(SCENE_MATERIAL *materials, uint32 count, const uint8 *bsd, uint32 bytes);
uint32 load_scene_file(uint32 image, const char *path, uint32 path_bytes, uint32 *sel);
SCENE_POINT *scene_point(uint32 idx);

#endif
