#include "hd.h"
#include "level_particles.h"

#include "actors.h"
#include "effects.h"
#include "game_main.h"
#include "graphics.h"
#include "hud.h"
#include "level_actors.h"
#include "level_contacts.h"
#include "level_display.h"
#include "level_effects.h"
#include "render.h"
#include "transforms.h"

static void level_update_billboards(uint32 object);
static void level_draw_billboards(uint32 object);

static uint32 level_create_billboards(uint32 kind)
{
    uint32 owner;
    sint32 signed_kind;
    FUNCTION_MARKER(0x80074898, "LEVEL.BIN");
    owner = level_allocate_actor(0, 0xB64, 0xFFFFFFFF, 0, 2, 0, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 0x1644;
    registered_actor_slot(owner)->update = level_update_billboards;
    registered_actor_slot(owner)->draw = level_draw_billboards;
    registered_actor_slot(owner)->destroy = level_release_actor;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    signed_kind = (sint16)kind;
    level_initialize_particles(owner, 0x42, 0x7FFF, 0, 0, 1, 0, 0xFFFFFFCE, 0xFFFFFF9C, 0xFFFFFFCE, 100, 20, 100, signed_kind, 0, signed_kind, 0, 0x70000, 20, 0, 0, 0xFFFFF800, 0, 0x18000, 0xF0000, 0, 0, 4, 5, 40);
    level_initialize_billboards(owner, 0x360, 0x1C0, 0x1F, 0x1F, 0x370, 0x1FD, 2);
    registered_actor_slot(owner)->roles = registered_actor_slot(owner)->roles | 0x200;
    return owner;
}

uint32 level_create_particle_bank(uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 end_r, uint32 end_g, uint32 end_b, sint32 count, uint32 lifetime, uint32 width_shift)
{
    FUNCTION_MARKER(0x800708F0, "LEVEL.BIN");
    return create_particle_streaks(0, x, y, z, dir, r, g, b, end_r, end_g, end_b, count, lifetime, width_shift);
}

void level_set_particle_origin(uint32 object, uint32 x, uint32 y, uint32 z)
{
    PARTICLE_EMITTER *emitter = &actor_billboards(object)->emitter;
    FUNCTION_MARKER(0x8006F7AC, "LEVEL.BIN");
    emitter->origin.wrap.x = x;
    emitter->origin.wrap.y = y;
    emitter->origin.wrap.z = z;
}

void level_update_particle_bank(uint32 object)
{
    PARTICLE_BANK *particle_bank;
    uint32 remaining;
    FUNCTION_MARKER(0x800702A4, "LEVEL.BIN");
    particle_bank = &registered_actor_slot(object)->particle_bank;
    remaining = particle_bank->lifetime - 1;
    particle_bank->lifetime = remaining;
    if ((sint32)remaining <= 0)
        level_remove_actor(object);
}

static void level_update_billboards(uint32 object)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x8007485C, "LEVEL.BIN");
    x = registered_actor_slot(object)->motion.pos.wrap.x;
    y = registered_actor_slot(object)->motion.pos.wrap.y;
    z = registered_actor_slot(object)->motion.pos.wrap.z;
    level_set_particle_origin(object, x, y, z);
    level_simulate_particles(object);
}

static void level_repeat_billboards(uint32 object)
{
    FUNCTION_MARKER(0x80074A38, "LEVEL.BIN");
    actor_billboards(object)->emitter.budget = 0x7FFF;
    level_update_billboards(object);
}

uint32 level_create_repeating_billboards(void)
{
    uint32 owner;
    FUNCTION_MARKER(0x80074A60, "LEVEL.BIN");
    owner = level_create_billboards(15);
    if (owner)
    {
        registered_actor_slot(owner)->update = level_repeat_billboards;
        level_set_actor_property(owner, 0, 0);
        level_set_actor_property(owner, 2, 0);
        level_set_actor_property(owner, 3, 0);
    }
    return owner;
}

void level_initialize_particles(uint32 object, uint32 flags, uint32 budget, uint32 interval, uint32 interval_range, uint32 count, uint32 count_range, uint32 dir_x, uint32 dir_y, uint32 dir_z, uint32 range_x, uint32 range_y, uint32 range_z, uint32 extent_x, uint32 extent_y, uint32 extent_z, uint32 speed, uint32 speed_range, uint32 life, uint32 life_range, uint32 acceleration_x, uint32 acceleration_y, uint32 acceleration_z, uint32 damping, uint32 limit, uint32 variation, uint32 variation_range, uint32 frames, uint32 frame_ticks, uint32 intensity)
{
    PARTICLE_EMITTER *emitter = &actor_billboards(object)->emitter;
    uint32 idx, high;
    FUNCTION_MARKER(0x8006E8D8, "LEVEL.BIN");
    if (!(flags & 7))
        flags = 2;
    emitter->flags = flags;
    emitter->interval = (uint16)interval;
    emitter->interval_range = (uint16)interval_range;
    emitter->count = (uint16)count;
    emitter->dir.x = (sint16)dir_x;
    emitter->dir.y = (sint16)dir_y;
    emitter->dir.z = (sint16)dir_z;
    emitter->initial_dir.x = (sint16)dir_x;
    emitter->initial_dir.y = (sint16)dir_y;
    emitter->initial_dir.z = (sint16)dir_z;
    emitter->dir_range.x = (sint16)range_x;
    emitter->dir_range.y = (sint16)range_y;
    emitter->dir_range.z = (sint16)range_z;
    emitter->initial_dir_range.x = (sint16)range_x;
    emitter->initial_dir_range.y = (sint16)range_y;
    emitter->initial_dir_range.z = (sint16)range_z;
    emitter->extent.x = (sint16)extent_x;
    emitter->extent.y = (sint16)extent_y;
    emitter->extent.z = (sint16)extent_z;
    emitter->initial_extent.x = (sint16)extent_x;
    emitter->initial_extent.y = (sint16)extent_y;
    emitter->initial_extent.z = (sint16)extent_z;
    emitter->count_range = (uint16)count_range;
    emitter->speed = speed;
    emitter->life = (uint16)life;
    emitter->life_range = (uint16)life_range;
    emitter->acceleration.wrap.x = acceleration_x;
    emitter->speed_range = speed_range;
    emitter->acceleration.wrap.y = acceleration_y;
    emitter->acceleration.wrap.z = acceleration_z;
    emitter->initial_acceleration.wrap.x = acceleration_x;
    emitter->initial_acceleration.wrap.y = acceleration_y;
    emitter->initial_acceleration.wrap.z = acceleration_z;
    if (acceleration_x || acceleration_z)
        emitter->flags |= 0x10;
    high = (sint32)limit >> 16;
    emitter->limit = limit;
    emitter->damping = damping;
    emitter->variation = variation;
    emitter->frames = (uint16)frames;
    emitter->frame_ticks = (uint16)frame_ticks;
    emitter->variation_range = variation_range;
    emitter->limit_sq = (uint16)(high * high);
    for (idx = 20; idx > 0; --idx)
    {
        emitter->particles[idx - 1].flags = 0;
    }
    emitter->budget = (uint16)budget;
    emitter->cooldown = (uint16)0;
    emitter->origin.wrap.x = 0;
    emitter->origin.wrap.y = 0;
    emitter->origin.wrap.z = 0;
    emitter->prev_origin.wrap.x = 0;
    emitter->prev_origin.wrap.y = 0;
    emitter->prev_origin.wrap.z = 0;
    emitter->intensity = (uint8)intensity;
}

void level_initialize_billboards(uint32 object, uint32 x, uint32 y, uint32 width, uint32 height, uint32 pal_x, uint32 pal_y, uint32 blend)
{
    BILLBOARD_BANK *bank;
    uint32 idx, buffer, left, mode, page;
    FUNCTION_MARKER(0x80070704, "LEVEL.BIN");
    bank = actor_billboards(object);
    bank->tex_x = (uint16)x;
    bank->tex_y = (uint16)y;
    bank->width = (uint16)width;
    bank->height = (uint16)height;
    bank->orientation = 0;
    left = (x & 63) << 2;
    mode = blend & 0xFFFF;
    page = ((mode ? mode - 1 : 1) & 3) << 5 | (y & 0x100) >> 4 | (x & 0x3C0) >> 6 | (y & 0x200) << 2;
    for (idx = 0; idx < 20; ++idx)
    {
        for (buffer = 0; buffer < 2; ++buffer)
        {
            POLY_FT4 *packet = &bank->packets[idx][buffer];
            SetPolyFT4(packet);
            setRGB0(packet, 128, 128, 128);
            setUV4(packet, left, y, left + width, y, left, y + height, left + width, y + height);
            packet->p[1].attr = (uint16)page;
            if (mode)
                SetSemiTrans(packet, 1);
            packet->p[0].attr = GetClut(pal_x & 0xFFFF, pal_y & 0xFFFF);
        }
    }
}

static uint32 level_emit_billboards(uint32 object)
{
    uint16 center[3], extent[3], corner[3];
    uint32 proj_depth, scr_xy[3];
    uint32 width, height, *ordering_table, vertical, ticks, frame, life, idx;
    uint32 count, extent_x, extent_z, center_x, extent_y, dx, dy, flags;
    sint32 x, y, z;
    BILLBOARD_BANK *bank = actor_billboards(object);
    POLY_FT4 *packet;
    PARTICLE_EMITTER *emitter = &bank->emitter;
    EFFECT_PARTICLE *particle;
    FUNCTION_MARKER(0x800741AC, "LEVEL.BIN");
    width = bank->width;
    ordering_table = level_disp.ordering;
    height = bank->height;
    extent[0] = (uint16)((uint32)(((sint32)width * level_disp.camera.m[0][0]) >> 12));
    extent[1] = (uint16)((uint32)(((sint32)width * level_disp.camera.m[0][1]) >> 12));
    vertical = (uint32)(((uint64)(height * 0x600) * 0x88888889) >> 41) & 0xFFFF;
    extent[2] = (uint16)((uint32)(((sint32)width * level_disp.camera.m[0][2]) >> 12));
    extent[0] = (uint16)((uint32)extent[0] + (((sint32)vertical * level_disp.camera.m[1][0]) >> 12));
    extent[1] = (uint16)((uint32)extent[1] + (((sint32)vertical * level_disp.camera.m[1][1]) >> 12));
    count = 0;
    extent[2] = (uint16)((uint32)extent[2] + (((sint32)vertical * level_disp.camera.m[1][2]) >> 12));
    for (idx = 0; idx < 20; ++idx)
    {
        particle = &emitter->particles[idx];
        if (!(particle->flags & 1))
            continue;
        x = (sint16)(particle->pos.wrap.x >> 16);
        y = (sint16)(particle->pos.wrap.y >> 16);
        z = (sint16)(particle->pos.wrap.z >> 16);
        center[0] = (uint16)x;
        center[1] = (uint16)y;
        center[2] = (uint16)z;
        extent_x = extent[0];
        ++count;
        extent_y = extent[1];
        corner[0] = (uint16)(extent_x + x);
        extent_z = extent[2];
        corner[1] = (uint16)(extent_y + y);
        corner[2] = (uint16)(extent_z + z);
        xport_gte_write_data(0, center[0] | (uint32)center[1] << 16);
        xport_gte_write_data(1, center[2]);
        xport_gte_write_data(2, corner[0] | (uint32)corner[1] << 16);
        xport_gte_write_data(3, corner[2]);
        xport_gte_write_data(4, corner[0] | (uint32)corner[1] << 16);
        xport_gte_write_data(5, corner[2]);
        xport_gte_execute(0x280030);
        packet = &bank->packets[idx][level_disp.front_idx];
        if (emitter->frames > 1)
        {
            if (particle->ticks < 2 || level_pause.active)
            {
                uint32 left = (bank->tex_x + (particle->frame << 3) & 63) << 2;
                uint32 top = bank->tex_y;
                setUV4(packet, left, top, left + 31, top, left, top + 31, left + 31, top + 31);
                if (level_pause.active)
                    goto anim_done;
            }
            ticks = particle->ticks + 1;
            particle->ticks = (uint16)ticks;
            if ((ticks & 0xFFFF) >= emitter->frame_ticks)
            {
                frame = particle->frame;
                particle->ticks = (uint16)0;
                ++frame;
                particle->frame = (uint16)frame;
                if ((frame & 0xFFFF) >= emitter->frames)
                    particle->frame = (uint16)0;
            }
        }
    anim_done:
        if ((sint32)xport_gte_read_flag() < 0)
            continue;
        proj_depth = xport_gte_read_data(19);
        proj_depth -= 128;
        scr_xy[0] = xport_gte_read_data(12);
        scr_xy[1] = xport_gte_read_data(13);
        scr_xy[2] = xport_gte_read_data(14);
        if ((sint32)proj_depth < 0 || (sint32)proj_depth >> 4 >= 512)
            continue;
        dx = (uint16)scr_xy[1];
        center_x = (uint16)scr_xy[0];
        dy = (uint16)(scr_xy[1] >> 16);
        life = particle->life;
        dy -= ((uint16)(scr_xy[0] >> 16));
        setRGB0(packet, life << 4, life << 4, life << 4);
        flags = bank->orientation;
        dx -= center_x;
        switch (flags)
        {
            case 0:
                packet->p[0].xy.x = (sint16)((uint16)scr_xy[0] - dx);
                packet->p[0].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy);
                packet->p[1].xy.x = (sint16)((uint16)scr_xy[0] + dx);
                packet->p[1].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy);
                packet->p[2].xy.x = (sint16)((uint16)scr_xy[0] - dx);
                packet->p[2].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy);
                packet->p[3].xy.x = (sint16)((uint16)scr_xy[0] + dx);
                packet->p[3].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy);
                break;
            case 1:
                packet->p[0].xy.x = (sint16)((uint16)scr_xy[0] + dx);
                packet->p[0].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy);
                packet->p[1].xy.x = (sint16)((uint16)scr_xy[0] + dx);
                packet->p[1].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy);
                packet->p[2].xy.x = (sint16)((uint16)scr_xy[0] - dx);
                packet->p[2].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy);
                packet->p[3].xy.x = (sint16)((uint16)scr_xy[0] - dx);
                packet->p[3].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy);
                break;
            case 2:
                packet->p[0].xy.x = (sint16)((uint16)scr_xy[0] - dx);
                packet->p[0].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy);
                packet->p[1].xy.x = (sint16)((uint16)scr_xy[0] - dx);
                packet->p[1].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy);
                packet->p[2].xy.x = (sint16)((uint16)scr_xy[0] + dx);
                packet->p[2].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy);
                packet->p[3].xy.x = (sint16)((uint16)scr_xy[0] + dx);
                packet->p[3].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy);
                break;
            case 3:
                packet->p[0].xy.x = (sint16)((uint16)scr_xy[0] + dx);
                packet->p[0].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy);
                packet->p[1].xy.x = (sint16)((uint16)scr_xy[0] - dx);
                packet->p[1].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy);
                packet->p[2].xy.x = (sint16)((uint16)scr_xy[0] + dx);
                packet->p[2].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy);
                packet->p[3].xy.x = (sint16)((uint16)scr_xy[0] - dx);
                packet->p[3].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy);
                break;
        }
        hd_sprite(packet, object, bank, particle, 0);
        AddPrim(ordering_table + (proj_depth >> 4), packet);
    }
    return count;
}

static void level_draw_billboards(uint32 object)
{
    FUNCTION_MARKER(0x800747CC, "LEVEL.BIN");
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    level_emit_billboards(object);
}

uint32 level_emit_particle_bank(uint32 pos[3], const SVECTOR *dir, uint32 scale, sint32 count, uint32 lifetime, uint32 width_shift, const uint8 *start_color, const uint8 *end_color)
{
    FUNCTION_MARKER(0x80070DEC, "LEVEL.BIN");
    return emit_particle_streaks(0, pos, dir, scale, count, lifetime, width_shift, start_color, end_color);
}

uint32 level_simulate_particles(uint32 object)
{
    PARTICLE_EMITTER *emitter = &actor_billboards(object)->emitter;
    EFFECT_PARTICLE *particle;
    uint32 saved_transform[8];
    sint16 vector[3], n[3];
    uint32 dir[3], rotated[3];
    SVECTOR vector_input, vector_output;
    VECTOR vector_dir, vector_t;
    sint32 transform_flags;
    uint32 active = 0, idx, emitter_flags, y, z, vx, accel_y, accel_z, velocity, local_offset, rotated_offset, spawn_coord, speed, lifetime;
    uint32 speed_sq, vx_sq, saved_control, vy_sq, saved_control_hi, restored_control, damping, axis;
    uint32 count, cursor, emitted, random, spread, origin_fixed, base_dir, origin_coord, variation, interval, centered, factor;
    sint32 threshold;
    FUNCTION_MARKER(0x8006EAC0, "LEVEL.BIN");
    for (idx = 0; idx < 20; ++idx)
    {
        particle = &emitter->particles[idx];
        if (!(particle->flags & 1))
            continue;
        active = 1;
        speed_sq = 0xFFFFFFFF;
        if ((sint32)particle->life <= 0)
        {
            particle->flags &= 0xFFFFFFFE;
            continue;
        }
        if ((sint32)particle->life < 32000)
            particle->life -= 1;
        y = particle->pos.wrap.y;
        z = particle->pos.wrap.z;
        particle->prev_pos.wrap.x = particle->pos.wrap.x;
        particle->pos.wrap.x += particle->vel.wrap.x;
        particle->prev_pos.wrap.y = y;
        particle->prev_pos.wrap.z = z;
        particle->pos.wrap.y = y + particle->vel.wrap.y;
        particle->pos.wrap.z = z + particle->vel.wrap.z;
        if (emitter->flags & 0x10)
        {
            vx = particle->vel.wrap.x;
            y = (sint32)(sint16)(particle->vel.wrap.y >> 16);
            z = (sint32)(sint16)(particle->vel.wrap.z >> 16);
            xport_gte_write_data(9, (uint32)((sint32)vx >> 16));
            xport_gte_write_data(10, y);
            xport_gte_write_data(11, z);
            xport_gte_execute(0xA00428);
            vx_sq = xport_gte_read_data(25);
            vy_sq = xport_gte_read_data(26);
            speed_sq = vx_sq + vy_sq + xport_gte_read_data(27);
            if ((sint32)speed_sq < (sint32)(uint32)((uint16)emitter->limit_sq))
            {
                if (emitter->acceleration.wrap.x)
                    particle->vel.wrap.x = vx + emitter->acceleration.wrap.x;
                accel_y = emitter->acceleration.wrap.y;
                if (accel_y)
                    particle->vel.wrap.y += accel_y;
                accel_z = emitter->acceleration.wrap.z;
                if (accel_z)
                    particle->vel.wrap.z += accel_z;
            }
        }
        else
        {
            if ((sint32)((sint32)particle->vel.wrap.y < 0 ? 0 - particle->vel.wrap.y : particle->vel.wrap.y) < (sint32)emitter->limit || (sint32)(particle->vel.wrap.y ^ emitter->acceleration.wrap.y) < 0)
            {
                if (emitter->acceleration.wrap.y)
                    particle->vel.wrap.y += emitter->acceleration.wrap.y;
            }
        }
        if (emitter->flags & 8)
        {
            if ((sint32)speed_sq < 0)
            {
                y = (sint32)(sint16)(particle->vel.wrap.y >> 16);
                z = (sint32)(sint16)(particle->vel.wrap.z >> 16);
                xport_gte_write_data(9, ((uint32)(sint32)(sint16)(particle->vel.wrap.x >> 16)));
                xport_gte_write_data(10, y);
                xport_gte_write_data(11, z);
                xport_gte_execute(0xA00428);
                vx_sq = xport_gte_read_data(25);
                vy_sq = xport_gte_read_data(26);
                speed_sq = vx_sq + vy_sq + xport_gte_read_data(27);
            }
            threshold = (sint16)(emitter->damping >> 16);
            if ((sint32)(threshold ? (uint32)threshold * (uint32)threshold : 0) < (sint32)speed_sq)
            {
                vector[0] = (sint16)(particle->vel.wrap.x >> 16);
                vector[1] = (sint16)(particle->vel.wrap.y >> 16);
                vector[2] = (sint16)(particle->vel.wrap.z >> 16);
                vector_input.vx = vector[0];
                vector_input.vy = vector[1];
                vector_input.vz = vector[2];
                vector_input.pad = 0;
                game_bind_normalization();
                VectorNormalSS(&vector_input, &vector_output);
                n[0] = vector_output.vx;
                n[1] = vector_output.vy;
                n[2] = vector_output.vz;
                for (axis = 0; axis < 3; ++axis)
                {
                    factor = (sint32)emitter->damping >> 12;
                    velocity = particle->vel.axis[axis];
                    particle->vel.axis[axis] = velocity - n[axis] * factor;
                }
            }
            else
            {
                particle->vel.wrap.x = 0;
                particle->vel.wrap.y = 0;
                particle->vel.wrap.z = 0;
            }
        }
        else
        {
            for (axis = 0; axis < 2; ++axis)
            {
                uint32 *vel = &particle->vel.axis[axis ? 2 : 0];
                velocity = *vel;
                damping = emitter->damping;
                if ((sint32)damping < (sint32)((sint32)velocity < 0 ? 0 - velocity : velocity))
                    *vel = (sint32)velocity > 0 ? velocity - damping : velocity + damping;
                else
                    *vel = 0;
            }
        }
    }
    if (emitter->flags & 0x20)
    {
        for (idx = 0; idx < 8; idx += 2)
        {
            saved_control = xport_gte_read_control(idx);
            saved_control_hi = xport_gte_read_control(idx + 1);
            saved_transform[idx] = saved_control;
            saved_transform[idx + 1] = saved_control_hi;
        }
        SetRotMatrix(&emitter->matrix);
        SetTransMatrix(&emitter->matrix);
    }
    if (((sint16)emitter->budget) > 0)
    {
        active = 1;
        if (emitter->flags & 1)
            emitter->budget = (uint16)(emitter->budget - 1);
        if (emitter->cooldown)
            emitter->cooldown = (uint16)(emitter->cooldown - 1);
        else
        {
            if (emitter->flags & 4)
                emitter->budget = (uint16)(emitter->budget - 1);
            count = emitter->count;
            cursor = 0;
            if (emitter->count_range)
            {
                random = random_next();
                count += (uint32)((sint32)(random * (uint32)((uint16)emitter->count_range)) >> 15);
            }
            for (emitted = 0; (sint32)emitted < (sint32)count; ++emitted)
            {
                while (cursor < 20 && emitter->particles[cursor].flags & 1)
                {
                    ++cursor;
                }
                if (cursor >= 20)
                    break;
                particle = &emitter->particles[cursor];
                particle->flags |= 1;
                emitter_flags = emitter->flags;
                ++cursor;
                centered = emitter_flags & 0x40;
                if (emitter_flags & 0x20)
                {
                    for (axis = 0; axis < 3; ++axis)
                    {
                        sint16 *range = &emitter->extent.axis[axis];
                        spread = (uint16)*range;
                        local_offset = centered ? 0 - (uint32)(((sint16)spread) >> 1) : 0;
                        if ((sint16)spread)
                        {
                            random = random_next();
                            spread = (sint32)*range;
                            if (centered)
                                local_offset += (uint32)((sint32)(random * spread) >> 15);
                            else
                                local_offset = (random * spread) >> 15;
                        }
                        vector[axis] = (sint16)local_offset;
                    }
                    vector_input.vx = vector[0];
                    vector_input.vy = vector[1];
                    vector_input.vz = vector[2];
                    vector_input.pad = 0;
                    transform_point_with_flags(&vector_input, &vector_t, &transform_flags);
                    rotated[0] = vector_t.vx;
                    rotated[1] = vector_t.vy;
                    rotated[2] = vector_t.vz;
                    for (axis = 0; axis < 2; ++axis)
                    {
                        rotated_offset = rotated[axis];
                        origin_fixed = emitter->origin.axis[axis];
                        particle->pos.axis[axis] = origin_fixed + (rotated_offset << 16);
                    }

                    particle->prev_pos.wrap.x = particle->pos.wrap.x;
                    particle->pos.wrap.z = emitter->origin.wrap.z + (rotated[2] << 16);

                    particle->prev_pos.wrap.y = particle->pos.wrap.y;
                    particle->prev_pos.wrap.z = particle->pos.wrap.z;
                    for (axis = 0; axis < 3; ++axis)
                    {
                        sint16 *range = &emitter->dir_range.axis[axis];
                        spread = (sint32)*range;
                        base_dir = (uint16)emitter->dir.axis[axis];
                        if (spread)
                        {
                            random = random_next();
                            spread = (sint32)*range;
                            base_dir += (uint32)((sint32)(random * spread) >> 15);
                        }
                        vector[axis] = (sint16)base_dir;
                    }
                    vector_input.vx = vector[0];
                    vector_input.vy = vector[1];
                    vector_input.vz = vector[2];
                    vector_input.pad = 0;
                    transform_point_with_flags(&vector_input, &vector_dir, &transform_flags);
                    dir[0] = vector_dir.vx;
                    dir[1] = vector_dir.vy;
                    dir[2] = vector_dir.vz;
                }
                else
                {
                    for (axis = 0; axis < 3; ++axis)
                    {
                        sint16 *range = &emitter->extent.axis[axis];
                        spread = (sint32)*range;
                        if (spread)
                        {
                            random = random_next();
                            spread = (sint32)*range;
                            origin_coord = (sint32)(sint16)(emitter->origin.axis[axis] >> 16);
                            spawn_coord = (sint32)(random * spread) >> 15;
                            if (centered)
                                origin_coord -= (uint32)((sint32)spread >> 1);
                            spawn_coord += origin_coord;
                        }
                        else
                            spawn_coord = (sint32)(sint16)(emitter->origin.axis[axis] >> 16);
                        particle->pos.axis[axis] = spawn_coord << 16;
                    }

                    particle->prev_pos.wrap.x = particle->pos.wrap.x;
                    particle->prev_pos.wrap.y = particle->pos.wrap.y;
                    particle->prev_pos.wrap.z = particle->pos.wrap.z;
                    for (axis = 0; axis < 3; ++axis)
                    {
                        sint16 *range = &emitter->dir_range.axis[axis];
                        spread = (sint32)*range;
                        if (spread)
                        {
                            random = random_next();
                            spread = (sint32)*range;
                            base_dir = emitter->dir.axis[axis];
                            dir[axis] = base_dir + ((sint32)(random * spread) >> 15);
                        }
                        else
                            dir[axis] = emitter->dir.axis[axis];
                    }
                }
                vector_dir.vx = dir[0];
                vector_dir.vy = dir[1];
                vector_dir.vz = dir[2];
                vector_dir.pad = 0;
                game_normalize_short_vector(&vector_dir, &vector_output);
                n[0] = vector_output.vx;
                n[1] = vector_output.vy;
                n[2] = vector_output.vz;
                if (((sint32)(sint16)(emitter->speed_range >> 16)))
                {
                    random = random_next();
                    speed = ((uint32)(sint32)(sint16)(emitter->speed >> 16)) + (uint32)((sint32)(random * ((sint16)(emitter->speed_range >> 16))) >> 15);
                }
                else
                    speed = (sint32)(sint16)(emitter->speed >> 16);
                factor = (sint32)(speed << 16) >> 12;
                for (axis = 0; axis < 3; ++axis)
                {
                    particle->vel.axis[axis] = n[axis] * factor;
                }
                if (emitter->life_range)
                {
                    random = random_next();
                    lifetime = (uint32)((uint16)emitter->life) + ((sint32)(random * (uint32)((uint16)emitter->life_range)) >> 15);
                }
                else
                    lifetime = emitter->life;
                particle->life = lifetime;
                if ((sint32)emitter->variation_range > 0)
                {
                    variation = emitter->variation;
                    random = random_next();
                    particle->variation = variation + ((sint32)(random * emitter->variation_range) >> 15);
                }
                if (emitter->flags & 2)
                    emitter->budget = (uint16)(emitter->budget - 1);
                interval = emitter->interval;
                if (emitter->interval_range)
                {
                    random = random_next();
                    interval += (uint32)((sint32)(random * (uint32)((uint16)emitter->interval_range)) >> 15);
                }
                emitter->cooldown = (uint16)interval;
            }
        }
    }
    if (emitter->flags & 0x20)
    {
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
    return active;
}

void level_draw_particle_bank(uint32 object)
{
    uint32 proj_depth, scr_xy[4];
    PARTICLE_BANK *particle_bank;
    PARTICLE_STREAK *streak;
    uint32 *ordering_table, shift, packet, end, idx, kind, tex;
    uint32 tex_x[2], tex_y[2], mode[2], clut_x[2], clut_y[2], width[2], height[2];
    uint32 left[2], top[2], page[2], poly_tag, bucket_tag, prev_tag, start_xy, corner_a_xy, start_z, end_xy, corner_b_xy, end_z;
    uint32 origin, endpoint, corner_c_xy, corner_d_xy, depth, link, *ot_bucket;
    sint32 dx, dy;
    FUNCTION_MARKER(0x8006FBF0, "LEVEL.BIN");
    particle_bank = &registered_actor_slot(object)->particle_bank;
    ordering_table = level_disp.ordering;
    shift = particle_bank->shift;
    packet = level_packet_cursor(level_disp.packet_idx, &end);
    end -= 52;
    if (packet > end)
        return;
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    tex_x[0] = particle_bank->texs[0].tex_x;
    tex_y[0] = particle_bank->texs[0].tex_y;
    mode[0] = particle_bank->texs[0].mode;
    clut_x[0] = particle_bank->texs[0].clut_x;
    clut_y[0] = particle_bank->texs[0].clut_y;
    width[0] = particle_bank->texs[0].width;
    height[0] = particle_bank->texs[0].height;
    tex_x[1] = particle_bank->texs[1].tex_x;
    tex_y[1] = particle_bank->texs[1].tex_y;
    mode[1] = particle_bank->texs[1].mode;
    clut_x[1] = particle_bank->texs[1].clut_x;
    clut_y[1] = particle_bank->texs[1].clut_y;
    width[1] = particle_bank->texs[1].width;
    height[1] = particle_bank->texs[1].height;
    for (idx = 0; idx < 2; ++idx)
    {
        left[idx] = (tex_x[idx] & 63) << 2;
        top[idx] = tex_y[idx] & 255;
        page[idx] = ((mode[idx] ? mode[idx] - 1 : 1) & 3) << 5 | (tex_y[idx] & 0x100) >> 4 | (tex_x[idx] & 0x3C0) >> 6 | (tex_y[idx] & 0x200) << 2;
    }
    for (idx = 0; (sint32)idx < (sint32)particle_bank->count; ++idx)
    {
        streak = &particle_bank->streaks[idx];
        kind = streak->kind & 3;
        start_xy = ((uint16)(streak->start.wrap.x >> 16)) | (uint32)((uint16)(streak->start.wrap.y >> 16)) << 16;
        start_z = (uint16)(streak->start.wrap.z >> 16);
        end_xy = ((uint16)(streak->end.wrap.x >> 16)) | (uint32)((uint16)(streak->end.wrap.y >> 16)) << 16;
        end_z = (uint16)(streak->end.wrap.z >> 16);
        /* high halves of VZ registers are not vector components */
        xport_gte_write_data(0, start_xy);
        xport_gte_write_data(1, start_z);
        xport_gte_write_data(2, start_xy);
        xport_gte_write_data(3, start_z);
        xport_gte_write_data(4, end_xy);
        xport_gte_write_data(5, end_z);
        xport_gte_execute(0x280030);
        POLY_GT4 *poly = packet_span(packet, sizeof(*poly));
        setPolyGT4(poly);
        tex = kind == 1 ? 0 : 1;
        poly->p[0].uv.u = (uint8)left[tex];
        poly->p[0].uv.v = (uint8)(height[tex] + top[tex] - 1);
        poly->p[1].uv.v = (uint8)(height[tex] + top[tex] - 1);
        poly->p[2].uv.u = (uint8)left[tex];
        poly->p[2].uv.v = (uint8)top[tex];
        poly->p[3].uv.v = (uint8)top[tex];
        poly->p[1].uv.u = (uint8)(width[tex] + left[tex] - 1);
        poly->p[3].uv.u = (uint8)(width[tex] + left[tex] - 1);
        poly->p[1].attr = (uint16)page[tex];
        if ((sint32)xport_gte_read_flag() < 0)
            continue;
        scr_xy[0] = xport_gte_read_data(12);
        scr_xy[1] = xport_gte_read_data(13);
        scr_xy[2] = xport_gte_read_data(14);
        depth = xport_gte_read_data(19) - 128;
        proj_depth = depth;
        if ((sint32)depth < 0 || (sint32)depth >> 4 >= 512)
            continue;
        origin = scr_xy[0];
        dx = (((sint16)origin) - ((sint16)scr_xy[2])) >> (shift & 31);
        dy = (((sint16)(origin >> 16)) - ((sint16)(scr_xy[2] >> 16))) >> (shift & 31);
        scr_xy[0] = (uint16)(((uint16)origin) + (uint32)dy);
        scr_xy[0] |= (uint32)(uint16)((origin >> 16) - dx) << 16;
        scr_xy[1] = (uint16)(((uint16)origin) - (uint32)dy);
        scr_xy[1] |= (uint32)(uint16)((origin >> 16) + dx) << 16;
        endpoint = scr_xy[2];
        scr_xy[2] = (uint16)(((uint16)endpoint) + (uint32)dy);
        scr_xy[2] |= (uint32)(uint16)((endpoint >> 16) - dx) << 16;
        scr_xy[3] = (uint16)(((uint16)endpoint) - (uint32)dy);
        corner_a_xy = scr_xy[0];
        scr_xy[3] |= (uint32)(uint16)((endpoint >> 16) + dx) << 16;
        corner_b_xy = scr_xy[1];
        corner_c_xy = scr_xy[2];
        corner_d_xy = scr_xy[3];
        poly->p[0].xy.xy = corner_a_xy;
        poly->p[1].xy.xy = corner_b_xy;
        poly->p[2].xy.xy = corner_c_xy;
        poly->p[3].xy.xy = corner_d_xy;
        poly->p[0].rgbc.r = streak->start_rgb[0];
        poly->p[0].rgbc.g = streak->start_rgb[1];
        poly->p[0].rgbc.b = streak->start_rgb[2];
        poly->p[1].rgbc.r = streak->start_rgb[0];
        poly->p[1].rgbc.g = streak->start_rgb[1];
        poly->p[1].rgbc.b = streak->start_rgb[2];
        poly->p[2].rgbc.r = streak->end_rgb[0];
        poly->p[2].rgbc.g = streak->end_rgb[1];
        poly->p[2].rgbc.b = streak->end_rgb[2];
        poly->p[3].rgbc.r = streak->end_rgb[0];
        poly->p[3].rgbc.g = streak->end_rgb[1];
        poly->p[3].rgbc.b = streak->end_rgb[2];
        if (mode[tex])
            poly->p[0].rgbc.code = (uint8)(poly->p[0].rgbc.code | 2);
        poly->p[0].attr = (uint16)(clut_y[tex] << 6 | clut_x[tex] >> 4 & 63);
        hd_streak(poly, object, streak, shift, 4);
        link = gpu_packet_link((uintptr)poly);
        poly_tag = poly->tag;
        ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
        prev_tag = *ot_bucket;
        poly->tag = poly_tag & 0xFF000000 | prev_tag & 0xFFFFFF;
        packet += 52;
        ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
        bucket_tag = *ot_bucket;
        *ot_bucket = bucket_tag & 0xFF000000 | link;
        if (end < packet)
            break;
    }
    level_commit_packets(packet);
}

static uint32 level_update_burst_grp(uint32 object, PARTICLE_GROUP *grp)
{
    uint32 idx, mag, limit, y, vy, vz, rot_z, spin_y, spin_z;
    BURST_PARTICLE *particle;
    FUNCTION_MARKER(0x80073960, "LEVEL.BIN");
    particle = grp->recs.particles;
    grp->phase = 2;
    if ((sint32)grp->count.particles <= 0)
        return 1;
    idx = 0;
    do
    {
        if (!(particle->flags & 2))
        {
            if (particle->ticks)
                particle->ticks = (uint8)(particle->ticks - 1);
            else
                particle->flags = (uint8)2;
            if (particle->delay)
                particle->delay = (uint8)(particle->delay - 1);
            else
            {
                limit = grp->motion.burst.speed_limit;
                mag = (sint32)particle->vel.wrap.y < 0 ? 0 - particle->vel.wrap.y : particle->vel.wrap.y;
                if ((sint32)limit < 0)
                    limit = 0 - limit;
                if ((sint32)mag < (sint32)limit)
                {
                    if (grp->motion.burst.acceleration)
                        particle->vel.wrap.y += grp->motion.burst.acceleration;
                }
                vy = particle->vel.wrap.y;
                vz = particle->vel.wrap.z;
                particle->pos.wrap.x += particle->vel.wrap.x;
                y = particle->pos.wrap.y;
                particle->pos.wrap.z += vz;
                particle->pos.wrap.y = y + vy;
                limit = grp->motion.burst.damping;
                if ((sint32)limit < (sint32)((sint32)vz < 0 ? 0 - vz : vz))
                    particle->vel.wrap.z = (sint32)vz > 0 ? vz - limit : vz + limit;
                else
                    particle->vel.wrap.z = 0;
                limit = grp->motion.burst.damping;
                if ((sint32)limit < (sint32)((sint32)particle->vel.wrap.x < 0 ? 0 - particle->vel.wrap.x : particle->vel.wrap.x))
                    particle->vel.wrap.x = (sint32)particle->vel.wrap.x > 0 ? particle->vel.wrap.x - limit : particle->vel.wrap.x + limit;
                else
                    particle->vel.wrap.x = 0;
                spin_y = particle->spin.wrap.y;
                spin_z = particle->spin.wrap.z;
                particle->rot.wrap.x = (uint16)(particle->rot.wrap.x + particle->spin.wrap.x);
                rot_z = particle->rot.wrap.z;
                particle->rot.wrap.y = (uint16)(particle->rot.wrap.y + spin_y);
                particle->rot.wrap.z = (uint16)(rot_z + spin_z);
            }
            grp->phase = 1;
        }
        ++idx;
        ++particle;
    } while ((sint32)idx < (sint32)grp->count.particles);
    return 1;
}

static void level_update_particle_burst(uint32 object)
{
    PARTICLE_BURST *burst;
    FUNCTION_MARKER(0x80073B08, "LEVEL.BIN");
    burst = &registered_actor_slot(object)->burst;
    if (burst->grps[0].phase == 2)
        burst->finished[0] = 1;
    else
        level_update_burst_grp(object, &burst->grps[0]);
    if (burst->grps[1].phase == 2)
        burst->finished[1] = 1;
    else
        level_update_burst_grp(object, &burst->grps[1]);
    if (burst->finished[1] && burst->finished[0])
        level_remove_actor(object);
}

void level_update_fixed_particles(uint32 object)
{
    PARTICLE_BANK *particle_bank;
    PARTICLE_STREAK *streak;
    uint32 lifetime, idx, end_red;
    FUNCTION_MARKER(0x800701DC, "LEVEL.BIN");
    particle_bank = &registered_actor_slot(object)->particle_bank;
    lifetime = particle_bank->lifetime;
    if (!lifetime)
    {
        level_remove_actor(object);
        return;
    }
    lifetime = lifetime - 1 & 255;
    particle_bank->lifetime = (uint8)lifetime;
    if (lifetime >= 3 || !particle_bank->count)
        return;
    idx = 0;
    streak = particle_bank->streaks;
    do
    {
        streak->start_rgb[0] = (uint8)((uint32)streak->start_rgb[0] >> 1);
        streak->start_rgb[1] = (uint8)((uint32)streak->start_rgb[1] >> 1);
        end_red = streak->end_rgb[0];
        streak->start_rgb[2] = (uint8)((uint32)streak->start_rgb[2] >> 1);
        streak->end_rgb[0] = (uint8)(end_red >> 1);
        streak->end_rgb[1] = (uint8)((uint32)streak->end_rgb[1] >> 1);
        streak->end_rgb[2] = (uint8)((uint32)streak->end_rgb[2] >> 1);
        ++idx;
        ++streak;
    } while (idx < particle_bank->count);
}

static void level_draw_particle_burst(uint32 object)
{
    uint32 proj_depth, scr_xy[4];
    uint32 rot[3], scales[3];
    SVECTOR vertices[4] = {0};
    EFFECT_TEXTURE tex = {0};
    uint8 color[3];
    PARTICLE_BURST *burst;
    uint32 *ordering_table, packet, end, idx, axis;
    uint32 mode, tex_x, tex_y, width, height, clut_x, clut_y, abr, u;
    uint32 clut, particle_blend, brightness, depth, *ot_bucket, tag, head, link;
    uint32 vertex, last_vertex, raw_scale, raw_width, raw_height, scale_y;
    sint32 angle;

    PARTICLE_GROUP *grp;
    BURST_PARTICLE *particle;
    FUNCTION_MARKER(0x800732F8, "LEVEL.BIN");
    burst = &registered_actor_slot(object)->burst;
    ordering_table = level_disp.ordering;
    grp = &burst->grps[0];
    particle = grp->recs.particles;
    packet = level_packet_cursor(level_disp.packet_idx, &end);
    end -= 40;
    if (end < packet)
        return;

    if (!burst->finished[0])
    {
        mode = grp->blend;
        tex_x = grp->tex_x;
        clut_x = grp->clut_x;
        tex_y = grp->tex_y;
        clut_y = grp->clut_y;
        width = grp->width;
        height = grp->height;
        abr = ((mode ? mode - 1 : 1) & 3) << 5;
        scale_y = grp->motion.burst.scale;
        scales[2] = (sint32)grp->motion.burst.scale;
        scales[0] = (sint32)grp->motion.burst.scale;
        scales[1] = (sint32)scale_y;
        for (idx = 0; (sint32)idx < (sint32)grp->count.particles; ++idx, ++particle)
        {
            if (!(particle->flags & 1))
                continue;
            if (particle->delay)
                continue;
            raw_width = particle->width;
            raw_height = particle->height;
            vertices[0].vx = (sint16)(0 - raw_width);
            vertices[0].vy = (sint16)(0 - raw_height);
            vertices[1].vx = (sint16)raw_width;
            vertices[1].vy = (sint16)(0 - raw_height);
            vertices[2].vx = (sint16)(0 - raw_width);
            vertices[2].vy = (sint16)raw_height;
            vertices[3].vx = (sint16)raw_width;
            vertices[3].vy = (sint16)raw_height;
            rot[0] = (sint32)((uint32)(sint16)particle->rot.wrap.x << 16);
            rot[1] = (sint32)((uint32)(sint16)particle->rot.wrap.y << 16);
            rot[2] = (sint32)((uint32)(sint16)particle->rot.wrap.z << 16);
            {
                MATRIX local = {0};
                level_build_scaled_matrix(particle->pos.axis, rot, scales, &local);
                install_scene_matrix(local);
            }
            for (axis = 0; axis < 3; ++axis)
            {
                xport_gte_write_data(axis * 2, (uint16)vertices[axis].vx | (uint32)(uint16)vertices[axis].vy << 16);
                xport_gte_write_data(axis * 2 + 1, (uint16)vertices[axis].vz);
            }
            xport_gte_execute(0x280030);
            POLY_FT4 *poly = packet_span(packet, sizeof(*poly));
            setPolyFT4(poly);
            poly->p[0].uv.v = (uint8)tex_y;
            u = (tex_x & 63) << 2;
            poly->p[0].uv.u = (uint8)u;
            poly->p[1].uv.v = (uint8)tex_y;
            poly->p[2].uv.u = (uint8)u;
            poly->p[1].uv.u = (uint8)(u + (uint8)width);
            poly->p[3].uv.u = (uint8)(u + (uint8)width);
            poly->p[2].uv.v = (uint8)(height + (uint8)tex_y);
            poly->p[3].uv.v = (uint8)(height + (uint8)tex_y);
            if ((sint32)xport_gte_read_control(31) < 0)
                continue;
            scr_xy[0] = xport_gte_read_data(12);
            scr_xy[1] = xport_gte_read_data(13);
            scr_xy[2] = xport_gte_read_data(14);
            proj_depth = xport_gte_read_data(19);
            xport_gte_write_data(0, (uint16)vertices[3].vx | (uint32)(uint16)vertices[3].vy << 16);
            xport_gte_write_data(1, (uint16)vertices[3].vz);
            xport_gte_execute(0x180001);
            clut = tex_clut_id(clut_x, clut_y);
            poly->p[0].attr = (uint16)clut;
            if (mode)
                setSemiTrans(poly, 1);
            depth = proj_depth;
            if ((sint32)depth < 0 || (sint32)depth >> 4 >= 512)
                continue;
            poly->p[1].attr = (uint16)(abr | (tex_y & 0x100) >> 4 | (tex_x & 0x3C0) >> 6 | (tex_y & 0x200) << 2);
            xport_gte_read_control(31);
            scr_xy[3] = xport_gte_read_data(14);
            last_vertex = particle->triangle ? 2 : 3;
            for (axis = 0; axis < 4; ++axis)
            {
                vertex = scr_xy[axis == 3 ? last_vertex : axis];
                poly->p[axis].xy.x = (sint16)vertex;
                poly->p[axis].xy.y = (sint16)(vertex >> 16);
            }
            poly->rgbc.r = particle->rgb[0];
            poly->rgbc.g = particle->rgb[1];
            poly->rgbc.b = particle->rgb[2];
            depth = proj_depth - 160;
            proj_depth = depth;
            if ((sint32)depth < 0)
                proj_depth = 0;
            depth = proj_depth;
            tag = poly->tag;
            ot_bucket = ordering_table + (uint32)((sint32)depth >> 4);
            head = *ot_bucket;
            poly->tag = tag & 0xFF000000 | head & 0xFFFFFF;
            depth = proj_depth;
            hd_debris(poly, object, particle, (sint32)grp->motion.burst.scale);
            link = gpu_packet_link((uintptr)poly);
            ot_bucket = ordering_table + (uint32)((sint32)depth >> 4);
            head = *ot_bucket;
            packet += 40;
            *ot_bucket = head & 0xFF000000 | link;
            if (end < packet)
                goto finish;
        }
    }
    if (end < packet)
        goto finish;
    grp = &burst->grps[1];
    particle = grp->recs.particles;
    if (!burst->finished[1])
    {
        tex.flags = 0;
        tex.x = grp->tex_x;
        tex.y = grp->tex_y;
        tex.stride = grp->stride;
        tex.clut_x = grp->clut_x;
        tex.clut_y = grp->clut_y;
        tex.u_span = grp->width;
        tex.v_span = grp->height;
        particle_blend = (uint8)grp->blend;
        tex.frames = 1;
        tex.frame = 0;
        tex.ticks = 0;
        tex.blend = (uint8)particle_blend;
        for (idx = 0; (sint32)idx < (sint32)grp->count.particles; ++idx, ++particle)
        {
            if (!(particle->flags & 1))
                continue;
            if (particle->delay)
                continue;
            brightness = particle->ticks << 1;
            color[2] = (uint8)brightness;
            color[1] = (uint8)brightness;
            color[0] = (uint8)brightness;
            tex.width = particle->width;
            tex.height = particle->height;
            raw_scale = grp->motion.burst.scale;
            angle = (sint16)particle->rot.wrap.z;
            if (level_draw_effect_quad(particle->pos.axis, (uint32)((sint32)raw_scale >> 4), angle, color, &tex, packet_span(packet, sizeof(POLY_FT4)), 4, 0, 0, 1))
            {
                packet += 40;
                if (end < packet)
                    break;
            }
        }
    }
finish:
    level_commit_packets(packet);
}

void level_draw_fixed_particles(uint32 object)
{
    uint32 proj_depth, scr_xy[4];
    PARTICLE_BANK *particle_bank;
    PARTICLE_STREAK *streak;
    uint32 *ordering_table, packet, end, tex_x, tex_y, width, height;
    uint32 clut_x, clut_y, mode, abr, left, bottom, idx, poly_tag, bucket_tag, prev_tag, corner_c_xy;
    uint32 start_xy, corner_a_xy, start_z, end_xy, corner_b_xy, end_z, origin, depth, link, *ot_bucket;
    sint32 dx, dy;
    FUNCTION_MARKER(0x8006F7BC, "LEVEL.BIN");
    particle_bank = &registered_actor_slot(object)->particle_bank;
    ordering_table = level_disp.ordering;
    packet = level_packet_cursor(level_disp.packet_idx, &end);
    end -= 40;
    if (packet > end)
        return;
    tex_x = particle_bank->texs[0].tex_x;
    left = (tex_x & 63) << 2;
    tex_y = particle_bank->texs[0].tex_y;
    mode = particle_bank->texs[0].mode;
    width = particle_bank->texs[0].width;
    height = particle_bank->texs[0].height;
    clut_x = particle_bank->texs[0].clut_x;
    clut_y = particle_bank->texs[0].clut_y;
    abr = ((mode ? mode - 1 : 1) & 3) << 5;
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    bottom = (tex_y & 255) + height - 1;
    for (idx = 0; idx < particle_bank->count; ++idx)
    {
        streak = &particle_bank->streaks[idx];
        start_xy = ((uint16)(streak->start.wrap.x >> 16)) | (uint32)((uint16)(streak->start.wrap.y >> 16)) << 16;
        start_z = (uint16)(streak->start.wrap.z >> 16);
        end_xy = ((uint16)(streak->end.wrap.x >> 16)) | (uint32)((uint16)(streak->end.wrap.y >> 16)) << 16;
        end_z = (uint16)(streak->end.wrap.z >> 16);
        /* unused high halves of GTE VZ inputs carry no vector component */
        xport_gte_write_data(0, start_xy);
        xport_gte_write_data(1, start_z);
        xport_gte_write_data(2, start_xy);
        xport_gte_write_data(3, start_z);
        xport_gte_write_data(4, end_xy);
        xport_gte_write_data(5, end_z);
        xport_gte_execute(0x280030);
        POLY_GT3 *poly = packet_span(packet, sizeof(*poly));
        setPolyGT3(poly);
        poly->p[1].uv.u = (uint8)(width + left - 1);
        poly->p[0].uv.v = (uint8)bottom;
        poly->p[1].uv.v = (uint8)bottom;
        poly->p[2].uv.u = (uint8)((width >> 1) + left);
        poly->p[2].uv.v = (uint8)(tex_y & 255);
        poly->p[0].uv.u = (uint8)left;
        poly->p[1].attr = (uint16)(abr | (tex_y & 0x100) >> 4 | (tex_x & 0x3C0) >> 6 | (tex_y & 0x200) << 2);
        if ((sint32)xport_gte_read_flag() < 0)
            continue;
        scr_xy[0] = xport_gte_read_data(12);
        scr_xy[1] = xport_gte_read_data(13);
        scr_xy[2] = xport_gte_read_data(14);
        depth = xport_gte_read_data(19) - 150;
        proj_depth = depth;
        if ((sint32)depth < 0 || (sint32)depth >> 4 >= 512)
            continue;
        origin = scr_xy[0];
        dx = (((sint16)origin) - ((sint16)scr_xy[2])) >> 4;
        dy = (((sint16)(origin >> 16)) - ((sint16)(scr_xy[2] >> 16))) >> 4;
        scr_xy[0] = (uint16)(((uint16)origin) + (uint32)dy);
        scr_xy[0] |= (uint32)(uint16)((origin >> 16) - dx) << 16;
        corner_a_xy = scr_xy[0];
        scr_xy[1] = (uint16)(((uint16)origin) - (uint32)dy);
        corner_c_xy = scr_xy[2];
        scr_xy[1] |= (uint32)(uint16)((origin >> 16) + dx) << 16;
        corner_b_xy = scr_xy[1];
        poly->p[2].xy.xy = corner_c_xy;
        poly->p[0].xy.xy = corner_a_xy;
        poly->p[1].xy.xy = corner_b_xy;
        poly->p[0].rgbc.r = streak->start_rgb[0];
        poly->p[0].rgbc.g = streak->start_rgb[1];
        poly->p[0].rgbc.b = streak->start_rgb[2];
        poly->p[1].rgbc.r = streak->start_rgb[0];
        poly->p[1].rgbc.g = streak->start_rgb[1];
        poly->p[1].rgbc.b = streak->start_rgb[2];
        poly->p[2].rgbc.r = streak->end_rgb[0];
        poly->p[2].rgbc.g = streak->end_rgb[1];
        poly->p[2].rgbc.b = streak->end_rgb[2];
        hd_streak(poly, object, streak, 4, 3);
        link = gpu_packet_link((uintptr)poly);
        if (mode)
            poly->p[0].rgbc.code = (uint8)(poly->p[0].rgbc.code | 2);
        poly->p[0].attr = (uint16)(clut_y << 6 | clut_x >> 4 & 63);
        poly_tag = poly->tag;
        ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
        prev_tag = *ot_bucket;
        poly->tag = poly_tag & 0xFF000000 | prev_tag & 0xFFFFFF;
        packet += 40;
        ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
        bucket_tag = *ot_bucket;
        *ot_bucket = bucket_tag & 0xFF000000 | link;
        if (end < packet)
            break;
    }
    level_commit_packets(packet);
}

uint32 level_create_fixed_particles(uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 unused_r, uint32 unused_g, uint32 unused_b, sint32 count, uint32 lifetime)
{
    FUNCTION_MARKER(0x800702E0, "LEVEL.BIN");

    return create_impact_sparks(0, x, y, z, dir, r, g, b, unused_r, unused_g, unused_b, count, lifetime);
}

uint32 level_emit_fixed_particles(uint32 pos[3], const SVECTOR *n, uint32 strength, const uint8 *start_color, const uint8 *end_color)
{
    FUNCTION_MARKER(0x800705EC, "LEVEL.BIN");
    return emit_impact_sparks(0, pos, n, strength, start_color, end_color);
}

uint32 level_create_particle_burst(uint32 pos[3], uint32 spread, sint32 count, uint32 vel_base, uint32 vel_range, uint32 color, uint32 color_range, uint32 tex_x, uint32 tex_y, uint32 clut_x, uint32 clut_y, uint32 tex_mode, uint32 scale, uint32 smoke_enabled, sint32 smoke_count)
{
    uint32 owner, size, axis, origin_coord, pos_offset, vel_offset, roles, brightness, oz, x, y, z;
    uint32 raw_count = count, raw_smoke_count = smoke_count;
    uint32 twice_spread = spread << 1, twice_vel_range = vel_range << 1;
    sint32 idx, random, signed_product;
    FUNCTION_MARKER(0x80073BA8, "LEVEL.BIN");
    size = raw_count * 52 + 100;
    if (smoke_enabled)
        size += raw_smoke_count * 52;
    owner = level_allocate_actor(0, size, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 0x31;
    registered_actor_slot(owner)->visibility.duration = 180;
    registered_actor_slot(owner)->visibility.remaining = 180;
    registered_actor_slot(owner)->update = level_update_particle_burst;
    registered_actor_slot(owner)->draw = level_draw_particle_burst;
    PARTICLE_BURST *burst = &registered_actor_slot(owner)->burst;
    registered_actor_slot(owner)->frame_flags = 0;
    registered_actor_slot(owner)->flags = 0x1028000;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->destroy = level_release_actor;
    roles = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->motion.grounded = 0;
    registered_actor_slot(owner)->roles = roles | 0x203;
    x = pos[0];
    y = pos[1];
    z = pos[2];
    registered_actor_slot(owner)->motion.pos.wrap.x = x;
    registered_actor_slot(owner)->motion.pos.wrap.y = y;
    registered_actor_slot(owner)->motion.pos.wrap.z = z;
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    registered_actor_slot(owner)->motion.frame_pos.wrap.x = x;
    registered_actor_slot(owner)->motion.frame_pos.wrap.y = y;
    registered_actor_slot(owner)->motion.frame_pos.wrap.z = z;
    BURST_PARTICLE *particle = burst->particles;
    burst->finished[0] = 0;
    burst->finished[1] = 0;
    burst->grps[0].recs.particles = particle;
    burst->grps[0].count.particles = count;
    burst->grps[0].phase = 1;
    burst->grps[0].motion.burst.damping = 0x20000;
    burst->grps[0].motion.burst.acceleration = 0x20000;
    burst->grps[0].motion.burst.speed_limit = 0x4B0000;
    burst->grps[0].motion.burst.scale = scale;
    burst->grps[0].tex_x = (uint16)tex_x;
    burst->grps[0].tex_y = (uint16)tex_y;
    burst->grps[0].clut_x = (uint16)clut_x;
    burst->grps[0].clut_y = (uint16)clut_y;
    burst->grps[0].width = (uint16)tex_mode;
    burst->grps[0].height = (uint16)tex_mode;
    burst->grps[0].stride = (uint16)8;
    burst->grps[0].blend = (uint16)0;
    for (idx = 0; idx < count; ++idx, ++particle)
    {
        particle->flags = (uint8)1;
        particle->delay = (uint8)0;
        particle->ticks = (uint8)((((sint32)random_next() * 10) >> 15) + 25);
        for (axis = 0; axis < 3; ++axis)
        {
            origin_coord = registered_actor_slot(owner)->motion.pos.axis[axis];
            pos_offset = (0 - spread) << 16;
            if (twice_spread)
            {
                signed_product = (sint32)random_next() * twice_spread;
                pos_offset = (0 - spread + (signed_product >> 15)) << 16;
            }
            particle->pos.axis[axis] = origin_coord + pos_offset;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            vel_offset = (0 - vel_base) << 16;
            if (twice_vel_range)
            {
                signed_product = (sint32)random_next() * twice_vel_range;
                vel_offset = (0 - vel_base + (signed_product >> 15)) << 16;
            }
            particle->vel.axis[axis] = vel_offset;
        }
        particle->rot.wrap.x = (uint16)((sint32)random_next() >> 3);
        particle->rot.wrap.y = (uint16)((sint32)random_next() >> 3);
        particle->rot.wrap.z = (uint16)((sint32)random_next() >> 3);
        particle->spin.wrap.x = (uint16)150;
        particle->spin.wrap.y = (uint16)100;
        particle->spin.wrap.z = (uint16)200;
        brightness = color & 255;
        if (color_range & 255)
        {
            random = random_next();
            brightness += (random * (color_range & 255)) >> 15;
        }
        particle->rgb[2] = (uint8)brightness;
        particle->rgb[1] = (uint8)brightness;
        particle->rgb[0] = (uint8)brightness;
        particle->triangle = (uint8)(((sint32)random_next() * 100) >> 15 >= 51);
        particle->width = (uint16)((((sint32)random_next() * 7) >> 15) + 5);
        particle->height = (uint16)((((sint32)random_next() * 7) >> 15) + 5);
    }
    if (!smoke_enabled)
    {
        burst->grps[1].count.particles = 0;
        burst->grps[1].recs.particles = NULL;
        burst->grps[1].phase = 2;
    }
    else
    {
        burst->grps[1].count.particles = smoke_count;
        burst->grps[1].recs.particles = particle;
        burst->grps[1].phase = 1;
        burst->grps[1].motion.burst.scale = scale;
        burst->grps[1].motion.burst.acceleration = 0xFFFFFFFC;
        burst->grps[1].motion.burst.speed_limit = 0x960000;
        burst->grps[1].tex_x = (uint16)1000;
        burst->grps[1].clut_x = (uint16)0x3E0;
        burst->grps[1].clut_y = (uint16)0xFA;
        burst->grps[1].width = (uint16)0x1F;
        burst->grps[1].height = (uint16)0x1F;
        burst->grps[1].motion.burst.damping = 2;
        burst->grps[1].tex_y = (uint16)0;
        burst->grps[1].stride = (uint16)8;
        burst->grps[1].blend = (uint16)2;
        for (idx = 0; idx < smoke_count; ++idx, ++particle)
        {
            particle->flags = (uint8)1;
            particle->delay = (uint8)idx;
            particle->ticks = (uint8)((((sint32)random_next() * 2) >> 15) + 20);
            particle->pos.wrap.x = registered_actor_slot(owner)->motion.pos.wrap.x;
            particle->pos.wrap.y = registered_actor_slot(owner)->motion.pos.wrap.y;
            oz = registered_actor_slot(owner)->motion.pos.wrap.z;
            particle->vel.wrap.x = 0;
            particle->pos.wrap.z = oz;
            signed_product = -(sint32)random_next() * 2;
            particle->vel.wrap.y = (uint32)((signed_product >> 15) - 2) << 16;
            particle->width = (uint16)5;
            particle->vel.wrap.z = 0;
            particle->rot.wrap.x = (uint16)0;
            particle->rot.wrap.y = (uint16)0;
            particle->rot.wrap.z = (uint16)0;
            particle->spin.wrap.x = (uint16)0;
            particle->spin.wrap.y = (uint16)0;
            particle->spin.wrap.z = (uint16)0;
            particle->height = (uint16)6;
        }
    }
    level_insert_after_cameras(owner);
    return owner;
}
