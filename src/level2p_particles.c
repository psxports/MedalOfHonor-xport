#include "callbacks.h"
#include "hd.h"
#include "level2p_particles.h"

#include "actors.h"
#include "effects.h"
#include "game_main.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_contacts.h"
#include "level2p_display.h"
#include "level2p_effects.h"
#include "render.h"
#include "transforms.h"

static uint32 multiplayer_create_billboards(uint32 kind);

uint32 multiplayer_create_particle_bank(uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 end_r, uint32 end_g, uint32 end_b, sint32 count, uint32 lifetime, uint32 width_shift)
{
    FUNCTION_MARKER(0x8006BB08, "LEVEL2P.BIN");
    return create_particle_streaks(1, x, y, z, dir, r, g, b, end_r, end_g, end_b, count, lifetime, width_shift);
}

static uint32 multiplayer_update_burst_grp(uint32 object, PARTICLE_GROUP *grp)
{
    uint32 idx, mag, limit;
    uint32 y, vy, vz, rot_z, spin_y, spin_z;
    BURST_PARTICLE *particle;
    FUNCTION_MARKER(0x8006DC9C, "LEVEL2P.BIN");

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

static void multiplayer_update_particle_burst(uint32 owner)
{
    PARTICLE_BURST *burst;
    FUNCTION_MARKER(0x8006DE44, "LEVEL2P.BIN");
    burst = &registered_actor_slot(owner)->burst;
    if (burst->grps[0].phase == 2)
        burst->finished[0] = 1;
    else
        multiplayer_update_burst_grp(owner, &burst->grps[0]);
    if (burst->grps[1].phase == 2)
        burst->finished[1] = 1;
    else
        multiplayer_update_burst_grp(owner, &burst->grps[1]);
    if (burst->finished[1] && burst->finished[0])
        multiplayer_remove_actor(owner);
}

void multiplayer_draw_fixed_particles(uint32 owner)
{
    uint32 proj_depth, scr_xy[4];
    PARTICLE_BANK *particle_bank;
    PARTICLE_STREAK *streak;
    uint32 *ordering_table, packet, limit, mode, width, clut_x, clut_y;
    uint32 u, v, end_v, page, idx, start_xy, start_z, end_xy, end_z;
    uint32 poly_code, prev_tag, bucket_tag, depth, center, scr0, scr1, end_scr, axis, link, *ot_bucket, tag;
    sint32 dx, dy;
    FUNCTION_MARKER(0x8006A9D4, "LEVEL2P.BIN");
    particle_bank = &registered_actor_slot(owner)->particle_bank;
    ordering_table = level_disp.ordering;
    packet = multiplayer_packet_cursor(level_disp.packet_idx, &limit);
    limit -= 40;
    if (limit < packet)
        return;
    mode = particle_bank->texs[0].mode;
    width = particle_bank->texs[0].width;
    clut_x = particle_bank->texs[0].clut_x;
    clut_y = particle_bank->texs[0].clut_y;
    u = ((uint32)particle_bank->texs[0].tex_x & 0x3F) << 2;
    v = particle_bank->texs[0].tex_y & 0xFF;
    end_v = v + particle_bank->texs[0].height - 1;
    page = ((mode ? mode - 1 : 1) & 3) << 5 | ((uint32)particle_bank->texs[0].tex_y & 0x100) >> 4 | ((uint32)particle_bank->texs[0].tex_x & 0x3C0) >> 6 | ((uint32)particle_bank->texs[0].tex_y & 0x200) << 2;
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    for (idx = 0; idx < particle_bank->count; ++idx)
    {
        streak = &particle_bank->streaks[idx];
        start_xy = (uint16)(streak->start.wrap.x >> 16);
        start_xy |= (uint32)((uint16)(streak->start.wrap.y >> 16)) << 16;
        start_z = (uint16)(streak->start.wrap.z >> 16);
        end_xy = (uint16)(streak->end.wrap.x >> 16);
        end_xy |= (uint32)((uint16)(streak->end.wrap.y >> 16)) << 16;
        end_z = (uint16)(streak->end.wrap.z >> 16);
        xport_gte_write_data(0, start_xy);
        xport_gte_write_data(1, start_z);
        xport_gte_write_data(2, start_xy);
        xport_gte_write_data(3, start_z);
        xport_gte_write_data(4, end_xy);
        xport_gte_write_data(5, end_z);
        xport_gte_execute(0x280030);
        POLY_GT3 *poly = packet_span(packet, sizeof(*poly));
        setPolyGT3(poly);
        poly->p[1].uv.u = (uint8)(width + u - 1);
        poly->p[0].uv.v = (uint8)end_v;
        poly->p[1].uv.v = (uint8)end_v;
        poly->p[2].uv.u = (uint8)((width >> 1) + u);
        poly->p[2].uv.v = (uint8)v;
        poly->p[0].uv.u = (uint8)u;
        poly->p[1].attr = (uint16)page;
        if ((sint32)xport_gte_read_control(31) < 0)
            continue;
        scr_xy[0] = xport_gte_read_data(12);
        scr_xy[1] = xport_gte_read_data(13);
        scr_xy[2] = xport_gte_read_data(14);
        depth = xport_gte_read_data(19) - 150;
        proj_depth = depth;
        if ((sint32)depth < 0)
            continue;
        if ((sint32)proj_depth >> 4 >= 512)
            continue;
        center = scr_xy[0];

        dx = ((sint16)center - ((sint16)scr_xy[2])) >> 4;
        dy = ((sint16)(center >> 16) - ((sint16)(scr_xy[2] >> 16))) >> 4;
        scr_xy[0] = (uint16)((uint16)center + dy);
        scr_xy[0] |= (uint32)(uint16)((uint16)(center >> 16) - dx) << 16;
        scr0 = scr_xy[0];
        scr_xy[1] = (uint16)((uint16)center - dy);
        end_scr = scr_xy[2];
        scr_xy[1] |= (uint32)(uint16)((uint16)(center >> 16) + dx) << 16;
        scr1 = scr_xy[1];
        poly->p[2].xy.xy = end_scr;
        poly->p[0].xy.xy = scr0;
        poly->p[1].xy.xy = scr1;
        for (axis = 0; axis < 3; ++axis)
        {
            ((uint8 *)&poly->p[0].rgbc)[axis] = streak->start_rgb[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            ((uint8 *)&poly->p[1].rgbc)[axis] = streak->start_rgb[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            ((uint8 *)&poly->p[2].rgbc)[axis] = streak->end_rgb[axis];
        }
        hd_streak(poly, owner, streak, 4, 3);
        link = gpu_packet_link((uintptr)poly);
        if (mode)
        {
            poly_code = poly->p[0].rgbc.code;
            poly->p[0].rgbc.code = (uint8)(poly_code | 2);
        }
        poly->p[0].attr = (uint16)(clut_y << 6 | clut_x >> 4 & 0x3F);
        tag = poly->tag;
        ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
        prev_tag = *ot_bucket;
        poly->tag = tag & 0xFF000000 | prev_tag & 0xFFFFFF;
        packet += 40;
        ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
        bucket_tag = *ot_bucket;
        *ot_bucket = bucket_tag & 0xFF000000 | link;
        if (limit < packet)
            break;
    }
    multiplayer_commit_packets(packet);
}

void multiplayer_draw_particle_bank(uint32 owner)
{
    uint32 proj_depth, scr_xy[4];
    PARTICLE_BANK *particle_bank;
    PARTICLE_STREAK *streak;
    uint32 *ordering_table, shift, packet, limit, tex_x[2], tex_y[2], mode[2];
    uint32 width[2], height[2], clut_x[2], clut_y[2], u[2], page[2];
    uint32 idx, sel, start_xy, start_z, end_xy, end_z;
    uint32 poly_code, prev_tag, bucket_tag, depth, center, endpoint, screen0, screen1, screen2, screen3, axis, link, *ot_bucket, tag;
    sint32 dx, dy;
    FUNCTION_MARKER(0x8006AE08, "LEVEL2P.BIN");
    particle_bank = &registered_actor_slot(owner)->particle_bank;
    ordering_table = level_disp.ordering;
    shift = particle_bank->shift;
    packet = multiplayer_packet_cursor(level_disp.packet_idx, &limit);
    limit -= 52;
    if (limit < packet)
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
        u[idx] = (tex_x[idx] & 0x3F) << 2;
        page[idx] = ((mode[idx] ? mode[idx] - 1 : 1) & 3) << 5 | (tex_y[idx] & 0x100) >> 4 | (tex_x[idx] & 0x3C0) >> 6 | (tex_y[idx] & 0x200) << 2;
    }
    for (idx = 0; (sint32)idx < (sint32)particle_bank->count; ++idx)
    {
        streak = &particle_bank->streaks[idx];
        start_xy = (uint16)(streak->start.wrap.x >> 16);
        start_xy |= (uint32)((uint16)(streak->start.wrap.y >> 16)) << 16;
        start_z = (uint16)(streak->start.wrap.z >> 16);
        end_xy = (uint16)(streak->end.wrap.x >> 16);
        end_xy |= (uint32)((uint16)(streak->end.wrap.y >> 16)) << 16;
        end_z = (uint16)(streak->end.wrap.z >> 16);
        sel = (streak->kind & 3) == 1 ? 0 : 1;
        xport_gte_write_data(0, start_xy);
        xport_gte_write_data(1, start_z);
        xport_gte_write_data(2, start_xy);
        xport_gte_write_data(3, start_z);
        xport_gte_write_data(4, end_xy);
        xport_gte_write_data(5, end_z);
        xport_gte_execute(0x280030);
        POLY_GT4 *poly = packet_span(packet, sizeof(*poly));
        setPolyGT4(poly);
        poly->p[0].uv.u = (uint8)u[sel];
        poly->p[0].uv.v = (uint8)(height[sel] + (tex_y[sel] & 0xFF) - 1);
        poly->p[1].uv.v = (uint8)(height[sel] + (tex_y[sel] & 0xFF) - 1);
        poly->p[2].uv.u = (uint8)u[sel];
        poly->p[2].uv.v = (uint8)(tex_y[sel] & 0xFF);
        poly->p[3].uv.v = (uint8)(tex_y[sel] & 0xFF);
        poly->p[1].uv.u = (uint8)(width[sel] + u[sel] - 1);
        poly->p[3].uv.u = (uint8)(width[sel] + u[sel] - 1);
        poly->p[1].attr = (uint16)page[sel];
        if ((sint32)xport_gte_read_control(31) < 0)
            continue;
        scr_xy[0] = xport_gte_read_data(12);
        scr_xy[1] = xport_gte_read_data(13);
        scr_xy[2] = xport_gte_read_data(14);
        depth = xport_gte_read_data(19) - 128;
        proj_depth = depth;
        if ((sint32)depth < 0)
            continue;
        if ((sint32)proj_depth >> 4 >= 512)
            continue;
        center = scr_xy[0];

        dx = ((sint16)center - ((sint16)scr_xy[2])) >> (shift & 31);
        dy = ((sint16)(center >> 16) - ((sint16)(scr_xy[2] >> 16))) >> (shift & 31);
        scr_xy[0] = (uint16)((uint16)center + dy);
        scr_xy[0] |= (uint32)(uint16)((uint16)(center >> 16) - dx) << 16;
        scr_xy[1] = (uint16)((uint16)center - dy);
        scr_xy[1] |= (uint32)(uint16)((uint16)(center >> 16) + dx) << 16;
        endpoint = scr_xy[2];
        scr_xy[2] = (uint16)((uint16)endpoint + dy);
        scr_xy[2] |= (uint32)(uint16)((uint16)(endpoint >> 16) - dx) << 16;
        scr_xy[3] = (uint16)((uint16)endpoint - dy);
        screen0 = scr_xy[0];
        scr_xy[3] |= (uint32)(uint16)((uint16)(endpoint >> 16) + dx) << 16;
        screen1 = scr_xy[1];
        screen2 = scr_xy[2];
        screen3 = scr_xy[3];
        poly->p[0].xy.xy = screen0;
        poly->p[1].xy.xy = screen1;
        poly->p[2].xy.xy = screen2;
        poly->p[3].xy.xy = screen3;
        for (axis = 0; axis < 3; ++axis)
        {
            ((uint8 *)&poly->p[0].rgbc)[axis] = streak->start_rgb[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            ((uint8 *)&poly->p[1].rgbc)[axis] = streak->start_rgb[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            ((uint8 *)&poly->p[2].rgbc)[axis] = streak->end_rgb[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            ((uint8 *)&poly->p[3].rgbc)[axis] = streak->end_rgb[axis];
        }
        if (mode[sel])
        {
            poly_code = poly->p[0].rgbc.code;
            poly->p[0].rgbc.code = (uint8)(poly_code | 2);
        }
        poly->p[0].attr = (uint16)(clut_y[sel] << 6 | clut_x[sel] >> 4 & 0x3F);
        hd_streak(poly, owner, streak, shift, 4);
        link = gpu_packet_link((uintptr)poly);
        tag = poly->tag;
        ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
        prev_tag = *ot_bucket;
        poly->tag = tag & 0xFF000000 | prev_tag & 0xFFFFFF;
        packet += 52;
        ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
        bucket_tag = *ot_bucket;
        *ot_bucket = bucket_tag & 0xFF000000 | link;
        if (limit < packet)
            break;
    }
    multiplayer_commit_packets(packet);
}

void multiplayer_update_fixed_particles(uint32 owner)
{
    PARTICLE_BANK *particle_bank;
    PARTICLE_STREAK *streak;
    uint32 life, idx, end_red;
    FUNCTION_MARKER(0x8006B3F4, "LEVEL2P.BIN");
    particle_bank = &registered_actor_slot(owner)->particle_bank;
    life = particle_bank->lifetime;
    if (!life)
    {
        multiplayer_remove_actor(owner);
        return;
    }
    life = life - 1 & 0xFF;
    particle_bank->lifetime = (uint8)life;
    if (life >= 3 || !particle_bank->count)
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

void multiplayer_update_particle_bank(uint32 owner)
{
    PARTICLE_BANK *particle_bank;
    uint32 life;
    FUNCTION_MARKER(0x8006B4BC, "LEVEL2P.BIN");
    particle_bank = &registered_actor_slot(owner)->particle_bank;
    life = particle_bank->lifetime - 1;
    particle_bank->lifetime = life;
    if ((sint32)life <= 0)
        multiplayer_remove_actor(owner);
}

uint32 multiplayer_emit_particle_bank(uint32 pos[3], const SVECTOR *dir, uint32 scale, uint32 count, uint32 lifetime, uint32 width_shift, const uint8 *start_color, const uint8 *end_color)
{
    FUNCTION_MARKER(0x8006C004, "LEVEL2P.BIN");
    return emit_particle_streaks(1, pos, dir, scale, (sint32)count, lifetime, width_shift, start_color, end_color);
}

static void multiplayer_release_particle_burst(uint32 owner)
{
    FUNCTION_MARKER(0x8006DEE4, "LEVEL2P.BIN");
    actors.particle_bursts -= 1;
    multiplayer_release_actor(owner);
}

static void multiplayer_draw_particle_burst(uint32 owner)
{
    uint32 proj_depth, scr_xy[4];
    uint32 rot[3], scale[3];
    EFFECT_TEXTURE tex = {0};
    uint8 color[3];
    PARTICLE_BURST *burst;
    uint32 *ordering_table, packet, limit;
    uint32 blend, tex_x, tex_y, clut_x, clut_y, width, height, mode;
    uint32 x, y, negative_x, negative_y, corners[4], u, right, bottom;
    uint32 clut, tex_page, scr_coord, biased_depth, poly_link, particle_blend, brightness, particle_scale, src, idx, component, degenerate, *ot_bucket, tag, link;
    sint32 angle;

    PARTICLE_GROUP *grp;
    BURST_PARTICLE *particle;
    FUNCTION_MARKER(0x8006D634, "LEVEL2P.BIN");
    burst = &registered_actor_slot(owner)->burst;
    ordering_table = level_disp.ordering;
    grp = &burst->grps[0];
    particle = grp->recs.particles;
    packet = multiplayer_packet_cursor(level_disp.packet_idx, &limit);
    limit -= 40;
    if (limit < packet)
        return;

    if (!burst->finished[0])
    {
        blend = grp->blend;
        tex_x = grp->tex_x;
        clut_x = grp->clut_x;
        tex_y = grp->tex_y;
        clut_y = grp->clut_y;
        width = grp->width;
        height = grp->height;
        mode = ((blend ? blend - 1 : 1) & 3) << 5;
        scale[0] = (sint32)grp->motion.burst.scale;
        scale[1] = (sint32)grp->motion.burst.scale;
        scale[2] = (sint32)grp->motion.burst.scale;
        idx = 0;
        while ((sint32)idx < (sint32)grp->count.particles)
        {
            if (particle->flags & 1 && !particle->delay)
            {
                x = particle->width;
                y = particle->height;
                negative_x = (0 - x) & 0xFFFF;
                negative_y = (0 - y) & 0xFFFF;
                corners[0] = negative_x | negative_y << 16;
                corners[1] = x | negative_y << 16;
                corners[2] = negative_x | y << 16;
                corners[3] = x | y << 16;
                rot[0] = (uint32)(sint32)(sint16)particle->rot.wrap.x << 16;
                rot[1] = (uint32)(sint32)(sint16)particle->rot.wrap.y << 16;
                rot[2] = (uint32)(sint32)(sint16)particle->rot.wrap.z << 16;
                /* borrow the initialized rotation and scale for the scene builder */
                multiplayer_install_scaled_transform(particle->pos.axis, rot, scale);
                xport_gte_write_data(0, corners[0]);
                xport_gte_write_data(1, 0);
                xport_gte_write_data(2, corners[1]);
                xport_gte_write_data(3, 0);
                xport_gte_write_data(4, corners[2]);
                xport_gte_write_data(5, 0);
                xport_gte_execute(0x280030);
                POLY_FT4 *poly = packet_span(packet, sizeof(*poly));
                SetPolyFT4(poly);
                poly->p[0].uv.v = (uint8)tex_y;
                u = (tex_x & 0x3F) << 2;
                poly->p[0].uv.u = (uint8)u;
                poly->p[1].uv.v = (uint8)tex_y;
                poly->p[2].uv.u = (uint8)u;
                right = u + (width & 0xFF);
                poly->p[1].uv.u = (uint8)right;
                poly->p[3].uv.u = (uint8)right;
                bottom = height + (tex_y & 0xFF);
                poly->p[2].uv.v = (uint8)bottom;
                poly->p[3].uv.v = (uint8)bottom;
                if ((sint32)xport_gte_read_control(31) < 0)
                    goto next_rec;
                scr_xy[0] = xport_gte_read_data(12);
                scr_xy[1] = xport_gte_read_data(13);
                scr_xy[2] = xport_gte_read_data(14);
                proj_depth = xport_gte_read_data(19);
                xport_gte_write_data(0, corners[3]);
                xport_gte_write_data(1, 0);
                xport_gte_execute(0x180001);
                clut = GetClut(clut_x, clut_y);
                poly->p[0].attr = (uint16)clut;
                if (blend)
                    SetSemiTrans(poly, 1);
                if ((sint32)proj_depth < 0 || (sint32)proj_depth >> 4 >= 512)
                    goto next_rec;
                tex_page = mode | (tex_y & 0x100) >> 4 | (tex_x & 0x3C0) >> 6 | (tex_y & 0x200) << 2;
                poly->p[1].attr = (uint16)tex_page;
                xport_gte_read_control(31);
                scr_xy[3] = xport_gte_read_data(14);
                degenerate = particle->triangle;
                for (component = 0; component < 8; ++component)
                {
                    src = component >> 1;
                    if (degenerate && component >= 6)
                        --src;
                    scr_coord = (uint16)(scr_xy[src] >> ((component & 1) * 16));
                    if (component & 1)
                        poly->p[component >> 1].xy.y = (sint16)scr_coord;
                    else
                        poly->p[component >> 1].xy.x = (sint16)scr_coord;
                }
                poly->rgbc.r = particle->rgb[0];
                poly->rgbc.g = particle->rgb[1];
                poly->rgbc.b = particle->rgb[2];
                biased_depth = proj_depth - 160;
                proj_depth = biased_depth;
                if ((sint32)biased_depth < 0)
                    proj_depth = 0;
                tag = poly->tag;
                ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
                link = *ot_bucket;
                poly->tag = tag & 0xFF000000 | link & 0xFFFFFF;
                ot_bucket = ordering_table + (uint32)((sint32)proj_depth >> 4);
                link = *ot_bucket;
                hd_debris(poly, owner, particle, (sint32)grp->motion.burst.scale);
                poly_link = gpu_packet_link((uintptr)poly);
                packet += 40;
                *ot_bucket = link & 0xFF000000 | poly_link;
                if (limit < packet)
                    goto commit;
            }
        next_rec:
            ++idx;
            ++particle;
        }
    }
    if (limit < packet)
        goto commit;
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
        tex.blend = particle_blend;
        idx = 0;
        while ((sint32)idx < (sint32)grp->count.particles)
        {
            if (particle->flags & 1 && !particle->delay)
            {
                brightness = particle->ticks << 1;
                color[2] = brightness;
                color[1] = brightness;
                color[0] = brightness;
                tex.width = particle->width;
                tex.height = particle->height;
                particle_scale = grp->motion.burst.scale;
                angle = (sint16)particle->rot.wrap.z;
                if (multiplayer_draw_effect_quad(particle->pos.axis, (sint32)particle_scale >> 4, angle, color, &tex, packet_span(packet, sizeof(POLY_FT4)), 4, 0, 0, 1))
                {
                    packet += 40;
                    if (limit < packet)
                        break;
                }
            }
            ++idx;
            ++particle;
        }
    }
commit:
    multiplayer_commit_packets(packet);
}

static void multiplayer_tick_billboards(BILLBOARD_BANK *bank, uint32 frame, uint32 paused)
{
    PARTICLE_EMITTER *emitter = &bank->emitter;
    if (emitter->frames < 2 || bank->animation_frame == frame)
        return;
    bank->animation_frame = frame;
    for (uint32 idx = 0; idx < 20; ++idx)
    {
        EFFECT_PARTICLE *particle = &emitter->particles[idx];
        if (!(particle->flags & 1))
            continue;
        /* the page flips between views, but both display the same animation sample */
        uint32 left = ((bank->tex_x + (particle->frame << 3)) & 63) << 2;
        uint32 top = bank->tex_y;
        for (uint32 page = 0; page < 2; ++page)
        {
            POLY_FT4 *packet = &bank->packets[idx][page];
            setUV4(packet, left, top, left + 31, top, left, top + 31, left + 31, top + 31);
        }
        if (!paused && ++particle->ticks >= emitter->frame_ticks)
        {
            particle->ticks = 0;
            if (++particle->frame >= emitter->frames)
                particle->frame = 0;
        }
    }
}

static uint32 multiplayer_emit_billboards(uint32 object)
{
    uint16 center[3], extent[3], corner[3];
    uint32 proj_depth, scr_xy[3];
    uint32 width, height, *ordering_table, extent_x, extent_z, packet_idx, scr_x, scr_y, vertical;
    uint32 idx, x, y, z, count, extent_y, center_x;
    uint32 dx, dy, brightness, mode, vertex, add_x, add_y;

    BILLBOARD_BANK *bank = actor_billboards(object);
    POLY_FT4 *packet;
    PARTICLE_EMITTER *emitter = &bank->emitter;
    EFFECT_PARTICLE *particle;
    FUNCTION_MARKER(0x8006E544, "LEVEL2P.BIN");
    multiplayer_tick_billboards(bank, level_timing.frames, level_pause.active);
    width = bank->width;
    ordering_table = level_disp.ordering;
    height = bank->height;
    extent[0] = (uint16)((sint32)(width * (uint32)level_disp.camera.m[0][0]) >> 12);
    vertical = height * 1536;
    vertical = ((uint64)vertical * 0x88888889) >> 41 & 0xFFFF;
    extent[1] = (uint16)((sint32)(width * (uint32)level_disp.camera.m[0][1]) >> 12);
    extent[2] = (uint16)((sint32)(width * (uint32)level_disp.camera.m[0][2]) >> 12);
    extent[0] = (uint16)((uint32)extent[0] + ((sint32)(vertical * (uint32)level_disp.camera.m[1][0]) >> 12));
    extent[1] = (uint16)((uint32)extent[1] + ((sint32)(vertical * (uint32)level_disp.camera.m[1][1]) >> 12));
    count = 0;
    extent[2] = (uint16)((uint32)extent[2] + ((sint32)(vertical * (uint32)level_disp.camera.m[1][2]) >> 12));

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
        packet_idx = level_disp.front_idx;
        packet = &bank->packets[idx][packet_idx];
        if ((sint32)xport_gte_read_control(31) < 0)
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
        brightness = particle->life << 4;
        dy -= ((uint16)(scr_xy[0] >> 16));
        setRGB0(packet, brightness, brightness, brightness);
        mode = bank->orientation;
        dx -= center_x;
        if (mode < 4)
        {
            for (vertex = 0; vertex < 4; ++vertex)
            {
                switch (mode)
                {
                    case 0:
                        add_x = vertex & 1;
                        add_y = vertex >= 2;
                        break;
                    case 1:
                        add_x = vertex < 2;
                        add_y = vertex & 1;
                        break;
                    case 2:
                        add_x = vertex >= 2;
                        add_y = !(vertex & 1);
                        break;
                    default:
                        add_x = !(vertex & 1);
                        add_y = vertex < 2;
                        break;
                }
                scr_x = (uint16)scr_xy[0];
                packet->p[vertex].xy.x = (sint16)(add_x ? scr_x + dx : scr_x - dx);
                scr_y = (uint16)(scr_xy[0] >> 16);
                packet->p[vertex].xy.y = (sint16)(add_y ? scr_y + dy : scr_y - dy);
            }
        }
        hd_sprite(packet, object, bank, particle, 0);
        AddPrim(ordering_table + (proj_depth >> 4), packet);
    }
    return count;
}

static void multiplayer_draw_billboards(uint32 owner)
{
    FUNCTION_MARKER(0x8006EB64, "LEVEL2P.BIN");
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    multiplayer_emit_billboards(owner);
}

static void multiplayer_update_billboards(uint32 owner)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x8006EBF4, "LEVEL2P.BIN");
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    multiplayer_set_particle_origin(owner, x, y, z);
    multiplayer_simulate_particles(owner);
}

static void multiplayer_repeat_billboards(uint32 owner)
{
    FUNCTION_MARKER(0x8006EDD0, "LEVEL2P.BIN");
    actor_billboards(owner)->emitter.budget = 0x7FFF;
    multiplayer_update_billboards(owner);
}

uint32 multiplayer_create_fixed_particles(uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 unused_r, uint32 unused_g, uint32 unused_b, sint32 count, uint32 lifetime)
{
    FUNCTION_MARKER(0x8006B4F8, "LEVEL2P.BIN");
    return create_impact_sparks(1, x, y, z, dir, r, g, b, unused_r, unused_g, unused_b, count, lifetime);
}

uint32 multiplayer_emit_fixed_particles(uint32 pos[3], const SVECTOR *n, uint32 strength, const uint8 *start_color, const uint8 *end_color)
{
    FUNCTION_MARKER(0x8006B804, "LEVEL2P.BIN");
    return emit_impact_sparks(1, pos, n, strength, start_color, end_color);
}

uint32 multiplayer_simulate_particles(uint32 object)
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
    FUNCTION_MARKER(0x80069CD8, "LEVEL2P.BIN");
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

void multiplayer_set_particle_origin(uint32 object, uint32 x, uint32 y, uint32 z)
{
    PARTICLE_EMITTER *emitter = &actor_billboards(object)->emitter;
    FUNCTION_MARKER(0x8006A9C4, "LEVEL2P.BIN");
    emitter->origin.wrap.x = x;
    emitter->origin.wrap.y = y;
    emitter->origin.wrap.z = z;
}

uint32 multiplayer_create_repeating_billboards(void)
{
    uint32 owner;
    FUNCTION_MARKER(0x8006EDF8, "LEVEL2P.BIN");
    owner = multiplayer_create_billboards(15);
    if (owner)
    {
        registered_actor_slot(owner)->update = multiplayer_repeat_billboards;
        multiplayer_set_actor_property(owner, 0, 0);
        multiplayer_set_actor_property(owner, 2, 0);
        multiplayer_set_actor_property(owner, 3, 0);
    }
    return owner;
}

uint32 multiplayer_create_particle_burst(uint32 pos[3], uint32 spread, sint32 count, uint32 vel_base, uint32 vel_range, uint32 color, uint32 color_range, uint32 tex_x, uint32 tex_y, uint32 clut_x, uint32 clut_y, uint32 tex_mode, uint32 scale, uint32 smoke_enabled, sint32 smoke_count)
{
    uint32 owner, size, axis, origin_coord, pos_offset, vel_offset, roles, brightness, oz, x, y, z;
    uint32 raw_count = count, raw_smoke_count = smoke_count;
    uint32 twice_spread = spread << 1, twice_vel_range = vel_range << 1;
    sint32 idx, random, signed_product;
    FUNCTION_MARKER(0x8006DF10, "LEVEL2P.BIN");
    if ((sint32)actors.particle_bursts >= 5)
        return 0;
    size = raw_count * 52 + 100;
    if (smoke_enabled)
        size += raw_smoke_count * 52;
    owner = multiplayer_allocate_actor(0, size, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 0x31;
    registered_actor_slot(owner)->visibility.duration = 180;
    registered_actor_slot(owner)->visibility.remaining = 180;
    registered_actor_slot(owner)->update = multiplayer_update_particle_burst;
    registered_actor_slot(owner)->draw = multiplayer_draw_particle_burst;
    PARTICLE_BURST *burst = &registered_actor_slot(owner)->burst;
    registered_actor_slot(owner)->frame_flags = 0;
    registered_actor_slot(owner)->flags = 0x1028000;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->destroy = multiplayer_release_particle_burst;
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
    multiplayer_insert_after_cameras(owner);
    actors.particle_bursts += 1;
    return owner;
}

static uint32 multiplayer_create_billboards(uint32 kind)
{
    uint32 owner;
    sint32 signed_kind;
    FUNCTION_MARKER(0x8006EC30, "LEVEL2P.BIN");
    owner = multiplayer_allocate_actor(0, 0xB64, 0xFFFFFFFF, 0, 2, 0, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 0x1644;
    registered_actor_slot(owner)->update = multiplayer_update_billboards;
    registered_actor_slot(owner)->draw = multiplayer_draw_billboards;
    registered_actor_slot(owner)->destroy = multiplayer_release_actor;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    signed_kind = (sint16)kind;
    multiplayer_initialize_particles(owner, 0x42, 0x7FFF, 0, 0, 1, 0, 0xFFFFFFCE, 0xFFFFFF9C, 0xFFFFFFCE, 100, 20, 100, signed_kind, 0, signed_kind, 0, 0x70000, 20, 0, 0, 0xFFFFF800, 0, 0x18000, 0xF0000, 0, 0, 4, 5, 40);
    multiplayer_initialize_billboards(owner, 0x360, 0x1C0, 0x1F, 0x1F, 0x370, 0x1FD, 2);
    registered_actor_slot(owner)->roles = registered_actor_slot(owner)->roles | 0x200;
    return owner;
}

void multiplayer_initialize_billboards(uint32 object, uint32 x, uint32 y, uint32 width, uint32 height, uint32 pal_x, uint32 pal_y, uint32 blend)
{
    BILLBOARD_BANK *bank;
    uint32 idx, buffer, left, mode, page;
    FUNCTION_MARKER(0x8006B91C, "LEVEL2P.BIN");
    bank = actor_billboards(object);
    bank->animation_frame = level_timing.frames - 1;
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

void multiplayer_initialize_particles(uint32 object, uint32 flags, uint32 budget, uint32 interval, uint32 interval_range, uint32 count, uint32 count_range, uint32 dir_x, uint32 dir_y, uint32 dir_z, uint32 range_x, uint32 range_y, uint32 range_z, uint32 extent_x, uint32 extent_y, uint32 extent_z, uint32 speed, uint32 speed_range, uint32 life, uint32 life_range, uint32 acceleration_x, uint32 acceleration_y, uint32 acceleration_z, uint32 damping, uint32 limit, uint32 variation, uint32 variation_range, uint32 frames, uint32 frame_ticks, uint32 intensity)
{
    PARTICLE_EMITTER *emitter = &actor_billboards(object)->emitter;
    uint32 idx, high;
    FUNCTION_MARKER(0x80069AF0, "LEVEL2P.BIN");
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
