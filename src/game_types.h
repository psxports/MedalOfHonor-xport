#ifndef MOH_GAME_TYPES_H
#define MOH_GAME_TYPES_H

#include <stddef.h>

#include "xport.h"

typedef struct ACTOR_CAMERA ACTOR_CAMERA;
typedef struct ACTOR_PART ACTOR_PART;
typedef struct LEVEL_POOL_SLOT LEVEL_POOL_SLOT;
typedef struct MENU_SETTINGS MENU_SETTINGS;
typedef struct MODEL_ANIMATION MODEL_ANIMATION;
typedef struct MODEL_INSTANCE MODEL_INSTANCE;
typedef struct MODEL_ROTATION MODEL_ROTATION;
typedef struct SCENE_MATERIAL SCENE_MATERIAL;
typedef struct SCREEN_CALLBACKS SCREEN_CALLBACKS;
typedef struct SCREEN_STATE SCREEN_STATE;
typedef struct SHELL_IMAGE SHELL_IMAGE;
typedef struct SHELL_TEXTURE_LIST SHELL_TEXTURE_LIST;
typedef struct VERTEX_CLIP VERTEX_CLIP;
typedef struct VERTEX_FRAME VERTEX_FRAME;

/* signed components share the unsigned view used for wrapping arithmetic */
typedef union
{
    struct
    {
        sint32 x, y, z;
    };

    struct
    {
        uint32 x, y, z;
    } wrap;

    uint32 axis[3];
    sint32 signed_axis[3];
} AXIS_VECTOR;

_Static_assert(sizeof(AXIS_VECTOR) == 3 * sizeof(uint32), "vector axes");
_Static_assert(offsetof(AXIS_VECTOR, y) == sizeof(uint32), "vector y");
_Static_assert(offsetof(AXIS_VECTOR, z) == 2 * sizeof(uint32), "vector z");

typedef union
{
    struct
    {
        sint16 x, y, z;
    };

    struct
    {
        uint16 x, y, z;
    } wrap;

    sint16 axis[3];
    uint16 bits[3];
} SHORT_AXES;

typedef union
{
    struct
    {
        sint16 x, y, z, w;
    };

    struct
    {
        uint16 x, y, z, w;
    } wrap;

    sint16 axis[4];
    uint16 bits[4];
} SHORT_AXES4;

_Static_assert(sizeof(SHORT_AXES) == 3 * sizeof(sint16), "short axes");
_Static_assert(sizeof(SHORT_AXES4) == 4 * sizeof(sint16), "four short components");

#endif
