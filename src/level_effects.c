#include "hd.h"
#include "hud.h"
#include "level_effects.h"

#include <string.h>

#include "actors.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "heap.h"
#include "level_actors.h"
#include "level_camera.h"
#include "level_collision.h"
#include "level_contacts.h"
#include "level_controls.h"
#include "level_display.h"
#include "level_models.h"
#include "level_music.h"
#include "level_particles.h"
#include "level_parts.h"
#include "level_scene.h"
#include "level_terrain.h"
#include "models.h"
#include "render.h"
#include "surfaces.h"
#include "triangles.h"

static void level_draw_light_actor(uint32 owner);
static void level_release_light_actor(uint32 owner);
static void level_draw_light_quad(uint32 owner);
static void level_update_light_actor(uint32 owner);

void level_clear_impact_marks(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x80061DE0, "LEVEL.BIN");
    impact_marks.cursor = 0xFFFFFFFF;
    for (idx = 100; idx; --idx)
    {
        impact_marks.recs[idx - 1].flags = 0;
    }
}

static void level_initialize_impact_packet(POLY_FT4 *packet, uint32 u, uint32 v, uint32 width, uint32 height, uint32 clut_x, uint32 clut_y)
{
    uint32 left, right;
    uint16 page, clut;
    FUNCTION_MARKER(0x8008BFFC, "LEVEL.BIN");
    height &= 0xFFFF;
    clut_x &= 0xFFFF;
    clut_y &= 0xFFFF;
    setPolyFT4(packet);
    setRGB0(packet, 0x50, 0x50, 0x50);
    left = (u & 0x3F) << 2;
    right = (u + width & 0x3F) << 2;
    setUV4(packet, left, v, right, v, left, v + height, right, v + height);
    page = GetTPage(0, 0, u & 0xFFC0, v & 0xFF00);
    packet->p[1].attr = page;
    clut = GetClut(clut_x, clut_y);
    packet->p[0].attr = clut;
}

void level_draw_impact_marks(void)
{
    IMPACT_MARK *mark;
    POLY_FT4 *packet;
    uint32 proj[3];
    uint32 packet_idx, idx, flags, update, axis, depth[3], high, low, avg, clips[3];
    sint32 width, height, x[3], y[3];
    FUNCTION_MARKER(0x8008C0C8, "LEVEL.BIN");
    packet_idx = level_disp.packet_idx;
    width = level_disp.clip_width;
    height = level_disp.clip_height;
    for (idx = 0; idx < 100; ++idx)
    {
        mark = &impact_marks.recs[idx];
        flags = mark->flags;
        if (!(flags & 1))
            continue;
        for (axis = 0; axis < 3; ++axis)
        {
            const SVECTOR *point = &mark->vertices[axis];
            xport_gte_write_data(axis * 2, (uint16)point->vx | (uint32)(uint16)point->vy << 16);
            xport_gte_write_data(axis * 2 + 1, (uint16)point->vz);
        }
        xport_gte_execute(0x280030);
        packet = &impact_marks.packets[idx][packet_idx];
        update = packet_idx ? 4 : 2;
        if (flags & update)
        {
            level_initialize_impact_packet(packet, mark->u, mark->v, mark->width, mark->height, mark->clut_x, mark->clut_y);
            mark->flags &= ~update;
        }
        if (xport_hd)
        {
            /* the HD projection clips all four world vertices against the actual viewport */
            setXY4(packet, 0, 0, 1, 0, 0, 1, 1, 1);
            hd_mark(packet, mark->vertices);
            AddPrim(level_disp.ordering + 1, packet);
            continue;
        }
        flags = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        if ((sint32)flags < 0 && flags & 0x7FF98000)
            continue;
        if ((sint32)xport_gte_read_data(24) <= 0)
            continue;
        proj[0] = xport_gte_read_data(12);
        proj[1] = xport_gte_read_data(13);
        proj[2] = xport_gte_read_data(14);
        depth[0] = xport_gte_read_data(17);
        depth[1] = xport_gte_read_data(18);
        depth[2] = xport_gte_read_data(19);
        high = depth[0] > depth[1] ? depth[0] : depth[1];
        low = depth[0] < depth[1] ? depth[0] : depth[1];
        if (depth[2] > high)
            high = depth[2];
        if (depth[2] < low)
            low = depth[2];
        avg = (high * 3 + low) >> 4;
        if (avg < 16)
        {
            depth[0] = xport_gte_read_data(17);
            depth[1] = xport_gte_read_data(18);
            depth[2] = xport_gte_read_data(19);
            high = depth[0] > depth[1] ? depth[0] : depth[1];
            if (depth[2] > high)
                high = depth[2];
            if (high < 10)
                continue;
        }
        if (avg >> 2 >= 512)
            continue;
        x[0] = (sint16)proj[0];
        y[0] = (sint16)(proj[0] >> 16);
        x[1] = (sint16)proj[1];
        y[1] = (sint16)(proj[1] >> 16);
        x[2] = (sint16)proj[2];
        y[2] = (sint16)(proj[2] >> 16);
        for (axis = 0; axis < 3; ++axis)
        {
            clips[axis] = (x[axis] < 0 ? 1 : x[axis] >= width ? 2 : 0) | (y[axis] < 0 ? 4 : y[axis] >= height ? 8 : 0);
        }
        if (clips[0] & clips[1] & clips[2])
            continue;
        const SVECTOR *corner_d = &mark->vertices[3];
        xport_gte_write_data(0, (uint16)corner_d->vx | (uint32)(uint16)corner_d->vy << 16);
        xport_gte_write_data(1, (uint16)corner_d->vz);
        xport_gte_execute(0x180001);
        avg -= 35;
        if ((sint32)avg < 0)
            avg = 35;
        uint32 corner_d_xy = xport_gte_read_data(14);
        setXY4(packet, proj[0], proj[0] >> 16, proj[1], proj[1] >> 16, proj[2], proj[2] >> 16, corner_d_xy, corner_d_xy >> 16);
        AddPrim(level_disp.ordering + (avg >> 2), packet);
    }
}

void level_play_impact_sparks(uint32 object)
{
    uint8 start_color[3] = {0xF0, 0x48, 0}, end_color[3] = {0x40, 0x10, 0};
    sint32 sample;
    FUNCTION_MARKER(0x80043140, "LEVEL.BIN");
    sample = (sint32)(random_next() * 7) >> 15;
    level_play_voice(0, sample, object, 0x30000, 0, 0x10000, 0x7FFF, 0, 0, 3, 0);
    level_emit_fixed_particles(registered_actor_slot(object)->motion.pos.axis, &registered_actor_slot(object)->contact_n, 0xC00, start_color, end_color);
}

static void level_fit_impact_xz(uint32 radius_x, uint32 radius_z, struct ACTOR_IMPACT *impact)
{
    sint32 vertex_b_coord, vertex_a_coord, vertex_c_coord, min_x, max_x, min_z, max_z, span_x, span_z;
    uint32 high_x, low_x, high_z, low_z, radius, adjusted_z, adjusted_x;
    FUNCTION_MARKER(0x8004DE80, "LEVEL.BIN");
    vertex_b_coord = impact->vertices[1].vx;
    vertex_a_coord = impact->vertices[0].vx;
    vertex_c_coord = impact->vertices[2].vx;
    min_x = vertex_a_coord < vertex_b_coord ? vertex_a_coord : vertex_b_coord;
    if (vertex_c_coord < min_x)
        min_x = vertex_c_coord;
    max_x = vertex_a_coord < vertex_b_coord ? vertex_b_coord : vertex_a_coord;
    if (max_x < vertex_c_coord)
        max_x = vertex_c_coord;
    vertex_b_coord = impact->vertices[1].vz;
    vertex_a_coord = impact->vertices[0].vz;
    vertex_c_coord = impact->vertices[2].vz;
    min_z = vertex_a_coord < vertex_b_coord ? vertex_a_coord : vertex_b_coord;
    if (vertex_c_coord < min_z)
        min_z = vertex_c_coord;
    max_z = vertex_a_coord < vertex_b_coord ? vertex_b_coord : vertex_a_coord;
    if (max_z < vertex_c_coord)
        max_z = vertex_c_coord;
    span_x = max_x - min_x;
    if (span_x < 0)
        span_x = -span_x;
    span_z = max_z - min_z;
    if (span_z < 0)
        span_z = -span_z;
    high_z = impact->point.vz + radius_z;
    high_x = impact->point.vx + radius_x;
    low_x = impact->point.vx - radius_x;
    low_z = impact->point.vz - radius_z;
    if (span_x < (sint32)(radius_x << 1))
        radius_x = span_x >> 1;
    if (span_z < (sint32)(radius_z << 1))
        radius_z = span_z >> 1;
    radius = (sint32)radius_z < (sint32)radius_x ? radius_z : radius_x;
    if (max_z < (sint32)high_z)
    {
        if ((sint32)low_z < min_z)
            adjusted_z = min_z + radius;
        else
            adjusted_z = (uint16)impact->point.vz - (high_z - max_z);
        impact->point.vz = (sint16)adjusted_z;
    }
    else if ((sint32)low_z < min_z)
    {
        impact->point.vz = (sint16)((uint16)impact->point.vz - (low_z - min_z));
    }
    if (max_x < (sint32)high_x)
    {
        if ((sint32)low_x < min_x)
            adjusted_x = min_x + radius;
        else
            adjusted_x = (uint16)impact->point.vx - (high_x - max_x);
        impact->point.vx = (sint16)adjusted_x;
    }
    else if ((sint32)low_x < min_x)
    {
        impact->point.vx = (sint16)((uint16)impact->point.vx - (low_x - min_x));
    }
}

static void level_fit_impact_zy(uint32 radius_z, uint32 radius_y, struct ACTOR_IMPACT *impact)
{
    sint32 vertex_b_coord, vertex_a_coord, vertex_c_coord, min_y, max_y, min_z, max_z, span_y, span_z;
    uint32 high_z, low_z, high_y, low_y, radius, adjusted_y, adjusted_z;
    FUNCTION_MARKER(0x8004E01C, "LEVEL.BIN");
    vertex_b_coord = impact->vertices[1].vy;
    vertex_a_coord = impact->vertices[0].vy;
    vertex_c_coord = impact->vertices[2].vy;
    min_y = vertex_a_coord < vertex_b_coord ? vertex_a_coord : vertex_b_coord;
    if (vertex_c_coord < min_y)
        min_y = vertex_c_coord;
    max_y = vertex_a_coord < vertex_b_coord ? vertex_b_coord : vertex_a_coord;
    if (max_y < vertex_c_coord)
        max_y = vertex_c_coord;
    vertex_b_coord = impact->vertices[1].vz;
    vertex_a_coord = impact->vertices[0].vz;
    vertex_c_coord = impact->vertices[2].vz;
    min_z = vertex_a_coord < vertex_b_coord ? vertex_a_coord : vertex_b_coord;
    if (vertex_c_coord < min_z)
        min_z = vertex_c_coord;
    max_z = vertex_a_coord < vertex_b_coord ? vertex_b_coord : vertex_a_coord;
    if (max_z < vertex_c_coord)
        max_z = vertex_c_coord;
    span_y = max_y - min_y;
    if (span_y < 0)
        span_y = -span_y;
    span_z = max_z - min_z;
    if (span_z < 0)
        span_z = -span_z;
    high_y = impact->point.vy + radius_y;
    high_z = impact->point.vz + radius_z;
    low_z = impact->point.vz - radius_z;
    low_y = impact->point.vy - radius_y;
    if (span_z < (sint32)(radius_z << 1))
        radius_z = span_z >> 1;
    if (span_y < (sint32)(radius_y << 1))
        radius_y = span_y >> 1;
    radius = (sint32)radius_y < (sint32)radius_z ? radius_y : radius_z;
    if (max_y < (sint32)high_y)
    {
        if ((sint32)low_y < min_y)
            adjusted_y = min_y + radius;
        else
            adjusted_y = (uint16)impact->point.vy - (high_y - max_y);
        impact->point.vy = (sint16)adjusted_y;
    }
    else if ((sint32)low_y < min_y)
    {
        impact->point.vy = (sint16)((uint16)impact->point.vy - (low_y - min_y));
    }
    if (max_z < (sint32)high_z)
    {
        if ((sint32)low_z < min_z)
            adjusted_z = min_z + radius;
        else
            adjusted_z = (uint16)impact->point.vz - (high_z - max_z);
        impact->point.vz = (sint16)adjusted_z;
    }
    else if ((sint32)low_z < min_z)
    {
        impact->point.vz = (sint16)((uint16)impact->point.vz - (low_z - min_z));
    }
}

static void level_fit_impact_xy(uint32 radius_x, uint32 radius_y, struct ACTOR_IMPACT *impact)
{
    sint32 vertex_b_coord, vertex_a_coord, vertex_c_coord, min_x, max_x, min_y, max_y, span_x, span_y;
    uint32 high_x, low_x, high_y, low_y, radius, adjusted_y, adjusted_x;
    FUNCTION_MARKER(0x8004E1B8, "LEVEL.BIN");
    vertex_b_coord = impact->vertices[1].vx;
    vertex_a_coord = impact->vertices[0].vx;
    vertex_c_coord = impact->vertices[2].vx;
    min_x = vertex_a_coord < vertex_b_coord ? vertex_a_coord : vertex_b_coord;
    if (vertex_c_coord < min_x)
        min_x = vertex_c_coord;
    max_x = vertex_a_coord < vertex_b_coord ? vertex_b_coord : vertex_a_coord;
    if (max_x < vertex_c_coord)
        max_x = vertex_c_coord;
    vertex_b_coord = impact->vertices[1].vy;
    vertex_a_coord = impact->vertices[0].vy;
    vertex_c_coord = impact->vertices[2].vy;
    min_y = vertex_a_coord < vertex_b_coord ? vertex_a_coord : vertex_b_coord;
    if (vertex_c_coord < min_y)
        min_y = vertex_c_coord;
    max_y = vertex_a_coord < vertex_b_coord ? vertex_b_coord : vertex_a_coord;
    if (max_y < vertex_c_coord)
        max_y = vertex_c_coord;
    span_x = max_x - min_x;
    if (span_x < 0)
        span_x = -span_x;
    span_y = max_y - min_y;
    if (span_y < 0)
        span_y = -span_y;
    high_y = impact->point.vy + radius_y;
    high_x = impact->point.vx + radius_x;
    low_x = impact->point.vx - radius_x;
    low_y = impact->point.vy - radius_y;
    if (span_x < (sint32)(radius_x << 1))
        radius_x = span_x >> 1;
    if (span_y < (sint32)(radius_y << 1))
        radius_y = span_y >> 1;
    radius = (sint32)radius_y < (sint32)radius_x ? radius_y : radius_x;
    if (max_y < (sint32)high_y)
    {
        if ((sint32)low_y < min_y)
            adjusted_y = min_y + radius;
        else
            adjusted_y = (uint16)impact->point.vy - (high_y - max_y);
        impact->point.vy = (sint16)adjusted_y;
    }
    else if ((sint32)low_y < min_y)
    {
        impact->point.vy = (sint16)((uint16)impact->point.vy - (low_y - min_y));
    }
    if (max_x < (sint32)high_x)
    {
        if ((sint32)low_x < min_x)
            adjusted_x = min_x + radius;
        else
            adjusted_x = (uint16)impact->point.vx - (high_x - max_x);
        impact->point.vx = (sint16)adjusted_x;
    }
    else if ((sint32)low_x < min_x)
    {
        impact->point.vx = (sint16)((uint16)impact->point.vx - (low_x - min_x));
    }
}

static uint32 level_build_impact_vertices(struct ACTOR_IMPACT *impact, SVECTOR vertices[4])
{
    SVECTOR angles = {0};
    VECTOR translation = {0};
    MATRIX matrix = {0};
    PsxGteContext gte_ctx;
    uint32 radius, negative_radius, len, sq_x, sq_z, idx;
    SVECTOR *vertex;
    uint32 vertex_x, vertex_y, vertex_z;
    sint32 x, y, z;
    FUNCTION_MARKER(0x8004E354, "LEVEL.BIN");
    radius = (uint32)((sint32)(random_next() << 2) >> 15) + 5;
    z = impact->n.vz;
    y = impact->n.vy;
    if (z < 0)
        z = -z;
    x = impact->n.vx;
    if (y < 0)
        y = -y;
    if (x < 0)
        x = -x;
    if ((x < z ? z : x) < y)
        level_fit_impact_xz(radius, radius, impact);
    else if (z < x)
        level_fit_impact_zy(radius, radius, impact);
    else
        level_fit_impact_xy(radius, radius, impact);
    negative_radius = 0 - radius;
    for (idx = 0; idx < 4; ++idx)
    {
        vertices[idx].vx = (sint16)((idx & 1) ? radius : negative_radius);
        vertices[idx].vy = (sint16)((idx & 2) ? radius : negative_radius);
        vertices[idx].vz = 0;
    }
    angles.vy = (sint16)((uint32)ratan2(impact->n.vx, impact->n.vz) + 0x800);
    z = impact->n.vz;
    x = impact->n.vx;
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, x);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);
    y = impact->n.vy;
    sq_x = xport_gte_read_data(25);
    xport_gte_read_data(26);
    sq_z = xport_gte_read_data(27);
    len = SquareRoot0WithNegativeTable(sq_x + sq_z, negative_root_coefficients);
    angles.vx = (sint16)((uint32)ratan2(y, (sint32)len) + 0x1000);
    translation.vx = impact->point.vx;
    translation.vy = impact->point.vy;
    translation.vz = impact->point.vz;
    psx_gte_save_context(&gte_ctx);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&gte_ctx);
    TransMatrix(&matrix, &translation);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    for (idx = 0; idx < 4; ++idx)
    {
        vertex = &vertices[idx];
        xport_gte_write_data(0, (uint16)vertex->vx | (uint32)(uint16)vertex->vy << 16);
        xport_gte_write_data(1, (uint16)vertex->vz);
        xport_gte_execute(0x480012);
        vertex_x = xport_gte_read_data(9);
        vertex_y = xport_gte_read_data(10);
        vertex_z = xport_gte_read_data(11);
        vertex->vx = (sint16)vertex_x;
        vertex->vy = (sint16)vertex_y;
        vertex->vz = (sint16)vertex_z;
    }
    return 1;
}

uint32 level_place_impact_mark(struct ACTOR_IMPACT *impact)
{
    uint32 idx;
    IMPACT_MARK *mark;
    FUNCTION_MARKER(0x8004E614, "LEVEL.BIN");
    idx = impact_marks.cursor;
    if (impact_marks.last.vx - 16 < impact->point.vx && impact->point.vx < impact_marks.last.vx + 16)
    {
        if (impact_marks.last.vy - 16 < impact->point.vy && impact->point.vy < impact_marks.last.vy + 16)
        {
            if (impact_marks.last.vz - 16 < impact->point.vz && impact->point.vz < impact_marks.last.vz + 16)
                return 0;
        }
    }
    if (!impact->n.vx && !impact->n.vy && !impact->n.vz)
        return 0;
    ++idx;
    if ((sint32)idx >= 100)
        idx = 0;
    mark = &impact_marks.recs[idx];
    level_build_impact_vertices(impact, mark->vertices);
    mark->u = 0x3E0;
    mark->v = 0xC0;
    mark->width = 7;
    mark->height = 0x1F;
    mark->clut_x = 0x3E0;
    mark->clut_y = 0xFC;
    impact_marks.cursor = idx;
    mark->flags |= 7;
    impact_marks.last.vx = impact->point.vx;
    impact_marks.last.vy = impact->point.vy;
    impact_marks.last.vz = impact->point.vz;
    impact_marks.last.pad = impact->point.pad;
    return 1;
}

void level_spawn_rotating_quad(ROTATING_QUAD *pool, const uint32 pos[3])
{
    ROTATING_QUAD *slot;
    uint32 idx, y, z;
    FUNCTION_MARKER(0x80072244, "LEVEL.BIN");
    slot = pool;
    for (idx = 0; idx < 5; ++idx, ++slot)
    {
        if (slot->flags & 1)
            continue;
        slot->flags |= 1;
        slot->lifetime = 60;
        slot->angle = (sint32)(random_next() << 12) >> 15;
        y = pos[1];
        z = pos[2];
        slot->pos.wrap.x = pos[0];
        slot->pos.wrap.y = y;
        slot->pos.wrap.z = z;
        slot->scale = 0x20000;
        slot->rgb[2] = (uint8)60;
        slot->rgb[1] = (uint8)60;
        slot->rgb[0] = (uint8)60;
        slot->spin = (uint32)((sint32)(random_next() * 25) >> 15) + 8;
        return;
    }
}

void level_spawn_impact_trails(IMPACT_TRAIL *pool, const uint32 pos[3], sint32 count, uint32 lifetime, uint32 horizontal_spread, uint32 vertical_spread, uint32 size, uint32 acceleration, uint32 extra_flags)
{
    IMPACT_TRAIL *slot;
    uint32 idx, random, oy, oz, vel_x, vel_y, vel_z, extent, remaining;
    uint32 horizontal_width, vertical_width, horizontal_base;
    FUNCTION_MARKER(0x800727B4, "LEVEL.BIN");
    remaining = count;
    horizontal_width = horizontal_spread << 1;
    horizontal_base = 0 - horizontal_spread;
    vertical_width = vertical_spread + 5;
    slot = pool;
    for (idx = 0; idx < 15; ++idx, ++slot)
    {
        if (slot->flags & 1)
            continue;
        slot->flags = slot->flags | 0x31 | extra_flags;
        slot->lifetime = lifetime;
        slot->angle = (sint32)(random_next() << 12) >> 15;
        oy = pos[1];
        oz = pos[2];
        slot->origin.wrap.x = pos[0];
        slot->origin.wrap.y = oy;
        slot->origin.wrap.z = oz;
        slot->pos.wrap.x = slot->origin.wrap.x;
        slot->pos.wrap.y = slot->origin.wrap.y;
        slot->pos.wrap.z = slot->origin.wrap.z;
        slot->prev_pos.wrap.x = slot->pos.wrap.x;
        slot->prev_pos.wrap.y = slot->pos.wrap.y;
        slot->prev_pos.wrap.z = slot->pos.wrap.z;
        slot->scale = 0x10000;
        slot->rgb[0] = (uint8)60;
        slot->rgb[2] = (uint8)0;
        slot->rgb[1] = (uint8)0;
        slot->spin = 0;
        vel_x = horizontal_base;
        if (horizontal_width)
        {
            random = random_next();
            vel_x += (uint32)((sint32)(random * horizontal_width) >> 15);
        }
        slot->vel.wrap.x = vel_x << 16;
        vel_y = 0 - vertical_spread;
        if (vertical_width)
        {
            random = random_next();
            vel_y += (uint32)((sint32)(random * vertical_width) >> 15);
        }
        slot->vel.wrap.y = vel_y << 16;
        vel_z = horizontal_base;
        if (horizontal_width)
        {
            random = random_next();
            vel_z += (uint32)((sint32)(random * horizontal_width) >> 15);
        }
        slot->vel.wrap.z = vel_z << 16;
        slot->friction = 0x10000;
        extent = size + 15;
        slot->width = (uint8)extent;
        slot->height = (uint8)extent;
        --remaining;
        slot->acceleration = acceleration;
        if ((sint32)remaining <= 0)
            return;
    }
}

void level_draw_rotating_quads(ROTATING_QUAD *effects)
{
    uint32 proj_depth, scr_xy[4];
    MATRIX matrix, *camera;
    VECTOR input, translated, scales;
    PsxGteContext context;
    uint32 *orders, packet, end, idx, scale, angle, tz;
    const uint32 width = 15, height = 15;
    uint32 depth, r, g, b, x0, y0, dx1, dx2, dy1, dy2;
    uint32 link, packet_tag, ot_head, prev_head, *slot;
    sint32 x1, x2, y1, y2;
    ROTATING_QUAD *quad;
    FUNCTION_MARKER(0x80072310, "LEVEL.BIN");
    orders = level_disp.ordering;
    packet = level_packet_cursor(level_disp.packet_idx, &end);
    end -= 40;
    if (end < packet + 200)
        return;
    for (idx = 0; idx < 5; ++idx)
    {
        quad = &effects[idx];
        if (!(quad->flags & 1))
            continue;
        scale = quad->scale;
        memset(&matrix, 0, sizeof(matrix));
        matrix.m[0][0] = 0x1000;
        matrix.m[1][1] = 0x1000;
        matrix.m[2][2] = 0x1000;
        scales.vx = (sint32)scale >> 4;
        scales.vy = scales.vx;
        scales.vz = 0;
        scales.pad = 0;
        angle = quad->angle;
        /* original scalar rotation leaves the shared GTE untouched */
        psx_gte_save_context(&context);
        RotMatrixZ((sint32)angle, &matrix);
        psx_gte_restore_context(&context);
        ScaleMatrix(&matrix, &scales);
        input.vx = (sint16)(quad->pos.wrap.x >> 16);
        input.vy = (sint16)(quad->pos.wrap.y >> 16);
        input.vz = (sint16)(quad->pos.wrap.z >> 16);
        input.pad = 0;
        camera = &level_disp.camera;
        ApplyMatrixLV(camera, &input, &translated);
        matrix.t[0] = (uint32)translated.vx + (uint32)level_disp.camera.t[0];
        tz = level_disp.camera.t[2];
        matrix.t[1] = (uint32)translated.vy + ((uint32)level_disp.camera.t[1]);
        matrix.t[2] = translated.vz + tz;
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        xport_gte_write_data(0, 0);
        xport_gte_write_data(1, 0);
        xport_gte_write_data(2, width | (0 - height) << 16);
        xport_gte_write_data(3, 0);
        xport_gte_write_data(4, width | height << 16);
        xport_gte_write_data(5, 0);
        xport_gte_execute(0x280030);
        if ((sint32)xport_gte_read_flag() < 0)
            continue;
        proj_depth = xport_gte_read_data(19);
        scr_xy[0] = xport_gte_read_data(12);
        scr_xy[1] = xport_gte_read_data(13);
        scr_xy[2] = xport_gte_read_data(14);
        depth = proj_depth - 800;
        proj_depth = depth;
        if ((sint32)depth < 0 || (sint32)depth >> 4 >= 512)
            continue;
        r = quad->rgb[0];
        g = quad->rgb[1];
        b = quad->rgb[2];
        x1 = (sint16)scr_xy[1];
        x0 = (uint16)scr_xy[0];
        x2 = (sint16)scr_xy[2];
        y1 = (sint16)(scr_xy[1] >> 16);
        y0 = (uint16)(scr_xy[0] >> 16);
        y2 = (sint16)(scr_xy[2] >> 16);
        POLY_FT4 *poly = packet_span(packet, sizeof(*poly));
        setPolyFT4(poly);
        setSemiTrans(poly, 1);
        poly->p[0].uv.u = (uint8)0xC0;
        poly->p[2].uv.u = (uint8)0xC0;
        poly->p[2].uv.v = (uint8)31;
        poly->p[3].uv.v = (uint8)31;
        poly->p[1].attr = (uint16)0x2F;
        poly->p[0].uv.v = (uint8)0;
        poly->p[1].uv.u = (uint8)0xDF;
        poly->p[1].uv.v = (uint8)0;
        poly->p[3].uv.u = (uint8)0xDF;
        poly->p[0].attr = (uint16)0x3EFF;
        dx1 = ((uint32)x1 - (uint32)(sint32)(sint16)x0) << 1;
        poly->rgbc.r = (uint8)r;
        poly->rgbc.g = (uint8)g;
        poly->rgbc.b = (uint8)b;
        dy1 = (uint32)y1 - (uint32)(sint32)(sint16)y0;
        poly->p[0].xy.x = (sint16)((uint16)scr_xy[0] + dx1);
        dx2 = ((uint32)x2 - (uint32)(sint32)(sint16)x0) << 1;
        poly->p[0].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy1);
        poly->p[1].xy.x = (sint16)((uint16)scr_xy[0] + dx2);
        dy2 = (uint32)y2 - (uint32)(sint32)(sint16)y0;
        poly->p[1].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) + dy2);
        poly->p[2].xy.x = (sint16)((uint16)scr_xy[0] - dx2);
        poly->p[2].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy2);
        poly->p[3].xy.x = (sint16)((uint16)scr_xy[0] - dx1);
        poly->p[3].xy.y = (sint16)((uint16)(scr_xy[0] >> 16) - dy1);
        hd_smoke(poly, quad->pos.axis, angle, scale >> 4, width, height, NULL);
        link = gpu_packet_link((uintptr)poly);
        packet_tag = poly->tag;
        slot = orders + (uint32)((sint32)proj_depth >> 4);
        prev_head = *slot;
        poly->tag = packet_tag & 0xFF000000 | prev_head & 0xFFFFFF;
        slot = orders + (uint32)((sint32)proj_depth >> 4);
        ot_head = *slot;
        packet += 40;
        *slot = ot_head & 0xFF000000 | link;
    }
    level_commit_packets(packet);
}

static void level_build_trail_corners(IMPACT_TRAIL *particle)
{
    SVECTOR angles = {0};
    VECTOR translation = {0};
    MATRIX matrix = {0};
    PsxGteContext context;
    uint32 width, height, idx, z, x_result, y_result, z_result;

    FUNCTION_MARKER(0x80072EEC, "LEVEL.BIN");
    width = particle->width;
    height = particle->height;
    angles.vx = 0x400;
    angles.vy = (sint16)(random_next() >> 3);

    translation.vx = (sint16)(particle->pos.wrap.x >> 16);
    particle->corners[3][2] = (uint16)0;
    particle->corners[2][2] = (uint16)0;
    particle->corners[1][2] = (uint16)0;
    particle->corners[0][2] = (uint16)0;
    particle->corners[2][0] = (uint16)(0 - width);
    particle->corners[0][0] = (uint16)(0 - width);
    particle->corners[1][1] = (uint16)(0 - height);
    particle->corners[0][1] = (uint16)(0 - height);
    particle->corners[3][0] = (uint16)width;
    particle->corners[1][0] = (uint16)width;
    particle->corners[3][1] = (uint16)height;
    particle->corners[2][1] = (uint16)height;
    translation.vy = (sint16)(particle->pos.wrap.y >> 16);
    translation.vz = (sint16)(particle->pos.wrap.z >> 16);

    /* the original rotation builder has no GTE effects */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&context);
    TransMatrix(&matrix, &translation);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);

    for (idx = 0; idx < 4; ++idx)
    {
        uint16 *point = particle->corners[idx];
        z = point[2] | (uint32)point[3] << 16;
        xport_gte_write_data(0, point[0] | (uint32)point[1] << 16);
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        x_result = xport_gte_read_data(9);
        y_result = xport_gte_read_data(10);
        z_result = xport_gte_read_data(11);
        point[0] = (uint16)x_result;
        point[1] = (uint16)y_result;
        point[2] = (uint16)z_result;
    }
}

static void trail_packet_fields(POLY_FT4 *poly)
{
    setPolyFT4(poly);
    poly->rgbc.r = (uint8)0x40;
    poly->p[0].attr = (uint16)0x3EFE;
    poly->rgbc.g = (uint8)0;
    poly->rgbc.b = (uint8)0;
    poly->p[0].uv.u = (uint8)128;
    poly->p[0].uv.v = (uint8)0;
    poly->p[1].uv.u = (uint8)159;
    poly->p[1].uv.v = (uint8)0;
    poly->p[2].uv.u = (uint8)128;
    poly->p[2].uv.v = (uint8)31;
    poly->p[3].uv.u = (uint8)159;
    poly->p[3].uv.v = (uint8)31;
    poly->p[1].attr = (uint16)15;
}

void level_draw_impact_trails(IMPACT_TRAIL *effects)
{
    uint32 proj_depth, scr_xy[4];
    uint32 packet, end, *orders, gte_flags, idx;
    uint32 xy, z, depth, a, b, c, d, *slot, tag, head, link, left, right;
    uint32 dx, dy;
    sint32 dir_x, dir_y, dir_z, x, y;

    IMPACT_TRAIL *trail;
    FUNCTION_MARKER(0x800729C0, "LEVEL.BIN");
    packet = level_packet_cursor(level_disp.packet_idx, &end);
    end -= 40;
    orders = level_disp.ordering;
    if (end < packet + 600)
        return;

    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);

    for (idx = 0; idx < 15; ++idx)
    {
        POLY_FT4 *poly = packet_span(packet, sizeof(*poly));
        trail = &effects[idx];
        if (!(trail->flags & 1))
            continue;
        if (trail->flags & 8)
        {
            xport_gte_write_data(0, trail->corners[0][0] | (uint32)trail->corners[0][1] << 16);
            xport_gte_write_data(1, trail->corners[0][2] | (uint32)trail->corners[0][3] << 16);
            xport_gte_write_data(2, trail->corners[1][0] | (uint32)trail->corners[1][1] << 16);
            xport_gte_write_data(3, trail->corners[1][2] | (uint32)trail->corners[1][3] << 16);
            xport_gte_write_data(4, trail->corners[2][0] | (uint32)trail->corners[2][1] << 16);
            xport_gte_write_data(5, trail->corners[2][2] | (uint32)trail->corners[2][3] << 16);
            xport_gte_execute(0x280030);
            if ((sint32)xport_gte_read_control(31) < 0)
                continue;
            scr_xy[0] = xport_gte_read_data(12);
            scr_xy[1] = xport_gte_read_data(13);
            scr_xy[2] = xport_gte_read_data(14);
            depth = xport_gte_read_data(19) - 128;
            proj_depth = depth;
            if ((sint32)depth < 0 || (sint32)depth >> 4 >= 512)
                continue;
            xport_gte_write_data(0, trail->corners[3][0] | (uint32)trail->corners[3][1] << 16);
            xport_gte_write_data(1, trail->corners[3][2] | (uint32)trail->corners[3][3] << 16);
            xport_gte_execute(0x180001);
            a = scr_xy[0];
            b = scr_xy[1];
            c = scr_xy[2];
            poly->p[0].xy.xy = a;
            poly->p[1].xy.xy = b;
            poly->p[2].xy.xy = c;
            poly->p[3].xy.xy = xport_gte_read_data(14);
            trail_packet_fields(poly);
        }
        else
        {
            if (!(trail->flags & 4))
                continue;
            dir_x = (sint16)(trail->prev_pos.wrap.x >> 16);
            dir_y = (sint16)(trail->prev_pos.wrap.y >> 16);
            dir_z = (sint16)(trail->prev_pos.wrap.z >> 16);
            xy = (uint32)((uint16)((sint32)(trail->prev_pos.wrap.x + ((trail->pos.wrap.x - trail->prev_pos.wrap.x) << 1)) >> 16)) | (uint32)((uint16)((sint32)(trail->prev_pos.wrap.y + ((trail->pos.wrap.y - trail->prev_pos.wrap.y) << 1)) >> 16)) << 16;
            z = (uint32)((uint16)((sint32)(trail->prev_pos.wrap.z + ((trail->pos.wrap.z - trail->prev_pos.wrap.z) << 1)) >> 16));
            xport_gte_write_data(0, xy);
            xport_gte_write_data(1, z);
            xport_gte_write_data(2, xy);
            xport_gte_write_data(3, z);
            xport_gte_write_data(4, (uint16)dir_x | (uint32)(uint16)dir_y << 16);
            xport_gte_write_data(5, (uint16)dir_z);
            xport_gte_execute(0x280030);
            trail->width = (uint8)12;
            trail->height = (uint8)12;
            gte_flags = xport_gte_read_control(31);
            trail_packet_fields(poly);
            if ((sint32)gte_flags < 0)
                continue;
            scr_xy[0] = xport_gte_read_data(12);
            scr_xy[1] = xport_gte_read_data(13);
            scr_xy[2] = xport_gte_read_data(14);
            depth = xport_gte_read_data(19) - 800;
            proj_depth = depth;
            if ((sint32)depth < 0 || (sint32)depth >> 4 >= 512)
                continue;
            x = (uint16)scr_xy[0];
            (void)scr_xy[0];
            y = (uint16)(scr_xy[0] >> 16);
            x = (sint16)x - ((sint16)scr_xy[2]);
            y = (sint16)y - ((sint16)(scr_xy[2] >> 16));
            if (x <= 0)
            {
                left = scr_xy[0];
                right = scr_xy[2];
            }
            else
            {
                left = scr_xy[2];
                right = scr_xy[0];
            }
            dx = x < 0 ? (uint32)-x : (uint32)x;
            dy = y < 0 ? (uint32)-y : (uint32)y;
            if (dx >= 6)
                dx >>= 1;
            scr_xy[0] = (uint16)((uint16)left - dx);
            scr_xy[0] |= (uint32)(uint16)((left >> 16) - dy) << 16;
            scr_xy[1] = (uint16)((uint16)right + dx);
            scr_xy[1] |= (uint32)(uint16)((right >> 16) - dy) << 16;
            scr_xy[2] = (uint16)((uint16)left - dx);
            scr_xy[2] |= (uint32)(uint16)((left >> 16) + dy) << 16;
            scr_xy[3] = (uint16)((uint16)right + dx);
            a = scr_xy[0];
            scr_xy[3] |= (uint32)(uint16)((right >> 16) + dy) << 16;
            b = scr_xy[1];
            c = scr_xy[2];
            d = scr_xy[3];
            poly->p[0].xy.xy = a;
            poly->p[1].xy.xy = b;
            poly->p[2].xy.xy = c;
            poly->p[3].xy.xy = d;
        }
        hd_impact_trail(poly, trail);
        depth = proj_depth;
        tag = poly->tag;
        slot = orders + (uint32)((sint32)depth >> 4);
        head = *slot;
        poly->tag = tag & 0xFF000000 | head & 0xFFFFFF;
        depth = proj_depth;
        link = gpu_packet_link((uintptr)poly);
        slot = orders + (uint32)((sint32)depth >> 4);
        head = *slot;
        packet += 40;
        *slot = head & 0xFF000000 | link;
    }
    level_commit_packets(packet);
}

uint32 level_update_rotating_quads(ROTATING_QUAD *effects)
{
    uint32 idx, active = 0, lifetime;
    FUNCTION_MARKER(0x80072704, "LEVEL.BIN");
    for (idx = 0; idx < 5; ++idx, ++effects)
    {
        if (!(effects->flags & 1))
            continue;
        lifetime = effects->lifetime - 1;
        active = 1;
        effects->lifetime = lifetime;
        if ((sint32)lifetime <= 0)
        {
            effects->flags = 0;
            effects->lifetime = 0;
        }
        else
        {
            effects->pos.wrap.y -= 0x10000;
            effects->angle += effects->spin;
            effects->rgb[0] = (uint8)(effects->rgb[0] - ((uint32)effects->rgb[0] >> 3));
            effects->rgb[1] = (uint8)(effects->rgb[1] - ((uint32)effects->rgb[1] >> 3));
            effects->rgb[2] = (uint8)(effects->rgb[2] - ((uint32)effects->rgb[2] >> 3));
        }
    }
    return active;
}

uint32 level_update_impact_trails(uint32 object, IMPACT_TRAIL *effects)
{
    uint32 idx, active = 0, lifetime, x, y, floor, vel, limit;
    FUNCTION_MARKER(0x800730D4, "LEVEL.BIN");
    for (idx = 0; idx < 15; ++idx, ++effects)
    {
        if (!(effects->flags & 1))
            continue;
        active = 1;
        lifetime = effects->lifetime - 1;
        effects->lifetime = lifetime;
        if ((sint32)lifetime <= 0)
        {
            effects->flags = 0;
            effects->lifetime = 0;
            continue;
        }
        effects->prev_pos.wrap.x = effects->pos.wrap.x;
        effects->prev_pos.wrap.y = effects->pos.wrap.y;
        effects->prev_pos.wrap.z = effects->pos.wrap.z;
        y = effects->pos.wrap.y;
        y += effects->vel.wrap.y;
        effects->pos.wrap.y = y;
        floor = registered_actor_slot(object)->motion.floor_y;
        if ((sint32)floor < (sint32)y)
        {
            if (!(effects->flags & 8))
            {
                effects->pos.wrap.y = floor;
                effects->vel.wrap.z = 0;
                effects->vel.wrap.y = 0;
                effects->vel.wrap.x = 0;
                level_build_trail_corners(effects);
                effects->flags = effects->flags & ~6 | 8;
            }
            continue;
        }
        if (effects->flags & 8)
            continue;
        effects->pos.wrap.x += effects->vel.wrap.x;
        x = effects->vel.wrap.x;
        effects->pos.wrap.z += effects->vel.wrap.z;
        if ((sint32)x > 0)
        {
            x -= effects->friction;
            effects->vel.wrap.x = x;
            if ((sint32)x < 0)
                effects->vel.wrap.x = 0;
        }
        else if ((sint32)x < 0)
        {
            x += effects->friction;
            effects->vel.wrap.x = x;
            if ((sint32)x > 0)
                effects->vel.wrap.x = 0;
        }
        vel = effects->vel.wrap.z;
        if ((sint32)vel > 0)
        {
            vel -= effects->friction;
            effects->vel.wrap.z = vel;
            if ((sint32)vel < 0)
                effects->vel.wrap.z = 0;
        }
        else if ((sint32)vel < 0)
        {
            vel += effects->friction;
            effects->vel.wrap.z = vel;
            if ((sint32)vel > 0)
                effects->vel.wrap.z = 0;
        }
        vel = effects->vel.wrap.y + effects->acceleration;
        limit = effects->acceleration << 1;
        effects->vel.wrap.y = vel;
        if ((sint32)limit < (sint32)vel)
            effects->vel.wrap.y = limit;
        effects->angle += effects->spin;
    }
    return active;
}

void level_init_effect_tex(struct EFFECT_TEXTURE *tex, uint32 x, uint32 y, uint32 width, uint32 height, uint32 stride, uint32 clut_x, uint32 clut_y, uint32 blend, uint32 frames)
{
    FUNCTION_MARKER(0x8006E004, "LEVEL.BIN");
    *tex = (EFFECT_TEXTURE){0, (uint16)width, (uint16)height, (uint16)x, (uint16)y, (uint16)stride, (uint16)clut_x, (uint16)clut_y, (uint16)width, (uint16)height, (uint8)blend, (uint8)frames, 0, 0};
}

uint32 level_draw_effect_quad(const uint32 *pos, uint32 scale, uint32 rot, const uint8 *color, struct EFFECT_TEXTURE *tex, POLY_FT4 *poly, uint32 rate, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    FUNCTION_MARKER(0x8006E058, "LEVEL.BIN");
    return draw_billboard_quad(0, pos, scale, rot, color, tex, poly, rate, depth_bias, vertical_scale, centered);
}

uint32 level_create_light_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *material)
{
    uint32 owner, allocation, kind, counter, scale;
    uint32 tx, ty, tz;
    uint32 axis, particle;
    sint32 visibility_duration, midpoint;
    FUNCTION_MARKER(0x800905C0, "LEVEL.BIN");
    owner = level_allocate_actor(3, 0x1344, material->identity, 0x15, 0, 5, 6, material);
    if (!owner)
        return 0;
    allocation = game_heap_calloc(0x3CC, 1);
    actors.light_allocation = allocation;
    memset(actors.light_pos.axis, 0, sizeof(actors.light_pos.axis));
    level_place_actor(owner, trigger);
    level_build_actor_matrix(owner);
    kind = material->kind;
    registered_actor_slot(owner)->col_mask = 0x88214051;
    registered_actor_slot(owner)->flags = 0x408;
    registered_actor_slot(owner)->roles = 0x4200;
    registered_actor_slot(owner)->kind = kind;
    visibility_duration = trigger->placement.duration;
    counter = actors.serials.light;
    registered_actor_slot(owner)->visibility.duration = visibility_duration;
    registered_actor_slot(owner)->visibility.remaining = visibility_duration;
    scale = trigger->placement.initial_health;
    actors.serials.light = (uint8)(counter + 1);
    registered_actor_slot(owner)->update = level_update_light_actor;
    registered_actor_slot(owner)->draw = level_draw_light_actor;
    registered_actor_slot(owner)->destroy = level_release_light_actor;
    registered_actor_slot(owner)->col_radius = (uint16)0;
    registered_actor_slot(owner)->identifier = (uint8)counter;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->initial_health = scale << 16;
    registered_actor_slot(owner)->health = scale << 16;
    level_set_box_bounds(owner, material->corners[0], material->corners[7], 0xFFFFFFFF);
    registered_actor_slot(owner)->properties[2] = 0;
    const SCENE_MATERIAL *model = registered_actor_slot(owner)->playback.material;
    const sint16 *low = model_point(model, 16);
    const sint16 *high = model_point(model, 32);
    ACTOR_LIGHT *light_effect = &registered_actor_slot(owner)->light_effect;
    for (axis = 0; axis < 3; ++axis)
    {
        midpoint = low[axis];
        midpoint += high[axis];
        light_effect->center.bits[axis] = (uint16)(midpoint >> 1);
    }
    SetRotMatrix(&registered_actor_slot(owner)->matrix);
    SetTransMatrix(&registered_actor_slot(owner)->matrix);
    xport_gte_write_data(0, light_effect->center.wrap.x | (uint32)light_effect->center.wrap.y << 16);
    xport_gte_write_data(1, light_effect->center.wrap.z | (uint32)light_effect->center.wrap.w << 16);
    xport_gte_execute(0x480012);
    tx = xport_gte_read_data(25);
    ty = xport_gte_read_data(26);
    tz = xport_gte_read_data(27);
    light_effect->world.wrap.x = (uint16)tx;
    light_effect->world.wrap.y = (uint16)ty;
    light_effect->world.wrap.z = (uint16)tz;
    light_effect->smoke_finished = (uint16)1;
    light_effect->smoke.count = (uint8)0x28;
    light_effect->smoke.phase = (uint8)2;
    light_effect->smoke.damping = 0xF0000;
    light_effect->smoke.acceleration = 0xFFFFE000;
    light_effect->smoke.tex_x = (uint16)1000;
    light_effect->smoke.clut_x = (uint16)0x3E0;
    light_effect->smoke.clut_y = (uint16)0xFA;
    light_effect->smoke.width = (uint16)0x1F;
    light_effect->smoke.height = (uint16)0x1F;
    light_effect->smoke.stride = (uint16)8;
    light_effect->smoke.scale = 0x27FFF;
    light_effect->smoke.tex_y = (uint16)0;
    light_effect->smoke.blend = (uint16)2;
    for (particle = 0; particle < 40; ++particle)
    {
        light_effect->smoke.particles[particle].phase = 6;
    }
    memcpy(light_effect->fire_origin.bits, light_effect->world.bits, sizeof(light_effect->world.bits));
    light_effect->fire_finished = (uint16)1;
    light_effect->repeats = (uint16)5;
    light_effect->fire.count = (uint8)0x28;
    light_effect->fire.phase = (uint8)2;
    light_effect->fire.scale = 0x10000;
    light_effect->fire.damping = 0xF0000;
    light_effect->fire.acceleration = 0xFFFFFE00;
    light_effect->fire.tex_y = (uint16)0x20;
    light_effect->fire.clut_y = (uint16)0xFF;
    light_effect->fire.width = (uint16)0x3F;
    light_effect->fire.height = (uint16)0x3F;
    light_effect->fire.stride = (uint16)0x10;
    light_effect->fire.tex_x = (uint16)0x3E0;
    light_effect->fire.clut_x = (uint16)0x3E0;
    light_effect->fire.blend = (uint16)2;
    for (particle = 0; particle < 40; ++particle)
    {
        light_effect->fire.particles[particle].phase = 6;
    }
    light_effect->radius = (uint16)100;
    light_effect->height = (uint16)400;
    light_effect->base_height = (uint16)400;
    light_effect->quad_enabled = (uint16)0;
    light_effect->height_variation = (uint16)25;
    return owner;
}

static void level_draw_light_actor(uint32 owner)
{
    FUNCTION_MARKER(0x8009053C, "LEVEL.BIN");
    level_draw_model_actor(owner);
    level_draw_light_quad(owner);
}

static void level_release_light_actor(uint32 owner)
{
    uint32 allocation;
    FUNCTION_MARKER(0x80090578, "LEVEL.BIN");
    allocation = actors.light_allocation;
    if (allocation)
    {
        game_heap_release(allocation);
        actors.light = 0;
    }
    level_release_model_actor(owner);
}

static uint32 draw_light_particles(LIGHT_PARTICLES *header, uint32 packet, uint32 end, uint32 warm)
{
    EXPLOSION_PARTICLE *particle = header->particles;
    EFFECT_TEXTURE tex = {0};
    uint8 color[3];
    uint32 idx, phase, green, blue;
    sint32 brightness, scale, angle;
    tex.flags = 0;
    tex.x = header->tex_x;
    tex.y = header->tex_y;
    tex.stride = header->stride;
    tex.clut_x = header->clut_x;
    tex.clut_y = header->clut_y;
    tex.u_span = header->width;
    tex.v_span = header->height;
    tex.blend = (uint8)header->blend;
    tex.frames = 1;
    tex.frame = 0;
    tex.ticks = 0;
    if (!header->count)
        return packet;
    idx = 0;
    do
    {
        phase = particle->phase;
        if (phase != 6 && (sint16)particle->delay <= 0)
        {
            brightness = (sint16)(particle->brightness >> 16);
            color[0] = (uint8)brightness;
            color[1] = (uint8)brightness;
            color[2] = (uint8)brightness;
            if (warm && phase == 5)
            {
                green = (uint8)(brightness - 10);
                color[1] = green > 128 ? 0 : green;
                blue = (uint8)(brightness - 15);
                color[2] = blue > 128 ? 0 : blue;
            }
            tex.width = particle->width;
            tex.height = particle->height;
            scale = (sint32)header->scale >> 4;
            angle = (sint16)particle->angle;
            if (level_draw_effect_quad(particle->pos.axis, scale, angle, color, &tex, packet_span(packet, sizeof(POLY_FT4)), 4, 0, 0, 1))
            {
                packet += 40;
                if (packet > end)
                    return packet;
            }
        }
        ++idx;
        ++particle;
    } while (idx < header->count);
    return packet;
}

static void level_draw_light_quad(uint32 owner)
{
    uint32 proj_depth, scr_xy[4];
    uint32 packet, end, *ot, radius, height, x, y, z, axis;
    uint32 header, *ot_bucket, head;
    uint16 vertices[4][3], last_y;
    POLY_FT4 *poly;
    FUNCTION_MARKER(0x8008EFA0, "LEVEL.BIN");
    ACTOR_LIGHT *light_effect = &registered_actor_slot(owner)->light_effect;
    packet = level_packet_cursor(level_disp.packet_idx, &end);
    end -= 40;
    if (packet > end)
        return;
    if (!(sint16)light_effect->fire_finished)
        packet = draw_light_particles(&light_effect->fire, packet, end, 1);
    if (packet <= end && !(sint16)light_effect->smoke_finished)
        packet = draw_light_particles(&light_effect->smoke, packet, end, 0);
    if (!(sint16)light_effect->quad_enabled)
        goto commit;
    if (packet > end)
        goto commit;
    radius = light_effect->radius;
    height = light_effect->height;
    ot = level_disp.ordering;
    {
        MATRIX local = {0};
        level_build_scaled_matrix(registered_actor_slot(owner)->motion.pos.axis, registered_actor_slot(owner)->motion.rot.axis, registered_actor_slot(owner)->scale.axis, &local);
        install_scene_matrix(local);
    }
    x = light_effect->center.wrap.x;
    for (axis = 0; axis < 4; ++axis)
    {
        vertices[axis][0] = x;
    }
    y = light_effect->center.wrap.y;
    vertices[0][1] = y;
    vertices[1][1] = y;
    z = light_effect->center.wrap.z;
    vertices[0][2] = (uint16)(z - radius);
    vertices[2][2] = (uint16)(z - radius);
    z = light_effect->center.wrap.z;
    vertices[1][2] = (uint16)(z + radius);
    vertices[3][2] = (uint16)(z + radius);
    y = light_effect->center.wrap.y;
    vertices[2][1] = (uint16)(y + height);
    vertices[3][1] = (uint16)(y + height);
    for (axis = 0; axis < 3; ++axis)
    {
        xport_gte_write_data(axis * 2, vertices[axis][0] | (uint32)vertices[axis][1] << 16);
        xport_gte_write_data(axis * 2 + 1, vertices[axis][2]);
    }
    xport_gte_execute(0x280030);
    poly = packet_span(packet, sizeof(*poly));
    SetPolyFT4(poly);
    poly->p[0].uv.u = (uint8)0xC0;
    poly->p[0].uv.v = (uint8)0xC0;
    poly->p[1].uv.u = (uint8)0xDF;
    poly->p[1].uv.v = (uint8)0xC0;
    poly->p[2].uv.u = (uint8)0xC0;
    poly->p[2].uv.v = (uint8)0xDF;
    poly->p[3].uv.u = (uint8)0xDF;
    poly->p[3].uv.v = (uint8)0xDF;
    if (xport_gte_read_control(31) & 0x7FFD8000)
        goto commit;
    scr_xy[0] = xport_gte_read_data(12);
    scr_xy[1] = xport_gte_read_data(13);
    scr_xy[2] = xport_gte_read_data(14);
    proj_depth = xport_gte_read_data(19);
    xport_gte_write_data(0, vertices[3][0] | (uint32)vertices[3][1] << 16);
    xport_gte_write_data(1, vertices[3][2]);
    xport_gte_execute(0x180001);
    poly->p[0].attr = GetClut(0x3F0, 0xF8);
    SetSemiTrans(poly, 1);
    if ((sint32)proj_depth < 0)
        goto commit;
    if ((sint32)proj_depth >> 4 >= 512)
        proj_depth = 0x1FD0;
    poly->p[1].attr = (uint16)0x4F;
    xport_gte_read_control(31);
    scr_xy[3] = xport_gte_read_data(14);
    poly->p[0].xy.x = (sint16)((uint16)scr_xy[0]);
    poly->p[0].xy.y = (sint16)((uint16)(scr_xy[0] >> 16));
    poly->p[1].xy.x = (sint16)((uint16)scr_xy[1]);
    poly->p[1].xy.y = (sint16)((uint16)(scr_xy[1] >> 16));
    poly->p[2].xy.x = (sint16)((uint16)scr_xy[2]);
    poly->p[2].xy.y = (sint16)((uint16)(scr_xy[2] >> 16));
    poly->p[3].xy.x = (sint16)((uint16)scr_xy[3]);
    last_y = (uint16)(scr_xy[3] >> 16);
    poly->rgbc.r = (uint8)0x80;
    poly->rgbc.g = (uint8)0x80;
    poly->rgbc.b = (uint8)0x80;
    poly->p[3].xy.y = (sint16)last_y;
    if ((sint32)proj_depth < 0)
        proj_depth = 0;
    header = poly->tag;
    ot_bucket = ot + (uint32)(((sint32)proj_depth) >> 4);
    head = *ot_bucket;
    poly->tag = header & 0xFF000000 | head & 0xFFFFFF;
    ot_bucket = ot + (uint32)(((sint32)proj_depth) >> 4);
    head = *ot_bucket;
    packet += 40;
    *ot_bucket = head & 0xFF000000 | gpu_packet_link((uintptr)poly);
commit:
    level_commit_packets(packet);
}

static sint32 particle_spawn_spread(sint32 radius)
{
    if (!radius)
        return -radius;
    return (((sint32)random_next() * (radius * 2)) >> 15) - radius;
}

static void level_spawn_light_smoke(EXPLOSION_PARTICLE *particle, uint32 owner)
{
    uint32 random, vel_y, peak;
    sint32 origin_coord, delay;
    FUNCTION_MARKER(0x8008F5B0, "LEVEL.BIN");

    ACTOR_LIGHT *light_effect = &registered_actor_slot(owner)->light_effect;
    particle->phase = (uint8)3;
    particle->brightness = 0;
    origin_coord = (sint16)light_effect->world.wrap.x;
    particle->pos.wrap.x = (uint32)(origin_coord + particle_spawn_spread((sint32)((sint16)light_effect->smoke_radius))) << 16;
    particle->pos.wrap.y = (uint32)(((sint16)light_effect->world.wrap.y) + ((sint16)light_effect->smoke_height)) << 16;
    origin_coord = (sint16)light_effect->world.wrap.z;
    particle->pos.wrap.z = (uint32)(origin_coord + particle_spawn_spread((sint32)((sint16)light_effect->smoke_radius))) << 16;
    particle->vel.wrap.x = (uint32)particle_spawn_spread((sint32)((sint16)light_effect->smoke_spread.wrap.x)) << 16;
    vel_y = 0x10000;
    if ((sint32)((sint16)light_effect->smoke_spread.wrap.y))
    {
        random = random_next();
        vel_y = (uint32)((((sint32)random * ((sint16)light_effect->smoke_spread.wrap.y)) >> 15) + 1) << 16;
    }
    particle->vel.wrap.y = vel_y;
    particle->vel.wrap.z = (uint32)particle_spawn_spread((sint32)((sint16)light_effect->smoke_spread.wrap.z)) << 16;
    particle->spin = (uint16)((random_next() * 3) >> 13);
    particle->angle = (uint16)(random_next() >> 3);
    particle->rise = 0x50000;
    peak = (((random_next() * 10) >> 15) + 20) << 16;
    particle->ticks = (uint8)45;
    particle->duration = (uint8)45;
    particle->peak = peak;
    particle->fade.initial = peak;
    particle->decay = 0x50000;
    particle->width = (uint16)120;
    particle->height = (uint16)120;
    delay = ((random_next() * 20) >> 15) + 8;
    particle->repeats = (uint8)255;
    particle->delay = (uint16)delay;
    particle->flags = (uint16)2;
}

static void level_spawn_light_flame(EXPLOSION_PARTICLE *particle, uint32 owner, uint32 lifetime)
{
    uint32 random, vel_y, repeats;
    sint32 origin_coord, spin;
    FUNCTION_MARKER(0x8008F7E4, "LEVEL.BIN");

    ACTOR_LIGHT *light_effect = &registered_actor_slot(owner)->light_effect;
    particle->phase = (uint8)3;
    particle->brightness = 0x50000;
    origin_coord = (sint16)light_effect->fire_origin.wrap.x;
    particle->pos.wrap.x = (uint32)(origin_coord + particle_spawn_spread((sint32)((sint16)light_effect->fire_radius))) << 16;
    particle->pos.wrap.y = (uint32)(((sint16)light_effect->fire_origin.wrap.y) + ((sint16)light_effect->fire_height)) << 16;
    origin_coord = (sint16)light_effect->fire_origin.wrap.z;
    particle->pos.wrap.z = (uint32)(origin_coord + particle_spawn_spread((sint32)((sint16)light_effect->fire_radius))) << 16;
    particle->vel.wrap.x = (uint32)particle_spawn_spread((sint32)((sint16)light_effect->fire_spread.wrap.x)) << 16;
    vel_y = 0;
    if ((sint32)((sint16)light_effect->fire_spread.wrap.y))
    {
        random = random_next();
        vel_y = (uint32)(((sint32)random * ((sint16)light_effect->fire_spread.wrap.y)) >> 15) << 16;
    }
    particle->vel.wrap.y = vel_y;
    particle->vel.wrap.z = (uint32)particle_spawn_spread((sint32)((sint16)light_effect->fire_spread.wrap.z)) << 16;
    spin = (sint32)((random_next() * 50) >> 15) - 25;
    particle->spin = (uint16)spin;
    particle->angle = (uint16)(random_next() >> 3);
    particle->rise = 0x140000;
    particle->peak = 0x400000;
    particle->fade.initial = 0x400000;
    particle->ticks = (uint8)5;
    particle->duration = (uint8)5;
    particle->decay = (((random_next() * 2) >> 15) + 3) << 16;
    particle->width = (uint16)((((random_next() * 100) >> 15) + 35) * 2);
    particle->height = (uint16)((((random_next() * 100) >> 15) + 35) * 2);
    particle->delay = (uint16)lifetime;
    repeats = (uint8)light_effect->repeats;
    particle->flags = (uint16)1;
    particle->repeats = (uint8)repeats;
}

static void particle_drag(uint32 *component, uint32 vel, uint32 threshold)
{
    uint32 mag = vel, new_vel;
    if ((sint32)vel < 0)
        mag = 0 - mag;
    if ((sint32)threshold < (sint32)mag)
    {
        new_vel = (sint32)vel > 0 ? vel - threshold : vel + threshold;
        *component = new_vel;
    }
    else
        *component = 0;
}

static uint32 level_update_light_particles(uint32 owner, LIGHT_PARTICLES *grp)
{
    EXPLOSION_PARTICLE *particle = grp->particles;
    uint32 idx = 0, brightness, ticks, growth;
    uint32 vy, vz, py, threshold, remaining;
    sint32 offset;
    FUNCTION_MARKER(0x8008FA60, "LEVEL.BIN");
    grp->phase = (uint8)2;
    while (idx < grp->count)
    {
        if ((sint32)((sint16)particle->delay))
        {
            particle->delay = (uint16)(particle->delay - 1);
            grp->phase = (uint8)1;
            goto next_particle;
        }
        if (grp->acceleration)
        {
            particle->vel.wrap.y += grp->acceleration;
        }
        vy = particle->vel.wrap.y;
        vz = particle->vel.wrap.z;
        particle->pos.wrap.x += particle->vel.wrap.x;
        py = particle->pos.wrap.y;
        particle->pos.wrap.z += vz;
        particle->pos.wrap.y = py + vy;
        particle_drag(&particle->vel.wrap.z, vz, grp->damping);
        particle_drag(&particle->vel.wrap.x, particle->vel.wrap.x, grp->damping);
        particle->angle = (uint16)(particle->angle + particle->spin);
        if ((uint32)particle->phase == 3)
        {
            brightness = particle->brightness;
            threshold = particle->peak;
            brightness += particle->rise;
            particle->brightness = brightness;
            if ((sint32)brightness >= (sint32)threshold)
            {
                particle->phase = (uint8)4;
                particle->brightness = particle->peak;
            }
            grp->phase = (uint8)1;
        }
        else if ((uint32)particle->phase == 4)
        {
            ticks = particle->ticks - 1;
            particle->ticks = (uint8)ticks;
            if (!(ticks & 255))
            {
                particle->phase = (uint8)5;
                if (particle->flags & 1)
                {
                    offset = (sint32)((random_next() * 20) >> 15) - 10;
                    particle->width = (uint16)((uint32)particle->width + offset);
                    offset = (sint32)((random_next() * 20) >> 15) - 10;
                    particle->height = (uint16)((uint32)particle->height + offset);
                }
            }
            grp->phase = (uint8)1;
        }
        else if ((uint32)particle->phase == 5)
        {
            brightness = particle->brightness;
            brightness -= particle->decay;
            particle->brightness = brightness;
            if ((sint32)brightness <= 0)
            {
                particle->phase = (uint8)6;
                remaining = particle->repeats;
                particle->brightness = 0;
                if (remaining)
                {
                    if (remaining != 255)
                        particle->repeats = (uint8)(remaining - 1);
                    remaining = particle->repeats;
                    if (particle->flags & 1)
                        level_spawn_light_flame(particle, owner, 0);
                    else
                        level_spawn_light_smoke(particle, owner);
                    particle->repeats = (uint8)remaining;
                }
            }
            if (particle->flags & 1)
            {
                particle->vel.wrap.y -= 0x8000;
            }
            grp->phase = (uint8)1;
        }
        if (particle->flags & 1)
        {
            if ((uint32)particle->phase != 6 && (uint32)particle->phase != 5)
            {
                growth = ((random_next() * 4) >> 15) + 12;
                if ((uint32)particle->width < 170)
                    particle->width = (uint16)(particle->width + growth);
                if ((uint32)particle->height < 170)
                    particle->height = (uint16)(particle->height + growth);
            }
        }
    next_particle:
        ++idx;
        ++particle;
    }
    return 1;
}

static void level_update_light_actor(uint32 owner)
{
    uint32 n[2], x, y, z, frame_flags, rot_x, rot_z, ticks, base_height, flicker, rot_y;
    LIGHT_PARTICLES *grp;
    EXPLOSION_PARTICLE *particle;
    uint32 smoke_mode, fire_mode, light_mode, idx, lifetime, camera, light, random, light_radius;
    uint32 angle, c, s;
    sint32 floor, radius, default_height, spread, signed_radius;
    FUNCTION_MARKER(0x8008FDF8, "LEVEL.BIN");
    ACTOR_LIGHT *light_effect = &registered_actor_slot(owner)->light_effect;
    floor = (sint16)level_actor_ground_height(owner, n);
    if (floor != -32767 && (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16) - floor + 550 >= 0)
    {
        frame_flags = registered_actor_slot(owner)->frame_flags;
        registered_actor_slot(owner)->frame_flags = frame_flags | 2;
    }
    SetRotMatrix(&registered_actor_slot(owner)->matrix);
    SetTransMatrix(&registered_actor_slot(owner)->matrix);
    xport_gte_write_data(0, light_effect->center.wrap.x | (uint32)light_effect->center.wrap.y << 16);
    xport_gte_write_data(1, light_effect->center.wrap.z | (uint32)light_effect->center.wrap.w << 16);
    xport_gte_execute(0x480012);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    light_effect->world.wrap.x = (uint16)x;
    light_effect->world.wrap.y = (uint16)y;
    light_effect->world.wrap.z = (uint16)z;
    level_check_anim_conditions(owner);
    level_update_anim_streams(owner);
    if (registered_actor_slot(owner)->properties[2])
    {
        angle = registered_actor_slot(owner)->properties[6] << 8;
        if (angle == 0x1000)
        {
            registered_actor_slot(owner)->properties[6] = 0;
            angle = 0;
        }
        c = rcos((sint32)angle);
        s = rsin((sint32)angle);
        registered_actor_slot(owner)->motion.vel.wrap.y = 0xFED40000;
        rot_x = registered_actor_slot(owner)->properties[7];
        registered_actor_slot(owner)->motion.rot.wrap.x = rot_x + (c << 10);
        rot_z = registered_actor_slot(owner)->properties[8];
        rot_z += s << 10;
        rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
        registered_actor_slot(owner)->motion.rot.wrap.z = rot_z;
        ticks = registered_actor_slot(owner)->properties[6];
        registered_actor_slot(owner)->motion.rot.wrap.y = rot_y + 0xC80000;
        registered_actor_slot(owner)->properties[6] = ticks + 1;
    }
    grp = &light_effect->smoke;
    smoke_mode = registered_actor_slot(owner)->properties[3];
    if (smoke_mode == 1)
    {
        light_effect->smoke_spread.wrap.y = (uint16)2;
        light_effect->smoke_radius = (uint16)210;
        light_effect->smoke_height = (uint16)64;
        light_effect->smoke_finished = (uint16)0;
        light_effect->smoke_spread.wrap.x = (uint16)90;
        light_effect->smoke_spread.wrap.z = (uint16)90;
        grp->count = (uint8)30;
        grp->phase = (uint8)1;
        grp->damping = 0xF0000;
        grp->scale = 0x27FFF;
        grp->acceleration = 0xFFFFE000;
        particle = grp->particles;
        for (idx = 0; idx < 40; ++idx, ++particle)
        {
            level_spawn_light_smoke(particle, owner);
        }
        registered_actor_slot(owner)->properties[3] = 0;
    }
    else if (smoke_mode == 2)
    {
        light_effect->smoke_spread.wrap.x = (uint16)10;
        light_effect->smoke_spread.wrap.z = (uint16)10;
        light_effect->smoke_height = (uint16)32;
        light_effect->smoke_finished = (uint16)0;
        light_effect->smoke_spread.wrap.y = (uint16)30;
        light_effect->smoke_radius = (uint16)0;
        grp->count = (uint8)30;
        grp->phase = (uint8)1;
        grp->damping = 0xF0000;
        grp->scale = 0x27FFF;
        grp->acceleration = 0xFFFFE000;
        registered_actor_slot(owner)->properties[3] = 0;
    }
    if (grp->phase == 2)
        light_effect->smoke_finished = (uint16)1;
    else
        level_update_light_particles(owner, grp);
    grp = &light_effect->fire;
    fire_mode = registered_actor_slot(owner)->properties[5];
    if (fire_mode == 1)
    {
        light_effect->fire_radius = (uint16)250;
        light_effect->repeats = (uint16)6;
        light_effect->fire_finished = (uint16)0;
        light_effect->fire_spread.wrap.x = (uint16)0;
        light_effect->fire_spread.wrap.y = (uint16)0;
        light_effect->fire_spread.wrap.z = (uint16)0;
        light_effect->fire_height = (uint16)40;
        grp->count = (uint8)40;
        light_effect->fire_count = (uint16)40;
        grp->phase = (uint8)1;
        grp->scale = 0x8000;
        grp->damping = 0xF0000;
        grp->acceleration = 0xFFFFFE00;
        particle = grp->particles;
        lifetime = 0;
        for (idx = 0; idx < 40; ++idx, ++particle)
        {
            level_spawn_light_flame(particle, owner, lifetime);
            random = random_next();
            lifetime += (random * 2) >> 15;
        }
        camera = actors.cameras[0];
        registered_actor_slot(owner)->properties[5] = 0;
        level_shake_camera(camera, 125, 30);
        level_set_vibration(0, 0, 250, 30, 1);
    }
    else if (fire_mode == 2)
    {
        light_effect->fire_radius = (uint16)450;
        light_effect->fire_height = (uint16)80;
        light_effect->repeats = (uint16)5;
        light_effect->fire_finished = (uint16)0;
        light_effect->fire_spread.wrap.x = (uint16)0;
        light_effect->fire_spread.wrap.y = (uint16)0;
        light_effect->fire_spread.wrap.z = (uint16)0;
        grp->count = (uint8)40;
        light_effect->fire_count = (uint16)40;
        grp->phase = (uint8)1;
        grp->damping = 0xF0000;
        grp->scale = 0x1818E;
        grp->acceleration = 0xFFFFFE00;
        particle = grp->particles;
        lifetime = 0;
        for (idx = 0; idx < 40; ++idx, ++particle)
        {
            level_spawn_light_flame(particle, owner, lifetime);
            random = random_next();
            lifetime += (random * 2) >> 15;
        }
        camera = actors.cameras[0];
        registered_actor_slot(owner)->properties[5] = 0;
        level_shake_camera(camera, 8, 10);
        level_set_vibration(0, 0, 220, 30, 1);
    }
    if (grp->phase == 2)
        light_effect->fire_finished = (uint16)1;
    else
        level_update_light_particles(owner, grp);
    light_mode = registered_actor_slot(owner)->properties[4];
    if (light_mode == 1 || light_mode == 2)
    {
        light_effect->radius = (uint16)100;
        base_height = light_mode == 1 ? 250 : 750;
        light_effect->height = (uint16)base_height;
        light_effect->base_height = (uint16)base_height;
        light_effect->quad_enabled = (uint16)1;
        light_effect->height_variation = (uint16)(light_mode == 1 ? 25 : 50);
        registered_actor_slot(owner)->properties[4] = 0;
    }
    if (actors.light_allocation)
    {
        actors.light_pos.wrap.x = (uint32)light_effect->world.wrap.x << 16;
        actors.light_pos.wrap.y = (uint32)light_effect->world.wrap.y << 16;
        actors.light_pos.wrap.z = (uint32)light_effect->world.wrap.z << 16;
        if (!(sint16)light_effect->fire_finished)
        {
            flicker = (random_next() * 20) >> 15;
            terrain.light_rgb[0] = (uint8)(flicker + 70);
            terrain.light_rgb[1] = (uint8)(flicker + 30);
            terrain.light_rgb[2] = (uint8)flicker;
            random = random_next();
            light_radius = light_effect->fire_radius * 4 - 50 + ((random * 100) >> 15);
            signed_radius = (sint16)light_radius;
            terrain.radius = (uint16)light_radius;
            light = actors.light_allocation;
            terrain.light_enabled = 0;
            terrain.radius_sq = signed_radius * signed_radius;
            radius = (sint16)light_effect->fire_radius;
            actors.detached_light = 1;
            actors.light = light;
            if (radius > 400)
            {
                camera = actors.cameras[0];
                uint32 shake = registered_actor_slot(camera)->camera.shake;
                if (!shake)
                {
                    level_shake_camera(camera, 8, 10);
                    level_set_vibration(0, 0, 220, 30, 1);
                }
                if (((sint16)light_effect->fire_radius) > 400)
                {
                    camera = actors.cameras[0];
                    uint32 shake = registered_actor_slot(camera)->camera.shake;
                    if (!shake)
                    {
                        level_shake_camera(camera, 8, 10);
                        level_set_vibration(0, 0, 220, 30, 1);
                    }
                }
            }
        }
        else
        {
            if (!(sint16)light_effect->quad_enabled)
                return;
            flicker = (random_next() * 20) >> 15;
            terrain.light_rgb[0] = (uint8)(flicker + 70);
            terrain.light_rgb[1] = (uint8)(flicker + 30);
            terrain.light_rgb[2] = (uint8)flicker;
            light_radius = ((random_next() * 50) >> 15) + 475;
            signed_radius = (sint16)light_radius;
            terrain.radius = (uint16)light_radius;
            light = actors.light_allocation;
            terrain.light_enabled = 0;
            actors.detached_light = 1;
            actors.light = light;
            terrain.radius_sq = signed_radius * signed_radius;
        }
    }
    if ((sint16)light_effect->quad_enabled)
    {
        radius = (sint16)light_effect->height_variation;
        default_height = (sint16)light_effect->base_height;
        spread = -radius;
        if (radius)
        {
            random = random_next();
            radius = (sint16)light_effect->height_variation;
            spread = (((sint32)random * (radius * 2)) >> 15) - radius;
        }
        light_effect->height = (uint16)(default_height + spread);
    }
}

void level_init_muzzle_flash(struct MUZZLE_FLASH *effect, uint32 owner, struct ACTOR_PART *slot, uint32 bone, const struct MUZZLE_OFFSET *offset)
{
    FUNCTION_MARKER(0x8006DCAC, "LEVEL.BIN");
    effect->bone = (uint16)bone;
    effect->life = 0;
    effect->offset = offset ? *offset : (MUZZLE_OFFSET){0};
    effect->owner = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    effect->slot = slot;
    level_init_effect_tex(&effect->tex, 0x3F0, 0x80, 0x1F, 0x1F, 8, 0x3E0, 0xF9, 2, 1);
}

static uint32 effect_actor(const struct MUZZLE_FLASH *effect)
{
    return resolve_actor_handle(effect->owner);
}

void level_draw_muzzle_flash(struct MUZZLE_FLASH *effect)
{
    uint8 color[3];
    SVECTOR point;
    MATRIX matrix;
    uint32 pos[3], origin[3];
    uint32 owner_flags, camera_y, packet_idx, angle, owner, camera, height, *rot, *scale, bone;
    POLY_FT4 *poly;
    sint32 life;
    MATRIX *matrix_ref = NULL;
    FUNCTION_MARKER(0x8006DD54, "LEVEL.BIN");
    life = (sint16)effect->life;
    owner = effect_actor(effect);
    if (life <= 0 || !live_actor(owner) || !(effect->slot ? effect->slot->playback.present : registered_actor_slot(owner)->playback.present))
    {
        effect->life = 0;
        return;
    }
    color[0] = 0xFFFFFF80 - ((uint32)((uint8)effect->life) << 5);
    color[1] = 0xFFFFFF80 - ((uint32)((uint8)effect->life) << 5);
    color[2] = 0xFFFFFF80 - ((uint32)((uint8)effect->life) << 5);
    angle = ((actors.update_stamp & 7) << 9) + (life << 7);
    if (effect->slot)
    {
        level_transform_model_point(effect->slot, effect->bone, &point);
    }
    else if (!aimed_muzzle(owner, 0, &point))
    {
        owner_flags = registered_actor_slot(owner)->flags;
        if (owner_flags & 1)
        {
            camera = actors.cameras[0];
            if (!camera)
            {
                effect->life = 0;
                return;
            }
            origin[0] = registered_actor_slot(camera)->motion.pos.wrap.x;
            height = registered_actor_slot(camera)->camera.eye_height;
            camera_y = registered_actor_slot(camera)->motion.pos.wrap.y;
            origin[1] = camera_y - (height << 16);
            origin[2] = registered_actor_slot(camera)->motion.pos.wrap.z;
            rot = registered_actor_slot(owner)->motion.rot.axis;
            scale = registered_actor_slot(owner)->scale.axis;
            memset(&matrix, 0, sizeof(matrix));
            level_build_scaled_matrix(origin, rot, scale, &matrix);
            matrix_ref = &matrix;
        }
        bone = effect->bone;
        SVECTOR flash_offset = {effect->offset.x, effect->offset.y, effect->offset.z, 0};
        level_model_slot(owner, &registered_actor_slot(owner)->playback, bone, &point, &flash_offset, matrix_ref);
    }
    pos[0] = (uint32)point.vx << 16;
    pos[2] = (uint32)point.vz << 16;
    pos[1] = (uint32)point.vy << 16;
    packet_idx = level_disp.packet_idx;
    if (packet_idx >= 2)
        runtime_error("Muzzle flash buffer", packet_idx);
    poly = &effect->packets[packet_idx];
    level_draw_effect_quad(pos, 0x800, angle, color, &effect->tex, poly, 0, 0, 0, 1);
    if (!level_pause.active)
        --effect->life;
}

void level_trigger_muzzle_flash(struct MUZZLE_FLASH *effect)
{
    FUNCTION_MARKER(0x8006DCA0, "LEVEL.BIN");
    effect->life = 1;
}
