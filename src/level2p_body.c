#include "level2p_body.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_spu.h"

#include "actors.h"
#include "animation.h"
#include "assets.h"
#include "audio.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "game_main.h"
#include "heap.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_camera.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_display.h"
#include "level2p_effects.h"
#include "level2p_hud.h"
#include "level2p_match.h"
#include "level2p_messages.h"
#include "level2p_models.h"
#include "level2p_movement.h"
#include "level2p_music.h"
#include "level2p_parts.h"
#include "level2p_pickups.h"
#include "level2p_scene.h"
#include "level2p_terrain.h"
#include "level2p_view.h"
#include "level2p_weapons.h"
#include "level2p_world.h"
#include "models.h"
#include "render.h"
#include "shell_progress.h"
#include "sound.h"
#include "transforms.h"
#include "triangles.h"

typedef struct
{
    uint32 flags;
    uint16 clip;
    uint32 src, axis, scale;
    sint32 step;
} BODY_ACTION;

static void multiplayer_blend_spine(const MODEL_ROTATION *base_pose, const MODEL_ROTATION *aim_pose, MODEL_ROTATION *blended_pose, uint32 count);
static void multiplayer_blend_quarter_pose(const MODEL_ROTATION *base_pose, const MODEL_ROTATION *aim_pose, MODEL_ROTATION *blended_pose, uint32 count);
static void multiplayer_spawn_player(uint32 owner, uint32 mode);
static uint32 multiplayer_place_player_at_spawn(uint32 owner);
static void multiplayer_after_life_start(void);

static const BODY_ACTION body_actions[46] = {
    {0,  8,  0, 0,  0x0,     65536 },
    {0,  14, 3, 3,  0x18000, -65536},
    {0,  14, 3, 3,  0x18000, -65536},
    {0,  12, 3, 6,  0x20000, -65536},
    {0,  16, 1, 4,  0x30000, -65536},
    {0,  18, 1, 1,  0x3B333, -65536},
    {0,  22, 5, 11, 0x8000,  -65536},
    {0,  22, 5, 8,  0x8000,  -65536},
    {4,  20, 0, 0,  0x0,     65536 },
    {0,  1,  0, 0,  0x0,     65536 },
    {0,  3,  3, 3,  0x10000, -65536},
    {0,  2,  3, 6,  0x10000, -65536},
    {0,  4,  1, 4,  0x10000, -65536},
    {0,  5,  1, 1,  0x10000, -65536},
    {0,  6,  5, 11, 0x10000, -65536},
    {0,  6,  5, 8,  0x10000, -65536},
    {4,  20, 0, 0,  0x0,     65536 },
    {4,  11, 0, 0,  0x0,     65536 },
    {0,  9,  0, 0,  0x0,     65536 },
    {4,  10, 0, 0,  0x0,     65536 },
    {0,  10, 2, 6,  0x4000,  -65536},
    {0,  10, 2, 3,  0x4000,  -65536},
    {12, 21, 0, 0,  0x0,     65536 },
    {12, 15, 3, 3,  0x18000, -65536},
    {12, 13, 3, 6,  0x28000, -65536},
    {12, 17, 1, 4,  0x10000, -65536},
    {12, 19, 1, 1,  0x10000, -65536},
    {12, 1,  0, 0,  0x0,     65536 },
    {12, 3,  3, 3,  0x10000, -65536},
    {12, 2,  3, 6,  0x10000, -65536},
    {12, 4,  1, 4,  0x10000, -65536},
    {12, 5,  1, 1,  0x10000, -65536},
    {5,  25, 0, 0,  0x0,     65536 },
    {5,  26, 0, 0,  0x0,     65536 },
    {5,  27, 0, 0,  0x0,     65536 },
    {5,  28, 0, 0,  0x0,     65536 },
    {5,  29, 0, 0,  0x0,     65536 },
    {4,  30, 0, 0,  0x0,     65536 },
    {4,  31, 0, 0,  0x0,     65536 },
    {5,  32, 0, 0,  0x0,     65536 },
    {5,  33, 0, 0,  0x0,     65536 },
    {4,  34, 0, 0,  0x0,     65536 },
    {4,  35, 0, 0,  0x0,     65536 },
    {4,  33, 0, 0,  0x0,     32768 },
    {4,  31, 0, 0,  0x0,     65536 },
    {4,  32, 0, 0,  0x0,     45875 },
};

static sint32 multiplayer_body_anim_step(uint32 owner, const BODY_ACTION *desc, uint32 motion_x, uint32 motion_y, uint32 motion_z)
{
    sint32 frame_step;
    uint32 src;
    uint32 axis;
    uint32 coefficient;

    FUNCTION_MARKER(0x80074E9C, "LEVEL2P.BIN");
    frame_step = desc->step;
    if (frame_step >= 0)
        return frame_step;
    switch ((desc->src))
    {
        case 1:
            src = motion_x;
            break;
        case 2:
            src = motion_y;
            break;
        case 3:
            src = motion_z;
            break;
        case 4:
            src = registered_actor_slot(owner)->motion.angular_vel.wrap.x;
            break;
        case 5:
            src = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
            break;
        case 6:
            src = registered_actor_slot(owner)->motion.angular_vel.wrap.z;
            break;
        default:
            src = 0;
            break;
    }
    if (src == 0)
        return 0;
    axis = desc->axis;
    coefficient = registered_actor_slot(owner)->player.body.coefficients[axis - 1];
    frame_step = (sint32)(((sint32)(src * coefficient) >> 18) * desc->scale) >> 10;
    if (frame_step < 0)
        return 0x10000;
    if (frame_step < 0x4000)
        return 0x4000;
    return frame_step;
}

static uint32 multiplayer_select_body_clip(uint32 owner, uint32 prev, uint32 motion_z, uint32 motion_x, uint32 motion_y)
{
    uint32 action;
    const BODY_ACTION *desc;
    uint32 action_flags, body_flags;
    uint16 clip_idx;
    sint32 frame_step;

    FUNCTION_MARKER(0x80074F84, "LEVEL2P.BIN");
    action = registered_actor_slot(owner)->player.body.action;
    if (prev != action)
    {
        desc = &body_actions[action];
        action_flags = desc->flags;
        registered_actor_slot(owner)->player.body.flags = action_flags;
        clip_idx = desc->clip;
        registered_actor_slot(owner)->body_playback.clip = clip_idx;
        action = registered_actor_slot(owner)->player.body.action;
        desc = &body_actions[action];
        frame_step = multiplayer_body_anim_step(owner, desc, motion_x, motion_y, motion_z);
        registered_actor_slot(owner)->player.body.step = frame_step;
        return 1;
    }
    body_flags = registered_actor_slot(owner)->player.body.flags;
    if ((body_flags & 2) != 0)
    {
        registered_actor_slot(owner)->player.body.step = 0;
        return 0;
    }
    desc = &body_actions[prev];
    frame_step = multiplayer_body_anim_step(owner, desc, motion_x, motion_y, motion_z);
    registered_actor_slot(owner)->player.body.step = frame_step;
    return 0;
}

static void multiplayer_select_aim_action(uint32 owner, uint32 motion_z, uint32 motion_x)
{
    uint32 moving;
    uint32 flags;
    uint32 selection;
    sint32 forward_mag;

    FUNCTION_MARKER(0x80075074, "LEVEL2P.BIN");

    moving = 0;
    if (((sint32)motion_mag(motion_z)) > 0x20000)
    {
        moving = 1;
    }
    else
    {
        if (((sint32)motion_mag(motion_x)) > 0x20000)
            moving = 1;
    }
    if (moving != 0)
    {
        forward_mag = motion_mag(motion_z);
        if (((sint32)motion_mag(motion_x)) < forward_mag)
        {
            flags = registered_actor_slot(owner)->player.flags;
            if ((flags & 2) != 0)
                selection = (sint32)motion_z > 0x20000 ? 0x1C : 0x1D;
            else
                selection = (sint32)motion_z > 0x20000 ? 0x17 : 0x18;
        }
        else
        {
            flags = registered_actor_slot(owner)->player.flags;
            if ((flags & 2) != 0)
                selection = (sint32)motion_x > 0x20000 ? 0x1F : 0x1E;
            else
                selection = (sint32)motion_x > 0x20000 ? 0x1A : 0x19;
        }
    }
    else
    {
        flags = registered_actor_slot(owner)->player.flags;
        if ((flags & 2) != 0)
        {
            selection = 0x1B;
            if ((flags & 0x200) == 0)
            {
                registered_actor_slot(owner)->player.body.action = selection;
                return;
            }
        }
        else
        {
            selection = 0x16;
        }
    }
    registered_actor_slot(owner)->player.body.action = selection;
}

static void multiplayer_local_motion(uint32 owner, uint32 *output_x, uint32 *output_y, uint32 *output_z)
{
    FUNCTION_MARKER(0x80074C50, "LEVEL2P.BIN");
    uint32 saved_transform[8];
    MATRIX matrix;
    VECTOR translation;
    uint32 idx;
    uint32 saved_control;
    uint32 saved_control_hi, restored_control;
    uint32 pos;
    uint32 prev;
    uint32 angle;
    uint32 mac[3];
    uint16 x;
    uint16 z;

    memset(&translation, 0, sizeof(translation));
    for (idx = 0; idx < 8; idx += 2)
    {
        saved_control = xport_gte_read_control(idx);
        saved_control_hi = xport_gte_read_control(idx + 1);
        saved_transform[idx] = saved_control;
        saved_transform[idx + 1] = saved_control_hi;
    }
    pos = registered_actor_slot(owner)->motion.pos.wrap.x;
    prev = registered_actor_slot(owner)->motion.frame_pos.wrap.x;
    x = (pos - prev) >> 16;
    pos = registered_actor_slot(owner)->motion.pos.wrap.z;
    prev = registered_actor_slot(owner)->motion.frame_pos.wrap.z;
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[2][2] = 0x1000;
    matrix.m[1][1] = 0x1000;
    matrix.m[0][0] = 0x1000;
    z = (pos - prev) >> 16;
    angle = registered_actor_slot(owner)->motion.rot.wrap.y;
    RotMatrixY((sint32)(0 - angle) >> 16, &matrix);
    TransMatrix(&matrix, &translation);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    xport_gte_write_data(0, x);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x486012);
    for (idx = 0; idx < 3; ++idx)
    {
        mac[idx] = xport_gte_read_data(25 + idx);
    }
    *output_x = mac[0] << 16;
    *output_z = mac[2] << 16;
    pos = registered_actor_slot(owner)->motion.pos.wrap.y;
    prev = registered_actor_slot(owner)->motion.frame_pos.wrap.y;
    *output_y = pos - prev;
    restored_control = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, restored_control);
    for (idx = 2; idx < 8; idx += 2)
    {
        restored_control = saved_transform[idx + 1];
        xport_gte_write_control(idx, saved_transform[idx]);
        xport_gte_write_control(idx + 1, restored_control);
    }
}

static void multiplayer_advance_body_clip(uint32 owner, uint32 changed)
{
    uint32 frame_fixed, frame_count;
    uint32 step;
    uint32 flags;
    const MODEL_INSTANCE *body = &registered_actor_slot(owner)->body_playback;
    uint32 packed_root;
    uint32 idx;
    sint32 frame;
    sint32 limit;
    sint32 old_frame;
    sint32 transition, clip_idx, root_coord;
    uint16 raw;

    FUNCTION_MARKER(0x800751BC, "LEVEL2P.BIN");

    frame_fixed = registered_actor_slot(owner)->player.body.frame;
    step = registered_actor_slot(owner)->player.body.step;
    frame_fixed += step;
    frame = (sint32)frame_fixed >> 16;
    registered_actor_slot(owner)->player.body.frame = frame_fixed;
    limit = (sint16)registered_actor_slot(owner)->player.body.last_frame;
    if (frame < limit && changed == 0)
    {
        old_frame = (sint16)registered_actor_slot(owner)->body_playback.frame;
        if (old_frame < frame)
        {
            registered_actor_slot(owner)->body_playback.frame = (uint16)frame;
            transition = (sint16)registered_actor_slot(owner)->body_playback.transition;
            raw = registered_actor_slot(owner)->body_playback.transition;
            if (transition > 0)
                registered_actor_slot(owner)->body_playback.transition = (uint16)(raw - 1);
        }
        goto decode;
    }
    if (frame >= limit && changed == 0)
    {
        flags = registered_actor_slot(owner)->player.body.flags;
        registered_actor_slot(owner)->player.body.flags = flags & 0xFFFFFFFB;
        if ((flags & 1) != 0)
        {
            limit = (sint16)registered_actor_slot(owner)->player.body.last_frame;
            raw = registered_actor_slot(owner)->player.body.last_frame;
            registered_actor_slot(owner)->player.body.frame = (uint32)limit << 16;
            registered_actor_slot(owner)->body_playback.frame = raw;
            flags = registered_actor_slot(owner)->player.body.flags;
            registered_actor_slot(owner)->player.body.step = 0;
            registered_actor_slot(owner)->player.body.flags = flags | 2;
        }
        else
        {
            old_frame = (sint16)registered_actor_slot(owner)->body_playback.frame;
            frame_fixed = registered_actor_slot(owner)->player.body.frame;
            frame_fixed -= (uint32)old_frame << 16;
            frame = (sint32)frame_fixed >> 16;
            limit = (sint16)registered_actor_slot(owner)->player.body.last_frame;
            registered_actor_slot(owner)->player.body.frame = frame_fixed;
            raw = registered_actor_slot(owner)->player.body.last_frame;
            registered_actor_slot(owner)->body_playback.frame = (uint16)(limit < frame ? raw : frame);
            registered_actor_slot(owner)->body_playback.prev_frame = (uint16)3;
        }
        goto decode;
    }
    flags = registered_actor_slot(owner)->player.body.flags;
    if ((flags & 8) == 0)
    {
        registered_actor_slot(owner)->player.body.frame = 0;
        registered_actor_slot(owner)->body_playback.frame = (uint16)0;
        registered_actor_slot(owner)->body_playback.prev_frame = (uint16)3;
    }
    clip_idx = (sint16)registered_actor_slot(owner)->body_playback.clip;
    frame_count = model_clip(body, clip_idx)->frame_count;
    registered_actor_slot(owner)->player.body.last_frame = (uint16)(frame_count - 1);
    if (body->clips)
    {
        save_model_pose(&registered_actor_slot(owner)->body_playback);
    }
    registered_actor_slot(owner)->body_playback.transition = (uint16)4;
    registered_actor_slot(owner)->body_playback.override_frame = (uint16)0xFFFF;
decode:
    for (idx = 0; idx < 3; ++idx)
    {
        clip_idx = (sint16)registered_actor_slot(owner)->body_playback.clip;
        frame = (sint16)registered_actor_slot(owner)->body_playback.frame;
        packed_root = model_frame(model_clip(body, clip_idx), frame)->root;
        if (idx == 0)
            root_coord = (sint32)(packed_root << 22) >> 22;
        else if (idx == 1)
            root_coord = (sint32)(packed_root << 11) >> 21;
        else
            root_coord = (sint32)(packed_root << 1) >> 22;
        registered_actor_slot(owner)->body_playback.root.axis[idx] = (uint16)root_coord;
    }
}

void multiplayer_select_hit_reaction(uint32 owner)
{
    uint32 saved_transform[8];
    MATRIX matrix;
    VECTOR translation;
    uint32 src_x, src_y, src_z, flags, prev, idx;
    uint32 saved_control, saved_control_hi, restored_control, x, y, extra, yaw, px, py, pz, tx, ty, tz;
    uint32 ax, ay, az, swap, distance, strength, action;

    FUNCTION_MARKER(0x80075438, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = flags | 0x8000;
    multiplayer_local_motion(owner, &src_x, &src_y, &src_z);
    flags = registered_actor_slot(owner)->player.flags;
    prev = registered_actor_slot(owner)->player.body.action;
    if (flags & 0x400)
    {
        memset(&translation, 0, sizeof(translation));
        for (idx = 0; idx < 8; idx += 2)
        {
            saved_control = xport_gte_read_control(idx);
            saved_control_hi = xport_gte_read_control(idx + 1);
            saved_transform[idx] = saved_control;
            saved_transform[idx + 1] = saved_control_hi;
        }
        x = registered_actor_slot(owner)->motion.pos.wrap.x;
        y = registered_actor_slot(owner)->player.body.hit_src.wrap.x;
        px = (sint32)(x - y) >> 16;
        x = registered_actor_slot(owner)->motion.pos.wrap.y;
        y = registered_actor_slot(owner)->player.body.hit_src.wrap.y;
        extra = registered_actor_slot(owner)->col_height;
        py = (sint32)(x - y - extra + 0xFF6A0000) >> 16;
        x = registered_actor_slot(owner)->motion.pos.wrap.z;
        y = registered_actor_slot(owner)->player.body.hit_src.wrap.z;
        memset(&matrix, 0, sizeof(matrix));
        matrix.m[2][2] = 0x1000;
        matrix.m[1][1] = 0x1000;
        matrix.m[0][0] = 0x1000;
        pz = (sint32)(x - y) >> 16;
        yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
        yaw = 0 - yaw;
        RotMatrixY((sint32)yaw >> 16, &matrix);
        TransMatrix(&matrix, &translation);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        xport_gte_write_data(0, px & 0xFFFF | py << 16);
        xport_gte_write_data(1, pz & 0xFFFF);
        xport_gte_execute(0x486012);
        tx = xport_gte_read_data(25);
        ty = xport_gte_read_data(26);
        tz = xport_gte_read_data(27);
        if ((sint32)ty > 0)
        {
            action = (sint32)tz > 0 ? 0x24 : 0x23;
            registered_actor_slot(owner)->player.body.action = action;
        }
        else
        {
            action = (sint32)tz > 0 ? 0x26 : 0x25;
            registered_actor_slot(owner)->player.body.action = action;
            multiplayer_clear_grounded(owner);
            ax = tx;
            ay = ty;
            az = tz;
            if ((sint32)ax < 0)
                ax = 0 - ax;
            if ((sint32)ay < 0)
                ay = 0 - ay;
            if ((sint32)az < 0)
                az = 0 - az;
            if ((sint32)ax < (sint32)ay)
            {
                swap = ax;
                ax = ay;
                ay = swap;
            }
            if ((sint32)ax < (sint32)az)
            {
                swap = ax;
                ax = az;
                az = swap;
            }
            distance = ax + ((sint32)(ay + az) >> 2);
            if ((sint32)distance >= 1000)
                distance = 1000;
            strength = 1000 - distance;
            registered_actor_slot(owner)->motion.vel.wrap.x = (strength * tx) << 3;
            registered_actor_slot(owner)->motion.speed = (strength * tz) << 3;
            registered_actor_slot(owner)->motion.vel.wrap.y = (strength * ty) << 3;
            if (registered_actor_slot(owner)->player.effect_flags & 0x100)
            {
                multiplayer_play_voice(0, 0x2E, owner, 0x20000, 0, 0x8000, 0x1999, 0, 0, 0, 0);
                x = registered_actor_slot(owner)->motion.vel.wrap.y;
                registered_actor_slot(owner)->motion.vel.wrap.y = (sint32)x >> 2;
            }
            restored_control = saved_transform[1];
            xport_gte_write_control(0, saved_transform[0]);
            xport_gte_write_control(1, restored_control);
            for (idx = 2; idx < 8; idx += 2)
            {
                restored_control = saved_transform[idx + 1];
                xport_gte_write_control(idx, saved_transform[idx]);
                xport_gte_write_control(idx + 1, restored_control);
            }
        }
    }
    else
    {
        x = random_next() & 31;
        if (x < 10 || x == 30)
            action = 0x20;
        else if (x < 20 || x == 31)
            action = 0x21;
        else
            action = 0x22;
        registered_actor_slot(owner)->player.body.action = action;
    }
    multiplayer_advance_body_clip(owner, multiplayer_select_body_clip(owner, prev, src_z, src_x, src_y));
}

static void reaction_accumulate_frame(uint32 owner, uint32 frame)
{
    const MODEL_INSTANCE *body = &registered_actor_slot(owner)->body_playback;
    uint32 packed_root = model_frame(model_clip(body, body->clip), frame)->root;
    uint32 axis, motion_delta, delta;
    for (axis = 0; axis < 3; ++axis)
    {
        motion_delta = registered_actor_slot(owner)->motion.delta.axis[axis];
        if (!axis)
            delta = (sint32)(packed_root << 22) >> 11;
        else if (axis == 1)
        {
            delta = (sint32)(packed_root << 11) >> 21;
            delta <<= 11;
        }
        else
        {
            delta = (sint32)(packed_root << 1) >> 22;
            delta <<= 11;
        }
        registered_actor_slot(owner)->motion.delta.axis[axis] = motion_delta + delta;
    }
}

void multiplayer_update_body_reaction(uint32 owner)
{
    uint32 contact, prev, flags, action, volume = 0, choice, changed;
    uint32 frame, x, y, z;
    sint32 clip_idx, reaction_frame, maximum, threshold;

    FUNCTION_MARKER(0x80075894, "LEVEL2P.BIN");
    contact = registered_actor_slot(owner)->motion.grounded;
    prev = registered_actor_slot(owner)->player.body.action;
    if (contact)
    {
        if (prev >= 0x20 && prev <= 0x22)
        {
            flags = registered_actor_slot(owner)->player.flags;
            if (!(flags & 0x40000000))
            {
                threshold = prev == 0x20 ? 49 : prev == 0x21 ? 60 : 23;
                if ((sint16)registered_actor_slot(owner)->body_playback.frame >= threshold)
                    volume = 0x10000;
            }
        }
        else if (prev >= 0x25 && prev <= 0x2A)
        {
            action = prev == 0x25 || prev == 0x28 || prev == 0x2A ? 0x23 : 0x24;
            volume = 0x20000;
            registered_actor_slot(owner)->player.body.action = action;
            registered_actor_slot(owner)->motion.vel.wrap.x = 0;
            registered_actor_slot(owner)->motion.speed = 0;
        }
    }
    else
    {
        flags = registered_actor_slot(owner)->frame_flags;
        if (flags & 0x18000 && prev - 0x25 < 2)
        {
            action = prev == 0x26 ? 0x28 : 0x27;
            volume = 0x20000;
            registered_actor_slot(owner)->player.body.action = action;
            registered_actor_slot(owner)->motion.vel.wrap.x = 0;
            registered_actor_slot(owner)->motion.speed = 0;
        }
        else if (registered_actor_slot(owner)->player.body.flags & 2)
        {
            clip_idx = (sint16)registered_actor_slot(owner)->body_playback.clip;
            if (clip_idx == 0x28)
                registered_actor_slot(owner)->player.body.action = 0x2A;
            else if (clip_idx == 0x27)
                registered_actor_slot(owner)->player.body.action = 0x29;
        }
    }
    if (volume)
    {
        choice = random_next();
        choice = ((sint32)(choice << 1) >> 15) + 0x19;
        multiplayer_play_voice(0, choice, owner, volume, 0, 0x8000, 0x3333, 0, 0, 0, 0);
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = flags | 0x40000000;
    }
    changed = multiplayer_select_body_clip(owner, prev, 0, 0, 0);
    frame = registered_actor_slot(owner)->body_playback.frame;
    multiplayer_advance_body_clip(owner, changed);
    if (!changed)
    {
        if ((sint16)registered_actor_slot(owner)->body_playback.frame < (sint16)frame)
        {
            do
            {
                ++frame;
                maximum = (sint16)registered_actor_slot(owner)->player.body.last_frame;
                reaction_frame = (sint16)frame;
                if (maximum < reaction_frame)
                {
                    frame = 0;
                    reaction_frame = 0;
                }
                reaction_accumulate_frame(owner, reaction_frame);
            } while ((sint16)registered_actor_slot(owner)->body_playback.frame < reaction_frame);
        }
        if ((sint16)frame < (sint16)registered_actor_slot(owner)->body_playback.frame)
        {
            do
            {
                ++frame;
                reaction_frame = (sint16)frame;
                reaction_accumulate_frame(owner, reaction_frame);
            } while (reaction_frame < (sint16)registered_actor_slot(owner)->body_playback.frame);
        }
    }
    x = registered_actor_slot(owner)->body_playback.frame;
    registered_actor_slot(owner)->player.body.saved_frame = (uint16)x;
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    registered_actor_slot(owner)->player.body.pos.wrap.x = x;
    registered_actor_slot(owner)->player.body.pos.wrap.y = y;
    registered_actor_slot(owner)->player.body.pos.wrap.z = z;
}

void multiplayer_update_body_action(uint32 owner)
{
    uint32 mode, flags, prev, src_x, src_y, src_z, action, changed = 0;
    uint32 x, y, z;
    sint32 forward_mag, side_mag, turn, saved_frame, cur_frame;

    FUNCTION_MARKER(0x80075D04, "LEVEL2P.BIN");
    mode = registered_actor_slot(owner)->player.body.flags;
    if (mode & 4)
    {
        if (!(mode & 8))
            goto apply_anim;
        multiplayer_local_motion(owner, &src_x, &src_y, &src_z);
        prev = registered_actor_slot(owner)->player.body.action;
        multiplayer_select_aim_action(owner, src_z, src_x);
        goto update_action;
    }

    multiplayer_local_motion(owner, &src_x, &src_y, &src_z);
    flags = registered_actor_slot(owner)->player.flags;
    prev = registered_actor_slot(owner)->player.body.action;
    if (flags & 0x6000000)
    {
        action = ((flags & 0x6000000) >> 25) + 0x2A;
        registered_actor_slot(owner)->player.body.action = action;
        registered_actor_slot(owner)->player.flags = flags & 0xF9FFFFFF;
        goto update_action;
    }
    if (registered_actor_slot(owner)->player.height_limit)
    {
        action = (sint32)src_y > 0 ? 0x15 : 0x14;
        goto store_action;
    }
    if (!registered_actor_slot(owner)->motion.grounded)
    {
        action = 0x12;
        if (registered_actor_slot(owner)->player.prev_grounded && registered_actor_slot(owner)->motion.vel.y < 0)
            action = 0x11;
        goto store_action;
    }
    if (!registered_actor_slot(owner)->player.prev_grounded)
    {
        action = 0x13;
        goto store_action;
    }
    if (flags & 0x600)
    {
        multiplayer_select_aim_action(owner, src_z, src_x);
        goto update_action;
    }
    if (flags & 0x800)
    {
        action = flags & 2 ? 0x10 : 8;
        goto store_action;
    }

    if ((sint32)motion_mag(src_z) <= 0x20000)
    {
        if ((sint32)motion_mag(src_x) <= 0x20000)
            goto turning;
    }
    forward_mag = motion_mag(src_z);
    side_mag = motion_mag(src_x);
    flags = registered_actor_slot(owner)->player.flags;
    if (side_mag < forward_mag)
    {
        if (flags & 2)
            action = (sint32)src_z > 0x20000 ? 10 : 11;
        else
            action = (sint32)src_z > 0x20000 ? 2 : 3;
    }
    else
    {
        if (flags & 2)
            action = (sint32)src_x > 0x20000 ? 13 : 12;
        else
            action = (sint32)src_x > 0x20000 ? 5 : 4;
    }
    goto store_action;

turning:
    turn = registered_actor_slot(owner)->motion.angular_vel.y;
    flags = registered_actor_slot(owner)->player.flags;
    if (turn > 0x10000)
        action = flags & 2 ? 15 : 7;
    else if (turn < -0x10000)
        action = flags & 2 ? 14 : 6;
    else
        action = flags & 2 ? 9 : 0;

store_action:
    registered_actor_slot(owner)->player.body.action = action;
update_action:
    changed = multiplayer_select_body_clip(owner, prev, src_z, src_x, src_y);
apply_anim:
    multiplayer_advance_body_clip(owner, changed);
    if (!changed)
    {
        saved_frame = (sint16)registered_actor_slot(owner)->player.body.saved_frame;
        cur_frame = (sint16)registered_actor_slot(owner)->body_playback.frame;
        if (saved_frame == cur_frame)
            return;
    }
    x = registered_actor_slot(owner)->body_playback.frame;
    registered_actor_slot(owner)->player.body.saved_frame = (uint16)x;
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    registered_actor_slot(owner)->player.body.pos.wrap.x = x;
    registered_actor_slot(owner)->player.body.pos.wrap.y = y;
    registered_actor_slot(owner)->player.body.pos.wrap.z = z;
}

uint32 multiplayer_attach_weapon(uint32 owner, uint32 reset)
{
    static const struct
    {
        uint32 model, bone;
        sint16 offset[4];
    } weapons[13] = {
        {0xD2242491, 21, {3, -1, 33, 0} },
        {0x1F2FC14D, 21, {8, -6, 34, 0} },
        {0xBC3FE9CC, 21, {14, 5, 39, 0} },
        {0xBB2224B4, 21, {7, 11, 25, 0} },
        {0x3F6C94E4, 21, {5, -3, 24, 0} },
        {0x4ED8A3AE, 21, {3, -3, 33, 0} },
        {0x18B9CDF6, 21, {3, -1, 46, 0} },
        {0xFFFFFFFF, 21, {3, -1, 46, 0} },
        {0x3C1B73C6, 21, {7, -3, 27, 0} },
        {0x0B0B1B0B, 21, {7, -2, 39, 0} },
        {0x582CBFCB, 21, {15, -3, 28, 0}},
        {0x5B24050A, 21, {15, -3, 28, 0}},
        {0x6EB4A258, 21, {-1, -1, 39, 0}},
    };

    uint32 idx, scale_x, scale_y, scale_z, axis;
    ACTOR_PART *part = &registered_actor_slot(owner)->parts[0];
    FUNCTION_MARKER(0x80078320, "LEVEL2P.BIN");
    part->playback.present = 1;
    if (reset)
        multiplayer_release_model(&part->playback, 0, 2);
    idx = registered_actor_slot(owner)->inventory.selection.active.kind;
    if (idx >= 13)
        runtime_error("Weapon model", idx);
    multiplayer_bind_model(&part->playback, weapons[idx].model, 0x57, 0);
    part->playback.owner_handle = actor_slot_handle(registered_actor_slot(owner));
    part->playback.parent = &registered_actor_slot(owner)->body_playback;
    scale_x = registered_actor_slot(owner)->scale.wrap.x;
    part->scale.wrap.x = scale_x;
    scale_y = registered_actor_slot(owner)->scale.wrap.y;
    part->scale.wrap.y = scale_y;
    scale_z = registered_actor_slot(owner)->scale.wrap.z;
    part->scale.wrap.z = scale_z;
    idx = registered_actor_slot(owner)->inventory.selection.active.kind;
    part->flags = 1;
    if (idx >= 13)
        runtime_error("Weapon bone", idx);
    part->bone = weapons[idx].bone;
    idx = registered_actor_slot(owner)->inventory.selection.active.kind;
    for (axis = 0; axis < 4; ++axis)
    {
        part->offset.bits[axis] = weapons[idx].offset[axis];
    }
    return 1;
}

static void multiplayer_setup_head_slot(uint32 owner)
{
    FUNCTION_MARKER(0x80078428, "LEVEL2P.BIN");
    ACTOR_SLOT *actor = registered_actor_slot(owner);
    ACTOR_PART *part = &actor->head_slot;
    part->playback.owner_handle = actor_slot_handle(actor);
    part->playback.parent = &actor->body_playback;
    part->bone = 13;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        part->scale.axis[axis] = actor->scale.axis[axis];
        part->offset.bits[axis] = 0;
    }
}

static void multiplayer_setup_body_camera(uint32 owner)
{
    FUNCTION_MARKER(0x800784A8, "LEVEL2P.BIN");
    ACTOR_SLOT *actor = registered_actor_slot(owner);
    actor->player.camera_bone = 13;
    actor->player.camera_offsets[0].vx = -200;
    actor->player.camera_offsets[0].vy = 0;
    actor->player.camera_offsets[0].vz = 55;
    actor->player.camera_offsets[1].vx = 30;
    actor->player.camera_offsets[1].vy = 200;
    actor->player.camera_offsets[1].vz = 25;
}

uint32 multiplayer_attach_player_model(uint32 owner)
{
    uint32 frame_count, idx;
    sint32 material_idx;
    FUNCTION_MARKER(0x800784E4, "LEVEL2P.BIN");
    material_idx = multiplayer_find_material(((level_loadout.player_models & 1) ? 0x96FE167F : 0xB94537A4));
    level_loadout.player_models += 1;
    registered_actor_slot(owner)->body_playback.present = 1;
    if (!multiplayer_initialize_model(&registered_actor_slot(owner)->body_playback, multiplayer_material_at(material_idx), 0x85, 0))
        return 0;
    registered_actor_slot(owner)->body_shapes = multiplayer_material_at(material_idx)->shapes;
    /* original state and sequence spans are unchecked */
    registered_actor_slot(owner)->body_playback.clip = (uint16)0;
    registered_actor_slot(owner)->body_playback.frame = (uint16)0;
    registered_actor_slot(owner)->body_playback.prev_frame = (uint16)3;
    idx = (sint16)registered_actor_slot(owner)->body_playback.clip;
    frame_count = model_clip(&registered_actor_slot(owner)->body_playback, idx)->frame_count;
    registered_actor_slot(owner)->player.body.last_frame = (uint16)(frame_count - 1);
    save_model_pose(&registered_actor_slot(owner)->body_playback);
    registered_actor_slot(owner)->body_playback.transition = (uint16)4;
    registered_actor_slot(owner)->body_playback.override_frame = (uint16)0xFFFF;
    if (!multiplayer_attach_weapon(owner, 0))
        return 0;
    multiplayer_setup_head_slot(owner);
    multiplayer_setup_body_camera(owner);
    return 1;
}

void multiplayer_build_body_matrix(uint32 owner)
{
    SVECTOR angles = {0};
    VECTOR translation = {0}, scale;
    MATRIX *matrix;
    PsxGteContext gte_ctx;
    FUNCTION_MARKER(0x80065A20, "LEVEL2P.BIN");
    scale.pad = 0;
    angles.vy = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.y >> 16);
    angles.vz = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.z >> 16);
    matrix = &registered_actor_slot(owner)->body_matrix;
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&gte_ctx);
    RotMatrixYXZ(&angles, matrix);
    psx_gte_restore_context(&gte_ctx);
    translation.vx = (sint16)(registered_actor_slot(owner)->player.body.pos.wrap.x >> 16);
    translation.vy = (sint16)(registered_actor_slot(owner)->player.body.pos.wrap.y >> 16);
    translation.vz = (sint16)(registered_actor_slot(owner)->player.body.pos.wrap.z >> 16);
    TransMatrix(matrix, &translation);
    scale.vx = registered_actor_slot(owner)->scale.x >> 4;
    scale.vy = registered_actor_slot(owner)->scale.y >> 4;
    scale.vz = registered_actor_slot(owner)->scale.z >> 4;
    slot_scale(matrix, &scale);
}

void multiplayer_missing_body_clips(void)
{
    FUNCTION_MARKER(0x8008BCC4, "LEVEL2P.BIN");
}

void multiplayer_update_body_pose(uint32 owner)
{
    FUNCTION_MARKER(0x800855FC, "LEVEL2P.BIN");
    multiplayer_update_model_pose(&registered_actor_slot(owner)->body_playback);
}

void multiplayer_pose_upper_body(uint32 owner)
{
    uint32 frames, scaled, weapon_kind, saved_frame;
    MODEL_ROTATION *pose, *extra;
    MODEL_ROTATION throw_pose[MODEL_JOINT_LIMIT];
    sint32 frame, first_frame, last_frame;
    FUNCTION_MARKER(0x8007CED8, "LEVEL2P.BIN");
    ACTOR_SLOT *actor = registered_actor_slot(owner);
    if (registered_actor_slot(owner)->player.flags & 0x1000)
        return;
    MODEL_INSTANCE *body = &actor->body_playback;
    MODEL_ROTATION *upper_pose = actor->upper_body;
    if (body->cur_pose != upper_pose)
        actor->base_pose = body->cur_pose;
    if (!actor->base_pose)
        runtime_error("Missing base player pose", owner);
    scaled = registered_actor_slot(owner)->motion.rot.wrap.x;
    frames = model_clip(body, 0x18)->frame_count;
    scaled = (sint32)(scaled + 0x2000000) >> 8;
    frame = ((sint32)(frames * scaled) >> 18) + 1;
    if (frame < 0)
        frame = 0;
    if (frame >= (sint32)frames)
        frame = (sint32)frames - 1;
    pose = multiplayer_decode_pose(body, 0x18, frame, upper_pose);
    memcpy(upper_pose, actor->base_pose, 9 * sizeof(*upper_pose));
    weapon_kind = registered_actor_slot(owner)->inventory.selection.active.kind;
    if (weapon_kind == 3 || weapon_kind == 10)
    {
        first_frame = (sint16)registered_actor_slot(owner)->player.throw_frame;
        last_frame = (sint16)registered_actor_slot(owner)->player.throw_end;
        saved_frame = registered_actor_slot(owner)->player.throw_frame;
        if (first_frame < last_frame)
            registered_actor_slot(owner)->player.throw_frame = (uint16)(saved_frame + 2);
        extra = multiplayer_decode_pose(body, 0x17, (uint32)(sint32)(sint16)registered_actor_slot(owner)->player.throw_frame, throw_pose);
        multiplayer_blend_spine(actor->base_pose + 9, pose + 9, upper_pose + 9, 5);
        memcpy(upper_pose + 14, extra + 14, 8 * sizeof(*upper_pose));
    }
    else
        multiplayer_blend_spine(actor->base_pose + 9, pose + 9, upper_pose + 9, 5);
    body->cur_pose = upper_pose;
}

static void multiplayer_blend_spine(const MODEL_ROTATION *base_pose, const MODEL_ROTATION *aim_pose, MODEL_ROTATION *blended_pose, uint32 count)
{
    FUNCTION_MARKER(0x80083774, "LEVEL2P.BIN");
    multiplayer_blend_quarter_pose(base_pose, aim_pose, blended_pose, count & 0xFF);
}

static uint32 quat_divide(uint32 numerator, uint32 divisor)
{
    if (!divisor)
        runtime_error("Original quaternion division BREAK 0x1C00", 0x80085658);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        runtime_error("Original quaternion division BREAK 0x1800", 0x80085658);
    return (uint32)((sint32)numerator / (sint32)divisor);
}

static void multiplayer_blend_quarter_pose(const MODEL_ROTATION *base_pose, const MODEL_ROTATION *aim_pose, MODEL_ROTATION *blended_pose, uint32 count)
{
    MODEL_ROTATION *end;
    uint32 idx, dot, negative, mag, divisor, angle, quarter, base_weight, aim_weight, blended_component, aim_sine, base_sine, weighted_component;
    sint32 left[4], right[4], c;
    FUNCTION_MARKER(0x80085658, "LEVEL2P.BIN");
    end = blended_pose + (count & 0xFF);
    while (blended_pose != end)
    {
        dot = 0;
        for (idx = 0; idx < 4; idx++)
        {
            left[idx] = base_pose->axis[idx];
            right[idx] = aim_pose->axis[idx];
            dot += left[idx] * (uint32)right[idx];
        }
        c = (sint32)(dot + 0x800) >> 12;
        negative = (uint32)c >> 31;
        if (c >= (sint32)(0x1000 - (uint32)POSE_DOT_TOLERANCE) && c <= (sint32)((uint32)POSE_DOT_TOLERANCE + 0x1000))
        {
            for (idx = 0; idx < 4; idx++)
            {
                blended_pose->axis[idx] = (sint16)right[idx];
            }
        }
        else
        {
            mag = negative ? 0 - (uint32)c : (uint32)c;
            if ((sint32)(0x1000 - mag) < POSE_LINEAR_THRESHOLD)
            {
                for (idx = 0; idx < 4; idx++)
                {
                    if (negative)
                        blended_component = ((left[idx] + right[idx] + 2) >> 2) - right[idx];
                    else
                        blended_component = right[idx] + ((left[idx] - right[idx] + 2) >> 2);
                    blended_pose->axis[idx] = (sint16)blended_component;
                }
            }
            else
            {
                divisor = SquareRoot12(((uint32)((sint32)(0x1000800 - mag * mag) >> 12)));
                angle = ratan2((sint32)divisor, (sint32)mag);
                quarter = (sint32)(angle + 2) >> 2;
                aim_sine = (uint32)rsin((sint32)(angle - quarter)) << 17;
                aim_weight = quat_divide(aim_sine, divisor);
                base_sine = (uint32)rsin((sint32)quarter) << 17;
                base_weight = quat_divide(base_sine, divisor);
                if (negative)
                    base_weight = 0 - base_weight;
                for (idx = 0; idx < 4; idx++)
                {
                    weighted_component = base_weight * left[idx] + aim_weight * right[idx] + 0x10000;
                    blended_pose->axis[idx] = (sint16)((sint32)weighted_component >> 17);
                }
            }
        }
        ++base_pose;
        ++aim_pose;
        ++blended_pose;
    }
}

void multiplayer_draw_player(uint32 owner)
{
    MATRIX saved;
    uint32 idx;
    uint32 bone, *ordering_table, kind;

    FUNCTION_MARKER(0x80077D70, "LEVEL2P.BIN");
    if (owner == actors.active_player)
    {
        if (registered_actor_slot(owner)->player.proj == 400 && !(registered_actor_slot(owner)->player.flags & 0x8000))
        {
            multiplayer_draw_model_actor(owner);
            multiplayer_draw_muzzle_flash(actor_muzzle_flash(owner));
        }
        if (registered_actor_slot(owner)->player.flags & 0x100)
            multiplayer_draw_scope(owner);
        else
        {
            idx = registered_actor_slot(owner)->inventory.selection.active.kind;
            multiplayer_draw_reticle(owner, level_weapons[idx].first_bone, level_weapons[idx].second_bone);
        }
        return;
    }
    saved = registered_actor_slot(owner)->matrix;
    registered_actor_slot(owner)->matrix = registered_actor_slot(owner)->body_matrix;
    registered_actor_slot(owner)->body_playback.max_depth_flags |= 0x8000;
    registered_actor_slot(owner)->body_playback.flags &= ~0x20;
    multiplayer_draw_model_actor(owner);
    bone = registered_actor_slot(owner)->parts[0].bone;
    multiplayer_pose_slot(owner, &registered_actor_slot(owner)->body_playback, &registered_actor_slot(owner)->parts[0], bone);
    multiplayer_draw_model_part(&registered_actor_slot(owner)->parts[0]);
    ordering_table = level_disp.ordering;
    kind = level_disp.packet_idx;
    multiplayer_draw_cached_model(&registered_actor_slot(owner)->body_playback, ordering_table, kind, player_body_ordering(owner));
    registered_actor_slot(owner)->matrix = saved;
}

void multiplayer_apply_damage(uint32 owner, uint32 damage, uint32 target)
{
    uint32 player = 0, flags, health, score_player, change, award;
    FUNCTION_MARKER(0x8004B60C, "LEVEL2P.BIN");
    if ((sint32)registered_actor_slot(owner)->damage_delay > 0)
        return;
    if (target && registered_actor_slot(target)->flags & 1)
        player = target;
    else if (target)
    {
        flags = registered_actor_slot(target)->roles;
        if (flags & 0x1000)
            player = actors.players[0];
        else if (flags & 0x2000)
            player = actors.players[1];
    }
    if (player)
    {
        flags = registered_actor_slot(player)->player.effect_flags;
        if (flags & 0x40)
            damage <<= registered_actor_slot(player)->player.damage_shift & 31;
        if (flags & 0x80)
            damage = (sint32)damage >> ((uint32)registered_actor_slot(player)->player.reduction_shift & 31);
    }
    health = registered_actor_slot(owner)->health - damage;
    registered_actor_slot(owner)->health = health;
    if ((sint32)health <= 0)
    {
        if (!(registered_actor_slot(owner)->flags & 0x20000000))
        {
            if (target)
            {
                flags = registered_actor_slot(target)->roles;
                score_player = 0;
                change = 1;
                award = 0;
                if (flags & 0x1000)
                {
                    score_player = actors.players[0];
                    if (owner == score_player)
                    {
                        score_player = owner;
                        change = 0xFFFFFFFF;
                        award = 1;
                    }
                    else if (owner == actors.players[1])
                        award = 1;
                }
                else if (flags & 0x2000)
                {
                    if (owner == actors.players[0])
                    {
                        score_player = actors.players[1];
                        award = 1;
                    }
                    else if (owner == actors.players[1])
                    {
                        score_player = owner;
                        change = 0xFFFFFFFF;
                        award = 1;
                    }
                }
                if (award)
                    multiplayer_add_score(score_player, change);
            }
            registered_actor_slot(owner)->frame_flags = registered_actor_slot(owner)->frame_flags | 0x4000;
            registered_actor_slot(owner)->flags = registered_actor_slot(owner)->flags | 0x20000000;
        }
        registered_actor_slot(owner)->health = 0;
    }
    if (!target || !(registered_actor_slot(target)->flags & 0x10000000))
        return;
    if (registered_actor_slot(target)->roles & 0x1000)
    {
        player = actors.players[0];
        if (owner != player)
        {
            multiplayer_count_marked_hit(player);
            return;
        }
    }
    if (registered_actor_slot(target)->roles & 0x2000)
    {
        player = actors.players[1];
        if (owner != player)
            multiplayer_count_marked_hit(player);
    }
}

void multiplayer_add_score(uint32 player, uint32 change)
{
    uint32 clock, deadline, points, limit;
    FUNCTION_MARKER(0x8007D310, "LEVEL2P.BIN");
    if (multiplayer_match.finished)
        return;

    if (!registered_actor_slot(player)->player.score)
    {
        clock = level_timing.ticks;
        deadline = registered_actor_slot(player)->player.score_deadline;
        if ((sint32)(clock - deadline) < 0 && (sint32)change > 0)
        {
            registered_actor_slot(player)->player.score_deadline = clock;
            goto score_limit;
        }
    }
    points = (uint16)registered_actor_slot(player)->player.score + change;
    registered_actor_slot(player)->player.score = (sint16)points;
    if ((sint32)change > 0)
        registered_actor_slot(player)->player.flags = registered_actor_slot(player)->player.flags | 0x8000000;
    else if ((sint16)points < 0)
    {
        clock = level_timing.ticks;
        registered_actor_slot(player)->player.score = 0;
        registered_actor_slot(player)->player.score_deadline = clock + 150;
    }
score_limit:
    limit = multiplayer_match.limits.score_limit;
    if (limit != 0xFFFFFFFF && (uint32)registered_actor_slot(player)->player.score >= limit)
        multiplayer_finish_match();
}

static void multiplayer_release_player(uint32 owner)
{
    FUNCTION_MARKER(0x80077F84, "LEVEL2P.BIN");
    multiplayer_release_model_actor(owner);
}

void multiplayer_register_players_ammo(void)
{
    FUNCTION_MARKER(0x8005C7F0, "LEVEL2P.BIN");
    multiplayer_register_ammo_text(actors.players[0]);
    multiplayer_register_ammo_text(actors.players[1]);
}

static void multiplayer_install_player_callbacks(uint32 owner)
{
    FUNCTION_MARKER(0x800782D4, "LEVEL2P.BIN");
    registered_actor_slot(owner)->update = multiplayer_update_player;
    registered_actor_slot(owner)->draw = multiplayer_draw_player;
    registered_actor_slot(owner)->hit = multiplayer_player_hit;
    registered_actor_slot(owner)->events = multiplayer_player_events;
    registered_actor_slot(owner)->touch = multiplayer_player_touch;
    registered_actor_slot(owner)->destroy = multiplayer_release_player;
}

uint32 multiplayer_create_player(void)
{
    uint32 owner;
    FUNCTION_MARKER(0x8007863C, "LEVEL2P.BIN");
    owner = multiplayer_allocate_actor(3, 0x994, level_weapons[level_loadout.kinds[0]].model_id, 0x147, 0, 20, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 1;
    registered_actor_slot(owner)->flags = 1;
    registered_actor_slot(owner)->col_mask = 0x88204651;
    registered_actor_slot(owner)->identifier = (uint8)0;
    registered_actor_slot(owner)->motion.speed_limit = 0x240000;
    multiplayer_install_player_callbacks(owner);
    if (multiplayer_attach_player_model(owner))
        return owner;
    game_heap_release(registered_actor_slot(owner)->heap_reservation);
    return 0;
}

static void multiplayer_restore_player_controls(uint32 owner, uint32 bind_player)
{
    uint32 flags, value, player, view_handle, target;
    FUNCTION_MARKER(0x80078148, "LEVEL2P.BIN");
    registered_actor_slot(owner)->flags = 0x29;
    registered_actor_slot(owner)->roles = 0x20000;
    player = registered_actor_slot(owner)->player.port;
    registered_actor_slot(owner)->roles = player ? 0x22000 : 0x21000;
    registered_actor_slot(owner)->player.prev_grounded = 1;
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->inventory.selection.active.slot = (uint8)0;
    flags &= 0x480000;
    registered_actor_slot(owner)->player.flags = flags;
    registered_actor_slot(owner)->player.prev_flags = flags;
    value = level_weapons[0].recoil;
    registered_actor_slot(owner)->player.fire_interval = value;
    player = 0xFFFFFFFF;
    if (bind_player)
        player = registered_actor_slot(owner)->player.port;
    multiplayer_stand_player(owner, player);
    registered_actor_slot(owner)->player.switching_weapon = 0;
    registered_actor_slot(owner)->player.kick_step = 0;
    registered_actor_slot(owner)->player.kick = 0;
    registered_actor_slot(owner)->recovery_stamp = 0;
    registered_actor_slot(owner)->player.damage_kind = 0xFFFFFFFF;
    registered_actor_slot(owner)->centers.local.y = (sint16)0xFF9C;
    registered_actor_slot(owner)->bounds_radius = (uint16)200;
    registered_actor_slot(owner)->col_radius = (uint16)100;
    registered_actor_slot(owner)->motion.contact_threshold = (uint16)0x80;
    view_handle = registered_actor_slot(owner)->view_handle;
    target = 0;
    /* TODO: Original nonzero handle uses an unchecked low16 table index */
    if (view_handle)
        target = actor_id(actor_slot(view_handle & 0xFFFF));
    if (target)
    {
        ACTOR_CAMERA *tracking = &registered_actor_slot(target)->camera;
        registered_actor_slot(owner)->motion.rot.wrap.x = 0;
        registered_actor_slot(owner)->player.sight.pitch = 0;
        registered_actor_slot(owner)->player.sight.pitch_input = 0;
        registered_actor_slot(owner)->player.sight.pitch_error = 0;
        multiplayer_apply_camera_pitch(owner, tracking);
    }
    multiplayer_tick_effects(owner, 1);
    multiplayer_resume_effects(owner);
    player = actors.players[0];
    if (owner == player)
        player = actors.players[1];
    if (player)
        multiplayer_resume_effects(player);
    multiplayer_clear_scoreboard(owner);
    registered_actor_slot(owner)->player.body.damage = 0;
}

static void multiplayer_initialize_player(uint32 owner)
{
    LEVEL_WEAPON *row;
    uint32 available_slot = 0xFFFFFFFF, first_special = 0xFFFFFFFF, initial_health, reserve, count, idx, weapon, cheats, frame_flags, amount;
    FUNCTION_MARKER(0x8005D0DC, "LEVEL2P.BIN");
    multiplayer_reset_statistics();
    initial_health = registered_actor_slot(owner)->initial_health;
    registered_actor_slot(owner)->frame_flags = 0;
    registered_actor_slot(owner)->action_flags = 0;
    registered_actor_slot(owner)->script_flags = 0;
    registered_actor_slot(owner)->motion.grounded = 0;
    registered_actor_slot(owner)->health = initial_health;
    multiplayer_restore_player_controls(owner, 1);
    count = level_loadout.count;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx)
    {
        weapon = level_loadout.kinds[idx];
        row = &level_weapons[weapon];
        if (row->flags & 1)
        {
            row->ammo = 0;
            weapon = level_loadout.kinds[idx];
            level_weapons[weapon].reserve_limit = 0;
        }
        cheats = player_progress.active_cheats;
        amount = level_weapons[level_loadout.kinds[idx]].reserve_limit;
        registered_actor_slot(owner)->inventory.ceiling[idx] = (uint16)amount;
        if (!(cheats & 0x40))
        {
            amount = level_weapons[level_loadout.kinds[idx]].ammo;
        }
        registered_actor_slot(owner)->inventory.reserve[idx] = (uint16)amount;
        reserve = (sint32)(sint16)registered_actor_slot(owner)->inventory.reserve[idx];
        registered_actor_slot(owner)->inventory.loaded[idx] = (uint16)0;
        if ((sint32)reserve != -1)
        {
            if ((sint16)available_slot == -1)
                available_slot = idx;
            if ((sint16)first_special == -1)
            {
                if (level_weapons[level_loadout.kinds[idx]].flags & 8)
                    first_special = idx;
            }
        }
    }
    if ((sint16)first_special == -1)
    {
        count = level_loadout.count;
        for (idx = 0; (sint32)idx < (sint32)count; ++idx)
        {
            if (level_weapons[level_loadout.kinds[idx]].flags & 8)
            {
                registered_actor_slot(owner)->inventory.reserve[idx] = (uint16)0;
                break;
            }
        }
    }
    if ((sint16)available_slot == -1)
    {
        registered_actor_slot(owner)->inventory.reserve[0] = (uint16)0;
        registered_actor_slot(owner)->inventory.selection.active.slot = (uint8)0;
    }
    else
        registered_actor_slot(owner)->inventory.selection.active.slot = (uint8)available_slot;
    multiplayer_install_player_callbacks(owner);
    frame_flags = registered_actor_slot(owner)->frame_flags;
    registered_actor_slot(owner)->frame_flags = frame_flags | 0x20000;
    multiplayer_check_anim_conditions(owner);
    multiplayer_update_anim_streams(owner);
    registered_actor_slot(owner)->motion.dir = 1;
    registered_actor_slot(owner)->motion.prev_dir = 1;
    registered_actor_slot(owner)->motion.vel.wrap.y = 0;
    multiplayer_equip_weapon(owner);
    multiplayer_add_score(owner, 0);
}

void multiplayer_setup_player(uint32 owner)
{
    uint32 player, initial_lives, sight_y, port, mode, angle, delta, prev, gain, aim_mode;
    FUNCTION_MARKER(0x800786F4, "LEVEL2P.BIN");
    player = actors.players[0];
    registered_actor_slot(owner)->player.port = (uint8)(owner == player ? 0 : 1);
    registered_actor_slot(owner)->initial_health = 0x200000;
    registered_actor_slot(owner)->health = 0x200000;
    multiplayer_restore_player_controls(owner, 0);
    registered_actor_slot(owner)->player.effect_flags = 0;
    registered_actor_slot(owner)->col_height = 0xF00000;
    registered_actor_slot(owner)->player.standing_height = 0xF00000;
    initial_lives = level_parameters.lives;
    port = registered_actor_slot(owner)->player.port;
    registered_actor_slot(owner)->player.flags = 0x400000;
    registered_actor_slot(owner)->player.sight.limit_x = (uint16)0xD0;
    registered_actor_slot(owner)->player.analog_mode = (sint8)0xFF;
    registered_actor_slot(owner)->player.sight.limit_y = (uint16)0x2B;
    registered_actor_slot(owner)->player.initial_lives = initial_lives;
    multiplayer_configure_pad(owner, port);
    registered_actor_slot(owner)->player.charge_ticks = 0;
    registered_actor_slot(owner)->player.throw_ticks = 0;
    registered_actor_slot(owner)->player.kick = 0;
    registered_actor_slot(owner)->player.kick_step = 0;
    registered_actor_slot(owner)->player.trigger_held = 0;
    registered_actor_slot(owner)->player.control_delay = 0;
    multiplayer_set_actor_property(owner, 14, 0);
    multiplayer_set_actor_property(owner, 2, 0);
    registered_actor_slot(owner)->motion.camera_rot.wrap.x = 0;
    registered_actor_slot(owner)->motion.camera_rot.wrap.y = 0;
    registered_actor_slot(owner)->motion.camera_rot.wrap.z = 0;
    registered_actor_slot(owner)->motion.grounded = 1;
    registered_actor_slot(owner)->player.body.action = 0;
    registered_actor_slot(owner)->player.body.saved_frame = (uint16)0xFFFF;
    registered_actor_slot(owner)->player.spawn_count = 0;
    registered_actor_slot(owner)->player.scoreboard_visible = 0;
    multiplayer_init_ammo_labels();
    multiplayer_place_player_at_spawn(owner);
    mode = registered_actor_slot(owner)->player.sight.mode;
    if (mode < 2)
    {
        angle = registered_actor_slot(owner)->motion.rot.wrap.x;
        delta = registered_actor_slot(owner)->motion.angular_vel.wrap.x;
        angle += delta;
        gain = registered_actor_slot(owner)->player.sight.pitch_input;
        prev = registered_actor_slot(owner)->player.sight.pitch;
        registered_actor_slot(owner)->player.sight.pitch_error = angle - (prev - (gain << 2));
        angle = registered_actor_slot(owner)->motion.rot.wrap.y;
        delta = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
        angle += delta;
        gain = registered_actor_slot(owner)->player.sight.yaw_input;
        prev = registered_actor_slot(owner)->player.sight.yaw;
        registered_actor_slot(owner)->player.sight.yaw_error = angle - (prev + (gain << 3));
    }
    else
    {
        angle = registered_actor_slot(owner)->motion.rot.wrap.x;
        delta = registered_actor_slot(owner)->motion.angular_vel.wrap.x;
        prev = registered_actor_slot(owner)->player.sight.pitch;
        registered_actor_slot(owner)->player.sight.pitch_error = angle + delta - prev;
        angle = registered_actor_slot(owner)->motion.rot.wrap.y;
        delta = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
        prev = registered_actor_slot(owner)->player.sight.yaw;
        registered_actor_slot(owner)->player.sight.yaw_error = angle + delta - prev;
    }
    multiplayer_build_actor_matrix(owner);
    multiplayer_refresh_col_bounds(owner);
    sint32 scope_material = multiplayer_find_material(0x3C8662);
    if (scope_material <= 0)
        registered_actor_slot(owner)->player.scope_material = 0;
    else
        registered_actor_slot(owner)->player.scope_material = multiplayer_material_at(scope_material);
    registered_actor_slot(owner)->saved_draw = registered_actor_slot(owner)->draw;
    registered_actor_slot(owner)->player.proj = 400;
    registered_actor_slot(owner)->player.proj_step = 1;
    aim_mode = multiplayer_weapon_aim_mode(owner);
    registered_actor_slot(owner)->player.sight.mode = aim_mode;
    if (aim_mode == 5)
    {
        registered_actor_slot(owner)->player.sight.x = (uint16)0x10E;
        sight_y = 0x37;
    }
    else
    {
        registered_actor_slot(owner)->player.sight.x = (uint16)0x100;
        sight_y = 0x47;
    }
    registered_actor_slot(owner)->player.sight.y = (uint16)sight_y;
    registered_actor_slot(owner)->player.sight.offset_x = (uint16)0;
    registered_actor_slot(owner)->player.sight.offset_y = (uint16)0;
    registered_actor_slot(owner)->player.sight.prev_mode = aim_mode;
}

void multiplayer_respawn_player(uint32 owner)
{
    uint32 view_handle, target = 0, flags;
    FUNCTION_MARKER(0x8005D708, "LEVEL2P.BIN");
    multiplayer_spawn_player(owner, 1);
    view_handle = registered_actor_slot(owner)->view_handle;
    /* original handle index and target are unchecked */
    if (view_handle)
        target = actor_id(actor_slot(view_handle & 0xFFFF));
    multiplayer_reset_camera(target);
    flags = level_disp.scene_flags;
    flags &= 0xFFFFFFFD;
    flags &= 0xFFFFF9FF;
    level_disp.scene_flags = flags;
}

void multiplayer_start_life(void)
{
    char filename[32];
    const char *format;
    uint32 channel, owner, next, kind, flags, active, idx;
    sint32 mission, stage;
    int len;
    FUNCTION_MARKER(0x8005D490, "LEVEL2P.BIN");
    fputs("InitNewLife()...\n", stdout);
    fputs("Turning off all sounds including looping ones...\n", stdout);
    for (channel = 1; channel < 24; ++channel)
    {
        multiplayer_stop_voice(channel);
    }
    level_audio.pending_keys = 0;
    terrain.near_depth = 250;
    level_audio.paused_clock = 0;
    level_audio.voices_saved = 0;
    level_audio.music_requested = 0;
    level_audio.starting_life = 1;
    level_audio.music_deferred = 0;
    level_audio.music_started = 0;
    level_text.objective_count = 0;
    DrawSync(0);
    owner = actor_id(actors.head);
    while (owner)
    {
        kind = registered_actor_slot(owner)->kind;
        next = actor_id(registered_actor_slot(owner)->next);
        if (!kind || kind > 3 && kind != 8)
            multiplayer_remove_actor(owner);
        owner = next;
    }
    multiplayer_stop_music();
    file_set_read_callback(FILE_MODULE_MULTIPLAYER, multiplayer_continue_stream);
    multiplayer_release_scripts();
    multiplayer_flush_deferred_releases();
    multiplayer_initialize_scripts();
    multiplayer_reset_face_animations();
    multiplayer_reset_desc_flags();
    multiplayer_initialize_desc_events();
    multiplayer_spawn_player(actors.players[0], 0);
    multiplayer_reset_camera(actors.cameras[0]);
    multiplayer_reset_spawn_queue();
    multiplayer_reset_compartment_request();
    multiplayer_spawn_player(actors.players[1], 0);
    multiplayer_reset_camera(actors.cameras[1]);
    multiplayer_send_initialize(actors.players[0], 0);
    multiplayer_send_initialize(actors.players[1], 0);
    level_disp.scene_flags &= 0xFFFFFFFD;
    multiplayer_after_life_start();
    multiplayer_prepare_night_sky();
    multiplayer_prepare_sky_gradient();
    multiplayer_clear_impact_marks();
    multiplayer_load_initial_compartments();
    active = level_audio.music_started;
    level_audio.music_requested = 1;
    if (active)
    {
        fputs("\nWARNING: Tried to reactivate music a second time. Ayo needs to know...\n", stdout);
        return;
    }
    level_audio.music_started = 1;
    sound_set_irq_callback(spu_level2p_irq_callback);
    idx = level_parameters.stage - 1;
    mission = multiplayer_music_maps[idx].mission;
    flags = game_settings.dialogue;
    stage = multiplayer_music_maps[idx].stage;
    format = flags ? "\\data\\msn%d\\lvl%d\\m%d_%da.vb" : "\\data\\msn%d\\lvl%d\\m%d_%d.vb";
    len = snprintf(filename, sizeof(filename), format, mission, stage, mission, stage);
    if (len < 0 || len >= sizeof(filename))
        abort();
    music_stream_start_path(1, filename, len + 1);
}

static void multiplayer_spawn_player(uint32 owner, uint32 mode)
{
    uint32 value;
    FUNCTION_MARKER(0x8005D3B8, "LEVEL2P.BIN");
    /* the mode carrier is not consumed by 5D0DC */
    multiplayer_initialize_player(owner);
    ++registered_actor_slot(owner)->player.spawn_count;
    if (mode)
        multiplayer_select_respawn_point(owner);
    else
    {
        multiplayer_place_player_at_spawn(owner);
        multiplayer_send_initialize(owner, 0);
    }
    value = actors.update_stamp;
    registered_actor_slot(owner)->bounds_stamp = value - 1;
    multiplayer_build_actor_matrix(owner);
    multiplayer_build_body_matrix(owner);
    multiplayer_refresh_col_bounds(owner);
}

SCENE_DESCRIPTOR *multiplayer_find_player_desc(uint32 player)
{
    SCENE_DESCRIPTOR *desc;
    uint32 count, idx;
    FUNCTION_MARKER(0x8006F800, "LEVEL2P.BIN");
    count = level_scene.desc_count;
    desc = level_scene.descs;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx, ++desc)
    {
        if (desc->identity == 0x8877B646)
        {
            if (((uint32)desc->placement.selector) == player)
                return desc;
        }
    }
    multiplayer_fatal_gradient(4, 0x38);
    return 0;
}

static uint32 multiplayer_place_player_at_spawn(uint32 owner)
{
    SCENE_DESCRIPTOR *spawn_desc;
    uint32 port, pos_x, pos_y, pos_z, rot_x, rot_y, actor_yaw, actor_pitch, x, y, z, pitch, yaw, roll, delta, prev;
    FUNCTION_MARKER(0x8006F890, "LEVEL2P.BIN");
    port = registered_actor_slot(owner)->player.port;
    spawn_desc = multiplayer_find_player_desc(port);
    pos_x = spawn_desc->placement.pos.x;
    registered_actor_slot(owner)->motion.pos.wrap.x = pos_x << 16;
    pos_y = spawn_desc->placement.pos.y;
    registered_actor_slot(owner)->motion.pos.wrap.y = pos_y << 16;
    pos_z = spawn_desc->placement.pos.z;
    registered_actor_slot(owner)->motion.pos.wrap.z = pos_z << 16;
    rot_x = spawn_desc->placement.rot.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    registered_actor_slot(owner)->motion.rot.wrap.x = rot_x << 16;
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    rot_y = spawn_desc->placement.rot.y;
    pitch = registered_actor_slot(owner)->motion.rot.wrap.x;
    registered_actor_slot(owner)->motion.rot.wrap.y = rot_y << 16;
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
    roll = spawn_desc->placement.rot.z;
    registered_actor_slot(owner)->motion.frame_pos.wrap.x = x;
    registered_actor_slot(owner)->motion.frame_pos.wrap.y = y;
    registered_actor_slot(owner)->motion.frame_pos.wrap.z = z;
    registered_actor_slot(owner)->motion.frame_rot.wrap.x = pitch;
    registered_actor_slot(owner)->motion.frame_rot.wrap.y = yaw;
    roll <<= 16;
    registered_actor_slot(owner)->motion.rot.wrap.z = roll;
    registered_actor_slot(owner)->motion.frame_rot.wrap.z = roll;
    registered_actor_slot(owner)->player.sight.pitch = pitch;
    actor_yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
    registered_actor_slot(owner)->player.sight.yaw = actor_yaw;
    actor_pitch = registered_actor_slot(owner)->motion.rot.wrap.x;
    delta = registered_actor_slot(owner)->motion.angular_vel.wrap.x;
    prev = registered_actor_slot(owner)->player.sight.pitch;
    registered_actor_slot(owner)->player.sight.pitch_error = actor_pitch + delta - prev;
    actor_yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
    delta = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
    prev = registered_actor_slot(owner)->player.sight.yaw;
    registered_actor_slot(owner)->player.sight.yaw_error = actor_yaw + delta - prev;
    return 1;
}

uint32 multiplayer_select_respawn_point(uint32 owner)
{
    uint32 point[3];
    SCENE_DESCRIPTOR *descs, *spawn_desc;
    uint32 other, count, idx, random, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, floor_y, pitch, yaw;
    uint32 candidates = 0, safe = 0, sel, prev, height, delta;
    sint32 spawn_distance;
    FUNCTION_MARKER(0x8006F9B8, "LEVEL2P.BIN");
    other = actors.players[0];
    descs = level_scene.descs;
    count = level_scene.desc_count;
    if (owner == other)
        other = actors.players[1];
    /* original table and player pointers are unchecked */
    spawn_desc = descs;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx, ++spawn_desc)
    {
        if (spawn_desc->flags & 3)
            continue;
        if (spawn_desc->identity != 0xFD092133)
            continue;
        /* borrow the initialized point for each distance query */
        point[0] = (uint32)spawn_desc->placement.pos.x << 16;
        candidates += 1;
        point[1] = (uint32)spawn_desc->placement.pos.y << 16;
        point[2] = (uint32)spawn_desc->placement.pos.z << 16;
        if (distance_xz_from_origin(point, registered_actor_slot(owner)->motion.pos.axis) > 0x7CFFFFF)
        {
            if (distance_xz_from_origin(point, registered_actor_slot(other)->motion.pos.axis) > 0x7CFFFFF)
                safe += 1;
        }
    }
    if (!candidates)
        return multiplayer_place_player_at_spawn(owner);
    random = random_next();
    random *= safe;
    sel = (sint32)random >> 15;
    spawn_desc = descs;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx, ++spawn_desc)
    {
        if (spawn_desc->flags & 3)
            continue;
        if (spawn_desc->identity != 0xFD092133)
            continue;
        point[0] = (uint32)spawn_desc->placement.pos.x << 16;
        point[1] = (uint32)spawn_desc->placement.pos.y << 16;
        point[2] = (uint32)spawn_desc->placement.pos.z << 16;
        spawn_distance = distance_xz_from_origin(point, registered_actor_slot(owner)->motion.pos.axis);
        if (spawn_distance <= 0x7CFFFFF && safe)
            continue;
        spawn_distance = distance_xz_from_origin(point, registered_actor_slot(other)->motion.pos.axis);
        if (spawn_distance <= 0x7CFFFFF && safe)
            continue;
        prev = sel;
        sel -= 1;
        if (prev)
            continue;
        pos_x = spawn_desc->placement.pos.x;
        registered_actor_slot(owner)->motion.pos.wrap.x = pos_x << 16;
        pos_y = spawn_desc->placement.pos.y;
        registered_actor_slot(owner)->motion.pos.wrap.y = pos_y << 16;
        pos_z = spawn_desc->placement.pos.z;
        registered_actor_slot(owner)->motion.pos.wrap.z = pos_z << 16;
        rot_x = spawn_desc->placement.rot.x;
        registered_actor_slot(owner)->motion.rot.wrap.x = rot_x << 16;
        rot_y = spawn_desc->placement.rot.y;
        registered_actor_slot(owner)->motion.rot.wrap.y = rot_y << 16;
        rot_z = spawn_desc->placement.rot.z;
        registered_actor_slot(owner)->motion.rot.wrap.z = rot_z << 16;
        height = multiplayer_query_floor(registered_actor_slot(owner)->motion.pos.axis, 0, 1, 0, 0, 1);
        floor_y = (sint16)height;
        if ((sint32)floor_y != -0x7FFF)
        {
            spawn_desc->placement.pos.y = (sint16)height;
            registered_actor_slot(owner)->motion.pos.wrap.y = floor_y << 16;
        }
        pitch = registered_actor_slot(owner)->motion.rot.wrap.x;
        registered_actor_slot(owner)->player.sight.pitch = pitch;
        yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
        registered_actor_slot(owner)->player.sight.yaw = yaw;
        pitch = registered_actor_slot(owner)->motion.rot.wrap.x;
        delta = registered_actor_slot(owner)->motion.angular_vel.wrap.x;
        prev = registered_actor_slot(owner)->player.sight.pitch;
        registered_actor_slot(owner)->player.sight.pitch_error = pitch + delta - prev;
        yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
        delta = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
        prev = registered_actor_slot(owner)->player.sight.yaw;
        registered_actor_slot(owner)->player.sight.yaw_error = yaw + delta - prev;
        return 1;
    }
    return 0;
}

static void multiplayer_after_life_start(void)
{
    FUNCTION_MARKER(0x8005C828, "LEVEL2P.BIN");
}

void multiplayer_after_graphics_reset(void)
{
    FUNCTION_MARKER(0x8005C830, "LEVEL2P.BIN");
}
