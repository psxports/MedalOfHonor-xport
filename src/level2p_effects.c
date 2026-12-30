#include "hd.h"
#include "hud.h"
#include "level2p_effects.h"

#include <string.h>

#include "actors.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "level2p_contacts.h"
#include "level2p_music.h"
#include "level2p_particles.h"
#include "render.h"
#include "surfaces.h"

static uint32 multiplayer_build_impact_vertices(struct ACTOR_IMPACT *impact, SVECTOR vertices[4]);

uint32 multiplayer_place_impact_mark(struct ACTOR_IMPACT *vector)
{
    uint32 idx;
    IMPACT_MARK *slot;
    FUNCTION_MARKER(0x8004F37C, "LEVEL2P.BIN");
    idx = impact_marks.cursor;
    if (impact_marks.last.vx - 16 < vector->point.vx && vector->point.vx < impact_marks.last.vx + 16)
    {
        if (impact_marks.last.vy - 16 < vector->point.vy && vector->point.vy < impact_marks.last.vy + 16)
        {
            if (impact_marks.last.vz - 16 < vector->point.vz && vector->point.vz < impact_marks.last.vz + 16)
                return 0;
        }
    }
    if (!vector->n.vx && !vector->n.vy && !vector->n.vz)
        return 0;
    ++idx;
    if ((sint32)idx >= 100)
        idx = 0;
    slot = &impact_marks.recs[idx];
    multiplayer_build_impact_vertices(vector, slot->vertices);
    slot->u = 0x3E0;
    slot->v = 0xC0;
    slot->width = 7;
    slot->height = 0x1F;
    slot->clut_x = 0x3E0;
    slot->clut_y = 0xFC;
    impact_marks.cursor = idx;
    slot->flags |= 7;
    impact_marks.last.vx = vector->point.vx;
    impact_marks.last.vy = vector->point.vy;
    impact_marks.last.vz = vector->point.vz;
    impact_marks.last.pad = vector->point.pad;
    return 1;
}

static void multiplayer_fit_impact_xz(uint32 radius_x, uint32 radius_z, struct ACTOR_IMPACT *impact)
{
    sint32 vertex_b_coord, vertex_a_coord, vertex_c_coord, min_x, max_x, min_z, max_z, span_x, span_z;
    uint32 high_x, low_x, high_z, low_z, radius, adjusted_z, adjusted_x;
    FUNCTION_MARKER(0x8004EBE8, "LEVEL2P.BIN");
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

static void multiplayer_fit_impact_zy(uint32 radius_z, uint32 radius_y, struct ACTOR_IMPACT *impact)
{
    sint32 vertex_b_coord, vertex_a_coord, vertex_c_coord, min_y, max_y, min_z, max_z, span_y, span_z;
    uint32 high_z, low_z, high_y, low_y, radius, adjusted_y, adjusted_z;
    FUNCTION_MARKER(0x8004ED84, "LEVEL2P.BIN");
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

static void multiplayer_fit_impact_xy(uint32 radius_x, uint32 radius_y, struct ACTOR_IMPACT *impact)
{
    sint32 vertex_b_coord, vertex_a_coord, vertex_c_coord, min_x, max_x, min_y, max_y, span_x, span_y;
    uint32 high_x, low_x, high_y, low_y, radius, adjusted_y, adjusted_x;
    FUNCTION_MARKER(0x8004EF20, "LEVEL2P.BIN");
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

static uint32 multiplayer_build_impact_vertices(struct ACTOR_IMPACT *impact, SVECTOR vertices[4])
{
    SVECTOR angles = {0};
    VECTOR translation = {0};
    MATRIX matrix = {0};
    PsxGteContext gte_ctx;
    uint32 radius, negative_radius, len, sq_x, sq_z, idx;
    SVECTOR *vertex;
    uint32 vertex_x, vertex_y, vertex_z;
    sint32 x, y, z;
    FUNCTION_MARKER(0x8004F0BC, "LEVEL2P.BIN");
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
        multiplayer_fit_impact_xz(radius, radius, impact);
    else if (z < x)
        multiplayer_fit_impact_zy(radius, radius, impact);
    else
        multiplayer_fit_impact_xy(radius, radius, impact);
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

static void multiplayer_initialize_impact_packet(POLY_FT4 *packet, uint32 u, uint32 v, uint32 width, uint32 height, uint32 clut_x, uint32 clut_y)
{
    uint32 left, right;
    uint16 page, clut;
    FUNCTION_MARKER(0x8008A560, "LEVEL2P.BIN");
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

void multiplayer_draw_impact_marks(void)
{
    IMPACT_MARK *mark;
    POLY_FT4 *packet;
    uint32 proj[3];
    uint32 packet_idx, *ordering_table, width, height, idx, flags, bit, i, depth;
    uint32 clip_a, clip_b, clip_c;
    sint32 depth_a, depth_b, depth_c, minimum, maximum, x1, y1, x2, y2;
    FUNCTION_MARKER(0x8008A62C, "LEVEL2P.BIN");
    packet_idx = level_disp.packet_idx;
    ordering_table = level_disp.ordering;
    width = level_disp.clip_width;
    height = level_disp.clip_height;
    for (idx = 0; idx < 100; ++idx)
    {
        mark = &impact_marks.recs[idx];
        flags = mark->flags;
        if (!(flags & 1))
            continue;
        for (i = 0; i < 3; ++i)
        {
            const SVECTOR *point = &mark->vertices[i];
            xport_gte_write_data(i * 2, (uint16)point->vx | (uint32)(uint16)point->vy << 16);
            xport_gte_write_data(i * 2 + 1, (uint16)point->vz);
        }
        xport_gte_execute(0x280030);
        packet = &impact_marks.packets[idx][packet_idx];
        bit = packet_idx ? 4 : 2;
        if (flags & bit)
        {
            multiplayer_initialize_impact_packet(packet, mark->u, mark->v, mark->width, mark->height, mark->clut_x, mark->clut_y);
            mark->flags &= ~bit;
        }
        if (xport_hd)
        {
            /* the HD projection clips all four world vertices against the actual viewport */
            setXY4(packet, 0, 0, 1, 0, 0, 1, 1, 1);
            hd_mark(packet, mark->vertices);
            AddPrim(ordering_table + 1, packet);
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
        depth_a = xport_gte_read_data(17);
        depth_b = xport_gte_read_data(18);
        depth_c = xport_gte_read_data(19);
        minimum = depth_a < depth_b ? depth_a : depth_b;
        if (depth_c < minimum)
            minimum = depth_c;
        maximum = depth_a < depth_b ? depth_b : depth_a;
        if (maximum < depth_c)
            maximum = depth_c;
        depth = (sint32)((uint32)maximum * 3 + (uint32)minimum) >> 4;
        if ((sint32)depth < 16)
        {
            depth_a = xport_gte_read_data(17);
            depth_b = xport_gte_read_data(18);
            depth_c = xport_gte_read_data(19);
            maximum = depth_a < depth_b ? depth_b : depth_a;
            if (maximum < depth_c)
                maximum = depth_c;
            if (maximum < 10)
                continue;
        }
        if (depth >> 2 >= 0x200)
            continue;
        x1 = (sint16)proj[1];
        y1 = (sint16)(proj[1] >> 16);
        x2 = (sint16)proj[2];
        y2 = (sint16)(proj[2] >> 16);
        clip_a = effect_clip_code((sint32)((sint16)proj[0]), (sint32)((sint16)(proj[0] >> 16)), (sint32)width, (sint32)height);
        if (clip_a)
        {
            clip_b = effect_clip_code(x1, y1, (sint32)width, (sint32)height);
            if (clip_b)
            {
                clip_c = effect_clip_code(x2, y2, (sint32)width, (sint32)height);
                if (clip_c && clip_a & clip_b & clip_c)
                    continue;
            }
        }
        const SVECTOR *corner_d = &mark->vertices[3];
        xport_gte_write_data(0, (uint16)corner_d->vx | (uint32)(uint16)corner_d->vy << 16);
        xport_gte_write_data(1, (uint16)corner_d->vz);
        xport_gte_execute(0x180001);
        depth -= 35;
        if ((sint32)depth < 0)
            depth = 35;
        uint32 corner_d_xy = xport_gte_read_data(14);
        setXY4(packet, proj[0], proj[0] >> 16, proj[1], proj[1] >> 16, proj[2], proj[2] >> 16, corner_d_xy, corner_d_xy >> 16);
        AddPrim(ordering_table + (depth >> 2), packet);
    }
}

void multiplayer_clear_impact_marks(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8005D45C, "LEVEL2P.BIN");
    impact_marks.cursor = 0xFFFFFFFF;
    for (idx = 100; idx; --idx)
    {
        impact_marks.recs[idx - 1].flags = 0;
    }
}

void multiplayer_play_impact_sparks(uint32 owner)
{
    uint8 start_color[3] = {0xF0, 0x48, 0}, end_color[3] = {0x40, 0x10, 0};
    sint32 sample;
    FUNCTION_MARKER(0x800434E8, "LEVEL2P.BIN");
    sample = (sint32)(random_next() * 7) >> 15;
    multiplayer_play_voice(0, sample, owner, 0x30000, 0, 0x10000, 0x7FFF, 0, 0, 3, 0);
    multiplayer_emit_fixed_particles(registered_actor_slot(owner)->motion.pos.axis, &registered_actor_slot(owner)->contact_n, 0xC00, start_color, end_color);
}

uint32 effect_clip_code(sint32 x, sint32 y, sint32 width, sint32 height)
{
    uint32 code = x < 0 ? 1 : (x >= width ? 2 : 0);
    if (y < 0)
        code += 4;
    else if (y >= height)
        code += 8;
    return code;
}

void multiplayer_init_effect_tex(struct EFFECT_TEXTURE *tex, uint32 x, uint32 y, uint32 width, uint32 height, uint32 stride, uint32 clut_x, uint32 clut_y, uint32 blend, uint32 frames)
{
    FUNCTION_MARKER(0x8006921C, "LEVEL2P.BIN");
    *tex = (EFFECT_TEXTURE){0, (uint16)width, (uint16)height, (uint16)x, (uint16)y, (uint16)stride, (uint16)clut_x, (uint16)clut_y, (uint16)width, (uint16)height, (uint8)blend, (uint8)frames, 0, 0};
}

uint32 multiplayer_draw_effect_quad(const uint32 *pos, uint32 scale, uint32 angle, const uint8 *color, struct EFFECT_TEXTURE *tex, POLY_FT4 *poly, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    FUNCTION_MARKER(0x80069270, "LEVEL2P.BIN");
    return draw_billboard_quad(1, pos, scale, angle, color, tex, poly, period, depth_bias, vertical_scale, centered);
}

void multiplayer_init_muzzle_flash(struct MUZZLE_FLASH *effect, uint32 owner, struct ACTOR_PART *slot, uint32 bone, const struct MUZZLE_OFFSET *offset)
{
    FUNCTION_MARKER(0x80068E64, "LEVEL2P.BIN");
    effect->bone = (uint16)bone;
    effect->life = 0;
    effect->offset = *offset;
    effect->owner = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    effect->slot = slot;
    multiplayer_init_effect_tex(&effect->tex, 0x3F0, 0x80, 0x1F, 0x1F, 8, 0x3E0, 0xF9, 2, 1);
}

static uint32 effect_owner(const struct MUZZLE_FLASH *effect)
{
    return resolve_actor_handle(effect->owner);
}

void multiplayer_draw_muzzle_flash(struct MUZZLE_FLASH *effect)
{
    uint8 color[3];
    SVECTOR point;
    MATRIX matrix;
    uint32 pos[3], origin[3];
    uint32 owner_flags, camera_y, packet_idx, angle, owner, camera, height, *rot, *scale, bone;
    POLY_FT4 *poly;
    uint32 handle;
    sint32 life;
    MATRIX *matrix_ref = NULL;
    FUNCTION_MARKER(0x80068F0C, "LEVEL2P.BIN");
    life = (sint16)effect->life;
    owner = effect_owner(effect);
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
        multiplayer_transform_model_point(effect->slot, effect->bone, &point);
    }
    else if (!aimed_muzzle(owner, 1, &point))
    {
        owner_flags = registered_actor_slot(owner)->flags;
        if (owner_flags & 1)
        {
            handle = registered_actor_slot(owner)->view_handle;
            camera = resolve_actor_handle(handle);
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
            multiplayer_build_scaled_matrix(origin, rot, scale, &matrix);
            matrix_ref = &matrix;
        }
        bone = effect->bone;
        SVECTOR flash_offset = {effect->offset.x, effect->offset.y, effect->offset.z, 0};
        multiplayer_model_slot(owner, &registered_actor_slot(owner)->playback, bone, &point, &flash_offset, matrix_ref);
    }
    pos[0] = (uint32)point.vx << 16;
    pos[2] = (uint32)point.vz << 16;
    pos[1] = (uint32)point.vy << 16;
    packet_idx = level_disp.packet_idx;
    if (packet_idx >= 2)
        runtime_error("Muzzle flash buffer", packet_idx);
    poly = &effect->packets[packet_idx];
    multiplayer_draw_effect_quad(pos, 0x800, angle, color, &effect->tex, poly, 0, 0, 0, 1);
    if (!level_pause.active)
        --effect->life;
}

void multiplayer_trigger_muzzle_flash(struct MUZZLE_FLASH *effect)
{
    FUNCTION_MARKER(0x80068E58, "LEVEL2P.BIN");
    effect->life = 1;
}
