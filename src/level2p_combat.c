#include "level2p_combat.h"

#include "psx_gte.h"

#include "actors.h"
#include "animation.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_contacts.h"
#include "level2p_effects.h"
#include "level2p_explosions.h"
#include "level2p_music.h"
#include "level2p_parts.h"
#include "level2p_world.h"
#include "models.h"

static uint32 multiplayer_test_target_radius(uint32 owner, uint32 target);

static uint32 firing_timer(const FIRE_INTERVAL *interval)
{
    uint32 base, random;
    base = (uint8)interval->base;
    if (interval->range)
    {
        random = random_next();
        base += (uint32)((sint32)(random * interval->range) >> 15);
    }
    return base;
}

static uint32 firing_angle(uint32 angle, uint32 spread, uint32 narrow)
{
    sint32 range = (sint16)spread, delta;
    if (narrow)
    {
        delta = range >> 1;
        if (range)
        {
            delta = (-range >> 1) + (((sint32)random_next() * range) >> 15);
        }
    }
    else
    {
        delta = -range;
        if (range)
        {
            delta = (((sint32)random_next() * (range * 2)) >> 15) - range;
        }
    }
    return angle + ((uint32)delta << 16);
}

static void firing_point(uint32 target, SVECTOR *point)
{
    uint32 target_height, target_y;
    point->vx = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.x >> 16));
    target_height = registered_actor_slot(target)->col_height;
    target_y = registered_actor_slot(target)->motion.pos.wrap.y;
    point->vy = (sint32)(target_y - ((sint32)target_height >> 1)) >> 16;
    point->vz = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.z >> 16));
}

static uint32 firing_spawn(uint32 owner, const ACTOR_WEAPON *weapon, const SVECTOR *point, struct ACTOR_PART *weapon_part, const SCENE_COMBAT *combat, uint32 special)
{
    if (special)
    {
        return multiplayer_create_rocket(owner, weapon->yaw, weapon->pitch, point, 0, 0, 0, 0x13F1, 0x800, 0x10000, 0x08000451);
    }

    return multiplayer_create_bullet(owner, weapon->yaw, weapon->pitch, point, weapon_part, 0, 0, (uint32)combat->bullet_damage << 16, 0, 0, 0x13F4, 0x800, 0, 0x08000401);
}

static void firing_sound(uint32 owner, const ACTOR_WEAPON *weapon, uint32 force_special)
{
    uint32 choice, bank;
    choice = weapon->sample;
    if ((sint32)choice < 0)
        return;
    bank = weapon->bank;
    if ((sint32)bank < 0)
    {
        bank = registered_actor_slot(owner)->playback.material->sound_bank;
    }
    multiplayer_play_voice((sint16)bank, choice, owner, 0x10000, 0, 0x10000, 0x1800, 0, 0, (force_special ? 3 : (weapon->projectile == 0x1773 ? 3 : 0)), 0);
}

static void multiplayer_fire_actor_weapon(uint32 owner, uint32 target, uint32 kind, struct ACTOR_PART *weapon_part)
{
    PROJECTILE_STATE *shot;
    SVECTOR point;
    const ACTOR_WEAPON *weapon;
    ACTOR_FIRE *fire;
    uint32 player, spread, mode, shot_delay, pitch, yaw, pitch_offset, yaw_offset, remaining_shots, action_flags, shots_left, player_flags, heading, base_pitch, base_yaw, special, projectile;
    const SVECTOR *target_point;
    sint32 angle;
    FUNCTION_MARKER(0x80051F80, "LEVEL2P.BIN");
    fire = &registered_actor_slot(owner)->fire;
    SCENE_DESCRIPTOR *scene_entry = registered_actor_slot(owner)->desc;
    mode = fire->mode;
    spread = registered_actor_slot(owner)->steering.spread;
    if ((kind & 0xFF) > 4)
        runtime_error("Actor weapon index", kind);
    weapon = &actor_weapons[kind & 0xFF];
    if (mode == 0)
    {
        shot_delay = fire->shot_delay;
        shot_delay = shot_delay ? shot_delay - 1 : 0;
        shots_left = fire->shots_left;
        fire->shot_delay = (uint8)shot_delay;
        if (!shots_left)
        {
            if (fire->burst_delay)
                fire->burst_delay = (uint8)(fire->burst_delay - 1);
        }
        goto finish;
    }
    if (mode == 2)
    {
        firing_point(target, &point);
        target_point = &point;
        special = weapon->projectile == 0x1773;
        projectile = firing_spawn(owner, weapon, target_point, weapon_part, &scene_entry->combat, special);
        if (special)
        {
            if (projectile)
            {
                pitch = registered_actor_slot(projectile)->motion.rot.wrap.x;
                registered_actor_slot(projectile)->motion.rot.wrap.x = firing_angle(pitch, spread, 0);
                yaw = registered_actor_slot(projectile)->motion.rot.wrap.y;
                registered_actor_slot(projectile)->motion.rot.wrap.y = firing_angle(yaw, spread, 0);
                shot = actor_projectile(projectile);
                registered_actor_slot(projectile)->motion.speed = 0x820000;
                shot->lifetime = (uint16)(((uint32)shot->lifetime) << 1);
                firing_sound(owner, weapon, 1);
            }
        }
        else if (projectile)
        {
            multiplayer_offset_tracer(projectile, owner);
            player = actors.players[0];
            player_flags = registered_actor_slot(player)->player.flags;
            pitch = registered_actor_slot(projectile)->motion.rot.wrap.x;
            registered_actor_slot(projectile)->motion.rot.wrap.x = firing_angle(pitch, spread, (player_flags & 2) != 0);
            yaw = registered_actor_slot(projectile)->motion.rot.wrap.y;
            registered_actor_slot(projectile)->motion.rot.wrap.y = firing_angle(yaw, spread, 0);
        }
        multiplayer_trigger_muzzle_flash(actor_muzzle_flash(owner));
        fire->mode = (uint8)0;
        goto finish;
    }
    if (mode != 1 && mode != 3 && mode != 4)
        goto finish;
    if (!fire->burst_delay)
    {
        fire->burst_delay = (uint8)firing_timer(&weapon->intervals[2]);
        fire->shots_left = (uint8)firing_timer(&weapon->intervals[1]);
        fire->shot_delay = (uint8)0;
        goto finish;
    }
    shot_delay = fire->shot_delay;
    if (shot_delay)
    {
        fire->shot_delay = (uint8)(shot_delay - 1);
        goto finish;
    }
    if (!fire->shots_left)
    {
        fire->burst_delay = (uint8)(fire->burst_delay - 1);
        goto finish;
    }
    fire->shot_delay = (uint8)firing_timer(&weapon->intervals[0]);
    heading = multiplayer_relative_heading(owner, target);
    angle = (sint16)(uint32)multiplayer_relative_heading(owner, target);
    if ((sint16)heading < 0)
        angle = -angle;
    if (angle < 350)
        mode = fire->mode;
    else
    {
        mode = fire->mode;
        if (mode != 4)
        {
            if (mode != 3)
                goto finish;
            mode = fire->mode;
        }
    }
    target_point = NULL;
    if (mode != 3)
    {
        firing_point(target, &point);
        target_point = &point;
    }
    special = weapon->projectile == 0x1773;
    projectile = firing_spawn(owner, weapon, target_point, weapon_part, &scene_entry->combat, special);
    if (special)
    {
        if (mode == 3)
        {
            if (projectile)
            {
                shot = actor_projectile(projectile);
                registered_actor_slot(projectile)->motion.speed = 0x960000;
                shot->lifetime = (uint16)(((uint32)shot->lifetime) << 1);
            }
        }
        else if (projectile)
        {
            pitch = registered_actor_slot(projectile)->motion.rot.wrap.x;
            registered_actor_slot(projectile)->motion.rot.wrap.x = firing_angle(pitch, spread, 0);
            yaw = registered_actor_slot(projectile)->motion.rot.wrap.y;
            yaw = firing_angle(yaw, spread, 0);
            shot = actor_projectile(projectile);
            registered_actor_slot(projectile)->motion.rot.wrap.y = yaw;
            registered_actor_slot(projectile)->motion.speed = 0x960000;
            shot->lifetime = (uint16)(((uint32)shot->lifetime) << 1);
        }
    }
    else if (projectile)
    {
        multiplayer_offset_tracer(projectile, owner);
        if (mode != 3)
        {
            player = actors.players[0];
            player_flags = registered_actor_slot(player)->player.flags;
            if (player_flags & 2)
            {
                pitch_offset = (uint32)((sint32)(random_next() * 40) >> 15) - 20;
                base_pitch = registered_actor_slot(projectile)->motion.rot.wrap.x;
                registered_actor_slot(projectile)->motion.rot.wrap.x = base_pitch + (pitch_offset << 16);
                yaw_offset = (uint32)((sint32)(random_next() * 180) >> 15) - 90;
                base_yaw = registered_actor_slot(projectile)->motion.rot.wrap.y;
                registered_actor_slot(projectile)->motion.rot.wrap.y = base_yaw + (yaw_offset << 16);
            }
            else
            {
                pitch = registered_actor_slot(projectile)->motion.rot.wrap.x;
                registered_actor_slot(projectile)->motion.rot.wrap.x = firing_angle(pitch, spread, 0);
                yaw = registered_actor_slot(projectile)->motion.rot.wrap.y;
                registered_actor_slot(projectile)->motion.rot.wrap.y = firing_angle(yaw, spread, 0);
            }
        }
    }
    multiplayer_trigger_muzzle_flash(actor_muzzle_flash(owner));
    firing_sound(owner, weapon, 0);
    remaining_shots = fire->shots_left - 1;
    fire->shots_left = (uint8)remaining_shots;
    if (!(remaining_shots & 0xFF))
    {
        action_flags = registered_actor_slot(owner)->action_flags;
        registered_actor_slot(owner)->action_flags = action_flags | 1;
        fire->shots_left = (uint8)0;
    }
finish:;
    fire->prev_mode = fire->mode;
}

static void multiplayer_aim_between_points(const uint32 origin[3], const uint32 target[3], uint32 angles[3], sint32 height)
{
    uint32 x_sq, sum;
    sint32 x, z, y, angle, len;
    FUNCTION_MARKER(0x800450D8, "LEVEL2P.BIN");

    z = (sint32)(target[2] - origin[2]) >> 16;

    angle = ratan2((sint32)(target[0] - origin[0]) >> 16, z);
    angles[1] = (uint32)angle << 16;

    x = (sint32)(target[0] - origin[0]) >> 16;
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, x);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);

    y = (sint32)(target[1] - origin[1] - (height >> 1)) >> 16;
    x_sq = xport_gte_read_data(25);
    xport_gte_read_data(26);
    sum = x_sq + xport_gte_read_data(27);
    /* retain the original sqrt call's lzcs side effect */
    xport_gte_write_data(30, sum);
    len = SquareRoot0((sint32)sum);
    angle = ratan2(y, len);
    angles[0] = 0 - ((uint32)angle << 16);
}

void multiplayer_weapon_anchor(uint32 owner, uint32 *anchor, uint32 first_bone, uint32 second_bone, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, SVECTOR *first_output, SVECTOR *second_output)
{
    FUNCTION_MARKER(0x800451CC, "LEVEL2P.BIN");
    if (slot)
    {
        multiplayer_transform_model_point(slot, second_bone, second_output);
        multiplayer_transform_model_point(slot, first_bone, first_output);
    }
    else
    {
        multiplayer_model_slot(owner, &registered_actor_slot(owner)->playback, second_bone, second_output, second_offset, 0);
        multiplayer_model_slot(owner, &registered_actor_slot(owner)->playback, first_bone, first_output, first_offset, 0);
    }
    anchor[0] = (uint32)second_output->vx << 16;
    anchor[1] = (uint32)second_output->vy << 16;
    anchor[2] = (uint32)second_output->vz << 16;
}

static void multiplayer_copy_actor_rot(uint32 owner, uint32 rot[3])
{
    uint32 rot_x, rot_y, rot_z;
    FUNCTION_MARKER(0x800452B0, "LEVEL2P.BIN");
    rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
    rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
    rot_z = registered_actor_slot(owner)->motion.rot.wrap.z;
    rot[0] = rot_x;
    rot[1] = rot_y;
    rot[2] = rot_z;
}

static void multiplayer_aim_delayed_projectile(uint32 owner, uint32 moving)
{
    PROJECTILE_STATE *shot;
    const uint32 *target;
    uint32 ox, col_mask, oy, oz;
    sint32 distance, speed;
    FUNCTION_MARKER(0x80045444, "LEVEL2P.BIN");
    shot = actor_projectile(moving);
    target = registered_actor_slot(owner)->player.sight.target.axis;
    ox = registered_actor_slot(owner)->player.sight.origin.wrap.x;
    oy = registered_actor_slot(owner)->player.sight.origin.wrap.y;
    oz = registered_actor_slot(owner)->player.sight.origin.wrap.z;
    registered_actor_slot(moving)->motion.pos.wrap.x = ox;
    registered_actor_slot(moving)->motion.pos.wrap.y = oy;
    registered_actor_slot(moving)->motion.pos.wrap.z = oz;
    multiplayer_aim_between_points(registered_actor_slot(moving)->motion.pos.axis, target, registered_actor_slot(moving)->motion.rot.axis, 0);
    distance = multiplayer_horizontal_distance(registered_actor_slot(moving)->motion.pos.axis, target);
    speed = registered_actor_slot(moving)->motion.speed;
    if (!speed)
    {
        runtime_error("original motion division BREAK 0x1c00", 0x800454BC);
        return;
    }
    if (speed == -1 && distance == (sint32)0x80000000)
    {
        runtime_error("original motion division BREAK 0x1800", 0x800454D4);
        return;
    }
    shot->restore_delay = (uint8)((uint32)(distance / speed) + 1);
    col_mask = registered_actor_slot(moving)->col_mask;
    shot->restored_flags = col_mask;
    registered_actor_slot(moving)->col_mask = registered_actor_slot(moving)->col_mask & 0xF7FFF9FF;
}

static void multiplayer_copy_actor_pos(uint32 owner, uint32 pos[3])
{
    FUNCTION_MARKER(0x80045520, "LEVEL2P.BIN");
    pos[0] = registered_actor_slot(owner)->motion.pos.wrap.x;
    pos[1] = registered_actor_slot(owner)->motion.pos.wrap.y;
    pos[2] = registered_actor_slot(owner)->motion.pos.wrap.z;
}

static void multiplayer_aim_at_camera_focus(uint32 owner, uint32 origin[3], uint32 angles[3])
{
    FUNCTION_MARKER(0x80045544, "LEVEL2P.BIN");
    multiplayer_aim_between_points(origin, registered_actor_slot(owner)->camera.focus.axis, angles, 0);
}

static void multiplayer_aim_from_point_pair(uint32 origin[3], uint32 angles[3], const SVECTOR *target, const SVECTOR *start_point, const SVECTOR *end_point)
{
    FUNCTION_MARKER(0x800452D0, "LEVEL2P.BIN");
    aim_from_points(origin, angles, target, start_point, end_point);
}

void multiplayer_aim_projectile(uint32 owner, uint32 moving, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 timed)
{
    FUNCTION_MARKER(0x80045570, "LEVEL2P.BIN");
    SVECTOR first_point = {0}, second_point = {0};
    uint32 handle, related, kind, direct;
    if (timed)
    {
        multiplayer_aim_delayed_projectile(owner, moving);
        return;
    }
    if (registered_actor_slot(owner)->flags & 1)
    {
        if (registered_actor_slot(owner)->player.flags & 0x100)
        {
            handle = registered_actor_slot(owner)->view_handle;
            related = resolve_actor_handle(handle);
            if (related)
            {
                multiplayer_copy_actor_pos(related, registered_actor_slot(moving)->motion.pos.axis);
                multiplayer_aim_at_camera_focus(related, registered_actor_slot(moving)->motion.pos.axis, registered_actor_slot(moving)->motion.rot.axis);
                return;
            }
        }
    }
    if (!(slot ? slot->playback.present : registered_actor_slot(owner)->playback.present))
    {
        multiplayer_copy_actor_pos(owner, registered_actor_slot(moving)->motion.pos.axis);
        multiplayer_copy_actor_rot(owner, registered_actor_slot(moving)->motion.rot.axis);
        return;
    }
    kind = registered_actor_slot(moving)->kind;
    direct = kind == 0x13F3;
    if (kind == 0x13F1)
        direct = registered_actor_slot(owner)->flags & 1;
    multiplayer_weapon_anchor(owner, registered_actor_slot(moving)->motion.pos.axis, first_bone, second_bone, slot, first_offset, second_offset, &first_point, &second_point);
    if (direct)
        multiplayer_copy_actor_rot(owner, registered_actor_slot(moving)->motion.rot.axis);
    else
        multiplayer_aim_from_point_pair(registered_actor_slot(moving)->motion.pos.axis, registered_actor_slot(moving)->motion.rot.axis, explicit_point, &first_point, &second_point);
}

static uint32 multiplayer_has_clear_sight(uint32 owner, uint32 target, uint32 limit)
{
    sint16 difference[3];
    SVECTOR bone;
    SVECTOR n, impact;
    uint32 fraction, start[3], end[3], model, owner_x, owner_y, owner_z, target_y, target_x, target_y_raw, target_z, col_height, bone_z, bone_idx;
    FUNCTION_MARKER(0x80054718, "LEVEL2P.BIN");
    if (!live_actor(owner) || !live_actor(target) || !registered_actor_slot(owner)->steering.allocation)
        return 0;
    owner_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    target_x = registered_actor_slot(target)->motion.pos.wrap.x;
    difference[0] = (sint32)(owner_x - target_x) >> 16;
    owner_y = registered_actor_slot(owner)->motion.pos.wrap.y;
    target_y_raw = registered_actor_slot(target)->motion.pos.wrap.y;
    difference[1] = (sint32)(owner_y - target_y_raw) >> 16;
    owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
    target_z = registered_actor_slot(target)->motion.pos.wrap.z;
    difference[2] = (sint32)(owner_z - target_z) >> 16;
    bone_idx = registered_actor_slot(owner)->steering.sight_bone;
    model = registered_actor_slot(owner)->playback.present;
    if (!model)
        return 0;
    multiplayer_model_slot(owner, &registered_actor_slot(owner)->playback, bone_idx, &bone, NULL, NULL);
    bone_z = bone.vz;
    start[0] = ((uint32)bone.vx) << 16;
    start[1] = ((uint32)bone.vy) << 16;
    start[2] = bone_z << 16;
    end[0] = registered_actor_slot(target)->motion.pos.wrap.x;
    target_y = registered_actor_slot(target)->motion.pos.wrap.y;
    col_height = registered_actor_slot(target)->col_height;
    end[1] = target_y - col_height;
    end[2] = registered_actor_slot(target)->motion.pos.wrap.z;

    if ((sint32)multiplayer_approximate_distance(difference[0], difference[1], difference[2]) >= (sint32)limit)
        return 0;
    return multiplayer_trace_world(start, end, &n, &impact, &fraction, &registered_actor_slot(owner)->impact, 0) >> 31;
}

uint32 multiplayer_test_nearest_player_radius(uint32 owner)
{
    uint32 target;
    FUNCTION_MARKER(0x80054948, "LEVEL2P.BIN");
    target = multiplayer_nearest_player(owner);
    return multiplayer_test_target_radius(owner, target);
}

static uint32 multiplayer_test_target_radius(uint32 owner, uint32 target)
{
    SVECTOR anchor_a, anchor_b, dir, delta;
    MATRIX matrix;
    uint32 radius, has_skeleton, view_handle, quat_yz, anchor_a_y, anchor_b_y, first_bone, second_bone, delta_x, reference, offset, steering_allocation;
    uint32 word0, word1, q0, q1, q2, q3, square2, square3, diagonal;
    uint32 x, y, z, a, b, c;
    FUNCTION_MARKER(0x80054978, "LEVEL2P.BIN");
    if (!live_actor(target))
        return 0;
    radius = registered_actor_slot(owner)->bounds_radius;
    ACTOR_SLOT *player = registered_actor_slot(target);
    if (!radius)
    {
        steering_allocation = registered_actor_slot(owner)->steering.allocation;
        if (steering_allocation)
            radius = (uint16)registered_actor_slot(owner)->steering.bounds_radius;
    }
    /* legacy repair: a missing model cannot define the query axis */
    if (!player->playback.present)
        return 0;
    has_skeleton = player->playback.skeleton != NULL;
    if (has_skeleton)
    {
        const SCENE_MATERIAL *anchors = player->playback.material;
        view_handle = registered_actor_slot(owner)->view_handle;
        offset = anchors->anchor_bones[1];
        reference = 0;
        if (view_handle)
            reference = resolve_actor_handle(view_handle);
        offset <<= 3;
        const MODEL_INSTANCE *playback = &player->playback;
        const MODEL_ROTATION *pose = playback->cur_pose;
        if (!pose || !reference)
            return 0;
        word0 = rot_xy(pose, offset >> 3);
        word1 = rot_zw(pose, offset >> 3);
        q0 = (sint16)word0;
        q1 = (sint32)word0 >> 16;
        q2 = (sint16)word1;
        q3 = (sint32)word1 >> 16;
        xport_gte_write_control(0, q3 << 16 | q0 & 0xFFFF);
        quat_yz = q1 << 16 | q2 & 0xFFFF;
        xport_gte_write_control(1, quat_yz);
        xport_gte_write_control(3, quat_yz);
        xport_gte_write_control(2, (0 - q2) & 0xFFFF | q3 << 16);
        xport_gte_write_control(4, 0 - q0);
        xport_gte_write_data(0, q3 << 17 | q0 << 1 & 0xFFFF);
        xport_gte_write_data(1, 0);
        xport_gte_execute(0x486012);
        square3 = q3 * q3;
        a = xport_gte_read_data(25);
        b = xport_gte_read_data(26);
        c = xport_gte_read_data(27);
        xport_gte_write_data(0, q1 << 1 & 0xFFFF);
        xport_gte_write_data(1, q3 << 1);
        a -= 0x1000;
        xport_gte_execute(0x486012);
        matrix.m[0][0] = (sint16)a;
        matrix.m[1][0] = (sint16)b;
        matrix.m[2][0] = (sint16)c;
        a = xport_gte_read_data(25);
        b = xport_gte_read_data(26);
        c = xport_gte_read_data(27);
        square2 = q2 * q2;
        xport_gte_write_data(0, (0 - (q1 << 1)) << 16);
        xport_gte_write_data(1, q0 << 1);
        b -= 0x1000;
        xport_gte_execute(0x486012);
        diagonal = (((uint32)((sint32)square2 >> 12) + (uint32)((sint32)square3 >> 12)) << 1) - 0x1000;
        matrix.m[0][1] = (sint16)a;
        matrix.m[1][1] = (sint16)b;
        matrix.m[2][1] = (sint16)c;
        a = xport_gte_read_data(25);
        b = xport_gte_read_data(26);
        matrix.m[0][2] = (sint16)a;
        matrix.m[1][2] = (sint16)b;
        matrix.m[2][2] = (sint16)diagonal;
        uint32 joint = offset >> 3;
        if (joint >= MODEL_JOINT_LIMIT)
            runtime_error("Invalid target joint", joint);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            matrix.t[axis] = playback->joint_pos[joint].axis[axis];
        }
        gte_SetRotMatrix(&matrix);
        gte_SetTransMatrix(&matrix);
        {
            const SVECTOR *tip = &anchors->anchor_offsets[1];
            xport_gte_write_data(0, (uint16)tip->vx | (uint32)(uint16)tip->vy << 16);
            xport_gte_write_data(1, (uint16)tip->vz | (uint32)(uint16)tip->pad << 16);
        }
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        anchor_a.vx = (sint16)x;
        anchor_a.vy = (sint16)y;
        anchor_a.vz = (sint16)z;
        x = (uint16)anchor_a.vx;
        y = (uint16)anchor_a.vy;
        anchor_b.vz = (sint16)((uint32)((uint16)anchor_a.vz) + 100);
        anchor_b.vx = (sint16)x;
        anchor_b.vy = (sint16)y;
        SetRotMatrix(&player->matrix);
        SetTransMatrix(&player->matrix);
        xport_gte_write_data(0, (uint16)anchor_a.vx | (uint32)(uint16)anchor_a.vy << 16);
        xport_gte_write_data(1, (uint16)anchor_a.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        anchor_a.vx = (sint16)x;
        anchor_a.vy = (sint16)y;
        anchor_a.vz = (sint16)z;
        anchor_a_y = (uint16)anchor_a.vy;
        a = (uint16)registered_actor_slot(reference)->camera.eye_height;
        anchor_a.vy = (sint16)(anchor_a_y + a);
        xport_gte_write_data(0, (uint16)anchor_b.vx | (uint32)(uint16)anchor_b.vy << 16);
        xport_gte_write_data(1, (uint16)anchor_b.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        anchor_b.vx = (sint16)x;
        anchor_b.vy = (sint16)y;
        anchor_b.vz = (sint16)z;
        anchor_b_y = (uint16)anchor_b.vy;
        a = (uint16)registered_actor_slot(reference)->camera.eye_height;
        anchor_b.vy = (sint16)(anchor_b_y + a);
    }
    else
    {
        first_bone = level_weapons[player->inventory.selection.active.kind].first_bone;
        if (!player->playback.present)
            return 0;
        multiplayer_model_slot(target, &player->playback, first_bone, &anchor_a, 0, 0);
        second_bone = level_weapons[player->inventory.selection.active.kind].second_bone;
        if (!player->playback.present)
            return 0;
        multiplayer_model_slot(target, &player->playback, second_bone, &anchor_b, 0, 0);
    }
    dir.vx = (sint16)((uint16)anchor_b.vx - (uint16)anchor_a.vx);
    dir.vy = (sint16)((uint16)anchor_b.vy - (uint16)anchor_a.vy);
    dir.vz = (sint16)((uint16)anchor_b.vz - (uint16)anchor_a.vz);
    slot_normalize(&dir);
    x = (uint16)player->centers.world.x;
    anchor_a.vx = (sint16)x;
    y = (uint16)player->centers.world.y;
    anchor_a.vy = (sint16)y;
    z = (uint16)player->centers.world.z;
    anchor_a.vz = (sint16)z;
    a = (uint16)registered_actor_slot(owner)->centers.world.x;
    anchor_b.vx = (sint16)a;
    b = (uint16)registered_actor_slot(owner)->centers.world.y;
    anchor_b.vy = (sint16)b;
    delta_x = a - x;
    c = (uint16)registered_actor_slot(owner)->centers.world.z;
    delta.vx = (sint16)delta_x;
    delta.vy = (sint16)(b - y);
    anchor_b.vz = (sint16)c;
    delta.vz = (sint16)(c - z);
    y = delta.vy;
    xport_gte_write_control(0, delta.vx);
    z = delta.vz;
    xport_gte_write_control(2, y);
    xport_gte_write_control(4, z);
    y = dir.vy;
    z = dir.vz;
    xport_gte_write_data(9, dir.vx);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x178000C);
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    delta.vx = (sint16)x;
    delta.vy = (sint16)y;
    delta.vz = (sint16)z;
    y = (uint16)delta.vy;
    z = (uint16)delta.vz;
    xport_gte_write_data(9, ((uint16)delta.vx));
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);
    radius *= radius;
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    return (sint32)(x + y + xport_gte_read_data(27)) <= (sint32)radius;
}

uint32 multiplayer_test_visibility(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result)
{
    FUNCTION_MARKER(0x80057B04, "LEVEL2P.BIN");
    return test_actor_visibility(owner, target, property, range, check_actors, store_result, 1);
}
