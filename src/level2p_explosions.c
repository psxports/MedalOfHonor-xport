#include "hd.h"
#include "lan.h"
#include "level2p_explosions.h"

#include <string.h>

#include "actors.h"
#include "controls.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "geometry.h"
#include "heap.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_camera.h"
#include "level2p_collision.h"
#include "level2p_combat.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_display.h"
#include "level2p_effects.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "level2p_particles.h"
#include "level2p_parts.h"
#include "models.h"
#include "render.h"
#include "triangles.h"

static void multiplayer_draw_rocket_trail(uint32 owner);
static uint32 multiplayer_projectile_touch(uint32 moving, uint32 other);
static uint32 multiplayer_projectile_events(uint32 owner, uint32 events);

static uint32 multiplayer_update_explosion_grp(uint32 owner, PARTICLE_GROUP *grp)
{
    uint32 idx, acceleration, brightness, ticks, pos_y, peak, vy, vz, step;
    EXPLOSION_PARTICLE *particle;
    FUNCTION_MARKER(0x8006C4B8, "LEVEL2P.BIN");

    particle = grp->recs.explosion;
    grp->phase = 2;
    for (idx = 0; (sint32)idx < (sint16)grp->count.explosion.total; ++idx, ++particle)
    {
        if ((sint32)((sint16)particle->delay))
        {
            particle->delay = (uint16)(particle->delay - 1);
            grp->phase = 1;
            continue;
        }
        acceleration = grp->motion.explosion.acceleration;
        if (acceleration)
        {
            particle->vel.wrap.y += acceleration;
        }
        vy = particle->vel.wrap.y;
        vz = particle->vel.wrap.z;
        particle->pos.wrap.x += particle->vel.wrap.x;
        pos_y = particle->pos.wrap.y;
        particle->pos.wrap.z += vz;
        particle->pos.wrap.y = pos_y + vy;
        if ((sint32)grp->motion.explosion.damping < (sint32)((sint32)vz < 0 ? 0 - vz : vz))
            particle->vel.wrap.z = (sint32)vz > 0 ? vz - grp->motion.explosion.damping : vz + grp->motion.explosion.damping;
        else
            particle->vel.wrap.z = 0;
        if ((sint32)grp->motion.explosion.damping < (sint32)((sint32)particle->vel.wrap.x < 0 ? 0 - particle->vel.wrap.x : particle->vel.wrap.x))
            particle->vel.wrap.x = (sint32)particle->vel.wrap.x > 0 ? particle->vel.wrap.x - grp->motion.explosion.damping : particle->vel.wrap.x + grp->motion.explosion.damping;
        else
            particle->vel.wrap.x = 0;
        particle->angle = (uint16)(particle->angle + particle->spin);
        switch ((uint32)particle->phase)
        {
            case 3:
                brightness = particle->brightness;
                peak = particle->peak;
                brightness += particle->rise;
                particle->brightness = brightness;
                if ((sint32)brightness >= (sint32)peak)
                {
                    particle->phase = (uint8)4;
                    particle->brightness = particle->peak;
                }
                grp->phase = 1;
                break;
            case 4:
                ticks = particle->ticks - 1;
                particle->ticks = (uint8)ticks;
                if (!(ticks & 0xFF))
                {
                    particle->phase = (uint8)5;
                    if (particle->flags & 1)
                    {
                        particle->fade.countdown = (uint16)(particle->fade.countdown - 1);
                        step = (uint32)((sint32)(random_next() * 20) >> 15) - 10;
                        particle->width = (uint16)(particle->width + step);
                        step = (uint32)((sint32)(random_next() * 20) >> 15) - 10;
                        particle->height = (uint16)(particle->height + step);
                    }
                }
                grp->phase = 1;
                break;
            case 5:
                brightness = particle->brightness;
                brightness -= particle->decay;
                particle->brightness = brightness;
                if ((sint32)brightness <= 0)
                {
                    particle->phase = (uint8)6;
                    particle->brightness = 0;
                }
                if (particle->flags & 1)
                {
                    particle->vel.wrap.y -= 0x8000;
                }
                grp->phase = 1;
                break;
            default:
                break;
        }
        if (!(particle->flags & 1))
            continue;
        if ((uint32)particle->phase == 6 || (uint32)particle->phase == 5)
            continue;
        step = (uint32)((sint32)(random_next() << 2) >> 15) + 12;
        if ((uint32)particle->width < 170)
            particle->width = (uint16)(particle->width + step);
        if ((uint32)particle->height < 170)
            particle->height = (uint16)(particle->height + step);
    }
    return 1;
}

static void multiplayer_draw_explosion(uint32 owner)
{
    EFFECT_TEXTURE tex = {0};
    uint8 color[3];
    PARTICLE_BURST *burst;
    uint32 phase, packet, limit, bank, idx, scale;
    sint32 brightness, angle;
    PARTICLE_GROUP *grp;
    EXPLOSION_PARTICLE *particle, *initial_particles;
    FUNCTION_MARKER(0x8006C13C, "LEVEL2P.BIN");
    burst = &registered_actor_slot(owner)->burst;
    initial_particles = burst->grps[0].recs.explosion;
    packet = multiplayer_packet_cursor(level_disp.packet_idx, &limit);
    limit -= 40;
    if (limit < packet)
        return;
    for (bank = 0; bank < 2; ++bank)
    {
        if (bank)
        {
            if (limit < packet)
                goto finish;
            grp = &burst->grps[1];
            particle = grp->recs.explosion;
        }
        else
        {
            grp = &burst->grps[0];
            particle = initial_particles;
        }
        if (burst->finished[bank])
            continue;
        tex.flags = 0;
        tex.x = grp->tex_x;
        tex.y = grp->tex_y;
        tex.stride = grp->stride;
        tex.clut_x = grp->clut_x;
        tex.clut_y = grp->clut_y;
        tex.u_span = grp->width;
        tex.v_span = grp->height;
        tex.blend = (uint8)grp->blend;
        tex.frames = 1;
        tex.frame = 0;
        tex.ticks = 0;
        for (idx = 0; (sint32)idx < (sint16)grp->count.explosion.total; ++idx, ++particle)
        {
            phase = particle->phase;
            if (phase == 6)
                continue;
            if ((sint16)particle->delay > 0)
                continue;
            brightness = (sint16)(particle->brightness >> 16);
            color[0] = (uint8)brightness;
            if (!bank && phase == 5)
            {
                color[1] = (uint8)(brightness - 10);
                if (color[1] > 128)
                    color[1] = 0;
                color[2] = (uint8)(brightness - 15);
                if (color[2] > 128)
                    color[2] = 0;
            }
            else
            {
                color[1] = color[0];
                color[2] = color[0];
            }
            tex.width = particle->width;
            tex.height = particle->height;
            scale = (sint32)grp->motion.explosion.scale >> 4;
            angle = (sint16)particle->angle;
            POLY_FT4 *quad = packet_span(packet, sizeof(POLY_FT4));
            if (multiplayer_draw_effect_quad(particle->pos.axis, scale, angle, color, &tex, quad, 4, 0, 0, 1))
            {
                if (!bank)
                    hd_explosion_fire(quad);
                packet += 40;
                if (limit < packet)
                    goto finish;
            }
        }
    }
finish:
    multiplayer_commit_packets(packet);
}

static void multiplayer_release_explosion(uint32 owner)
{
    uint32 has_playback, effect_reservation;
    FUNCTION_MARKER(0x8006CCB8, "LEVEL2P.BIN");
    has_playback = registered_actor_slot(owner)->playback.present;
    if (has_playback)
    {
        multiplayer_release_model(&registered_actor_slot(owner)->playback, owner, 2);
        effect_reservation = registered_actor_slot(owner)->shapes[0].effect_reservation;
        if (effect_reservation)
            game_heap_release(effect_reservation);
    }
    else
    {
        effect_reservation = registered_actor_slot(owner)->shapes[0].effect_reservation;
        if (effect_reservation)
        {
            multiplayer_release_model(&registered_actor_slot(owner)->shapes[0].effect_playback, 0, 2);
            effect_reservation = registered_actor_slot(owner)->shapes[0].effect_reservation;
            game_heap_release(effect_reservation);
        }
    }
    multiplayer_release_actor(owner);
}

static void multiplayer_update_explosion(uint32 owner)
{
    PARTICLE_BURST *burst;
    uint32 timer, player, owner_x, player_x, player_z, owner_z;
    uint32 scale, handle, target, intensity, damage, flags;
    uint32 radius, r, g, b;
    sint32 dx, dz, distance, radius_signed;
    const uint8 start_color[3] = {0x40, 0x40, 0x40};
    const uint8 end_color[3] = {0x20, 0x20, 0x20};

    PARTICLE_GROUP *grp;
    FUNCTION_MARKER(0x8006C7EC, "LEVEL2P.BIN");
    burst = &registered_actor_slot(owner)->burst;
    grp = &burst->grps[0];
    timer = grp->motion.explosion.timer;
    if (timer)
    {
        --timer;
        grp->motion.explosion.timer = timer;
        if ((sint32)timer <= 0)
        {
            player = actors.players[0];
            owner_x = registered_actor_slot(owner)->motion.pos.wrap.x;
            player_x = registered_actor_slot(player)->motion.pos.wrap.x;
            dx = (sint32)(player_x - owner_x) >> 16;
            player_z = registered_actor_slot(player)->motion.pos.wrap.z;
            owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
            dz = (sint32)(player_z - owner_z) >> 16;
            scale = multiplayer_actor_property(0, owner);
            multiplayer_emit_particle_bank(registered_actor_slot(owner)->motion.pos.axis, &registered_actor_slot(owner)->contact_n, scale, 5, 3, 2, start_color, end_color);
            grp->motion.explosion.timer = 0;

            if (dx < 0)
                dx = -dx;
            if (dz < 0)
                dz = -dz;
            distance = dx >= dz ? dx + (dz >> 2) : dz + (dx >> 2);
            if (distance < 3000)
            {
                player = actors.players[0];
                handle = registered_actor_slot(player)->view_handle;
                target = resolve_actor_handle(handle);
                intensity = (3000 - distance) >> 4;
                multiplayer_shake_camera(target, intensity, 10);
                multiplayer_set_vibration(0, 0, intensity, 10, 1);
            }
            player = actors.players[1];
            if (player)
            {
                player_x = registered_actor_slot(player)->motion.pos.wrap.x;
                owner_x = registered_actor_slot(owner)->motion.pos.wrap.x;
                dx = (sint32)(player_x - owner_x) >> 16;
                player_z = registered_actor_slot(player)->motion.pos.wrap.z;
                owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
                dz = (sint32)(player_z - owner_z) >> 16;
                if (dx < 0)
                    dx = -dx;
                if (dz < 0)
                    dz = -dz;
                distance = dx >= dz ? dx + (dz >> 2) : dz + (dx >> 2);
                if (distance < 3000)
                {
                    handle = registered_actor_slot(player)->view_handle;
                    target = resolve_actor_handle(handle);
                    intensity = (3000 - distance) >> 4;
                    multiplayer_shake_camera(target, intensity, 10);
                    multiplayer_set_vibration(1, 0, intensity, 10, 1);
                }
            }
        }
    }

    damage = registered_actor_slot(owner)->shapes[0].damage;
    if ((sint32)damage > 0)
    {
        damage += 0xFFEF6AAB;
        if ((sint32)damage <= 0x8000)
            damage = 0x8000;
        registered_actor_slot(owner)->shapes[0].damage = damage;
    }
    if (grp->phase != 2)
    {
        multiplayer_update_explosion_grp(owner, grp);
        if (grp->phase == 2)
        {
            burst->finished[0] = 1;
            registered_actor_slot(owner)->shapes[0].damage = 0;
            flags = registered_actor_slot(owner)->roles;
            registered_actor_slot(owner)->bounds_radius = (uint16)0;
            registered_actor_slot(owner)->shape_count = 0;
            registered_actor_slot(owner)->roles = flags & 0xFFFFFFFD;
        }
    }
    grp = &burst->grps[1];
    if (grp->phase == 2)
        burst->finished[1] = 1;
    else
        multiplayer_update_explosion_grp(owner, grp);
    if (burst->finished[1] && burst->finished[0])
        multiplayer_remove_actor(owner);

    if (actors.light != owner)
        return;
    if ((uint32)terrain.explosion_ticks < 8)
    {
        radius = terrain.radius + 175;
        radius_signed = (sint16)radius;
        r = terrain.light_rgb[0];
        terrain.explosion_ticks += 1;
        terrain.light_rgb[0] = (uint8)(r + 8);
        g = terrain.light_rgb[1];
        b = terrain.light_rgb[2];
        terrain.radius = (uint16)radius;
        terrain.light_rgb[1] = (uint8)(g + 3);
        terrain.light_rgb[2] = (uint8)(b + 1);
        terrain.radius_sq = radius_signed * radius_signed;
    }
    else
    {
        terrain.light_rgb[0] = (uint8)(terrain.light_rgb[0] - 4);
        b = terrain.light_rgb[2];
        terrain.light_rgb[1] = (uint8)(terrain.light_rgb[1] - 3);
        if (b)
            terrain.light_rgb[2] = (uint8)(b - 1);
        radius = terrain.radius - 75;
        radius_signed = (sint16)radius;
        terrain.radius = (uint16)radius;
        terrain.radius_sq = radius_signed * radius_signed;
        if (burst->finished[0])
        {
            actors.light = 0;
            terrain.explosion_ticks = 0;
        }
    }
}

uint32 multiplayer_create_explosion(uint32 parent, sint32 fire_count, sint32 smoke_count, uint32 radius, uint32 scale, uint32 property, uint32 intensity, uint32 col_scale, const SCENE_PLACEMENT *placement)
{
    uint32 explosion, axis, pos, offset, roles, pos_x, pos_y, pos_z, peak, actor_roles, allocation;
    uint32 x, y, z, sequence = 0, dir = 1;
    uint32 raw_fire = fire_count, raw_smoke = smoke_count, diameter = radius << 1;
    sint32 idx, random, signed_product, angle = 0, s_fixed, c_fixed;
    FUNCTION_MARKER(0x8006CD4C, "LEVEL2P.BIN");
    intensity = 0x640000;
    if (!parent && !placement)
        return 0;
    explosion = multiplayer_allocate_actor(0, (raw_fire + raw_smoke + 1) * 60 + 100, 0xFFFFFFFF, 0, 1, 0, 0, 0);
    if (!explosion)
        return 0;
    registered_actor_slot(explosion)->kind = 0x31;
    registered_actor_slot(explosion)->visibility.duration = 180;
    registered_actor_slot(explosion)->visibility.remaining = 180;
    registered_actor_slot(explosion)->update = multiplayer_update_explosion;
    registered_actor_slot(explosion)->draw = multiplayer_draw_explosion;
    registered_actor_slot(explosion)->hit = multiplayer_apply_part_damage;
    registered_actor_slot(explosion)->col_mask = 0x88004451;
    actor_roles = registered_actor_slot(explosion)->roles;
    registered_actor_slot(explosion)->frame_flags = 0;
    registered_actor_slot(explosion)->flags = 0x1228000;
    registered_actor_slot(explosion)->events = NULL;
    registered_actor_slot(explosion)->destroy = multiplayer_release_explosion;
    registered_actor_slot(explosion)->motion.grounded = 0;
    registered_actor_slot(explosion)->roles = actor_roles | 0x201;
    PARTICLE_BURST *burst = &registered_actor_slot(explosion)->burst;
    if (parent)
    {
        x = registered_actor_slot(parent)->motion.pos.wrap.x;
        y = registered_actor_slot(parent)->motion.pos.wrap.y;
        z = registered_actor_slot(parent)->motion.pos.wrap.z;
        registered_actor_slot(explosion)->motion.pos.wrap.x = x;
        registered_actor_slot(explosion)->motion.pos.wrap.y = y;
        registered_actor_slot(explosion)->motion.pos.wrap.z = z;
        registered_actor_slot(explosion)->score_weapon = registered_actor_slot(parent)->score_weapon;
        actor_roles = registered_actor_slot(parent)->roles;
        if (online_playing())
            registered_actor_slot(explosion)->roles |= actor_roles & 0x40000000;
        roles = registered_actor_slot(explosion)->roles;
        registered_actor_slot(explosion)->roles = roles | actor_roles & 0x100000;
        if (!registered_actor_slot(parent)->contact_n.vx && !registered_actor_slot(parent)->contact_n.vy && !registered_actor_slot(parent)->contact_n.vz)
        {
            angle = (sint16)(registered_actor_slot(parent)->motion.rot.wrap.y >> 16) + 0x800;
        }
        else
        {
            registered_actor_slot(explosion)->contact_n = registered_actor_slot(parent)->contact_n;
            dir = 0;
        }
    }
    else
    {
        pos_x = placement->pos.x;
        registered_actor_slot(explosion)->motion.pos.wrap.x = pos_x << 16;
        pos_y = placement->pos.y;
        registered_actor_slot(explosion)->motion.pos.wrap.y = pos_y << 16;
        pos_z = placement->pos.z;
        registered_actor_slot(explosion)->score_weapon = (sint16)0xFFFF;
        registered_actor_slot(explosion)->motion.pos.wrap.z = pos_z << 16;
        angle = placement->rot.y + 0x800;
    }
    if (dir)
    {
        s_fixed = rsin(angle) * 65536;
        if (s_fixed < 0)
            s_fixed += 0xFFF;
        s_fixed = (s_fixed >> 12) * 40;
        c_fixed = rcos(angle) * 65536;
        if (c_fixed < 0)
            c_fixed += 0xFFF;
        c_fixed = (c_fixed >> 12) * 5;
        registered_actor_slot(explosion)->contact_n.vx = (sint16)(s_fixed >> 16);
        registered_actor_slot(explosion)->contact_n.vy = (sint16)0;
        registered_actor_slot(explosion)->contact_n.vz = (sint16)(c_fixed >> 13);
    }
    x = registered_actor_slot(explosion)->motion.pos.wrap.x;
    y = registered_actor_slot(explosion)->motion.pos.wrap.y;
    z = registered_actor_slot(explosion)->motion.pos.wrap.z;
    registered_actor_slot(explosion)->motion.frame_pos.wrap.x = x;
    registered_actor_slot(explosion)->motion.frame_pos.wrap.y = y;
    registered_actor_slot(explosion)->motion.frame_pos.wrap.z = z;
    multiplayer_set_actor_property(explosion, 0, property);
    EXPLOSION_PARTICLE *particle = burst->explosion;
    burst->finished[0] = 0;
    burst->finished[1] = 0;
    burst->grps[0].count.explosion.total = (uint16)fire_count;
    burst->grps[0].recs.explosion = particle;
    burst->grps[0].count.explosion.remaining = (uint16)fire_count;
    burst->grps[0].phase = 1;
    burst->grps[0].motion.explosion.damping = 0xF0000;
    burst->grps[0].motion.explosion.timer = 1;
    burst->grps[0].motion.explosion.acceleration = 0xFFFFFE00;
    burst->grps[0].tex_y = (uint16)0x20;
    burst->grps[0].clut_y = (uint16)0xFF;
    burst->grps[0].width = (uint16)0x3F;
    burst->grps[0].height = (uint16)0x3F;
    burst->grps[0].stride = (uint16)0x10;
    burst->grps[0].tex_x = (uint16)0x3E0;
    burst->grps[0].clut_x = (uint16)0x3E0;
    burst->grps[0].blend = (uint16)2;
    burst->grps[0].motion.explosion.scale = scale;
    for (idx = 0; idx < fire_count; ++idx, ++particle)
    {
        particle->phase = (uint8)3;
        particle->brightness = 0x50000;
        for (axis = 0; axis < 3; ++axis)
        {
            pos = registered_actor_slot(explosion)->motion.pos.axis[axis];
            offset = (0 - radius) << 16;
            if (diameter)
            {
                signed_product = (sint32)random_next() * diameter;
                offset = (0 - radius + (signed_product >> 15)) << 16;
            }
            particle->pos.axis[axis] = pos + offset;
        }
        particle->vel.wrap.x = 0;
        particle->vel.wrap.y = 0;
        particle->vel.wrap.z = 0;
        particle->spin = (uint16)((((sint32)random_next() * 50) >> 15) - 25);
        particle->angle = (uint16)((sint32)random_next() >> 3);
        particle->rise = 0x140000;
        particle->peak = 0x400000;
        particle->fade.initial = 0x400000;
        particle->ticks = (uint8)5;
        particle->duration = (uint8)5;
        particle->decay = ((((sint32)random_next() * 2) >> 15) + 3) << 16;
        particle->width = (uint16)(((((sint32)random_next() * 100) >> 15) + 35) * 2);
        particle->height = (uint16)(((((sint32)random_next() * 100) >> 15) + 35) * 2);
        particle->delay = (uint16)sequence;
        random = random_next();
        sequence += random >> 15;
        particle->repeats = (uint8)0;
        particle->flags = (uint16)1;
    }
    burst->grps[1].count.explosion.total = (uint16)smoke_count;
    burst->grps[1].recs.explosion = particle;
    burst->grps[1].count.explosion.remaining = (uint16)smoke_count;
    burst->grps[1].phase = 1;
    burst->grps[1].motion.explosion.scale = scale << 1;
    burst->grps[1].motion.explosion.damping = 0x1E0000;
    burst->grps[1].motion.explosion.acceleration = 0xFFFFE000;
    burst->grps[1].tex_x = (uint16)1000;
    burst->grps[1].clut_x = (uint16)0x3E0;
    burst->grps[1].clut_y = (uint16)0xFA;
    burst->grps[1].width = (uint16)0x1F;
    burst->grps[1].height = (uint16)0x1F;
    burst->grps[1].stride = (uint16)8;
    burst->grps[1].tex_y = (uint16)0;
    burst->grps[1].blend = (uint16)2;
    for (idx = 0; idx < smoke_count; ++idx, ++particle)
    {
        particle->phase = (uint8)3;
        particle->brightness = 0;
        for (axis = 0; axis < 3; ++axis)
        {
            pos = registered_actor_slot(explosion)->motion.pos.axis[axis];
            offset = (0 - radius) << 16;
            if (diameter)
            {
                signed_product = (sint32)random_next() * diameter;
                offset = (0 - radius + (signed_product >> 15)) << 16;
            }
            particle->pos.axis[axis] = pos + offset;
        }
        particle->vel.wrap.x = 0;
        particle->vel.wrap.y = 0;
        particle->vel.wrap.z = 0;
        particle->spin = (uint16)(((sint32)random_next() * 3) >> 13);
        particle->angle = (uint16)((sint32)random_next() >> 3);
        particle->rise = 0x50000;
        peak = ((((sint32)random_next() * 10) >> 15) + 20) << 16;
        particle->ticks = (uint8)45;
        particle->duration = (uint8)45;
        particle->peak = peak;
        particle->fade.initial = peak;
        particle->decay = 0x50000;
        particle->width = (uint16)120;
        particle->height = (uint16)120;
        particle->delay = (uint16)((((sint32)random_next() * 20) >> 15) + 8);
        particle->repeats = (uint8)0;
        particle->flags = (uint16)2;
    }
    registered_actor_slot(explosion)->bounds_radius = (uint16)(radius * 5);
    registered_actor_slot(explosion)->shape_count = 1;
    registered_actor_slot(explosion)->shapes[0].contact = 0;
    ACTOR_SHAPE *shape = &registered_actor_slot(explosion)->shapes[0];
    shape->model_instance = 0;
    shape->kind = 5;
    shape->default_kind = 5;
    shape->damage = intensity;
    registered_actor_slot(explosion)->contact_damage = intensity;
    shape->center.wrap.x = (sint16)(registered_actor_slot(explosion)->motion.pos.wrap.x >> 16);
    shape->center.wrap.y = (sint16)(registered_actor_slot(explosion)->motion.pos.wrap.y >> 16);
    shape->center.wrap.z = (sint16)(registered_actor_slot(explosion)->motion.pos.wrap.z >> 16);
    shape->radius = radius * col_scale;
    shape->default_radius = shape->radius;
    shape->radius_sq = shape->radius * shape->radius;
    if (multiplayer_find_material(0x42A7A5EF) >= 0)
    {
        allocation = game_heap_allocate(0xB0);
        registered_actor_slot(explosion)->shapes[0].effect_reservation = allocation;
        registered_actor_slot(explosion)->shapes[0].effect_playback.present = allocation != 0;
        if (allocation)
        {
            if (!multiplayer_bind_model(&registered_actor_slot(explosion)->shapes[0].effect_playback, 0x42A7A5EF, 0x16, 0))
            {
                game_heap_release(allocation);
                registered_actor_slot(explosion)->shapes[0].effect_reservation = 0;
                registered_actor_slot(explosion)->shapes[0].effect_playback.present = 0;
            }
        }
    }
    multiplayer_rebuild_shape_bounds(explosion);
    multiplayer_insert_after_cameras(explosion);
    terrain.light_rgb[0] = (uint8)0x50;
    terrain.light_rgb[1] = (uint8)0x28;
    terrain.light_rgb[2] = (uint8)10;
    terrain.radius = (uint16)0x96;
    terrain.radius_sq = 0x57E4;
    actors.detached_light = 0;
    actors.light = explosion;
    terrain.explosion_ticks = 0;
    terrain.light_enabled = 1;
    if (parent)
    {
        actor_roles = registered_actor_slot(parent)->roles;
        if (online_playing())
            registered_actor_slot(explosion)->roles |= actor_roles & 0x40000000;
        if (actor_roles & 0x1000)
            registered_actor_slot(explosion)->roles = registered_actor_slot(explosion)->roles | 0x1000;
        else if (actor_roles & 0x2000)
            registered_actor_slot(explosion)->roles = registered_actor_slot(explosion)->roles | 0x2000;
    }
    multiplayer_build_actor_matrix(explosion);
    multiplayer_refresh_col_bounds(explosion);
    return explosion;
}

static uint32 multiplayer_projectile_hit(uint32 owner, uint32 projectile_shape, uint32 target, uint32 target_shape)
{
    PROJECTILE_STATE *shot;
    uint32 kind;
    FUNCTION_MARKER(0x800441E0, "LEVEL2P.BIN");
    shot = actor_projectile(owner);

    if (projectile_shooter(shot) == target)
        return 0;
    kind = registered_actor_slot(target)->kind;
    if (kind - 0x13F0 < 10 || kind == 0x25)
        return 0;
    multiplayer_apply_part_damage(owner, projectile_shape, target, target_shape);
    if (shot->flags & 0x100)
    {
        registered_actor_slot(owner)->contact_n.vz = (sint16)0;
        registered_actor_slot(owner)->contact_n.vy = (sint16)0;
        registered_actor_slot(owner)->contact_n.vx = (sint16)0;
        multiplayer_create_explosion(owner, 6, 6, 0x4B, 0x10000, 0x1000, 0x40000, 5, 0);
        multiplayer_play_projectile_sounds(owner);
        multiplayer_remove_actor(owner);
        return 1;
    }
    if (registered_actor_slot(target)->kind == 0x1402)
    {
        multiplayer_play_voice(0, (uint32)((sint32)random_next() >> 15) + 12, owner, 0x20000, 0, 0x10000, 0x4CCD, 0, 0, 0, 0);
    }
    multiplayer_remove_actor(owner);
    return 1;
}

static uint32 multiplayer_grenade_hit(uint32 owner, uint32 grenade_shape, uint32 target, uint32 target_shape)
{
    PROJECTILE_STATE *shot;
    uint32 kind;
    FUNCTION_MARKER(0x800443BC, "LEVEL2P.BIN");
    shot = actor_projectile(owner);

    if (projectile_shooter(shot) == target)
        return 0;
    kind = registered_actor_slot(target)->kind;
    if (kind - 0x13F0 < 10 || kind == 0x1777)
        return 0;
    multiplayer_apply_part_damage(owner, grenade_shape, target, target_shape);
    if (shot->flags & 0x100)
    {
        registered_actor_slot(owner)->contact_n.vz = (sint16)0;
        registered_actor_slot(owner)->contact_n.vy = (sint16)0;
        registered_actor_slot(owner)->contact_n.vx = (sint16)0;
        multiplayer_create_explosion(owner, 6, 6, 0x4B, 0x10000, 0x1000, 0x40000, 5, 0);
        multiplayer_play_projectile_sounds(owner);
        multiplayer_remove_actor(owner);
    }
    return 1;
}

static void multiplayer_handle_grenade_commands(uint32 owner)
{
    PROJECTILE_STATE *shot;
    uint32 flags, sel, rot_x, rot_y, rot_z, actor_flags, spin, range_delta, player;
    sint32 distance, speed;
    FUNCTION_MARKER(0x800444C8, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->action_flags;
    shot = actor_projectile(owner);
    if (flags & 1)
    {
        sel = multiplayer_nearest_actor_by_masks(owner, 0x50, 0xFFFFFFFF);
        if (!sel)
            goto failed_selection;
        rot_x = registered_actor_slot(sel)->motion.rot.wrap.x;
        rot_y = registered_actor_slot(sel)->motion.rot.wrap.y;
        rot_z = registered_actor_slot(sel)->motion.rot.wrap.z;
        registered_actor_slot(owner)->motion.rot.wrap.x = rot_x;
        registered_actor_slot(owner)->motion.rot.wrap.y = rot_y;
        registered_actor_slot(owner)->motion.rot.wrap.z = rot_z;
        actor_flags = registered_actor_slot(owner)->flags;
        registered_actor_slot(owner)->motion.speed = 0x190000;
        registered_actor_slot(owner)->motion.vel.wrap.y = 0xFFDF0000;
        registered_actor_slot(owner)->motion.grounded = 0;
        registered_actor_slot(owner)->flags = actor_flags | 0x40000A0;
        shot->rot.wrap.x = (uint32)((sint32)(random_next() << 12) >> 15) << 16;
        shot->rot.wrap.y = 0;
        shot->rot.wrap.z = 0;
        shot->angular_vel.wrap.x = ((uint32)((sint32)(random_next() * 650) >> 15) + 200) << 16;
        spin = ((uint32)((sint32)(random_next() * 30) >> 15) + 10) << 16;
        shot->flags = (uint16)0x348;
        shot->angular_vel.wrap.y = spin;
        shot->angular_vel.wrap.z = 0;
        shot->lifetime = (uint16)(shot->lifetime + 8);
        shot->fuse = (uint8)(shot->fuse + 8);
        return;
    }
    if (flags & 8)
    {
        registered_actor_slot(owner)->slot_handle = 0;
        actor_flags = registered_actor_slot(owner)->flags;
        registered_actor_slot(owner)->motion.grounded = 0;
        registered_actor_slot(owner)->flags = actor_flags | 0x40000A0;
        shot->flags = (uint16)0x348;
        return;
    }
    if (flags & 2)
    {
        sel = multiplayer_nearest_actor_by_masks(owner, 0x50, 0xFFFFFFFF);
        if (!sel)
            goto failed_selection;
        registered_actor_slot(owner)->slot_handle = actor_slot_handle(registered_actor_slot(sel));
        registered_actor_slot(owner)->slot_bone = 17;
        shot->lifetime = (uint16)120;
        shot->fuse = (uint8)90;
        shot->rot.wrap.x = 0;
        shot->rot.wrap.y = 0;
        shot->rot.wrap.z = 0;
        shot->angular_vel.wrap.x = 0;
        shot->angular_vel.wrap.y = 0;
        shot->angular_vel.wrap.z = 0;
        shot->flags = (uint16)(shot->flags & 0xFDF6);
        return;
    }
    if (!(flags & 4))
        return;
    sel = multiplayer_nearest_actor_by_masks(owner, 0x50, 0xFFFFFFFF);
    if (!sel)
    {
        registered_actor_slot(owner)->flags = registered_actor_slot(owner)->flags | 0x40000A0;
        shot->flags = (uint16)0x348;
        registered_actor_slot(owner)->slot_handle = 0;
        return;
    }
    registered_actor_slot(owner)->slot_handle = 0;
    player = actors.players[0];
    rot_x = registered_actor_slot(sel)->motion.rot.wrap.x;
    rot_y = registered_actor_slot(sel)->motion.rot.wrap.y;
    rot_z = registered_actor_slot(sel)->motion.rot.wrap.z;
    registered_actor_slot(owner)->motion.rot.wrap.x = rot_x;
    registered_actor_slot(owner)->motion.rot.wrap.y = rot_y;
    registered_actor_slot(owner)->motion.rot.wrap.z = rot_z;
    range_delta = multiplayer_approximate_distance_xz(owner, player) - 700;
    distance = (sint32)range_delta < 0 ? 0 : (sint32)range_delta;
    registered_actor_slot(owner)->motion.vel.wrap.y = 0xFFE70000;
    speed = (distance >> 6) + 30;
    if (distance >= 2001)
    {
        speed = (distance >> 6) + 35;
        registered_actor_slot(owner)->motion.vel.wrap.y = 0xFFE20000;
    }
    else if (distance >= 1301)
        speed = (distance >> 6) + 35;
    if (speed >= 66)
        speed = 65;
    actor_flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->motion.speed = (uint32)speed << 16;
    registered_actor_slot(owner)->motion.grounded = 0;
    registered_actor_slot(owner)->flags = actor_flags | 0x40000A0;
    shot->angular_vel.wrap.x = ((uint32)((sint32)(random_next() * 650) >> 15) + 200) << 16;
    spin = ((uint32)((sint32)(random_next() * 30) >> 15) + 10) << 16;
    shot->lifetime = (uint16)120;
    shot->fuse = (uint8)90;
    shot->angular_vel.wrap.y = spin;
    shot->flags = (uint16)0x348;
    return;
failed_selection:
    registered_actor_slot(owner)->flags = registered_actor_slot(owner)->flags | 0x40000A0;
    shot->flags = (uint16)0x348;
}

static void multiplayer_update_projectile(uint32 owner)
{
    PROJECTILE_STATE *shot;
    SVECTOR slot_pos;
    uint32 timer, particle_count, slot_bone, rot_x, handle, related, rot_z, vel_y, acceleration_y;
    uint32 third, flags, speed, channel, x, y, z;
    FUNCTION_MARKER(0x80044818, "LEVEL2P.BIN");
    shot = actor_projectile(owner);
    timer = shot->lifetime - 1 & 0xFFFF;
    shot->lifetime = (uint16)timer;
    if (!timer && registered_actor_slot(owner)->kind)
    {
        multiplayer_remove_actor(owner);
        return;
    }
    timer = shot->restore_delay;
    if (timer)
    {
        timer = timer - 1 & 0xFF;
        shot->restore_delay = (uint8)timer;
        if (!timer)
            registered_actor_slot(owner)->col_mask = shot->restored_flags;
    }
    multiplayer_rebuild_shape_bounds(owner);
    if (registered_actor_slot(owner)->kind == 0x13F3)
        multiplayer_handle_grenade_commands(owner);
    if (shot->flags & 0x40)
    {
        timer = shot->fuse;
        if (timer)
        {
            timer = timer - 1 & 0xFF;
            shot->fuse = (uint8)timer;
            if (!timer)
            {
                if (!shot->on_fuse)
                {
                    if (shot->flags & 0x100)
                    {
                        registered_actor_slot(owner)->contact_n.vz = (sint16)0;
                        registered_actor_slot(owner)->contact_n.vy = (sint16)0;
                        registered_actor_slot(owner)->contact_n.vx = (sint16)0;
                        multiplayer_create_explosion(owner, 8, 10, 0x55, 0x10000, 0x1000, 0x40000, 5, 0);
                        particle_count = ((random_next() * 5) >> 15) + 15;
                        multiplayer_create_particle_burst(registered_actor_slot(owner)->motion.pos.axis, 5, particle_count, 40, 25, 80, 30, 0x3FF, 0x3F, 0x3E0, 0xFF, 1, 0x10000, 0, 0);
                        multiplayer_play_projectile_sounds(owner);
                    }
                    multiplayer_remove_actor(owner);
                    return;
                }
                shot->on_fuse(owner);
                if (registered_actor_slot(owner)->flags & 0x80000)
                    return;
            }
        }
    }
    handle = registered_actor_slot(owner)->slot_handle;
    related = resolve_actor_handle(handle);
    if (related && registered_actor_slot(owner)->slot_bone >= 0)
    {
        handle = registered_actor_slot(owner)->slot_handle;
        related = resolve_actor_handle(handle);
        slot_bone = registered_actor_slot(owner)->slot_bone;
        multiplayer_model_slot(related, &registered_actor_slot(related)->playback, slot_bone, &slot_pos, 0, 0);
        registered_actor_slot(owner)->motion.angular_vel.wrap.z = 0;
        registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
        registered_actor_slot(owner)->motion.angular_vel.wrap.x = 0;
        registered_actor_slot(owner)->motion.vel.wrap.z = 0;
        registered_actor_slot(owner)->motion.vel.wrap.y = 0;
        registered_actor_slot(owner)->motion.vel.wrap.x = 0;
        registered_actor_slot(owner)->motion.speed = 0;
        shot->flags = (uint16)(shot->flags & 0xFDF6);
        return;
    }

    third = shot->rot.wrap.y;
    shot->rot.wrap.x += shot->angular_vel.wrap.x;
    rot_z = shot->rot.wrap.z;
    shot->rot.wrap.y = third + shot->angular_vel.wrap.y;
    flags = shot->flags;
    shot->rot.wrap.z = rot_z + shot->angular_vel.wrap.z;
    if (flags & 0x400)
    {
        if (registered_actor_slot(owner)->motion.grounded)
        {
            if (flags & 2)
            {
                multiplayer_play_voice(1, ((random_next() << 1) >> 15) + 7, owner, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 0, 0);
            }
            rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
            if (rot_x)
                registered_actor_slot(owner)->motion.rot.wrap.x = (sint32)rot_x >> 1;
            if (shot->angular_vel.wrap.y)
                shot->angular_vel.wrap.y = (sint32)shot->angular_vel.wrap.y >> 1;
            shot->rot.wrap.z = 0x4000000;
            speed = registered_actor_slot(owner)->motion.speed;
            speed -= (sint32)speed >= 0x190000 ? 0x30000 : 0x10000;
            registered_actor_slot(owner)->motion.speed = speed;
            if ((sint32)speed >= 0)
                goto apply_acceleration;
            shot->rot.wrap.z = 0x4000000;
            registered_actor_slot(owner)->motion.vel.wrap.z = 0;
            registered_actor_slot(owner)->motion.vel.wrap.x = 0;
            registered_actor_slot(owner)->motion.angular_vel.wrap.z = 0;
            registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
            registered_actor_slot(owner)->motion.angular_vel.wrap.x = 0;
            registered_actor_slot(owner)->motion.speed = 0;
            channel = shot->voice;
            shot->angular_vel.wrap.z = 0;
            shot->angular_vel.wrap.y = 0;
            shot->angular_vel.wrap.x = 0;
            shot->rot.wrap.x = 0;
            shot->flags = (uint16)(shot->flags & 0xFBFF);
        }
        else
            channel = shot->voice;
        if ((sint32)channel > 0)
        {
            multiplayer_stop_voice(channel);
            shot->voice = 0;
        }
    }
apply_acceleration:
    flags = shot->flags;
    if (flags & 1 && !(flags & 2))
    {
        vel_y = registered_actor_slot(owner)->motion.vel.wrap.y;
        acceleration_y = shot->acceleration_y;
        registered_actor_slot(owner)->motion.vel.wrap.y = vel_y + acceleration_y;
    }
    if (flags & 1 && flags & 2 || shot->flags & 2)
        shot->flags = (uint16)(shot->flags & 0xFFFD);
    if (shot->flags & 0x10)
    {
        x = registered_actor_slot(owner)->motion.pos.wrap.x;
        y = registered_actor_slot(owner)->motion.pos.wrap.y;
        z = registered_actor_slot(owner)->motion.pos.wrap.z;
        multiplayer_set_particle_origin(owner, x, y, z);
        if (!multiplayer_simulate_particles(owner))
            multiplayer_remove_actor(owner);
    }
    shot->prev_speed = registered_actor_slot(owner)->motion.speed;
}

static void multiplayer_draw_tracer(uint32 owner)
{
    PROJECTILE_STATE *shot;
    uint32 proj_depth;
    uint32 *ordering, x, y, z, idx;
    LINE_G2 *packet;
    FUNCTION_MARKER(0x80044CD4, "LEVEL2P.BIN");
    shot = actor_projectile(owner);
    ordering = level_disp.ordering;
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    x = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    idx = level_disp.packet_idx;
    y = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
    z = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    packet = &shot->tracers[idx];
    xport_gte_write_data(0, x | y << 16);
    /* vz0 discards the original unspecified upper half */
    xport_gte_write_data(1, (uint32)(sint32)(sint16)z);
    xport_gte_execute(0x180001);
    if ((sint32)xport_gte_read_control(31) < 0)
        return;
    packet->p[0].xy.xy = xport_gte_read_data(14);
    proj_depth = xport_gte_read_data(19);
    if ((sint32)proj_depth < 0 || (sint32)proj_depth >> 4 >= 512)
        return;
    hd_tracer(packet, owner, registered_actor_slot(owner)->motion.pos.axis, shot->flags & 0x2000 ? shot->launch_pos.axis : registered_actor_slot(owner)->motion.frame_pos.axis);
    if (shot->flags & 0x2000)
    {
        x = shot->launch_pos.wrap.x >> 16;
        shot->flags = (uint16)(shot->flags & 0xDFFF);
        y = shot->launch_pos.wrap.y >> 16;
        z = shot->launch_pos.wrap.z >> 16;
    }
    else
    {
        x = (uint16)(registered_actor_slot(owner)->motion.frame_pos.wrap.x >> 16);
        y = (uint16)(registered_actor_slot(owner)->motion.frame_pos.wrap.y >> 16);
        z = (uint16)(registered_actor_slot(owner)->motion.frame_pos.wrap.z >> 16);
    }
    xport_gte_write_data(0, x | y << 16);
    xport_gte_write_data(1, (uint32)(sint32)(sint16)z);
    xport_gte_execute(0x180001);
    if ((sint32)xport_gte_read_control(31) < 0)
        return;
    packet->p[1].xy.xy = xport_gte_read_data(14);
    AddPrim(ordering + (proj_depth >> 4), packet);
}

static void multiplayer_draw_projectile(uint32 owner)
{
    PROJECTILE_STATE *shot;
    MATRIX saved, *matrix;
    uint32 kind;
    FUNCTION_MARKER(0x80044EB4, "LEVEL2P.BIN");
    kind = registered_actor_slot(owner)->kind;
    shot = actor_projectile(owner);
    if (kind == 0x13F1)
        multiplayer_draw_rocket_trail(owner);
    if (shot->flags & 0x80)
    {
        if (shot->lifetime & 1)
            multiplayer_draw_tracer(owner);
        return;
    }
    if (registered_actor_slot(owner)->kind != 0x13F3)
    {
        multiplayer_draw_model_actor(owner);
        return;
    }
    matrix = &registered_actor_slot(owner)->matrix;
    saved = *matrix;
    multiplayer_build_scaled_matrix(registered_actor_slot(owner)->motion.pos.axis, shot->rot.axis, registered_actor_slot(owner)->scale.axis, matrix);
    multiplayer_draw_model_actor(owner);
    *matrix = saved;
}

static void multiplayer_release_projectile(uint32 owner)
{
    PROJECTILE_STATE *shot;
    uint32 handle, related, channel;
    FUNCTION_MARKER(0x80044FA4, "LEVEL2P.BIN");
    shot = actor_projectile(owner);
    if (shot->released)
        return;
    handle = registered_actor_slot(owner)->slot_handle;
    related = resolve_actor_handle(handle);
    handle = registered_actor_slot(owner)->slot_handle;
    if (resolve_actor_handle(handle))
    {
        if (actor_handle_resolves_to(registered_actor_slot(related)->slot_handle, owner))
            registered_actor_slot(related)->slot_handle = 0;
    }
    channel = shot->voice;
    shot->released = 1;
    if ((sint32)channel > 0)
    {
        multiplayer_stop_voice(channel);
        shot->voice = 0;
    }
    if (shot->flags & 0x80)
        multiplayer_release_actor(owner);
    else
        multiplayer_release_model_actor(owner);
    if (actors.light == owner)
        actors.light = 0;
}

static void multiplayer_draw_rocket_trail(uint32 owner)
{
    uint32 proj_depth;
    uint32 *ordering, packet_idx, idx;
    BILLBOARD_BANK *bank = actor_billboards(owner);
    EFFECT_PARTICLE *particle;
    POLY_FT4 *packet;
    uint32 x, y, z, scr, color;
    sint32 numerator, size;
    FUNCTION_MARKER(0x800466FC, "LEVEL2P.BIN");
    ordering = level_disp.ordering;
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    for (idx = 0; idx < 20; ++idx)
    {
        particle = &bank->emitter.particles[idx];
        if (!(particle->flags & 1))
            continue;
        x = (uint16)(particle->pos.wrap.x >> 16);
        packet_idx = level_disp.packet_idx;
        y = (uint16)(particle->pos.wrap.y >> 16);
        z = (uint16)(particle->pos.wrap.z >> 16);
        packet = &bank->packets[idx][packet_idx];
        xport_gte_write_data(0, x | y << 16);
        /* vz0 discards the original vector padding halfword */
        xport_gte_write_data(1, z);
        xport_gte_execute(0x180001);
        if ((sint32)xport_gte_read_control(31) < 0)
            continue;
        scr = xport_gte_read_data(14);
        proj_depth = xport_gte_read_data(19);
        if ((sint32)proj_depth < 0 || (sint32)proj_depth >> 4 >= 512)
            continue;
        numerator = proj_depth << 2;
        if (!(sint32)level_disp.proj)
        {
            runtime_error("Original particle size division BREAK 0x1C00", 0x80046828);
            return;
        }
        if ((sint32)level_disp.proj == -1 && numerator == -2147483647 - 1)
        {
            runtime_error("Original particle size division BREAK 0x1800", 0x80046840);
            return;
        }
        size = (sint32)((10 - particle->life) * ((sint32)((64u - numerator / (sint32)level_disp.proj) << 16) >> 5)) >> 16;
        x = scr & 0xFFFF;
        y = scr >> 16;
        setXY4(packet, x - size, y - size, x + size, y - size, x - size, y, x + size, y);
        hd_sprite(packet, owner, bank, particle, 1);
        color = (particle->life << 1) + 10;
        setRGB0(packet, color, color, color);
        AddPrim(ordering + (proj_depth >> 4), packet);
    }
}

static uint32 multiplayer_create_projectile(uint32 owner, uint32 kind, uint32 model, uint32 speed, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, uint32 unused_projectile_option, uint32 damage, uint32 duration, uint32 extra_bytes, struct ACTOR_PART *slot, const SVECTOR *first_anchor, const SVECTOR *second_anchor, uint32 timed, uint32 object_flags, uint32 role_flags, uint32 col_mask)
{
    FUNCTION_MARKER(0x80045718, "LEVEL2P.BIN");
    PROJECTILE_STATE *shot;
    uint32 object, roles, initial_flags, coord, inherited, flags, idx, axis, pos[3];
    sint16 rot[3];
    sint32 src_idx, object_x, owner_x, object_z, owner_z, dx, dz, distance, product;

    object = multiplayer_allocate_actor(model != 0xFFFFFFFF, extra_bytes + 0x90, model, model != 0xFFFFFFFF ? 0x147 : 0, 2, 0, 0, 0);
    if (!object)
        return 0;
    registered_actor_slot(object)->update = multiplayer_update_projectile;
    registered_actor_slot(object)->draw = multiplayer_draw_projectile;
    registered_actor_slot(object)->hit = multiplayer_projectile_hit;
    registered_actor_slot(object)->events = multiplayer_projectile_events;
    registered_actor_slot(object)->destroy = multiplayer_release_projectile;
    registered_actor_slot(object)->kind = kind;
    roles = registered_actor_slot(object)->roles;
    registered_actor_slot(object)->flags = object_flags | 0x108;
    registered_actor_slot(object)->col_mask = col_mask;
    registered_actor_slot(object)->roles = roles | 0x200 | role_flags;
    inherited = registered_actor_slot(owner)->flags;
    registered_actor_slot(object)->contact_damage = damage;
    initial_flags = registered_actor_slot(object)->flags;
    registered_actor_slot(object)->flags = initial_flags | inherited & 4;
    registered_actor_slot(object)->slot_handle = 0;
    shot = actor_projectile(object);
    registered_actor_slot(object)->slot_bone = -1;
    shot->flags = (uint16)0;
    shot->shooter = actor_slot_handle(registered_actor_slot(owner));
    shot->lifetime = (uint16)duration;
    shot->released = 0;
    shot->voice = 0;
    shot->grenade_preset = 0;
    shot->acceleration_y = 0x10000;
    flags = registered_actor_slot(owner)->roles;
    if (online_playing())
        registered_actor_slot(object)->roles |= flags & 0x40000000;
    if (flags & 0x1000)
        registered_actor_slot(object)->roles = registered_actor_slot(object)->roles | 0x1000;
    else if (flags & 0x2000)
        registered_actor_slot(object)->roles = registered_actor_slot(object)->roles | 0x2000;
    registered_actor_slot(object)->motion.vel.wrap.x = 0;
    registered_actor_slot(object)->motion.vel.wrap.y = 0;
    registered_actor_slot(object)->motion.vel.wrap.z = 0;
    registered_actor_slot(object)->motion.speed = speed;
    uint32 from_muzzle = !slot && !explicit_point && kind != 0x13F3 && aimed_projectile(owner, object, 1);
    if (!from_muzzle)
        multiplayer_aim_projectile(owner, object, first_bone, second_bone, explicit_point, slot, first_anchor, second_anchor, timed);
    registered_actor_slot(object)->motion.grounded = 0;
    shot->secondary_handle = 0;
    shot->on_fuse = NULL;
    multiplayer_build_actor_matrix(object);
    for (axis = 0; axis < 3; ++axis)
    {
        pos[axis] = registered_actor_slot(object)->motion.pos.axis[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        registered_actor_slot(object)->motion.frame_pos.axis[axis] = pos[axis];
    }
    multiplayer_refresh_col_bounds(object);
    if (registered_actor_slot(owner)->flags & 1)
    {
        src_idx = ((sint8)registered_actor_slot(owner)->inventory.selection.active.slot);
        idx = equipped_weapon_kind(src_idx);
        if (!from_muzzle && (level_weapons[idx].flags & 2))
        {
            rot[0] = (sint16)(uint16)registered_actor_slot(object)->matrix.m[0][2];
            rot[1] = (sint16)(uint16)registered_actor_slot(object)->matrix.m[1][2];
            rot[2] = (sint16)(uint16)registered_actor_slot(object)->matrix.m[2][2];
            object_x = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
            owner_x = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
            dx = (sint16)(object_x - owner_x);
            object_z = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
            owner_z = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
            dz = (sint16)(object_z - owner_z);
            if (dx < 0)
                dx = -dx;
            if (dz < 0)
                dz = -dz;
            distance = dx >= dz ? dx + (dz >> 2) : dz + (dx >> 2);
            distance -= distance >> 2;
            for (axis = 0; axis < 3; ++axis)
            {
                product = -rot[axis] * distance;
                coord = registered_actor_slot(object)->motion.pos.axis[axis];
                registered_actor_slot(object)->motion.pos.axis[axis] = coord + ((uint32)(product >> 12) << 16);
            }
        }
    }
    if (model == 0 || model == 0xFFFFFFFF)
    {
        registered_actor_slot(object)->shapes[0].effect_playback.present = 0;
        registered_actor_slot(object)->shapes[1].effect_playback.present = 0;
    }
    multiplayer_rebuild_shape_bounds(object);
    multiplayer_append_actor(object);
    for (axis = 0; axis < 3; ++axis)
    {
        pos[axis] = registered_actor_slot(object)->motion.pos.axis[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        shot->launch_pos.axis[axis] = pos[axis];
    }
    return object;
}

static void multiplayer_initialize_tracer(uint32 owner, uint32 r, uint32 g, uint32 b, uint32 end_r, uint32 end_g, uint32 end_b)
{
    PROJECTILE_STATE *shot;
    uint32 pos_x, pos_y, pos_z;
    LINE_G2 *line;
    FUNCTION_MARKER(0x80045B1C, "LEVEL2P.BIN");
    shot = actor_projectile(owner);
    shot->flags = (uint16)(shot->flags | 0xA0);
    line = shot->tracers;
    for (uint32 i = 0; i < 2; ++i)
    {
        setLineG2(&line[i]);
        setRGB0(&line[i], r, g, b);
        setRGB1(&line[i], end_r, end_g, end_b);
    }
    pos_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
    pos_z = registered_actor_slot(owner)->motion.pos.wrap.z;
    registered_actor_slot(owner)->motion.frame_pos.wrap.x = pos_x;
    registered_actor_slot(owner)->motion.frame_pos.wrap.y = pos_y;
    registered_actor_slot(owner)->motion.frame_pos.wrap.z = pos_z;
}

uint32 multiplayer_create_grenade(uint32 owner, uint32 model, uint32 first_bone, uint32 second_bone, uint32 timer, uint32 speed, const SVECTOR *explicit_point, const SVECTOR *first_anchor, const SVECTOR *second_anchor)
{
    PROJECTILE_STATE *shot;
    MATRIX matrix;
    VECTOR t = {0};
    uint32 object, flags, role, speed_z;
    sint32 input_z, angle;
    FUNCTION_MARKER(0x80045BF8, "LEVEL2P.BIN");
    object = multiplayer_create_projectile(owner, 0x13F3, model, speed << 16, first_bone, second_bone, explicit_point, 0x20, 0x4000, 150, 0, 0, first_anchor, second_anchor, 0, 0, 0, 0);
    if (!object)
        return 0;
    registered_actor_slot(object)->col_radius = (uint16)40;
    registered_actor_slot(object)->col_height = 0x280000;
    registered_actor_slot(object)->touch = multiplayer_projectile_touch;
    registered_actor_slot(object)->hit = multiplayer_grenade_hit;
    flags = registered_actor_slot(object)->flags;
    role = registered_actor_slot(object)->roles;
    shot = actor_projectile(object);
    registered_actor_slot(object)->flags = flags | 0x40000A0;
    registered_actor_slot(object)->roles = role | 0x40;
    shot->flags = (uint16)0x4349;
    shot->fuse = (uint8)timer;
    shot->acceleration_y = 0x30000;
    shot->rot.wrap.x = ((random_next() << 12) >> 15) << 16;
    shot->rot.wrap.y = 0;
    shot->rot.wrap.z = 0;
    shot->angular_vel.wrap.x = (((random_next() * 650) >> 15) + 200) << 16;
    shot->angular_vel.wrap.y = (((random_next() * 30) >> 15) + 10) << 16;
    shot->angular_vel.wrap.z = 0;
    shot->grenade_preset = 120;
    registered_actor_slot(object)->motion.rot.wrap.z = 0;
    input_z = (sint16)(registered_actor_slot(object)->motion.speed >> 16);
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[0][0] = 0x1000;
    matrix.m[1][1] = 0x1000;
    matrix.m[2][2] = 0x1000;
    angle = (sint16)(registered_actor_slot(object)->motion.rot.wrap.x >> 16);
    RotMatrixX(angle, &matrix);
    TransMatrix(&matrix, &t);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    xport_gte_write_data(0, 0);
    /* vz0 discards the original vector padding halfword */
    xport_gte_write_data(1, input_z);
    xport_gte_execute(0x486012);
    t.vx = xport_gte_read_data(25);
    t.vy = xport_gte_read_data(26);
    t.vz = xport_gte_read_data(27);
    registered_actor_slot(object)->motion.vel.wrap.y = (uint32)t.vy << 16;
    speed_z = t.vz;
    registered_actor_slot(object)->motion.rot.wrap.x = 0;
    registered_actor_slot(object)->bounds_radius = (uint16)76;
    registered_actor_slot(object)->motion.speed = speed_z << 16;
    return object;
}

uint32 multiplayer_create_bullet(uint32 owner, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 damage, uint32 spread, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 col_mask)
{
    FUNCTION_MARKER(0x80045E68, "LEVEL2P.BIN");
    PROJECTILE_STATE *shot;
    uint32 random, speed, object, roles, mask, center, dx, dy, dz;
    speed = (random_next() % 70 + 600) << 16;
    object = multiplayer_create_projectile(owner, kind, 0xFFFFFFFF, speed, first_bone, second_bone, explicit_point, 0x20, damage, 15, 0, slot, first_offset, second_offset, timed, object_flags, role_flags, col_mask);
    if (!object)
        return 0;
    shot = actor_projectile(object);
    registered_actor_slot(object)->touch = multiplayer_projectile_touch;
    shot->flags = (uint16)0;
    if (registered_actor_slot(owner)->flags & 1 && registered_actor_slot(owner)->player.effect_flags & 0x20)
        shot->flags = (uint16)0xA40;
    multiplayer_initialize_tracer(object, 230, 180, 70, 40, 20, 10);
    roles = registered_actor_slot(object)->roles;
    registered_actor_slot(object)->roles = roles | 0x90004;
    if (spread)
    {
        random = random_next();
        mask = (2u << (spread & 31)) - 1u;
        center = 1u << (spread & 31);
        dx = (random & mask) - center;
        dy = (random_next() & mask) - center;
        dz = (random_next() & mask) - center;
        registered_actor_slot(object)->motion.rot.wrap.x = registered_actor_slot(object)->motion.rot.wrap.x + (dx << 9);
        registered_actor_slot(object)->motion.rot.wrap.y = registered_actor_slot(object)->motion.rot.wrap.y + (dy << 9);
        registered_actor_slot(object)->motion.rot.wrap.z = registered_actor_slot(object)->motion.rot.wrap.z + (dz << 9);
    }
    return object;
}

uint32 multiplayer_create_rocket(uint32 owner, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 col_mask)
{
    FUNCTION_MARKER(0x8004609C, "LEVEL2P.BIN");
    PROJECTILE_STATE *shot;
    uint32 object, flags, role, x, y, z;
    object = multiplayer_create_projectile(owner, kind, 0x9EED43D5, 0xC80000, first_bone, second_bone, explicit_point, 0x20, 0x40000, 30, 0xB64, 0, first_offset, second_offset, timed, object_flags, role_flags, col_mask);
    if (!object)
        return 0;
    shot = actor_projectile(object);
    registered_actor_slot(object)->touch = multiplayer_projectile_touch;
    flags = registered_actor_slot(object)->flags;
    role = registered_actor_slot(object)->roles;
    registered_actor_slot(object)->flags = flags | 0x4000000;
    registered_actor_slot(object)->roles = role | 4;
    shot->flags = (uint16)0x130;
    x = (sint16)(registered_actor_slot(object)->motion.vel.wrap.x >> 16);
    y = (sint16)((sint16)(registered_actor_slot(object)->motion.vel.wrap.y >> 16) - 25);
    z = (sint16)(registered_actor_slot(object)->motion.vel.wrap.z >> 16);
    multiplayer_initialize_particles(object, 2, 100, 1, 0, 3, 3, x, y, z, 12, 20, 12, 5, 5, 5, 0x50000, 0x190000, 6, 8, 0, 0xFFFFE000, 0, 0x50000, 0x230000, 0, 0, 1, 2, 40);
    multiplayer_initialize_billboards(object, 0x278, 0x1EC, 31, 19, 400, 0x1F5, 2);
    if (registered_actor_slot(owner)->flags & 1 && registered_actor_slot(owner)->player.effect_flags & 0x20)
        shot->flags = (uint16)(shot->flags | 0xA40);
    multiplayer_start_anim_stream(object, 0, 1, 0);
    terrain.light_rgb[0] = (uint8)180;
    terrain.light_rgb[1] = (uint8)160;
    terrain.light_rgb[2] = (uint8)16;
    terrain.radius = (uint16)500;
    terrain.radius_sq = 250000;
    actors.detached_light = 0;
    actors.light = object;
    return object;
}

uint32 multiplayer_create_spread_bullet(uint32 owner, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 col_mask)
{
    PROJECTILE_STATE *shot;
    uint32 speed, object, dx, dy, dz;
    FUNCTION_MARKER(0x80046318, "LEVEL2P.BIN");
    speed = (((random_next() * 400) >> 15) + 350) << 16;
    object = multiplayer_create_projectile(owner, kind, 0xFFFFFFFF, speed, first_bone, second_bone, explicit_point, 0x20, 0x20000, 15, 0, slot, first_offset, second_offset, timed, object_flags, role_flags, col_mask);
    if (!object)
        return 0;
    shot = actor_projectile(object);
    registered_actor_slot(object)->touch = multiplayer_projectile_touch;
    shot->flags = (uint16)0;
    if (registered_actor_slot(owner)->flags & 1 && registered_actor_slot(owner)->player.effect_flags & 0x20)
        shot->flags = (uint16)0xA40;
    multiplayer_initialize_tracer(object, 230, 180, 70, 40, 20, 10);
    registered_actor_slot(object)->roles = registered_actor_slot(object)->roles | 0x24;
    dx = (random_next() & 0x3FFF) - 0x2000;
    dy = (random_next() & 0x3FFF) - 0x2000;
    dz = (random_next() & 0x3FFF) - 0x2000;
    registered_actor_slot(object)->motion.rot.wrap.x = registered_actor_slot(object)->motion.rot.wrap.x + (dx << 9);
    registered_actor_slot(object)->motion.rot.wrap.y = registered_actor_slot(object)->motion.rot.wrap.y + (dy << 9);
    registered_actor_slot(object)->motion.rot.wrap.z = registered_actor_slot(object)->motion.rot.wrap.z + (dz << 9);
    return object;
}

static uint32 multiplayer_projectile_touch(uint32 moving, uint32 other)
{
    FUNCTION_MARKER(0x80043E7C, "LEVEL2P.BIN");
    return contact_response(moving, other, 1);
}

static uint32 multiplayer_projectile_events(uint32 owner, uint32 events)
{
    FUNCTION_MARKER(0x8004362C, "LEVEL2P.BIN");
    return actor_reaction(owner, events, 1);
}
