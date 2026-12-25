#ifndef SHELL_GROUP_H
#define SHELL_GROUP_H

#include "psx.h"

typedef struct SHELL_DIRECTORY SHELL_DIRECTORY;
typedef struct SHELL_STATISTICS SHELL_STATISTICS;
typedef struct SHELL_MODEL SHELL_MODEL;
typedef struct SHELL_SEQUENCE SHELL_SEQUENCE;
typedef struct SHELL_MODEL_FRAME SHELL_MODEL_FRAME;

typedef struct
{
    uint16 flags;
    sint16 vertex[3], normal[3];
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
    MATRIX rotation;
    VECTOR position, scale;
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
    SHELL_MODEL_FRAME *previous, *next;
    SHELL_SEQUENCE *owner;
    uint32 index;
    const SVECTOR *vertices;
};

struct SHELL_SEQUENCE
{
    SHELL_SEQUENCE *previous, *next;
    SHELL_MODEL *owner;
    SHELL_MODEL_FRAME *first, *last, *current;
    uint32 index, count;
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
    uint32 vertex_count, normal_count, face_count;
    SHELL_MODEL_PACKETS *packets;
    SHELL_MODEL *next_release;
    uint32 scroll[2], scroll_step[2];
    uint8 scroll_mask[2];
    PSX_RECT window;
    SVECTOR *vertex_normals;
    uint8 (*normal_uv)[4];
};

void shell_free_retired_packets(void);
void shell_select_sequence(SHELL_MODEL *model, sint32 index);

typedef struct SCREEN_STATE SCREEN_STATE;
typedef struct SHELL_GROUP SHELL_GROUP;

typedef struct
{
    uint8 color[4];
    uint16 directions[9], matrix[3][3];
    uint8 ambient[4];
} WIDGET_LIGHTING;

typedef struct SHELL_TEXTURE SHELL_TEXTURE;
typedef struct SHELL_TEXTURE_LIST SHELL_TEXTURE_LIST;

struct SHELL_TEXTURE_LIST
{
    SHELL_TEXTURE *first, *last;
    uint32 count;
};

struct SHELL_TEXTURE
{
    SHELL_TEXTURE_LIST *owner;
    SHELL_TEXTURE *previous, *next;
    uint32 mode, width, height, depth, blend;
    uint16 clut, page;
    sint16 x, y;
    uint8 uv[8];
};

typedef struct SHELL_TIM SHELL_TIM;

typedef struct SHELL_WIDGET SHELL_WIDGET;

struct SHELL_WIDGET
{
    SHELL_WIDGET *previous, *next;
    uint32 index;
    char model_name[28], texture_name[28], second_texture_name[28];
    SHELL_MODEL *model;
    SHELL_TEXTURE_LIST *texture, *second_texture;
    uint8 single, shared_model, shared_texture, texture_mode, hidden;
    uint32 flags, screen_x, screen_y, position[3], rotation[3];
    WIDGET_LIGHTING lighting[2];
    uint32 lighting_index, options, depth_bias;
    uint32 model_options[3], transform_words[3];
    uint16 transform_halves[3];
    uint32 transform_mode, scale[4];
};

typedef struct
{
    uint32 start, end, current;
    uint32 value[4], delta[3];
    uint32 duration, count;
    uint8 reverse;
} SHELL_COLOR;

typedef struct SHELL_IMAGE SHELL_IMAGE;

struct SHELL_IMAGE
{
    SHELL_IMAGE *previous, *next;
    char name[28];
    SHELL_TEXTURE_LIST *texture;
    uint32 index, depth;
    POLY_FT4 *packets;
    uint16 region[4], x, y, width, height, blend_mode;
    uint8 has_region, rotated, use_size, shared, hidden, disabled, translucent;
    SHELL_COLOR color;
};

typedef struct SHELL_GROUP_ITEM SHELL_GROUP_ITEM;

struct SHELL_GROUP_ITEM
{
    SHELL_GROUP_ITEM *previous, *next;
    char name[28];
    uint32 index, values[4], parameters[3], order_value;
    uint8 flags[2];
    SHELL_COLOR color;
};

struct SHELL_GROUP
{
    SCREEN_STATE *owner;
    SHELL_GROUP *previous, *next;
    char name[28], destination[28];
    SCREEN_STATE *target;
    uint32 index, draw_mode;
    uint8 hidden, disabled, highlight;
    SHELL_GROUP_ITEM *single_item, *item, *first_item, *last_item;
    uint32 item_count;
    SHELL_IMAGE *single_image, *image, *first_image, *last_image;
    uint32 image_count;
    SHELL_WIDGET *single_widget, *widget, *first_widget, *last_widget;
    uint32 widget_count;
};

#endif
