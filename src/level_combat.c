#include "level_combat.h"
#include "lan.h"

#include "psx_gte.h"

#include "actors.h"
#include "animation.h"
#include "controls.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "hud.h"
#include "level_actors.h"
#include "level_camera.h"
#include "level_collision.h"
#include "level_contacts.h"
#include "level_controls.h"
#include "level_effects.h"
#include "level_explosions.h"
#include "level_models.h"
#include "level_music.h"
#include "level_parts.h"
#include "level_steering.h"
#include "level_world.h"
#include "models.h"
#include "shell_progress.h"

static void level_aim_between_points(const uint32 origin[3], const uint32 target[3], uint32 angles[3], sint32 height);
static uint32 level_test_target_radius(uint32 owner, uint32 target);

static void level_draw_rotated_weapon(uint32 owner)
{
    SVECTOR point = {0};
    MATRIX saved, *matrix;
    uint32 pos[3], rot[3];
    uint32 x, y, z, recoil_pitch, recoil_yaw, actor_angle;
    FUNCTION_MARKER(0x8005D8B0, "LEVEL.BIN");
    point.vz = (sint16)registered_actor_slot(owner)->properties[11];
    matrix = &registered_actor_slot(owner)->matrix;
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, (uint16)point.vz);
    xport_gte_execute(0x480012);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    point.vx = x;
    point.vy = y;
    point.vz = z;
    xport_gte_read_control(31);
    pos[0] = (uint32)point.vx << 16;
    pos[2] = (uint32)point.vz << 16;
    pos[1] = (uint32)point.vy << 16;
    recoil_pitch = registered_actor_slot(owner)->properties[12];
    actor_angle = registered_actor_slot(owner)->motion.rot.wrap.x;
    rot[0] = actor_angle + (recoil_pitch << 16);
    recoil_yaw = registered_actor_slot(owner)->properties[13];
    actor_angle = registered_actor_slot(owner)->motion.rot.wrap.y;
    rot[2] = 0;
    rot[1] = actor_angle + (recoil_yaw << 16);
    saved = *matrix;
    level_build_scaled_matrix(pos, rot, registered_actor_slot(owner)->scale.axis, matrix);
    level_draw_model_actor(owner);
    *matrix = saved;
    level_draw_muzzle_flash(actor_muzzle_flash(owner));
}

static void level_update_aim_actor(uint32 owner)
{
    SVECTOR aim;
    uint32 gunner = 0, candidate, frame_flags, yaw, candidate_kind, player_flags, action_flags, firing, camera_height, yaw_speed, turn_input, yaw_delta, focus_y, horizontal_distance, pitch, trigger_held, fire_delay, projectile_flags, recoil_z, pitch_offset, yaw_offset, support_flags, mode, recovery_handle, target;
    uint32 pad_idx, root, heading, reference, delta, input, product;
    uint32 prev_mode, min_focus_y, spawn_flags, candidate_height, recoil_pitch, recoil_yaw, aim_mode, max_focus_y, spawn_roles, candidate_y, shot_pitch, shot_yaw, x, y, z, created;
    sint32 base_height, floor_y, focus_z, actor_y, focus_x, vertical, step;
    FUNCTION_MARKER(0x8005DA24, "LEVEL.BIN");
    support_flags = registered_actor_slot(owner)->support_flags;
    if (!(support_flags & 1) && registered_actor_slot(owner)->properties[4])
    {
        frame_flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->frame_flags = frame_flags | 0x2000;
    }
    level_check_anim_conditions(owner);
    yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
    level_set_actor_property(owner, 8, yaw);
    level_update_anim_streams(owner);
    heading = level_actor_property(8, owner);
    mode = registered_actor_slot(owner)->properties[9];
    registered_actor_slot(owner)->motion.rot.wrap.y = heading;
    if (mode)
    {
        candidate = actor_id(actors.head);
        while (candidate)
        {
            candidate_kind = registered_actor_slot(candidate)->kind;
            if (candidate_kind == 1)
            {
                player_flags = registered_actor_slot(candidate)->player.flags;
                if (player_flags & 0x4000)
                {
                    recovery_handle = registered_actor_slot(candidate)->player.recovery_handle;
                    if (resolve_actor_handle(recovery_handle) == owner)
                    {
                        gunner = candidate;
                        break;
                    }
                }
            }
            candidate = actor_id(registered_actor_slot(candidate)->next);
        }
        if (!gunner)
        {
            action_flags = registered_actor_slot(owner)->action_flags;
            recovery_handle = registered_actor_slot(owner)->parent_handle;
            registered_actor_slot(owner)->action_flags = action_flags | 0x400;
            target = resolve_actor_handle(recovery_handle);
            if (target)
                registered_actor_slot(target)->roles |= 0x4000;
        }
        else
        {
            floor_y = (sint16)(registered_actor_slot(gunner)->motion.floor_y >> 16);
            actor_y = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
            pad_idx = registered_actor_slot(gunner)->player.port;
            base_height = actor_y - (floor_y + 95);
            support_flags = registered_actor_slot(owner)->support_flags;
            root = actors.cameras[0];
            ACTOR_CAMERA *tracking = &registered_actor_slot(root)->camera;
            if (support_flags & 1)
            {
                recovery_handle = registered_actor_slot(owner)->parent_handle;
                target = resolve_actor_handle(recovery_handle);
                if (target)
                    registered_actor_slot(target)->roles &= 0xFFFFBFFF;
            }
            firing = level_action_held(pad_idx, 0);
            registered_actor_slot(owner)->properties[5] = firing != 0;
            prev_mode = registered_actor_slot(owner)->properties[10];
            aim_mode = registered_actor_slot(owner)->properties[9];
            if (prev_mode != aim_mode)
            {
                camera_height = base_height;
                camera_height <<= 16;
                tracking->eye_height = base_height;
                tracking->eye_offset.wrap.y = camera_height;
                tracking->eye_target.wrap.y = camera_height;
                tracking->focus_height = base_height - 2;
                tracking->focus_target.wrap.y = camera_height;
                tracking->focus_offset.wrap.y = camera_height;
            }
            input = level_read_digital_axis(pad_idx, 3, 1);
            if (!input && level_input.ports[0].analog)
                input = level_read_axis(pad_idx, 3, 1);
            if (modern_active)
            {
                registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
                registered_actor_slot(owner)->motion.rot.wrap.y += input;
            }
            else if (input + 0x10000 > 0x20000)
            {
                yaw_speed = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
                turn_input = yaw_speed * 3 + input;
                heading = registered_actor_slot(owner)->motion.rot.wrap.y;
                yaw_delta = (sint32)turn_input >> 1;
                registered_actor_slot(owner)->motion.rot.wrap.y = heading + yaw_delta;
            }
            else
            {
                yaw_speed = registered_actor_slot(owner)->motion.angular_vel.wrap.y;
                heading = registered_actor_slot(owner)->motion.rot.wrap.y;
                yaw_delta = (sint32)yaw_speed >> 4;
                registered_actor_slot(owner)->motion.rot.wrap.y = heading + yaw_delta;
            }
            const SCENE_DESCRIPTOR *desc = registered_actor_slot(owner)->desc;
            reference = desc->placement.rot.y;
            reference <<= 16;
            while ((sint32)reference < -0x08000000)
            {
                reference += 0x10000000;
            }
            while ((sint32)reference > 0x08000000)
            {
                reference -= 0x10000000;
            }
            heading = registered_actor_slot(owner)->motion.rot.wrap.y;
            while ((sint32)heading < -0x08000000)
            {
                heading += 0x10000000;
            }
            while ((sint32)heading > 0x08000000)
            {
                heading -= 0x10000000;
            }
            registered_actor_slot(owner)->motion.rot.wrap.y = heading;
            delta = heading - reference;
            while ((sint32)delta < -0x08000000)
            {
                delta += 0x10000000;
            }
            while ((sint32)delta > 0x08000000)
            {
                delta -= 0x10000000;
            }
            if (((sint32)delta < 0 ? 0 - delta : delta) > 0x02940000)
            {
                if ((sint32)delta < 0)
                    registered_actor_slot(owner)->motion.rot.wrap.y = reference - 0x02940000;
                else if ((sint32)delta > 0)
                    registered_actor_slot(owner)->motion.rot.wrap.y = reference + 0x02940000;
            }
            input = level_read_digital_axis(pad_idx, 2, 0);
            if (modern_active)
            {
                /* original elevation stops are 60 up and 110 down at a range of 200 */
                sint32 elevation = prev_mode == aim_mode ? (sint32)registered_actor_slot(owner)->motion.rot.wrap.x : 0;
                elevation -= (sint32)input / 2;
                if (elevation > 190 * 65536)
                    elevation = 190 * 65536;
                if (elevation < -328 * 65536)
                    elevation = -328 * 65536;
                registered_actor_slot(owner)->motion.rot.wrap.x = (uint32)elevation;
            }
            else
            {
                if (!input && level_input.ports[pad_idx].analog)
                {
                    input = level_read_axis(pad_idx, 2, 0);
                    if (!input)
                        input = level_read_modified_axis(pad_idx, 0, 2, 0);
                }
                step = (sint32)input >> 3;
                if (step)
                {
                    if (step > 0x30000)
                        step = 0x30000;
                    if (step < -0x30000)
                        step = -0x30000;
                    focus_y = tracking->focus_target.wrap.y;
                    focus_y += step;
                    min_focus_y = base_height - 60;
                    min_focus_y <<= 16;
                    max_focus_y = base_height + 110;
                    max_focus_y <<= 16;
                    tracking->focus_target.wrap.y = focus_y;
                    if ((sint32)max_focus_y < (sint32)focus_y)
                        tracking->focus_target.wrap.y = max_focus_y;
                    if ((sint32)tracking->focus_target.wrap.y < (sint32)min_focus_y)
                        tracking->focus_target.wrap.y = min_focus_y;
                }
                focus_z = ((sint16)(tracking->focus_target.wrap.z >> 16));
                focus_x = ((sint16)(tracking->focus_target.wrap.x >> 16));
                xport_gte_write_data(9, focus_x);
                xport_gte_write_data(10, focus_x);
                xport_gte_write_data(11, focus_z);
                xport_gte_execute(0xA00428);
                vertical = ((sint16)(tracking->focus_target.wrap.y >> 16)) - base_height;
                x = xport_gte_read_data(25);
                y = xport_gte_read_data(26);
                z = xport_gte_read_data(27);
                (void)y;
                horizontal_distance = SquareRoot0((sint32)(x + z));
                pitch = ratan2(vertical, (sint32)horizontal_distance);
                registered_actor_slot(owner)->motion.rot.wrap.x = (0 - pitch) << 16;
            }
            ACTOR_SLOT *player = registered_actor_slot(gunner);
            player->player.sight.yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
            player->player.sight.pitch = registered_actor_slot(owner)->motion.rot.wrap.x;
        }
    }
    else
    {
        support_flags = registered_actor_slot(owner)->support_flags;
        if (support_flags & 1)
        {
            recovery_handle = registered_actor_slot(owner)->parent_handle;
            target = resolve_actor_handle(recovery_handle);
            if (target)
                registered_actor_slot(target)->roles |= 0x4000;
        }
    }
    trigger_held = registered_actor_slot(owner)->properties[5];
    if (!trigger_held)
    {
        registered_actor_slot(owner)->properties[6] = 0;
    }
    else
    {
        fire_delay = registered_actor_slot(owner)->properties[6];
        if ((sint32)fire_delay > 0)
        {
            registered_actor_slot(owner)->properties[6] = fire_delay - 1;
        }
        else
        {
            mode = registered_actor_slot(owner)->properties[9];
            if (mode)
            {
                if (gunner)
                    level_build_actor_matrix(owner);
                created = level_create_bullet(owner, 0x94, 0x38, 0, 0, 0, 0, 0x50000, 0, 0, 0x13F4, 0, 0, 0);
                if (created)
                {
                    if (gunner)
                    {
                        registered_actor_slot(created)->motion.rot.wrap.x = registered_actor_slot(owner)->motion.rot.wrap.x;
                        registered_actor_slot(created)->motion.rot.wrap.y = registered_actor_slot(owner)->motion.rot.wrap.y;
                    }
                    registered_actor_slot(created)->col_mask = lan_coop() ? 0x08000451 : 0x08000450;
                    spawn_flags = registered_actor_slot(created)->flags;
                    spawn_roles = registered_actor_slot(created)->roles;
                    registered_actor_slot(created)->flags = spawn_flags | 0x2000;
                    registered_actor_slot(created)->roles = spawn_roles | 0x20;
                    product = random_next() * 100;
                    if ((sint32)product >> 15 >= 51)
                        level_create_delayed_sound(owner, registered_actor_slot(owner)->motion.pos.axis, 0xCCCC);
                }
                if (gunner)
                {
                    pad_idx = registered_actor_slot(gunner)->player.port;
                    level_set_vibration(pad_idx, 0, 0xFF, 3, 1);
                    recovery_handle = registered_actor_slot(gunner)->view_handle;
                    level_shake_camera(resolve_actor_handle(recovery_handle), 5, 3);
                }
                mission_stats.shots += 1;
            }
            else
            {
                candidate = level_closest_player(owner);
                aim.vx = ((sint16)(registered_actor_slot(candidate)->motion.pos.wrap.x >> 16));
                candidate_height = registered_actor_slot(candidate)->col_height;
                candidate_y = registered_actor_slot(candidate)->motion.pos.wrap.y;
                aim.vy = (sint32)(candidate_y - ((sint32)candidate_height >> 1)) >> 16;
                aim.vz = ((sint16)(registered_actor_slot(candidate)->motion.pos.wrap.z >> 16));
                created = level_create_bullet(owner, 0x94, 0x38, &aim, 0, 0, 0, 0x50000, 0, 0, 0x13F4, 0, 0, 0);
                if (created)
                {
                    projectile_flags = registered_actor_slot(created)->flags;
                    registered_actor_slot(created)->col_mask = 0x08000401;
                    registered_actor_slot(created)->flags = projectile_flags | 0x800;
                }
            }
            level_trigger_muzzle_flash(actor_muzzle_flash(owner));
            product = random_next() * 20;
            recoil_z = ((sint32)product >> 15) - 10;
            registered_actor_slot(owner)->properties[11] = recoil_z;
            product = random_next() * 66;
            pitch_offset = ((sint32)product >> 15) - 33;
            registered_actor_slot(owner)->properties[12] = pitch_offset;
            product = random_next() * 40;
            yaw_offset = ((sint32)product >> 15) - 20;
            recoil_pitch = registered_actor_slot(owner)->properties[12];
            registered_actor_slot(owner)->properties[13] = yaw_offset;
            /* a failed shot has no projectile to receive recoil */
            if (created)
            {
                shot_pitch = registered_actor_slot(created)->motion.rot.wrap.x;
                registered_actor_slot(created)->motion.rot.wrap.x = shot_pitch + (recoil_pitch << 16);
                recoil_yaw = registered_actor_slot(owner)->properties[13];
                shot_yaw = registered_actor_slot(created)->motion.rot.wrap.y;
                registered_actor_slot(created)->motion.rot.wrap.y = shot_yaw + (recoil_yaw << 16);
            }
            level_play_voice(1, 0xB, owner, 0x20000, 0, 0x10000, 0x1800, 0, 0, 2, 0);
            registered_actor_slot(owner)->properties[6] = 2;
            goto finish;
        }
    }
    registered_actor_slot(owner)->properties[11] = 0;
    registered_actor_slot(owner)->properties[12] = 0;
    registered_actor_slot(owner)->properties[13] = 0;
finish:
    support_flags = registered_actor_slot(owner)->support_flags;
    mode = registered_actor_slot(owner)->properties[9];
    registered_actor_slot(owner)->properties[4] = support_flags & 1;
    registered_actor_slot(owner)->properties[10] = mode;
}

static uint32 level_test_actor_touch(uint32 owner, uint32 other)
{
    SVECTOR n;
    FUNCTION_MARKER(0x8005E288, "LEVEL.BIN");
    return level_test_convex_contact(owner, other, &n, 0) != 0;
}

uint32 level_create_aim_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material)
{
    uint32 owner, steering_reservation, kind, serial, duration, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, col_radius, bounds_radius, initial_health, heading;
    FUNCTION_MARKER(0x8005E2AC, "LEVEL.BIN");
    owner = level_allocate_actor(3, 0x88, material->identity, 0x157, 0, 10, 0, material);
    if (!owner)
        return 0;
    steering_reservation = level_allocate_steering_state();
    if (!steering_reservation)
    {
        registered_actor_slot(owner)->kind = material->kind;
        level_defer_actor_removal(owner);
        level_release_model(&registered_actor_slot(owner)->playback, owner, 2);
        level_release_after_delay(registered_actor_slot(owner)->heap_reservation, 2);
        return 0;
    }
    registered_actor_slot(owner)->steering.allocation = steering_reservation;
    kind = material->kind;
    registered_actor_slot(owner)->roles = 0x00040211;
    registered_actor_slot(owner)->flags = 0x03038000;
    serial = actors.serials.aim;
    registered_actor_slot(owner)->col_mask = 0x411;
    registered_actor_slot(owner)->kind = kind;
    duration = desc->placement.duration;
    registered_actor_slot(owner)->visibility.duration = duration;
    registered_actor_slot(owner)->visibility.remaining = duration;
    initial_health = desc->placement.initial_health;
    actors.serials.aim = (uint8)(serial + 1);
    registered_actor_slot(owner)->identifier = (uint8)serial;
    registered_actor_slot(owner)->properties[4] = 0;
    registered_actor_slot(owner)->initial_health = initial_health << 16;
    registered_actor_slot(owner)->health = initial_health << 16;
    pos_x = desc->placement.pos.x;
    registered_actor_slot(owner)->motion.pos.wrap.x = pos_x << 16;
    pos_y = desc->placement.pos.y;
    registered_actor_slot(owner)->motion.pos.wrap.y = pos_y << 16;
    pos_z = desc->placement.pos.z;
    registered_actor_slot(owner)->motion.pos.wrap.z = pos_z << 16;
    rot_x = desc->placement.rot.x;
    registered_actor_slot(owner)->motion.frame_rot.wrap.x = rot_x << 16;
    rot_y = desc->placement.rot.y;
    registered_actor_slot(owner)->motion.frame_rot.wrap.y = rot_y << 16;
    rot_z = desc->placement.rot.z;
    registered_actor_slot(owner)->motion.frame_rot.wrap.z = rot_z << 16;
    pos_x = desc->placement.pos.x;
    registered_actor_slot(owner)->motion.frame_pos.wrap.x = pos_x << 16;
    pos_y = desc->placement.pos.y;
    registered_actor_slot(owner)->motion.frame_pos.wrap.y = pos_y << 16;
    pos_z = desc->placement.pos.z;
    registered_actor_slot(owner)->motion.frame_pos.wrap.z = pos_z << 16;
    registered_actor_slot(owner)->update = level_update_aim_actor;
    registered_actor_slot(owner)->draw = level_draw_rotated_weapon;
    registered_actor_slot(owner)->destroy = level_release_model_actor;
    heading = registered_actor_slot(owner)->motion.frame_rot.wrap.y;
    registered_actor_slot(owner)->touch = level_test_actor_touch;
    registered_actor_slot(owner)->col_radius = (uint16)0;
    registered_actor_slot(owner)->properties[10] = 0;
    registered_actor_slot(owner)->properties[9] = 0;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->properties[7] = heading;
    registered_actor_slot(owner)->steering.sight_bone = (sint16)13;
    registered_actor_slot(owner)->steering.primary_range = (sint16)3000;
    registered_actor_slot(owner)->steering.range = (sint16)3000;
    registered_actor_slot(owner)->steering.view_angle = (sint16)0x200;
    registered_actor_slot(owner)->steering.bearing.idx = -1;
    registered_actor_slot(owner)->steering.limit_idx = (sint16)0;
    registered_actor_slot(owner)->steering.slow_distance = (sint16)0;
    registered_actor_slot(owner)->steering.default_ratio = 0x10000;
    registered_actor_slot(owner)->bounds_radius = (uint16)100;
    registered_actor_slot(owner)->motion.contact_threshold = (uint16)100;
    col_radius = registered_actor_slot(owner)->col_radius;
    registered_actor_slot(owner)->centers.local.y = (sint16)-50;
    registered_actor_slot(owner)->steering.col_radius = (sint16)col_radius;
    bounds_radius = registered_actor_slot(owner)->bounds_radius;
    registered_actor_slot(owner)->steering.default_limit[1] = (sint16)0;
    registered_actor_slot(owner)->steering.default_limit[0] = (sint16)0;
    registered_actor_slot(owner)->steering.limit[1] = (sint16)0;
    registered_actor_slot(owner)->steering.limit[0] = (sint16)0;
    registered_actor_slot(owner)->steering.bounds_radius = (sint16)bounds_radius;
    level_init_muzzle_flash(actor_muzzle_flash(owner), owner, 0, 0x38, 0);
    return owner;
}

static uint32 enemy_firing_timer(const FIRE_INTERVAL *interval)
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

static uint32 enemy_firing_angle(uint32 angle, uint32 spread, uint32 narrow)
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

static void enemy_firing_point(uint32 target, SVECTOR *point)
{
    uint32 target_height, target_y;
    point->vx = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.x >> 16));
    target_height = registered_actor_slot(target)->col_height;
    target_y = registered_actor_slot(target)->motion.pos.wrap.y;
    point->vy = (sint32)(target_y - ((sint32)target_height >> 1)) >> 16;
    point->vz = ((sint16)(registered_actor_slot(target)->motion.pos.wrap.z >> 16));
}

static uint32 enemy_firing_spawn(uint32 owner, const ACTOR_WEAPON *weapon, const SVECTOR *point, struct ACTOR_PART *weapon_part, const SCENE_COMBAT *combat, uint32 special)
{
    if (special)
    {
        return level_create_rocket(owner, weapon->yaw, weapon->pitch, point, 0, 0, 0, 0x13F1, 0x800, 0x10000, 0x08000451);
    }

    return level_create_bullet(owner, weapon->yaw, weapon->pitch, point, weapon_part, 0, 0, (uint32)combat->bullet_damage << 16, 0, 0, 0x13F4, 0x800, 0, 0x08000401);
}

static void enemy_firing_sound(uint32 owner, const ACTOR_WEAPON *weapon, uint32 force_special)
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
    level_play_voice((sint16)bank, choice, owner, 0x10000, 0, 0x10000, 0x1800, 0, 0, (force_special ? 3 : (weapon->projectile == 0x1773 ? 3 : 0)), 0);
}

void level_fire_actor_weapon(uint32 owner, uint32 target, uint32 kind, struct ACTOR_PART *weapon_part)
{
    PROJECTILE_STATE *shot;
    SVECTOR point;
    const ACTOR_WEAPON *weapon;
    ACTOR_FIRE *fire;
    uint32 player, spread, mode, shot_delay, pitch, yaw, pitch_offset, yaw_offset, remaining_shots, action_flags, shots_left, player_flags, heading, base_pitch, base_yaw, special, projectile;
    const SVECTOR *target_point;
    sint32 angle;
    FUNCTION_MARKER(0x8005163C, "LEVEL.BIN");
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
        enemy_firing_point(target, &point);
        target_point = &point;
        special = weapon->projectile == 0x1773;
        projectile = enemy_firing_spawn(owner, weapon, target_point, weapon_part, &scene_entry->combat, special);
        if (special)
        {
            if (projectile)
            {
                pitch = registered_actor_slot(projectile)->motion.rot.wrap.x;
                registered_actor_slot(projectile)->motion.rot.wrap.x = enemy_firing_angle(pitch, spread, 0);
                yaw = registered_actor_slot(projectile)->motion.rot.wrap.y;
                registered_actor_slot(projectile)->motion.rot.wrap.y = enemy_firing_angle(yaw, spread, 0);
                shot = actor_projectile(projectile);
                registered_actor_slot(projectile)->motion.speed = 0x820000;
                shot->lifetime = (uint16)(((uint32)shot->lifetime) << 1);
                enemy_firing_sound(owner, weapon, 1);
            }
        }
        else if (projectile)
        {
            level_offset_tracer(projectile, owner);
            player = target;
            player_flags = registered_actor_slot(player)->player.flags;
            pitch = registered_actor_slot(projectile)->motion.rot.wrap.x;
            registered_actor_slot(projectile)->motion.rot.wrap.x = enemy_firing_angle(pitch, spread, (player_flags & 2) != 0);
            yaw = registered_actor_slot(projectile)->motion.rot.wrap.y;
            registered_actor_slot(projectile)->motion.rot.wrap.y = enemy_firing_angle(yaw, spread, 0);
        }
        level_trigger_muzzle_flash(actor_muzzle_flash(owner));
        fire->mode = (uint8)0;
        goto finish;
    }
    if (mode != 1 && mode != 3 && mode != 4)
        goto finish;
    if (!fire->burst_delay)
    {
        fire->burst_delay = (uint8)enemy_firing_timer(&weapon->intervals[2]);
        fire->shots_left = (uint8)enemy_firing_timer(&weapon->intervals[1]);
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
    fire->shot_delay = (uint8)enemy_firing_timer(&weapon->intervals[0]);
    heading = level_relative_heading(owner, target);
    angle = (sint16)(uint32)level_relative_heading(owner, target);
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
        enemy_firing_point(target, &point);
        target_point = &point;
    }
    special = weapon->projectile == 0x1773;
    projectile = enemy_firing_spawn(owner, weapon, target_point, weapon_part, &scene_entry->combat, special);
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
            registered_actor_slot(projectile)->motion.rot.wrap.x = enemy_firing_angle(pitch, spread, 0);
            yaw = registered_actor_slot(projectile)->motion.rot.wrap.y;
            yaw = enemy_firing_angle(yaw, spread, 0);
            shot = actor_projectile(projectile);
            registered_actor_slot(projectile)->motion.rot.wrap.y = yaw;
            registered_actor_slot(projectile)->motion.speed = 0x960000;
            shot->lifetime = (uint16)(((uint32)shot->lifetime) << 1);
        }
        else if ((sint16)spread)
        {
            /* preserve pitch and yaw draws when the rocket allocation fails */
            random_next();
            random_next();
        }
    }
    else if (projectile)
    {
        level_offset_tracer(projectile, owner);
        if (mode != 3)
        {
            player = target;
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
                registered_actor_slot(projectile)->motion.rot.wrap.x = enemy_firing_angle(pitch, spread, 0);
                yaw = registered_actor_slot(projectile)->motion.rot.wrap.y;
                registered_actor_slot(projectile)->motion.rot.wrap.y = enemy_firing_angle(yaw, spread, 0);
            }
        }
    }
    level_trigger_muzzle_flash(actor_muzzle_flash(owner));
    enemy_firing_sound(owner, weapon, 0);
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

static void level_aim_from_point_pair(uint32 origin[3], uint32 angles[3], const SVECTOR *target, const SVECTOR *start_point, const SVECTOR *end_point)
{
    FUNCTION_MARKER(0x80044F10, "LEVEL.BIN");
    aim_from_points(origin, angles, target, start_point, end_point);
}

static void level_copy_actor_rot(uint32 owner, uint32 rot[3])
{
    uint32 rot_x, rot_y, rot_z;
    FUNCTION_MARKER(0x80044EF0, "LEVEL.BIN");
    rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
    rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
    rot_z = registered_actor_slot(owner)->motion.rot.wrap.z;
    rot[0] = rot_x;
    rot[1] = rot_y;
    rot[2] = rot_z;
}

static void level_copy_actor_pos(uint32 owner, uint32 pos[3])
{
    FUNCTION_MARKER(0x80045160, "LEVEL.BIN");
    pos[0] = registered_actor_slot(owner)->motion.pos.wrap.x;
    pos[1] = registered_actor_slot(owner)->motion.pos.wrap.y;
    pos[2] = registered_actor_slot(owner)->motion.pos.wrap.z;
}

static void level_aim_at_camera_focus(uint32 owner, uint32 origin[3], uint32 angles[3])
{
    FUNCTION_MARKER(0x80045184, "LEVEL.BIN");
    level_aim_between_points(origin, registered_actor_slot(owner)->camera.focus.axis, angles, 0);
}

void level_aim_from_mirrored_pos(uint32 owner)
{
    uint32 target[3], origin[3], x, z, difference;
    uint32 angle_x, angle_z, flags;
    sint32 coord;
    FUNCTION_MARKER(0x80090938, "LEVEL.BIN");
    coord = registered_actor_slot(owner)->script_pos.x;
    registered_actor_slot(owner)->properties[2] = 1;
    target[0] = (uint32)coord << 16;
    target[1] = (uint32)registered_actor_slot(owner)->script_pos.y << 16;
    target[2] = (uint32)registered_actor_slot(owner)->script_pos.z << 16;
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    difference = x - target[0];
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    origin[0] = target[0] - difference;
    origin[2] = target[2] - (z - target[2]);
    coord = registered_actor_slot(owner)->script_pos.y;
    origin[1] = ((uint32)coord - 15000) << 16;
    calculate_aim_angles(origin, target, registered_actor_slot(owner)->motion.rot.axis, 0);
    angle_x = registered_actor_slot(owner)->motion.rot.wrap.x;
    angle_z = registered_actor_slot(owner)->motion.rot.wrap.z;
    registered_actor_slot(owner)->motion.rot.wrap.x = angle_x - 0x4000000;
    angle_x = registered_actor_slot(owner)->motion.rot.wrap.x;
    registered_actor_slot(owner)->motion.pos.wrap.x = origin[0];
    registered_actor_slot(owner)->motion.pos.wrap.y = origin[1];
    flags = registered_actor_slot(owner)->action_flags;
    registered_actor_slot(owner)->motion.vel.wrap.x = 0;
    registered_actor_slot(owner)->motion.vel.wrap.z = 0;
    registered_actor_slot(owner)->motion.vel.wrap.y = 0;
    registered_actor_slot(owner)->properties[6] = 0;
    registered_actor_slot(owner)->properties[7] = angle_x;
    registered_actor_slot(owner)->properties[8] = angle_z;
    registered_actor_slot(owner)->action_flags = flags | 1;
    registered_actor_slot(owner)->motion.pos.wrap.z = origin[2];
}

void level_weapon_anchor(uint32 object, uint32 *anchor, uint32 first_bone, uint32 second_bone, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, SVECTOR *first_out, SVECTOR *second_out)
{
    FUNCTION_MARKER(0x80044E0C, "LEVEL.BIN");
    if (slot)
    {
        level_transform_model_point(slot, second_bone, second_out);
        level_transform_model_point(slot, first_bone, first_out);
    }
    else
    {
        level_model_slot(object, &registered_actor_slot(object)->playback, second_bone, second_out, second_offset, 0);
        level_model_slot(object, &registered_actor_slot(object)->playback, first_bone, first_out, first_offset, 0);
    }
    anchor[0] = (uint32)second_out->vx << 16;
    anchor[1] = (uint32)second_out->vy << 16;
    anchor[2] = (uint32)second_out->vz << 16;
}

static void level_aim_between_points(const uint32 origin[3], const uint32 target[3], uint32 angles[3], sint32 height)
{
    FUNCTION_MARKER(0x80044D18, "LEVEL.BIN");
    calculate_aim_angles(origin, target, angles, height);
}

static void level_aim_delayed_projectile(uint32 owner, uint32 object)
{
    PROJECTILE_STATE *shot;
    const uint32 *target;
    uint32 ox, col_mask, oy, oz;
    sint32 distance, speed;
    FUNCTION_MARKER(0x80045084, "LEVEL.BIN");
    shot = actor_projectile(object);
    target = registered_actor_slot(owner)->player.sight.target.axis;
    ox = registered_actor_slot(owner)->player.sight.origin.wrap.x;
    oy = registered_actor_slot(owner)->player.sight.origin.wrap.y;
    oz = registered_actor_slot(owner)->player.sight.origin.wrap.z;
    registered_actor_slot(object)->motion.pos.wrap.x = ox;
    registered_actor_slot(object)->motion.pos.wrap.y = oy;
    registered_actor_slot(object)->motion.pos.wrap.z = oz;
    level_aim_between_points(registered_actor_slot(object)->motion.pos.axis, target, registered_actor_slot(object)->motion.rot.axis, 0);
    distance = level_horizontal_distance(registered_actor_slot(object)->motion.pos.axis, target);
    speed = registered_actor_slot(object)->motion.speed;
    if (!speed)
    {
        runtime_error("original motion division BREAK 0x1c00", 0x800450FC);
        return;
    }
    if (speed == -1 && distance == (sint32)0x80000000)
    {
        runtime_error("original motion division BREAK 0x1800", 0x80045114);
        return;
    }
    shot->restore_delay = (uint8)((uint32)(distance / speed) + 1);
    col_mask = registered_actor_slot(object)->col_mask;
    shot->restored_flags = col_mask;
    registered_actor_slot(object)->col_mask = registered_actor_slot(object)->col_mask & 0xF7FFFDFF;
}

void level_aim_projectile(uint32 owner, uint32 object, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 timed)
{
    FUNCTION_MARKER(0x800451B0, "LEVEL.BIN");
    uint32 camera, kind, special;
    SVECTOR first_point, second_point;
    if (timed)
    {
        level_aim_delayed_projectile(owner, object);
        return;
    }
    if (registered_actor_slot(owner)->flags & 1 && registered_actor_slot(owner)->player.flags & 0x100)
    {
        camera = player_camera(owner, 0);
        level_copy_actor_pos(camera, registered_actor_slot(object)->motion.pos.axis);
        level_aim_at_camera_focus(camera, registered_actor_slot(object)->motion.pos.axis, registered_actor_slot(object)->motion.rot.axis);
        return;
    }
    if (!(slot ? slot->playback.present : registered_actor_slot(owner)->playback.present))
    {
        level_copy_actor_pos(owner, registered_actor_slot(object)->motion.pos.axis);
        level_copy_actor_rot(owner, registered_actor_slot(object)->motion.rot.axis);
        return;
    }
    kind = registered_actor_slot(object)->kind;
    special = kind == 0x13F3 || kind == 0x13F1 && registered_actor_slot(owner)->flags & 1;
    level_weapon_anchor(owner, registered_actor_slot(object)->motion.pos.axis, first_bone, second_bone, slot, first_offset, second_offset, &first_point, &second_point);
    if (special)
        level_copy_actor_rot(owner, registered_actor_slot(object)->motion.rot.axis);
    else
        level_aim_from_point_pair(registered_actor_slot(object)->motion.pos.axis, registered_actor_slot(object)->motion.rot.axis, explicit_point, &first_point, &second_point);
}

static uint32 level_has_clear_sight(uint32 owner, uint32 target, uint32 limit)
{
    sint16 difference[3];
    SVECTOR bone;
    SVECTOR n, impact;
    uint32 fraction, start[3], end[3], model, owner_x, owner_y, owner_z, target_y, target_x, target_y_raw, target_z, col_height, bone_z, bone_idx;
    FUNCTION_MARKER(0x80056D08, "LEVEL.BIN");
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
    level_model_slot(owner, &registered_actor_slot(owner)->playback, bone_idx, &bone, NULL, NULL);
    bone_z = bone.vz;
    start[0] = ((uint32)bone.vx) << 16;
    start[1] = ((uint32)bone.vy) << 16;
    start[2] = bone_z << 16;
    end[0] = registered_actor_slot(target)->motion.pos.wrap.x;
    target_y = registered_actor_slot(target)->motion.pos.wrap.y;
    col_height = registered_actor_slot(target)->col_height;
    end[1] = target_y - col_height;
    end[2] = registered_actor_slot(target)->motion.pos.wrap.z;

    if ((sint32)(uint32)level_approximate_distance(difference[0], difference[1], difference[2]) >= (sint32)limit)
        return 0;
    return level_trace_world(start, end, &n, &impact, &fraction, &registered_actor_slot(owner)->impact, 0) >> 31;
}

uint32 level_test_player_radius(uint32 owner)
{
    FUNCTION_MARKER(0x80056F38, "LEVEL.BIN");
    for (uint32 i = 0; i < (lan_coop() ? online_capacity() : 1); ++i)
    {
        if (online_present(i) && actors.players[i] && (!lan_coop() || registered_actor_slot(actors.players[i])->health) && level_test_target_radius(owner, actors.players[i]))
            return 1;
    }
    return 0;
}

static uint32 level_test_target_radius(uint32 owner, uint32 target)
{
    MATRIX matrix;
    SVECTOR point0, point1, dir, displacement;
    uint32 distance, extra, global_owner;
    uint32 offset, quat_xy, quat_zw, quat_yz, matrix_zz, a, b, c, d;
    uint32 twice_a, twice_b, twice_d, c_sq, d_sq, x, y, z, bone;
    uint32 target_x, target_y, target_z, owner_x, owner_y, owner_z, sum;
    FUNCTION_MARKER(0x80056F60, "LEVEL.BIN");
    if (!live_actor(target))
        return 0;
    distance = registered_actor_slot(owner)->bounds_radius;
    ACTOR_SLOT *player = registered_actor_slot(target);
    if (!distance)
    {
        extra = registered_actor_slot(owner)->steering.allocation;
        if (extra)
            distance = (uint16)registered_actor_slot(owner)->steering.bounds_radius;
    }
    if (!player->playback.present)
        return 0;
    if (player->playback.skeleton != NULL)
    {
        const SCENE_MATERIAL *anchors = player->playback.material;
        global_owner = player_camera(target, 0);
        bone = anchors->anchor_bones[1];
        const MODEL_INSTANCE *playback = &player->playback;
        const MODEL_ROTATION *pose = playback->cur_pose;
        if (!pose)
            return 0;
        ACTOR_CAMERA *tracking = &registered_actor_slot(global_owner)->camera;
        offset = bone << 3;
        quat_xy = rot_xy(pose, bone);
        quat_zw = rot_zw(pose, bone);
        a = (uint32)(sint16)quat_xy;
        b = (sint32)quat_xy >> 16;
        c = (uint32)(sint16)quat_zw;
        d = (sint32)quat_zw >> 16;
        xport_gte_write_control(0, d << 16 | a & 0xFFFF);
        quat_yz = b << 16 | c & 0xFFFF;
        xport_gte_write_control(1, quat_yz);
        xport_gte_write_control(3, quat_yz);
        xport_gte_write_control(2, d << 16 | (0 - c) & 0xFFFF);
        xport_gte_write_control(4, 0 - a);
        twice_a = a << 1;
        twice_b = b << 1;
        twice_d = d << 1;
        xport_gte_write_data(0, d << 17 | twice_a & 0xFFFF);
        xport_gte_write_data(1, 0);
        xport_gte_execute(0x486012);
        d_sq = d * d;
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        xport_gte_write_data(0, twice_b & 0xFFFF);
        xport_gte_write_data(1, twice_d);
        xport_gte_execute(0x486012);
        matrix.m[0][0] = x - 0x1000;
        matrix.m[1][0] = y;
        matrix.m[2][0] = z;
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        c_sq = c * c;
        xport_gte_write_data(0, (0 - twice_b) << 16);
        xport_gte_write_data(1, twice_a);
        xport_gte_execute(0x486012);
        matrix_zz = (((uint32)((sint32)c_sq >> 12) + (uint32)((sint32)d_sq >> 12)) << 1) - 0x1000;
        matrix.m[0][1] = x;
        matrix.m[1][1] = y - 0x1000;
        matrix.m[2][1] = z;
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        matrix.m[0][2] = x;
        matrix.m[1][2] = y;
        matrix.m[2][2] = matrix_zz;
        uint32 joint = offset >> 3;
        if (joint >= MODEL_JOINT_LIMIT)
            runtime_error("Invalid target joint", joint);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            matrix.t[axis] = playback->joint_pos[joint].axis[axis];
        }
        /* matrix padding and vertex padding only enter discarded GTE high halves */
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
        point0.vx = x;
        point0.vy = y;
        point0.vz = z;
        point1.vx = point0.vx;
        point1.vy = point0.vy;
        point1.vz = point0.vz + 100;
        SetRotMatrix(&player->matrix);
        SetTransMatrix(&player->matrix);
        xport_gte_write_data(0, ((uint16)point0.vx) | (uint32)(uint16)point0.vy << 16);
        xport_gte_write_data(1, (uint16)point0.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        point0.vx = x;
        point0.vy = y;
        point0.vz = z;
        point0.vy += (uint16)tracking->eye_height;
        xport_gte_write_data(0, ((uint16)point1.vx) | (uint32)(uint16)point1.vy << 16);
        xport_gte_write_data(1, (uint16)point1.vz);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        point1.vx = x;
        point1.vy = y;
        point1.vz = z;
        point1.vy += (uint16)tracking->eye_height;
    }
    else
    {
        bone = level_weapons[player->inventory.selection.active.kind].first_bone;
        level_model_slot(target, &player->playback, bone, &point0, NULL, NULL);
        bone = level_weapons[player->inventory.selection.active.kind].second_bone;
        level_model_slot(target, &player->playback, bone, &point1, NULL, NULL);
    }
    dir.vx = point1.vx - point0.vx;
    dir.vy = point1.vy - point0.vy;
    dir.vz = point1.vz - point0.vz;
    slot_normalize(&dir);
    target_x = (uint16)player->centers.world.x;
    target_y = (uint16)player->centers.world.y;
    target_z = (uint16)player->centers.world.z;
    owner_x = (uint16)registered_actor_slot(owner)->centers.world.x;
    owner_y = (uint16)registered_actor_slot(owner)->centers.world.y;
    owner_z = (uint16)registered_actor_slot(owner)->centers.world.z;
    displacement.vx = owner_x - target_x;
    displacement.vy = owner_y - target_y;
    displacement.vz = owner_z - target_z;
    xport_gte_write_control(0, displacement.vx);
    xport_gte_write_control(2, displacement.vy);
    xport_gte_write_control(4, displacement.vz);
    xport_gte_write_data(9, dir.vx);
    xport_gte_write_data(10, dir.vy);
    xport_gte_write_data(11, dir.vz);
    xport_gte_execute(0x178000C);
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    displacement.vx = x;
    displacement.vy = y;
    displacement.vz = z;
    xport_gte_write_data(9, (uint16)displacement.vx);
    xport_gte_write_data(10, (uint16)displacement.vy);
    xport_gte_write_data(11, (uint16)displacement.vz);
    xport_gte_execute(0xA00428);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    sum = x + y + xport_gte_read_data(27);
    return (sint32)(distance * distance) >= (sint32)sum;
}

uint32 level_test_visibility(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result)
{
    FUNCTION_MARKER(0x8005A0C8, "LEVEL.BIN");
    return test_actor_visibility(owner, target, property, range, check_actors, store_result, 0);
}
