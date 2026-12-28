#ifndef MOH_ANIMATION_H
#define MOH_ANIMATION_H

#include "psx.h"
#include "game_types.h"

typedef struct
{
    uint8 bytes[3];
    uint16 pairs[3][2][3];
} ACTOR_ANIMATION_VECTORS;

typedef struct
{
    const uint32 *resume, *caller, *base;
    uint16 len;
} ANIMATION_CALL;

enum
{
    ANIMATION_CONDITION_LIMIT = 40
};

typedef struct
{
    const uint32 *command;
    uint32 mask, flags, arguments[8];
} ANIMATION_CONDITION;

typedef struct
{
    const MODEL_ANIMATION *desc;
    const uint32 *cursor;
    uint32 masks[4];
    ANIMATION_CONDITION conditions[ANIMATION_CONDITION_LIMIT];
    uint16 threshold, anim, countdown, depth;
    ANIMATION_CALL calls[5];
} ANIMATION_STREAM;

enum
{
    POSE_LINEAR_THRESHOLD = 140,
    POSE_DOT_TOLERANCE = 8
};

typedef struct
{
    const MODEL_ANIMATION *desc;
    MODEL_INSTANCE *playback;
    uint32 mode, layer, stop, owner;
} ANIMATION_COMMAND_CONTEXT;

extern ANIMATION_COMMAND_CONTEXT anim_command;

const uint32 *execute_anim_command(uint32 opcode, uint32 owner, const uint32 *command, uint32 flags, uint32 peer_overlay);
const uint32 *anim_play_clip(uint32 owner, const uint32 *command, uint32 multiplayer);
const uint32 *clear_anim_conditions(uint32 owner, const uint32 *command);
uint32 check_anim_conditions(uint32 player, uint32 multiplayer);
const uint32 *register_anim_condition(uint32 owner, const uint32 *command);
sint32 prepare_anim_table(SCENE_MATERIAL *material);
uint32 start_anim_stream(uint32 object, sint32 anim, uint32 force, uint32 channel, uint32 multiplayer);
void apply_root_motion(uint32 object, uint32 multiplayer);
void update_anim_streams(uint32 owner, uint32 multiplayer);
sint32 prepare_vertex_anim(SCENE_MATERIAL *material);
void snapshot_model_points(MODEL_INSTANCE *playback);
void release_vertex_animations(void);
const VERTEX_CLIP *vertex_clip(const SCENE_MATERIAL *material, uint32 idx);
const VERTEX_FRAME *vertex_frame(const SCENE_MATERIAL *material, uint32 clip, uint32 frame);
void bone_rot(uint32 quat_xy, uint32 quat_zw, uint32 matrix[5]);
void save_model_pose(MODEL_INSTANCE *model);
uint32 rot_xy(const MODEL_ROTATION *pose, uint32 bone);
uint32 rot_zw(const MODEL_ROTATION *pose, uint32 bone);
MODEL_ROTATION *unpack_model_rotations(const uint32 *input, MODEL_ROTATION *output, uint32 count);

#endif
