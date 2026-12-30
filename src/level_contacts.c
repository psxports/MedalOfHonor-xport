#include "hd.h"
#include "lan.h"
#include "level_contacts.h"

#include <string.h>

#include "actors.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "geometry.h"
#include "level_actions.h"
#include "level_camera.h"
#include "level_collision.h"
#include "level_controls.h"
#include "level_movement.h"
#include "level_music.h"
#include "models.h"
#include "render.h"
#include "shell_progress.h"
#include "surfaces.h"

uint32 level_object_touch(uint32 owner, uint32 other)
{
    ACTOR_TOUCH touch = registered_actor_slot(owner)->touch;
    return touch ? touch(owner, other) : 0;
}

static uint32 inactive_partner(uint32 object)
{
    if (!lan_coop())
        return 0;
    const ACTOR_SLOT *actor = registered_actor_slot(object);
    return actor->kind == 1 && !online_present(actor->player.port);
}

void level_process_actor_contacts(uint32 head)
{
    ACTOR_HIT hit;
    ACTOR_EVENTS events;
    uint32 object = head, next, target, next_target, actor_flags, actor_roles, target_flags;
    uint32 actor_shape, target_shape, distance_out;
    uint32 sel_target, sel_idx, contact_count, idx, shape_tag, tag, sq_distance;
    uint32 actor_hit, target_hit, touch_result, closest_tag, closest_object;
    sint32 closest, distance, chosen_distance;

    typedef struct
    {
        uint32 object;
        sint16 distance;
        uint16 tag;
        uint32 processed;
    } CONTACT;

    CONTACT contacts[159], *contact;
    SVECTOR dir;
    uint32 cur_x, cur_y, cur_z, prev_x, prev_y, prev_z, dir_y, dir_z, sq_x, sq_y;
    FUNCTION_MARKER(0x8006C08C, "LEVEL.BIN");
    if (!head)
        return;
    /* request the actual hit distance even when callbacks later change collision mode */
    dir.pad = 0;
    while (object)
    {
        actor_flags = registered_actor_slot(object)->flags;
        next = actor_id(registered_actor_slot(object)->next);
        if ((actor_flags & 0x80000) || inactive_partner(object))
            goto next_object;
        actor_roles = registered_actor_slot(object)->roles;
        if (actor_roles & 2)
            goto next_object;
        if (!(actor_roles & 4))
        {
            target = next;
            while (target)
            {
                target_flags = registered_actor_slot(target)->flags;
                next_target = actor_id(registered_actor_slot(target)->next);
                if (!(target_flags & 0x80000) && !inactive_partner(target) && !(registered_actor_slot(target)->roles & 6) && registered_actor_slot(object)->col_mask & target_flags && level_actor_spheres_overlap(object, target))
                {
                    level_object_touch(object, target);
                    level_object_touch(target, object);
                    if (level_query_shape_pair(object, &actor_shape, target, &target_shape))
                    {
                        hit = registered_actor_slot(object)->hit;
                        if (hit)
                        {
                            hit(object, actor_shape, target, target_shape);
                        }
                        hit = registered_actor_slot(target)->hit;
                        if (hit)
                        {
                            hit(target, target_shape, object, actor_shape);
                        }
                        if (registered_actor_slot(object)->flags & 0x80000)
                            break;
                    }
                }
                target = next_target;
            }
            goto next_object;
        }
        closest = 999999999;
        tag = 0xFFFFFFFF;
        sel_target = 0;
        contact_count = 0;
        sel_idx = 0;
        cur_x = registered_actor_slot(object)->motion.pos.wrap.x;
        prev_x = registered_actor_slot(object)->motion.frame_pos.wrap.x;
        dir.vx = (sint16)((cur_x - prev_x) >> 16);
        cur_y = registered_actor_slot(object)->motion.pos.wrap.y;
        prev_y = registered_actor_slot(object)->motion.frame_pos.wrap.y;
        dir.vy = (sint16)((cur_y - prev_y) >> 16);
        cur_z = registered_actor_slot(object)->motion.pos.wrap.z;
        prev_z = registered_actor_slot(object)->motion.frame_pos.wrap.z;
        dir.vz = (sint16)((cur_z - prev_z) >> 16);
        dir_y = (uint16)dir.vy;
        dir_z = (uint16)dir.vz;
        xport_gte_write_data(9, ((uint16)dir.vx));
        xport_gte_write_data(10, dir_y);
        xport_gte_write_data(11, dir_z);
        xport_gte_execute(0xA00428);
        sq_x = xport_gte_read_data(25);
        sq_y = xport_gte_read_data(26);
        sq_distance = sq_x + sq_y + xport_gte_read_data(27);
        game_bind_normalization();
        VectorNormalSS(&dir, &dir);
        if (!dir.vx && !dir.vy && !dir.vz)
        {
            dir.vx = registered_actor_slot(object)->matrix.m[0][2];
            dir.vy = registered_actor_slot(object)->matrix.m[1][2];
            dir.vz = registered_actor_slot(object)->matrix.m[2][2];
        }
        target = head;
        while (target)
        {
            target_flags = registered_actor_slot(target)->flags;
            next_target = actor_id(registered_actor_slot(target)->next);
            if (inactive_partner(target))
                goto next_candidate;
            if (lan_coop() && (target_flags & 1) && registered_actor_slot(object)->kind - 0x13F0 < 10 && projectile_shooter(actor_projectile(object)) == target)
                goto next_candidate;
            if (target_flags & 0x80000 || registered_actor_slot(target)->roles & 6 || !(registered_actor_slot(object)->col_mask & target_flags) || target == object || !level_query_motion_sphere(object, target, &dir, &distance_out))
                goto next_candidate;
            if (!(registered_actor_slot(object)->roles & 0x80000))
            {
                level_object_touch(object, target);
                if (level_query_motion_shapes(object, &dir, sq_distance, target, &target_shape))
                {
                    hit = registered_actor_slot(object)->hit;
                    if (hit)
                        hit(object, 0xFFFFFFFF, target, target_shape);
                    hit = registered_actor_slot(target)->hit;
                    if (hit)
                        hit(target, target_shape, object, 0xFFFFFFFF);
                    if (registered_actor_slot(object)->flags & 0x80000)
                        break;
                }
            }
            else if (contact_count < 159)
            {
                if (registered_actor_slot(target)->shape_count)
                {
                    if (!level_query_motion_shapes(object, &dir, sq_distance, target, &target_shape))
                        goto next_candidate;
                    distance = distance_out;
                    if (distance < closest)
                    {
                        closest = distance;
                        tag = target_shape;
                        sel_target = target;
                        sel_idx = contact_count;
                    }
                    contact = &contacts[contact_count++];
                    distance = (sint16)distance_out;
                    shape_tag = (uint16)target_shape;
                    contact->object = target;
                    contact->distance = (sint16)distance;
                    contact->processed = 0;
                    contact->tag = (uint16)shape_tag;
                }
                else
                {
                    distance = distance_out;
                    if (distance < closest)
                    {
                        closest = distance;
                        tag = 0xFFFFFFFF;
                        sel_target = target;
                        sel_idx = contact_count;
                    }
                    contact = &contacts[contact_count++];
                    contact->distance = (sint16)(sint32)((sint16)distance_out);
                    contact->object = target;
                    contact->processed = 0;
                    contact->tag = 0xFFFF;
                }
            }
        next_candidate:
            target = next_target;
        }
        if (sel_target && registered_actor_slot(object)->roles & 0x80000)
        {
            actor_hit = 0;
            target_hit = 0;
            closest_tag = 0;
            for (;;)
            {
                contacts[sel_idx].processed = 1;
                touch_result = level_object_touch(object, sel_target);
                if (!registered_actor_slot(sel_target)->shape_count || tag == 0xFFFFFFFF)
                {
                    actor_hit = 0;
                    target_hit = 0;
                }
                else
                {
                    hit = registered_actor_slot(object)->hit;
                    if (hit)
                        actor_hit = hit(object, 0xFFFFFFFF, sel_target, tag);
                    hit = registered_actor_slot(sel_target)->hit;
                    if (hit)
                        target_hit = hit(sel_target, tag, object, 0xFFFFFFFF);
                }
                if (touch_result || actor_hit || target_hit)
                    break;
                chosen_distance = 999999999;
                closest_object = 0;
                contact = contacts;
                for (idx = 0; idx < contact_count; ++idx, ++contact)
                {
                    if (contact->processed)
                        continue;
                    distance = contact->distance;
                    if (distance < (sint16)closest || distance >= chosen_distance)
                        continue;
                    if (contact->object == sel_target)
                        continue;
                    closest_object = contact->object;
                    closest_tag = contact->tag;
                    chosen_distance = distance;
                    sel_idx = idx;
                }
                sel_target = closest_object;
                if (!sel_target)
                    break;
                closest = chosen_distance;
                tag = (sint16)closest_tag;
            }
        }
        if (!(registered_actor_slot(object)->flags & 0x80000) && registered_actor_slot(object)->roles & 8)
        {
            events = registered_actor_slot(object)->events;
            if (events)
                events(object, 0);
        }
    next_object:
        object = next;
    }
}

uint32 level_player_hit(uint32 owner, uint32 damage, uint32 other, uint32 desc_idx)
{
    uint32 kind, flags, port, accepted = 1;
    uint32 count, idx, reference, prev_health;
    uint32 saved_parameter, recovery_stamp, pos_x, forward_x, random, update_stamp, pos_y, forward_y, random_y, pos_z, forward_z;
    uint32 choice, variation;
    sint32 distance;
    sint16 other_pos[3], owner_pos[3];

    FUNCTION_MARKER(0x8007C1D0, "LEVEL.BIN");
    kind = registered_actor_slot(other)->kind;

    if (kind == 0x1772)
    {
        flags = registered_actor_slot(owner)->player.flags;
        port = registered_actor_slot(owner)->player.port;
        if (flags & 0x4020)
            goto tail;
        if (registered_actor_slot(owner)->player.switching_weapon)
            goto tail;
        if (registered_actor_slot(owner)->player.throw_ticks)
            goto tail;
        recovery_stamp = registered_actor_slot(owner)->recovery_stamp;
        update_stamp = registered_actor_slot(owner)->update_stamp;
        if (recovery_stamp == update_stamp)
            goto tail;
        if (!level_action_pressed(port, 5))
            goto tail;

        other_pos[0] = (sint16)(registered_actor_slot(other)->motion.pos.wrap.x >> 16);
        other_pos[1] = (sint16)(registered_actor_slot(other)->motion.pos.wrap.y >> 16);
        other_pos[2] = (sint16)(registered_actor_slot(other)->motion.pos.wrap.z >> 16);
        owner_pos[0] = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        owner_pos[1] = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
        owner_pos[2] = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        if (!actor_faces_displacement(other, owner_pos, other_pos))
            goto tail;

        level_notify_active_triggers(owner);
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.flags = flags | 0x4000;
        registered_actor_slot(owner)->update = level_update_player_hit_recovery;
        registered_actor_slot(owner)->player.recovery_handle = actor_slot_handle(registered_actor_slot(other));
        pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
        pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
        pos_z = registered_actor_slot(owner)->motion.pos.wrap.z;
        registered_actor_slot(owner)->player.recovery_pos.wrap.x = pos_x;
        registered_actor_slot(owner)->player.recovery_pos.wrap.y = pos_y;
        registered_actor_slot(owner)->player.recovery_pos.wrap.z = pos_z;
        goto tail;
    }

    if (kind == 0x1405 || kind == 0x1402)
    {
        count = registered_actor_slot(other)->shape_count;
        if (count)
        {
            for (idx = 0; idx < count; ++idx)
            {
                if (registered_actor_slot(other)->shapes[idx].kind == 5 && registered_actor_slot(other)->shapes[idx].contact)
                {
                    desc_idx = idx;
                    break;
                }
            }
        }
    }
    kind = registered_actor_slot(other)->kind;
    if (kind - 0x13F0 < 10)
    {
        if (projectile_shooter(actor_projectile(other)) == owner)
        {
            accepted = 0;
            goto tail;
        }
    }

    kind = registered_actor_slot(other)->kind;
    prev_health = registered_actor_slot(owner)->health;
    if (kind == 0x31)
    {
        distance = level_approximate_distance_xz(owner, other);
        if (desc_idx >= ACTOR_SHAPE_LIMIT)
            runtime_error("Explosion shape", desc_idx);
        saved_parameter = registered_actor_slot(other)->shapes[desc_idx].damage;
        if (distance < 300 && (sint16)registered_actor_slot(other)->burst.grps[0].count.explosion.remaining > 0)
            registered_actor_slot(other)->shapes[desc_idx].damage = 0x03E80000;
        if (!damage)
            damage = 1;
        if (!(player_progress.active_cheats & 0x80))
            level_apply_part_damage(owner, (sint32)damage, other, (sint32)desc_idx);
        registered_actor_slot(other)->shapes[desc_idx].damage = saved_parameter;
    }
    else if (!(player_progress.active_cheats & 0x80))
    {
        level_apply_part_damage(owner, (sint32)damage, other, (sint32)desc_idx);
    }
    if (prev_health == registered_actor_slot(owner)->health)
        return accepted;

    registered_actor_slot(owner)->bounds_radius = (uint16)200;
    kind = registered_actor_slot(other)->kind;
    registered_actor_slot(owner)->player.damage_kind = kind;
    forward_x = (uint16)registered_actor_slot(other)->matrix.m[0][2];
    forward_y = (uint16)registered_actor_slot(other)->matrix.m[1][2];
    forward_z = (uint16)registered_actor_slot(other)->matrix.m[2][2];
    registered_actor_slot(owner)->player.hit_delta.wrap.x = (sint16)forward_x * 96;
    reference = registered_actor_slot(owner)->view_handle;
    registered_actor_slot(owner)->player.hit_delta.wrap.y = (sint16)forward_y * 96;
    registered_actor_slot(owner)->player.hit_ticks = 8;
    registered_actor_slot(owner)->player.hit_delta.wrap.z = (sint16)forward_z * 96;
    level_shake_camera(resolve_actor_handle(reference), 20, 10);

    random = random_next() * 100;
    if ((sint32)random >> 15 < 30)
    {
        random_y = random_next() * 100;
        level_play_voice(0, ((sint32)random_y >> 15 < 51 ? 28 : 27), owner, 0x20000, 0, 0x8000, 0x1000, 0, 0, 0, 0);
    }
    kind = registered_actor_slot(other)->kind;
    if (kind == 0x1402)
    {
        if (desc_idx >= ACTOR_SHAPE_LIMIT)
            runtime_error("Attack shape", desc_idx);
        registered_actor_slot(other)->shapes[desc_idx].kind = 1;
        choice = 34;
        variation = 0x3333;
    }
    else
    {
        random = random_next() * 100;
        choice = (sint32)random >> 15 < 50 ? 12 : 13;
        variation = 0x7FFF;
    }
    level_play_voice(0, (sint32)choice, owner, 0x20000, 0, 0x10000, variation, 0, 0, 0, 0);
    port = registered_actor_slot(owner)->player.port;
    level_set_vibration(port, 1, 0xFF, 2, 0);
    return accepted;

tail:
    kind = registered_actor_slot(other)->kind;
    registered_actor_slot(owner)->player.damage_kind = kind;
    registered_actor_slot(owner)->shapes[1].kind = 7;
    return accepted;
}

uint32 level_player_touch(uint32 object, uint32 other)
{
    SVECTOR dir;
    SVECTOR col_n;
    uint32 kind, product, old;
    sint32 other_x, other_z, other_radius, pos_x, pos_z, player_radius, dx, dz, abs_x, abs_z, maximum, minimum, overlap;
    FUNCTION_MARKER(0x8007C030, "LEVEL.BIN");
    kind = registered_actor_slot(other)->kind;
    if ((kind == 0x1402 || kind == 0x1405) && registered_actor_slot(other)->playback.tint == 0x80)
    {
        other_x = (sint16)(registered_actor_slot(other)->motion.pos.wrap.x >> 16);
        pos_x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
        dx = (sint16)(other_x - pos_x);
        other_z = (sint16)(registered_actor_slot(other)->motion.pos.wrap.z >> 16);
        pos_z = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
        dz = (sint16)(other_z - pos_z);
        dir.vx = dx;
        dir.vy = 0;
        dir.vz = dz;
        dir.pad = 0;
        abs_x = dx < 0 ? -dx : dx;
        abs_z = dz < 0 ? -dz : dz;
        maximum = abs_x;
        minimum = abs_z;
        if (maximum < minimum)
        {
            maximum = abs_z;
            minimum = abs_x;
        }
        other_radius = (sint16)registered_actor_slot(other)->col_radius;
        player_radius = (sint16)registered_actor_slot(object)->col_radius;
        overlap = other_radius + player_radius - (maximum + (minimum >> 2));
        if (overlap <= 0)
            return 0;
        VectorNormalSS(&dir, &dir);
        if (overlap > 0x41)
            overlap = 0x41;
        product = (0u - dir.vx) * overlap;
        old = registered_actor_slot(object)->motion.delta.wrap.x;
        registered_actor_slot(object)->motion.delta.wrap.x = old + ((uint32)((sint32)product >> 12) << 16);
        product = (0u - dir.vz) * overlap;
        old = registered_actor_slot(object)->motion.delta.wrap.z;
        registered_actor_slot(object)->motion.speed = 0;
        registered_actor_slot(object)->motion.vel.wrap.x = 0;
        registered_actor_slot(object)->motion.vel.wrap.z = 0;
        registered_actor_slot(object)->motion.delta.wrap.z = old + ((uint32)((sint32)product >> 12) << 16);
    }
    else
    {
        if (!level_test_convex_contact(object, other, &col_n, 0))
            return 0;
        level_build_actor_matrix(object);
    }
    return 1;
}

uint32 level_approximate_distance_xz(uint32 owner, uint32 target)
{
    uint32 x, owner_x, z, owner_z;
    FUNCTION_MARKER(0x80050658, "LEVEL.BIN");
    x = registered_actor_slot(target)->motion.pos.wrap.x;
    owner_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    z = registered_actor_slot(target)->motion.pos.wrap.z;
    x -= owner_x;
    owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
    if ((sint32)x < 0)
        x = 0 - x;
    z -= owner_z;
    if ((sint32)z < 0)
        z = 0 - z;
    return ((sint32)x >> 16) + ((sint32)z >> 16) - ((sint32)((sint32)z < (sint32)x ? z : x) >> 17);
}

uint32 level_relative_bearing(uint32 owner, const SVECTOR *point, uint32 *angle_output)
{
    FUNCTION_MARKER(0x80056B00, "LEVEL.BIN");
    return actor_relative_bearing(owner, point, angle_output);
}

uint32 level_set_scene_bearing(uint32 owner, uint32 idx)
{
    FUNCTION_MARKER(0x80057474, "LEVEL.BIN");
    return calculate_scene_bearing(owner, &registered_actor_slot(owner)->steering.bearing, idx);
}

sint32 level_relative_heading(uint32 owner, uint32 target)
{
    uint32 target_x, owner_x, target_z, owner_z, angle;
    sint32 heading, x;
    FUNCTION_MARKER(0x8003F858, "LEVEL.BIN");
    target_x = registered_actor_slot(target)->motion.pos.wrap.x;
    owner_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    heading = (sint16)(registered_actor_slot(owner)->motion.rot.wrap.y >> 16);
    x = (sint32)(target_x - owner_x) >> 16;
    target_z = registered_actor_slot(target)->motion.pos.wrap.z;
    owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
    angle = ratan2(x, (sint32)(target_z - owner_z) >> 16) - (uint32)heading;
    while ((sint16)angle < -2048)
    {
        angle += 4096;
    }
    while ((sint16)angle > 2048)
    {
        angle -= 4096;
    }
    return (sint16)angle;
}

uint32 level_abs(uint32 value)
{
    FUNCTION_MARKER(0x80056EA0, "LEVEL.BIN");
    return (sint32)value < 0 ? 0 - value : value;
}

sint32 level_approximate_distance(sint16 x, sint16 y, sint16 z)
{
    FUNCTION_MARKER(0x80056EB4, "LEVEL.BIN");
    return approximate_distance(x, y, z);
}

sint32 level_wrap_angle(uint32 angle)
{
    FUNCTION_MARKER(0x80056E40, "LEVEL.BIN");
    while ((sint16)angle < -0x800)
    {
        angle += 0x1000;
    }
    while ((sint16)angle > 0x800)
    {
        angle -= 0x1000;
    }
    return (sint16)angle;
}

sint32 level_horizontal_distance(const uint32 origin[3], const uint32 target[3])
{
    uint32 x, z, oz;
    FUNCTION_MARKER(0x8006D6A0, "LEVEL.BIN");
    x = target[0];
    z = target[2];
    x -= origin[0];
    oz = origin[2];
    if ((sint32)x < 0)
        x = 0 - x;
    z -= oz;
    if ((sint32)z < 0)
        z = 0 - z;
    return (sint32)(x + z - ((sint32)((sint32)z < (sint32)x ? z : x) >> 1));
}

void level_snapshot_transform(uint32 object)
{
    ACTOR_MOTION *motion;
    uint32 axis;
    FUNCTION_MARKER(0x8006C808, "LEVEL.BIN");
    motion = &registered_actor_slot(object)->motion;
    for (axis = 0; axis < 3; ++axis)
    {
        motion->frame_pos.axis[axis] = registered_actor_slot(object)->motion.pos.axis[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        motion->frame_rot.axis[axis] = registered_actor_slot(object)->motion.rot.axis[axis];
    }
}

uint32 level_step_actor_physics(uint32 object)
{
    FUNCTION_MARKER(0x8006C83C, "LEVEL.BIN");
    return physics_owner(object, 0);
}

void level_clear_grounded(uint32 object)
{
    FUNCTION_MARKER(0x80075118, "LEVEL.BIN");
    registered_actor_slot(object)->motion.grounded = 0;
}

void level_actor_rot(uint32 object, MATRIX *matrix)
{
    FUNCTION_MARKER(0x8006A870, "LEVEL.BIN");
    build_actor_rot(object, matrix);
}

void level_build_scaled_matrix(const uint32 pos[3], const uint32 rot[3], const uint32 scale[3], MATRIX *matrix)
{
    FUNCTION_MARKER(0x8008D918, "LEVEL.BIN");
    build_scaled_transform(pos, rot, scale, matrix);
}

void level_install_scaled_camera(uint32 object)
{
    MATRIX actor_matrix = {0}, scene;
    uint32 prepared, axis, angle, rot[3], matrix_words[8];
    uint32 rot_xz_yx, rot_zx_zy, trans_y, rot_zz, trans_z;
    FUNCTION_MARKER(0x8008D660, "LEVEL.BIN");
    prepared = !(registered_actor_slot(actors.cameras[0])->camera.mode & 0x1800);
    if (prepared)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            angle = registered_actor_slot(object)->motion.rot.axis[axis];
            angle += registered_actor_slot(object)->motion.camera_rot.axis[axis];
            rot[axis] = angle & 0xFFFFFFF;
        }
        level_build_scaled_matrix(registered_actor_slot(object)->motion.pos.axis, rot, registered_actor_slot(object)->scale.axis, &actor_matrix);
    }
    memcpy(&scene, &level_disp.camera, sizeof(scene));
    for (axis = 0; axis < 6; ++axis)
    {
        scene.m[axis / 3][axis % 3] = (sint16)(scene.m[axis / 3][axis % 3] * 3);
    }
    /* legacy repair: take alternate translation from the published scene camera */
    for (axis = 0; axis < 3; ++axis)
    {
        scene.t[axis] = (uint32)scene.t[axis] * 3;
    }
    if (registered_actor_slot(actors.cameras[0])->camera.mode & 0x1800)
    {
        memcpy(matrix_words, &scene, sizeof(matrix_words));
    }
    else
    {
        if (!prepared)
        {
            /* legacy repair: build a missing first matrix when the fresh flag selects it */
            for (axis = 0; axis < 3; ++axis)
            {
                angle = registered_actor_slot(object)->motion.rot.axis[axis];
                angle += registered_actor_slot(object)->motion.camera_rot.axis[axis];
                rot[axis] = angle & 0xFFFFFFF;
            }
            level_build_scaled_matrix(registered_actor_slot(object)->motion.pos.axis, rot, registered_actor_slot(object)->scale.axis, &actor_matrix);
        }
        actor_matrix.t[1] = 0;
        actor_matrix.t[2] = 0;
        actor_matrix.t[0] = 0;
        MulMatrix2(&scene, &actor_matrix);
        modern_viewmodel(object, &actor_matrix);
        memcpy(matrix_words, &actor_matrix, sizeof(matrix_words));
    }
    hd_weapon_matrix(object, matrix_words);
    rot_xz_yx = matrix_words[1];
    xport_gte_write_control(0, matrix_words[0]);
    xport_gte_write_control(1, rot_xz_yx);
    rot_zx_zy = matrix_words[3];
    rot_zz = matrix_words[4];
    xport_gte_write_control(2, matrix_words[2]);
    xport_gte_write_control(3, rot_zx_zy);
    xport_gte_write_control(4, rot_zz);
    trans_y = matrix_words[6];
    xport_gte_write_control(5, matrix_words[5]);
    trans_z = matrix_words[7];
    xport_gte_write_control(6, trans_y);
    xport_gte_write_control(7, trans_z);
}

void level_build_actor_matrix(uint32 object)
{
    SVECTOR rot = {0};
    VECTOR translation = {0}, scale;
    MATRIX *matrix;
    PsxGteContext gte_ctx;
    FUNCTION_MARKER(0x8006A76C, "LEVEL.BIN");
    scale.pad = 0;
    rot.vx = (sint16)(registered_actor_slot(object)->motion.rot.wrap.x >> 16);
    rot.vy = (sint16)(registered_actor_slot(object)->motion.rot.wrap.y >> 16);
    rot.vz = (sint16)(registered_actor_slot(object)->motion.rot.wrap.z >> 16);
    matrix = &registered_actor_slot(object)->matrix;
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&gte_ctx);
    RotMatrixYXZ(&rot, matrix);
    psx_gte_restore_context(&gte_ctx);
    translation.vx = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    translation.vy = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    translation.vz = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
    TransMatrix(matrix, &translation);
    scale.vx = registered_actor_slot(object)->scale.x >> 4;
    scale.vy = registered_actor_slot(object)->scale.y >> 4;
    scale.vz = registered_actor_slot(object)->scale.z >> 4;
    slot_scale(matrix, &scale);
}

void level_install_free_part_transform(ACTOR_PART *part)
{
    FUNCTION_MARKER(0x8008D9D8, "LEVEL.BIN");
    {
        MATRIX local = {0};
        level_build_scaled_matrix(part->pos.axis, part->rot.axis, part->scale.axis, &local);
        part->matrix = local;
        install_scene_matrix(local);
    }
}

void level_install_actor_matrix(uint32 object)
{
    FUNCTION_MARKER(0x8008D850, "LEVEL.BIN");
    install_scene_matrix(registered_actor_slot(object)->matrix);
}

SVECTOR *level_transform_model_point(struct ACTOR_PART *part, uint32 bone, SVECTOR *output)
{
    uint32 saved_transform[8];
    MATRIX matrix;
    VECTOR t;
    sint32 flags;
    uint32 idx, saved_control, saved_control_hi, restored_control;
    FUNCTION_MARKER(0x8008E38C, "LEVEL.BIN");
    if (!part)
        return output;
    const sint16 *point = model_point(part->playback.material, bone);
    output->vx = point[0];
    output->vy = point[1];
    output->vz = point[2];
    for (idx = 0; idx < 8; idx += 2)
    {
        saved_control = xport_gte_read_control(idx);
        saved_control_hi = xport_gte_read_control(idx + 1);
        saved_transform[idx] = saved_control;
        saved_transform[idx + 1] = saved_control_hi;
    }
    if (part->bone && part->flags & 1)
    {
        SetRotMatrix(&part->matrix);
        SetTransMatrix(&part->matrix);
    }
    else
    {
        memset(&matrix, 0, sizeof(matrix));
        level_build_scaled_matrix(part->pos.axis, part->rot.axis, part->scale.axis, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
    }
    RotTrans(output, &t, &flags);
    restored_control = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, restored_control);
    for (idx = 2; idx < 8; idx += 2)
    {
        restored_control = saved_transform[idx + 1];
        xport_gte_write_control(idx, saved_transform[idx]);
        xport_gte_write_control(idx + 1, restored_control);
    }
    output->vx = (sint16)t.vx;
    output->vy = (sint16)t.vy;
    output->vz = (sint16)t.vz;
    return output;
}

static SVECTOR *level_actor_slot(uint32 owner, uint32 bone, SVECTOR *output, const SVECTOR *offset, MATRIX *matrix)
{
    FUNCTION_MARKER(0x8008E354, "LEVEL.BIN");
    return level_model_slot(owner, &registered_actor_slot(owner)->playback, bone, output, offset, matrix);
}

SVECTOR *level_model_slot(uint32 owner, const MODEL_INSTANCE *playback, uint32 bone, SVECTOR *output, const SVECTOR *offset, MATRIX *matrix)
{
    FUNCTION_MARKER(0x8008DABC, "LEVEL.BIN");
    transform_slot_point(owner, playback, bone, output, offset, matrix, 0);
    return output;
}

void level_set_model_blend(MODEL_INSTANCE *playback, uint32 blend)
{
    FUNCTION_MARKER(0x8008DAA8, "LEVEL.BIN");
    if (playback->present)
        playback->blend = blend;
}

static uint32 level_test_contact_plane(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *plane)
{
    FUNCTION_MARKER(0x80078350, "LEVEL.BIN");
    return cylinder_crosses_plane(0, point, radius, height, plane);
}

static uint32 level_vertical_contact(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *vertex_a, const SVECTOR *vertex_b, const SVECTOR *vertex_c, const SVECTOR *plane)
{
    FUNCTION_MARKER(0x8007711C, "LEVEL.BIN");
    return test_vertical_contact(point, radius, height, vertex_a, vertex_b, vertex_c, plane);
}

static uint32 level_cylinder_triangle(const SVECTOR *point, uint32 radius, uint32 height, uint32 mode, const SVECTOR *vertex_a, const SVECTOR *vertex_b, const SVECTOR *vertex_c, const SVECTOR *plane)
{
    FUNCTION_MARKER(0x800776C0, "LEVEL.BIN");
    return intersect_cylinder_triangle(point, radius, height, mode, vertex_a, vertex_b, vertex_c, plane);
}

static sint32 level_contact_leaf(const SVECTOR *point, uint32 radius, uint32 height, const COLLISION_FACE *faces, const sint16 *indices, uint32 face_count, const SVECTOR *movement, uint32 filter, uint16 *auxiliary, SVECTOR **planes, uint16 *distances, uint32 capacity, uint32 initial_count, uint32 mode)
{
    FUNCTION_MARKER(0x8007848C, "LEVEL.BIN");
    return (sint32)collect_leaf_contacts(0, point, radius, height, faces, indices, face_count, movement, filter, auxiliary, planes, distances, capacity, initial_count, mode, 0);
}

static sint32 level_contact_region(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *movement, uint16 *auxiliary, SVECTOR **planes, uint16 *distances, uint32 capacity, uint32 filter, uint32 mode)
{
    FUNCTION_MARKER(0x800787C0, "LEVEL.BIN");
    return (sint32)collect_region_contacts(0, point, radius, height, movement, auxiliary, planes, distances, capacity, filter, mode, 0);
}

static COLLISION_GROUP *level_contact_grp_at(uint32 x, uint32 z, uint32 idx)
{
    COLLISION_GROUP *bounds = col_world.contact.grps[idx];
    sint32 near_z, far_z;
    FUNCTION_MARKER(0x80078A38, "LEVEL.BIN");

    if ((sint32)x < bounds->min_x || bounds->max_x < (sint32)x)
        return NULL;
    near_z = bounds->min_z;
    far_z = bounds->max_z;
    return (sint32)z >= near_z && (sint32)z <= far_z ? bounds : NULL;
}

COLLISION_GROUP *level_contact_grp_near(uint32 x, uint32 z, uint32 radius, uint32 idx)
{
    COLLISION_GROUP *containing_grp;
    COLLISION_GROUP *bounds;
    uint32 dx, dz;
    sint32 nearest_x, nearest_z;
    FUNCTION_MARKER(0x80078AA4, "LEVEL.BIN");
    containing_grp = level_contact_grp_at(x, z, idx);
    if (containing_grp)
        return containing_grp;
    bounds = col_world.contact.grps[idx];

    nearest_x = bounds->min_x;
    if (bounds->min_x < (sint32)x && ((sint32)x >= bounds->max_x || (sint32)(bounds->max_x - x) < (sint32)(x - bounds->min_x)))
        nearest_x = bounds->max_x;
    nearest_z = bounds->min_z;
    if (bounds->min_z < (sint32)z && ((sint32)z >= bounds->max_z || (sint32)(bounds->max_z - z) < (sint32)(z - bounds->min_z)))
        nearest_z = bounds->max_z;
    dx = x - nearest_x;
    dz = z - nearest_z;
    return (sint32)(dz * dz + dx * dx) < (sint32)(radius * radius) ? bounds : NULL;
}

void level_collect_contact_groups(void)
{
    FUNCTION_MARKER(0x800770A8, "LEVEL.BIN");
    collect_col_groups(&col_world.contact);
}

static sint32 level_contact_candidates(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *movement, uint16 *auxiliary, SVECTOR **planes, uint16 *distances, uint32 capacity, uint32 filter, uint32 mode)
{
    FUNCTION_MARKER(0x80078E2C, "LEVEL.BIN");
    return (sint32)collect_contact_candidates(0, point, radius, height, movement, auxiliary, planes, distances, capacity, filter, mode);
}

static sint32 level_select_contact(uint32 start, uint32 count, const uint32 prev[3], const uint32 pos[3], uint32 radius, uint32 height, SVECTOR **planes, uint16 *distances)
{
    FUNCTION_MARKER(0x80078D1C, "LEVEL.BIN");
    return col_select_contact(0, start, count, prev, pos, radius, height, planes, distances);
}

void level_resolve_contact(const SVECTOR *plane, uint32 pos[3], const uint32 prev[3], uint32 height, uint32 radius)
{
    uint32 distance, x, z;
    FUNCTION_MARKER(0x80078C4C, "LEVEL.BIN");
    distance = level_contact_distance(plane, pos, height, radius);
    distance = (sint32)distance >> 8;
    x = pos[0];
    x -= prev[0];
    x -= (plane->vx >> 7) * distance;
    z = pos[2];
    z -= prev[2];
    z -= (plane->vz >> 7) * distance;
    pos[0] = x + prev[0];
    pos[2] = z + prev[2];
}

sint32 level_check_movement(uint32 object, const SVECTOR *movement, const uint32 prev[3], uint32 *mode_out)
{
    FUNCTION_MARKER(0x80078F60, "LEVEL.BIN");
    return check_actor_movement(0, object, movement, prev, mode_out);
}

uint32 level_contact_distance(const SVECTOR *plane, const uint32 pos[3], uint32 height, uint32 radius)
{
    uint32 y, horizontal_dot;
    FUNCTION_MARKER(0x80078BCC, "LEVEL.BIN");

    horizontal_dot = (uint32)plane->vx * ((sint32)pos[0] >> 15);

    horizontal_dot += (uint32)plane->vz * ((sint32)pos[2] >> 15);
    y = (sint32)pos[1] >> 15;
    if ((sint32)(uint32)plane->vy >= 0)
        y -= height << 1;
    return horizontal_dot + plane->vy * y + ((uint32)plane->pad << 16) - (radius << 16);
}
