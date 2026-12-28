#ifndef MOH_SHELL_MODELS_H
#define MOH_SHELL_MODELS_H

#include "psx.h"
#include "game_types.h"

typedef struct SHELL_MODEL_FRAME SHELL_MODEL_FRAME;
typedef struct SHELL_SEQUENCE SHELL_SEQUENCE;
typedef struct SHELL_MODEL SHELL_MODEL;
typedef struct SHELL_KEYFRAME SHELL_KEYFRAME;
typedef struct SHELL_ANIMATION SHELL_ANIMATION;
typedef struct SHELL_ANIM_ITEM SHELL_ANIM_ITEM;

typedef struct
{
    uint16 flags;
    sint16 vertex[3], n[3];
    uint8 uv[3][2], color[3][4];
    uint16 page, clut;
} SHELL_FACE;

typedef struct
{
    MATRIX light, color;
    uint8 ambient[4], tint[4];
} SHELL_LIGHTING;

typedef struct
{
    MATRIX matrix;
    VECTOR pos, scale;
    SVECTOR angles;
    uint8 scaled;
    SHELL_LIGHTING lighting;
} SHELL_TRANSFORM;

typedef struct
{
    uint32 light[3][4], color[3][4], rgb[2][4];
} SHELL_LIGHT_VALUES;

typedef struct
{
    uint8 enabled, reverse;
    uint32 mode, duration, counter;
    SHELL_LIGHTING first, second, current;
    SHELL_LIGHT_VALUES values, delta;
} SHELL_LIGHT_ANIMATION;

struct SHELL_MODEL_FRAME
{
    SHELL_MODEL_FRAME *prev, *next;
    SHELL_SEQUENCE *owner;
    uint32 idx;
    const SVECTOR *vertices;
};

struct SHELL_SEQUENCE
{
    SHELL_SEQUENCE *prev, *next;
    SHELL_MODEL *owner;
    SHELL_MODEL_FRAME *first, *last, *current;
    uint32 idx, count;
};

typedef union
{
    POLY_F3 flat[2];
    POLY_G3 shaded[2];

    struct
    {
        POLY_FT3 base[2], blend[2];
    } textured;

    struct
    {
        POLY_GT3 base[2];
        DR_TWIN enable[2], disable[2];
    } lit;
} SHELL_FACE_PACKETS;

typedef struct
{
    LINE_F2 bounds[2][12];
    SHELL_FACE_PACKETS faces[];
} SHELL_MODEL_PACKETS;

struct SHELL_MODEL
{
    SHELL_SEQUENCE *first, *last, *current;
    uint32 sequence_count, type, depth_bias, frame_limit, frame_start, frame_time, frame_step;
    uint8 wrapped, alternate, skip_bounds, lit, morph;
    uint8 tint[4];
    uint32 draw_mode;
    SHELL_TRANSFORM transform;
    SHELL_LIGHT_ANIMATION lighting;
    SVECTOR bounds[8];
    const SVECTOR *vertices, *normals, *morph_vertices;
    const SHELL_FACE *faces;
    uint32 vertex_count, n_count, face_count;
    SHELL_MODEL_PACKETS *packets;
    SHELL_MODEL *next_release;
    uint32 scroll[2], scroll_step[2];
    uint8 scroll_mask[2];
    PSX_RECT window;
    SVECTOR *vertex_normals;
    uint8 (*n_uv)[4];
};

typedef struct
{
    uint32 vectors[16][4];
    uint32 proj[3];
} SHELL_POSE;

_Static_assert(sizeof(SHELL_POSE) == 0x10C, "SST pose size");

struct SHELL_KEYFRAME
{
    SHELL_ANIMATION *owner;
    SHELL_KEYFRAME *next, *prev;
    SHELL_POSE initial, current, step;
    uint32 idx, morph, sequence, elapsed, duration, vertex_shift;
    sint32 event;
    uint32 argument;
};

struct SHELL_ANIMATION
{
    SHELL_ANIM_ITEM *owner;
    SHELL_KEYFRAME *first, *last, *current;
    uint32 count;
    uint8 alternate, prepared, allocate_vertices;
    SVECTOR *vertices;
    uint32 capacity;
    uint32 (*accumulators)[4], (*steps)[4];
};

typedef struct
{
    SHELL_ANIM_ITEM *first, *last;
    uint32 count;
} SHELL_ANIM_LIST;

struct SHELL_ANIM_ITEM
{
    SHELL_ANIM_LIST *owner;
    SHELL_ANIM_ITEM *next, *prev;
    SHELL_ANIMATION *anim;
    char model_name[28], tex_name[28], tex1_name[28];
    uint32 flags, copy_transform[4], depth_bias, idx;
    uint8 hidden, shared, draw_copy;
    SHELL_MODEL *model, *copy;
    SHELL_TEXTURE_LIST *tex, *tex1;
};

typedef void (*SHELL_ANIMATION_EVENT)(sint32 sample);

SHELL_MODEL *shell_create_animated_model(const uint8 *model_bytes, uint32 bytes, sint16 flags);
sint32 shell_prepare_blended_faces(SHELL_MODEL *model, const SHELL_TEXTURE_LIST *list);
sint32 shell_update_n_uv(SHELL_MODEL *model, const SHELL_TEXTURE_LIST *list);
void shell_free_retired_packets(void);
SHELL_MODEL *shell_create_model(const uint8 *model_bytes, uint32 bytes, const SHELL_TRANSFORM *parameters, uint32 flags, const uint8 *color, uint32 depth_bias);
void shell_apply_lighting(SHELL_TRANSFORM *parameters);
void shell_apply_transform(SHELL_TRANSFORM *parameters);
uint32 shell_draw_model(SHELL_MODEL *model, uint32 flags);
void shell_vector_delta(const uint32 src[3], const uint32 dst[3], sint32 duration, uint32 output[3]);
sint32 shell_release_model(SHELL_MODEL *model);
void shell_set_camera(const VECTOR *pos, const SVECTOR *rot);
SHELL_ANIM_ITEM *shell_append_anim_item(SCREEN_STATE *scr);
SHELL_ANIMATION *shell_create_anim(SHELL_ANIM_ITEM *owner);
SHELL_KEYFRAME *shell_append_anim_frame(SHELL_ANIMATION *anim, sint32 mode);
void shell_select_sequence(SHELL_MODEL *model, sint32 idx);
sint32 shell_prepare_anim(SHELL_ANIMATION *anim);
sint32 shell_advance_anim(SHELL_ANIMATION *anim, SHELL_ANIMATION_EVENT on_event);
sint32 shell_skip_anim_frame(SHELL_ANIMATION *anim);
sint32 shell_release_anim_assets(SCREEN_STATE *scr);
sint32 shell_remove_anim_item(SHELL_ANIM_ITEM *item);

#endif
