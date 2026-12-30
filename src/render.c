#include "render.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

#include "actors.h"
#include "diagnostics.h"
#include "game_main.h"
#include "graphics.h"
#include "heap.h"
#include "level2p_contacts.h"
#include "level2p_display.h"
#include "level2p_models.h"
#include "level_contacts.h"
#include "level_display.h"
#include "level_models.h"
#include "models.h"
#include "shell_session.h"
#include "surfaces.h"
#include "terrain.h"

static void tim_upload_payload(const uint8 *tim_stream, uint32 readable_bytes, PSX_RECT *rect, const uint8 *pix, uint16 *atlas);

uint32 model_sort_word;
uint32 cached_model_depths;

MODEL_ORDERING player_ordering[4];

LEVEL_SKY level_sky;

LEVEL_DISPLAY level_disp;

LEVEL_PACKETS level_packets;

sint32 model_depth_scale(const SCENE_MATERIAL *material)
{
    const sint16 *scale = material->depth_scale;
    sint32 maximum = scale[1] < scale[2] ? scale[2] : scale[1];
    return scale[0] >= maximum ? scale[0] : maximum;
}

uint32 model_depth_range(const MODEL_INSTANCE *playback, sint32 *depth_out, uint32 direct, uint32 multiplayer)
{
    uint32 saved_transform[8];
    uint32 owner, rotated = 0, idx;
    uint32 saved_control, saved_control_hi, restored_control, depth;
    const SCENE_MATERIAL *material = playback->material;
    sint32 level;
    if (direct)
    {
        *depth_out = 0;
        return 0;
    }
    owner = resolve_actor_handle(playback->owner_handle);
    if (owner)
    {
        const MODEL_INSTANCE *parent_playback = playback->parent;
        if (!parent_playback || !parent_playback->present)
        {
            owner = resolve_actor_handle(playback->owner_handle);
            parent_playback = &registered_actor_slot(owner)->playback;
        }
        if (parent_playback->clips)
            level_scene.depth_parent = parent_playback;
        else
        {
            material = parent_playback->material;
            rotated = 1;
        }
    }
    level = model_depth_scale(material) - 2;
    if (level < 0)
        level = 0;
    if (rotated)
    {
        for (idx = 0; idx < 8; idx += 2)
        {
            saved_control = xport_gte_read_control(idx);
            saved_control_hi = xport_gte_read_control(idx + 1);
            saved_transform[idx] = saved_control;
            saved_transform[idx + 1] = saved_control_hi;
        }
        owner = resolve_actor_handle(playback->owner_handle);
        if (multiplayer)
            multiplayer_install_actor_matrix(owner);
        else
            level_install_actor_matrix(owner);
    }
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    depth = xport_gte_read_data(19);
    if (rotated)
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
    depth -= 1u << ((uint32)level + 9 & 31);
    *depth_out = depth;
    if ((sint32)depth < 0)
        *depth_out = 0;
    return level;
}

static void model_store_proj(MODEL_VERTEX *point)
{
    if ((xport_gte_read_flag() & 0x80020000) == 0x80000000)
        point->z = 0xFFFF;
    else
    {
        point->xy = xport_gte_read_data(14);
        point->z = (uint16)xport_gte_read_data(19);
    }
}

static void model_depth_bounds(const MODEL_VERTEX *point, uint32 *minimum, uint32 *maximum)
{
    sint32 depth = (sint16)point->z;
    uint32 bits = point->z;
    if (depth != -1)
    {
        if (depth < (sint16)*minimum)
            *minimum = bits;
        if ((sint16)*maximum < depth)
            *maximum = bits;
    }
}

uint32 emit_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering, uint32 direct, uint32 multiplayer, uint32 tinted)
{
    uint32 saved_transform[8];
    uint32 limit, packet, vertex_table, count, code, kind;
    uint32 control, even, odd, grp, poly_tag, xy_b, depth_b, bucket_tag, xy_c, depth_c, offset_a, offset_b, offset_c, xy_a, poly_link;
    MODEL_WORK work = {0};
    MODEL_VERTEX *prev, *vertex, *vertex_a, *vertex_b, *vertex_c;
    uint32 i, minimum = 32767, maximum = 0xFFFF8000, shift, bucket_min = 1;
    uint32 related, bucket, color_a, color_b, color_c, emitted = 0, depth_flags;
    uint32 factor, products[9];
    sint32 depth;
    if (!playback->cur_pose)
        return 0;
    kind = level_disp.packet_idx;
    const MESH_POLYGONS *polygons = playback->mesh_polygons;
    const MESH_VERTICES *vertex_data = playback->mesh_vertices;
    packet = multiplayer ? multiplayer_packet_cursor(kind, &limit) : level_packet_cursor(kind, &limit);
    count = polygons->count;
    limit -= 40;
    vertex_table = packet + count * 40;
    if (vertex_table > limit)
        return 0;
    code = playback->blend ? 0x36 : 0x34;
    if (vertex_table + vertex_data->count * 16 > limit)
        return 0;
    for (control = 0; control < 8; control += 2)
    {
        even = xport_gte_read_control(control);
        odd = xport_gte_read_control(control + 1);
        saved_transform[control] = even;
        saved_transform[control + 1] = odd;
    }
    if (multiplayer)
        multiplayer_transform_skeleton(playback, &work);
    else
        level_transform_skeleton(playback, &work);
    odd = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, odd);
    for (control = 2; control < 8; control += 2)
    {
        odd = saved_transform[control + 1];
        xport_gte_write_control(control, saved_transform[control]);
        xport_gte_write_control(control + 1, odd);
    }
    if (work.count < 2 || work.grps[0] != work.vertices)
        XPORT_TODO;
    prev = work.vertices;
    xport_gte_write_data(0, prev->xy);
    xport_gte_write_data(1, prev->z);
    xport_gte_execute(0x180001);
    model_store_proj(prev);
    vertex = prev + 1;
    xport_gte_write_data(0, vertex->xy);
    xport_gte_write_data(1, vertex->z);
    xport_gte_execute(0x180001);
    i = 1;
    while ((sint32)i < (sint32)(work.count - 1))
    {
        model_depth_bounds(prev, &minimum, &maximum);
        model_store_proj(vertex);
        prev = vertex;
        ++vertex;
        xport_gte_write_data(0, vertex->xy);
        xport_gte_write_data(1, vertex->z);
        xport_gte_execute(0x180001);
        i++;
    }
    model_depth_bounds(prev, &minimum, &maximum);
    model_store_proj(vertex);
    model_depth_bounds(vertex, &minimum, &maximum);
    shift = 4;
    if (!direct)
    {
        bucket_min = 2;
        shift = (((sint16)maximum) - ((sint16)minimum)) >> 9;
    }
    related = resolve_actor_handle(playback->owner_handle);
    for (i = 0; (sint32)i < (sint32)count; ++i)
    {
        const MESH_FACE *face = &polygons->faces[i];
        grp = face->grp[0];
        offset_a = face->offset[0];
        if (grp >= 32 || offset_a >= work.sizes[grp])
            XPORT_TODO;
        vertex_a = &work.grps[grp][offset_a];
        grp = face->grp[1];
        offset_b = face->offset[1];
        if (grp >= 32 || offset_b >= work.sizes[grp])
            XPORT_TODO;
        vertex_b = &work.grps[grp][offset_b];
        grp = face->grp[2];
        offset_c = face->offset[2];
        if (grp >= 32 || offset_c >= work.sizes[grp])
            XPORT_TODO;
        vertex_c = &work.grps[grp][offset_c];
        if ((sint16)vertex_a->z < 0 || (sint16)vertex_b->z < 0 || (sint16)vertex_c->z < 0)
            continue;
        xy_b = vertex_b->xy;
        xy_c = vertex_c->xy;
        xport_gte_write_data(12, vertex_a->xy);
        xport_gte_write_data(14, xy_c);
        xport_gte_write_data(13, xy_b);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) <= 0)
            continue;
        depth_b = vertex_b->z;
        depth_c = vertex_c->z;
        xport_gte_write_data(17, vertex_a->z);
        xport_gte_write_data(18, depth_b);
        xport_gte_write_data(19, depth_c);
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7) << 2;
        if (!direct)
        {
            if (depth < (sint16)minimum)
                depth = (sint16)minimum;
            depth = (uint32)depth - (uint32)(sint32)(sint16)minimum;
        }
        bucket = depth >> (shift & 31);
        color_a = face->color[0];
        color_b = face->color[1];
        color_c = face->color[2];
        xy_a = vertex_a->xy;
        factor = tinted ? playback->tint : 128;
        depth = level_scene.lighting.fog_depth;
        POLY_GT3 *poly = packet_span(packet, sizeof(*poly));
        poly->p[0].xy.xy = xy_a;
        poly->p[1].xy.xy = vertex_b->xy;
        poly->p[2].xy.xy = vertex_c->xy;
        if (!depth)
        {
            poly->p[0].rgbc.rgbc = face->color[0];
            poly->p[1].rgbc.rgbc = face->color[1];
            poly->p[2].rgbc.rgbc = face->color[2];
        }
        else
        {
            xport_gte_write_data(20, color_a);
            xport_gte_write_data(21, color_b);
            xport_gte_write_data(22, color_c);
            xport_gte_write_data(6, color_c);
            xport_gte_execute(0xF8002A);
            poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
            poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
            poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
        }
        setlen(poly, 9);
        poly->p[0].rgbc.code = ((uint8)code);
        poly->p[0].uv_attr = face->uv_attr[0];
        poly->p[1].uv_attr = face->uv_attr[1];
        poly->p[2].uv.uv = face->uv;
        if (factor != 128)
        {
            products[0] = poly->p[0].rgbc.r * factor;
            products[1] = poly->p[0].rgbc.g * factor;
            products[2] = poly->p[0].rgbc.b * factor;
            products[3] = poly->p[1].rgbc.r * factor;
            products[4] = poly->p[1].rgbc.g * factor;
            products[5] = poly->p[1].rgbc.b * factor;
            products[6] = poly->p[2].rgbc.r * factor;
            products[7] = poly->p[2].rgbc.g * factor;
            poly->p[0].rgbc.r = ((uint8)(products[0] >> 7));
            poly->p[0].rgbc.g = ((uint8)(products[1] >> 7));
            products[8] = poly->p[2].rgbc.b * factor;
            poly->p[1].rgbc.r = ((uint8)(products[3] >> 7));
            poly->p[0].rgbc.b = ((uint8)(products[2] >> 7));
            poly->p[1].rgbc.g = ((uint8)(products[4] >> 7));
            poly->p[1].rgbc.b = ((uint8)(products[5] >> 7));
            poly->p[2].rgbc.r = ((uint8)(products[6] >> 7));
            poly->p[2].rgbc.g = ((uint8)(products[7] >> 7));
            poly->p[2].rgbc.b = ((uint8)(products[8] >> 7));
        }
        if (related)
            bucket -= 15;
        if ((sint32)bucket < (sint32)bucket_min)
            bucket = bucket_min;
        if ((sint32)bucket >= 512)
            bucket = 511;
        emitted++;
        uint32 *ot_bucket = ordering + bucket;
        poly_tag = poly->tag;
        bucket_tag = *ot_bucket;
        poly->tag = poly_tag & 0xFF000000 | bucket_tag & 0xFFFFFF;
        poly_link = gpu_packet_link((uintptr)poly);
        bucket_tag = *ot_bucket;
        packet += 40;
        *ot_bucket = bucket_tag & 0xFF000000 | poly_link;
    }
    depth_flags = playback->max_depth_flags;
    model_sort_word = minimum | maximum << 16;
    playback->min_depth = (sint16)minimum;
    playback->depth_shift = shift;
    playback->max_depth_flags = (uint16)(depth_flags & 0x8000 | maximum);
    if (multiplayer)
        multiplayer_commit_packets(packet);
    else
        level_commit_packets(packet);
    return (sint32)emitted > 0;
}

static void attached_scale_color(POLY_GT3 *poly, uint32 factor, uint32 blend_mode)
{
    uint32 products[9], blend;
    products[0] = poly->p[0].rgbc.r * factor;
    products[1] = poly->p[0].rgbc.g * factor;
    products[2] = poly->p[0].rgbc.b * factor;
    products[3] = poly->p[1].rgbc.r * factor;
    products[4] = poly->p[1].rgbc.g * factor;
    products[5] = poly->p[1].rgbc.b * factor;
    products[6] = poly->p[2].rgbc.r * factor;
    products[7] = poly->p[2].rgbc.g * factor;
    poly->p[0].rgbc.r = ((uint8)(products[0] >> 7));
    poly->p[0].rgbc.g = ((uint8)(products[1] >> 7));
    products[8] = poly->p[2].rgbc.b * factor;
    poly->p[1].rgbc.r = ((uint8)(products[3] >> 7));
    poly->p[1].rgbc.g = ((uint8)(products[4] >> 7));
    poly->p[1].rgbc.b = ((uint8)(products[5] >> 7));
    poly->p[2].rgbc.r = ((uint8)(products[6] >> 7));
    poly->p[0].rgbc.b = ((uint8)(products[2] >> 7));
    poly->p[2].rgbc.g = ((uint8)(products[7] >> 7));
    blend = poly->p[1].attr;
    poly->p[2].rgbc.b = ((uint8)(products[8] >> 7));
    poly->p[1].attr = ((uint16)(blend & 0xFF9F | (blend_mode & 3) << 5));
}

static void attached_link(POLY_GT3 *poly, uint32 *ordering, uint32 bucket)
{
    uint32 table_word;
    poly->tag = poly->tag & 0xFF000000 | ordering[bucket] & 0xFFFFFF;
    table_word = ordering[bucket];
    ordering[bucket] = table_word & 0xFF000000 | gpu_packet_link((uintptr)poly);
}

uint32 emit_attached_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth, uint32 multiplayer)
{
    uint32 sort_depth, proj_flags, indexed_colors, vertex_rgb[3];
    uint32 factor, code, packet, limit;
    uint32 uv_c, xy_a, xy_b, xy_c, uv_b, color_indices, light_color, color_b, uv_a, max_depth, color, color_c, mask, color_idx, i;
    uint32 count, emitted = 0;
    sint32 fog, minimum, proj, bucket;
    fog = level_scene.lighting.fog_depth;
    const MODEL_INSTANCE *parent_playback = playback->parent;
    const uint32 *colors = playback->material->colors;
    if (!parent_playback || !parent_playback->present)
    {
        uint32 owner = resolve_actor_handle(playback->owner_handle);
        if (!owner)
            return 0;
        parent_playback = &registered_actor_slot(owner)->playback;
    }
    minimum = parent_playback->min_depth;
    code = playback->blend ? 0x36 : 0x34;
    factor = playback->tint;
    packet = multiplayer ? multiplayer_packet_cursor(packet_idx, &limit) : level_packet_cursor(packet_idx, &limit);
    limit -= 40;
    indexed_colors = level_scene.lighting.count != 0;
    const MODEL_FACE_LIST *faces = playback->material->faces[pass];
    const MODEL_FACE *cursor = faces->faces;
    count = faces->count;
    load_triangle_vertices(playback->material, cursor->indices);
    for (;;)
    {
        if ((sint32)count < 1 || packet >= limit)
            break;
        xport_gte_execute(0x280030);
        POLY_GT3 *poly = packet_span(packet, sizeof(*poly));
        setlen(poly, 9);
        const MODEL_FACE *face = cursor;
        uv_a = face->uv_attr[0];
        uv_b = face->uv_attr[1];
        uv_c = face->uv_attr[2];
        ++cursor;
        count--;
        poly->p[0].uv_attr = uv_a;
        poly->p[1].uv_attr = uv_b;
        poly->p[2].uv_attr = uv_c;
        proj_flags = xport_gte_read_flag();
        xport_gte_execute(0x1400006);
        if ((sint32)count > 0)
            load_triangle_vertices(playback->material, cursor->indices);
        if ((proj_flags & 0x80020000) == 0x80000000)
            continue;
        if ((sint32)xport_gte_read_data(24) <= 0)
            continue;
        max_depth = parent_playback->max_depth_flags & 0x7FFF;
        xy_a = xport_gte_read_data(12);
        xy_b = xport_gte_read_data(13);
        xy_c = xport_gte_read_data(14);
        xport_gte_execute(0x158002D);
        proj = xport_gte_read_data(7) << 2;
        if (proj < minimum)
            proj = minimum;
        color_indices = face->indices;
        color_b = colors[color_indices >> 10 & 1023];
        vertex_rgb[2] = colors[color_indices >> 20 & 1023];
        vertex_rgb[0] = colors[color_indices & 1023];
        vertex_rgb[1] = color_b;
        bucket = (uint32)((sint32)((uint32)proj - (uint32)minimum) >> ((uint32)((sint32)(max_depth - minimum) >> 9) & 31)) - 15;
        sort_depth = bucket;
        if (bucket <= 0)
            sort_depth = 1;
        if ((sint32)sort_depth >= 512)
            sort_depth = 511;
        if (!pass && indexed_colors)
        {
            mask = 0xFFFFFF;
            for (i = 0; i < 3; i++)
            {
                color = vertex_rgb[i];
                color_idx = color & mask;
                if (color_idx < 40)
                {
                    light_color = level_scene.lighting.colors[color_idx].color;
                    vertex_rgb[i] = color & 0xFF000000 | light_color & mask;
                }
            }
            if (!fog)
            {
                poly->p[0].rgbc.rgbc = vertex_rgb[0];
                poly->p[1].rgbc.rgbc = vertex_rgb[1];
                color_c = vertex_rgb[2];
                poly->p[0].rgbc.code = ((uint8)code);
                poly->p[2].rgbc.rgbc = color_c;
            }
        }
        /* without fog or remapping the packet retains its previous colors and code */
        if (fog)
        {
            xport_gte_write_data(20, vertex_rgb[0]);
            xport_gte_write_data(21, vertex_rgb[1]);
            xport_gte_write_data(22, vertex_rgb[2]);
            xport_gte_write_data(6, vertex_rgb[2]);
            xport_gte_execute(0xF8002A);
            poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
            poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
            poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
            poly->p[0].rgbc.code = ((uint8)code);
            if (factor != 128)
                attached_scale_color(poly, factor, playback->blend);
            emitted++;
            attached_link(poly, ordering, sort_depth);
        }
        else
        {
            attached_link(poly, ordering, sort_depth);
            if (factor != 128)
                attached_scale_color(poly, factor, playback->blend);
            emitted++;
        }
        packet += 40;
        poly->p[0].xy.xy = xy_a;
        poly->p[1].xy.xy = xy_b;
        poly->p[2].xy.xy = xy_c;
    }
    if (depth)
        *depth = minimum;
    if (multiplayer)
        multiplayer_commit_packets(packet);
    else
        level_commit_packets(packet);
    return (sint32)emitted > 0;
}

uint32 emit_model_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth, uint32 direct, uint32 multiplayer)
{
    uint32 sort_depth, proj_flags, indexed_colors, vertex_rgb[3];
    uint32 code, depth_scale, uv_a, parent_actor, color, limit, packet, shift, color_a;
    uint32 owner_handle, related, count, uv_b, light_color, uv_c, color_b, proj, depth_offset, bucket, color_c, mask, color_idx, i, *ot_bucket;
    uint32 emitted = 0;
    sint32 fog, minimum;
    fog = level_scene.lighting.fog_depth;
    const uint32 *colors = playback->material->colors;
    code = playback->blend ? 0x36 : 0x34;
    xport_gte_write_data(6, code << 24);
    indexed_colors = level_scene.lighting.count != 0;
    packet = multiplayer ? multiplayer_packet_cursor(packet_idx, &limit) : level_packet_cursor(packet_idx, &limit);
    limit -= 40;
    depth_scale = multiplayer ? multiplayer_model_depth_range(playback, &minimum, direct) : level_model_depth_range(playback, &minimum, direct);
    shift = direct ? 4 : depth_scale + 1;
    const MODEL_FACE_LIST *faces = playback->material->faces[pass];
    const MODEL_FACE *cursor = faces->faces;
    count = faces->count;
    load_triangle_vertices(playback->material, cursor->indices);
    owner_handle = playback->owner_handle;
    related = resolve_actor_handle(owner_handle);
    while ((sint32)count > 0 && packet < limit)
    {
        xport_gte_execute(0x280030);
        uv_a = cursor->uv_attr[0];
        uv_b = cursor->uv_attr[1];
        uv_c = cursor->uv_attr[2];
        POLY_GT3 *poly = packet_span(packet, sizeof(*poly));
        poly->p[0].uv_attr = uv_a;
        poly->p[1].uv_attr = uv_b;
        poly->p[2].uv_attr = uv_c;
        proj_flags = xport_gte_read_flag();
        xport_gte_execute(0x1400006);
        if (count > 1)
            load_triangle_vertices(playback->material, cursor[1].indices);
        if (proj_flags & 0x7FFD8000 || (sint32)xport_gte_read_data(24) <= 0)
            goto next_triangle;
        xport_gte_execute(0x158002D);
        proj = xport_gte_read_data(7) << 2;
        const MODEL_INSTANCE *parent_playback = playback->parent;
        if (related && (!parent_playback || !parent_playback->present))
        {
            owner_handle = playback->owner_handle;
            parent_actor = resolve_actor_handle(owner_handle);
            parent_playback = parent_actor ? &registered_actor_slot(parent_actor)->playback : NULL;
        }
        if (related && parent_playback && parent_playback->clips)
        {
            depth_offset = proj - parent_playback->min_depth;
            sort_depth = depth_offset;
            if ((sint32)depth_offset < 0)
                bucket = 0;
            else
                bucket = (sint32)depth_offset >> (parent_playback->depth_shift & 31);
        }
        else
            bucket = (proj - minimum) >> (shift & 31);
        sort_depth = bucket;
        bucket = sort_depth;
        if ((sint32)bucket < 0)
            goto next_triangle;
        if ((sint32)bucket >= 512)
            sort_depth = 509;
        poly->p[0].xy.xy = xport_gte_read_data(12);
        poly->p[1].xy.xy = xport_gte_read_data(13);
        poly->p[2].xy.xy = xport_gte_read_data(14);
        color_a = colors[cursor->indices & 1023];
        color_b = colors[cursor->indices >> 10 & 1023];
        color_c = colors[cursor->indices >> 20 & 1023];
        vertex_rgb[0] = color_a;
        vertex_rgb[1] = color_b;
        vertex_rgb[2] = color_c;
        if (!pass && indexed_colors)
        {
            mask = 0xFFFFFF;
            for (i = 0; i < 3; i++)
            {
                color = i ? vertex_rgb[i] : color_a;
                color_idx = color & mask;
                if (color_idx < 40)
                {
                    light_color = level_scene.lighting.colors[color_idx].color;
                    vertex_rgb[i] = color & 0xFF000000 | light_color & mask;
                }
            }
        }
        if (related)
        {
            bucket = sort_depth - 15;
            sort_depth = bucket;
            if ((sint32)bucket <= 0)
                sort_depth = 1;
        }
        if (fog)
        {
            xport_gte_write_data(20, vertex_rgb[0]);
            xport_gte_write_data(21, vertex_rgb[1]);
            xport_gte_write_data(22, vertex_rgb[2]);
            xport_gte_write_data(6, vertex_rgb[2]);
            xport_gte_execute(0xF8002A);
            emitted++;
            ot_bucket = ordering + sort_depth;
            poly->tag = *ot_bucket | 0x9000000;
            *ot_bucket = gpu_packet_link((uintptr)poly);
            poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
            poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
            poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
            poly->p[0].rgbc.code = ((uint8)code);
        }
        else
        {
            emitted++;
            color_a = vertex_rgb[0];
            color_b = vertex_rgb[1];
            color_c = vertex_rgb[2];
            poly->p[0].rgbc.rgbc = color_a;
            poly->p[1].rgbc.rgbc = color_b;
            poly->p[2].rgbc.rgbc = color_c;
            poly->p[0].rgbc.code = ((uint8)code);
            ot_bucket = ordering + sort_depth;
            poly->tag = *ot_bucket | 0x9000000;
            *ot_bucket = gpu_packet_link((uintptr)poly);
        }
        packet += 40;
    next_triangle:
        count--;
        ++cursor;
    }
    if (depth)
        *depth = minimum;
    if (multiplayer)
        multiplayer_commit_packets(packet);
    else
        level_commit_packets(packet);
    return (sint32)emitted > 0;
}

void advance_scene_colors(void)
{
    uint32 row;
    for (row = 0; row < level_scene.lighting.count; ++row)
    {
        SCENE_COLOR *color = &level_scene.lighting.colors[row];
        if (!color->count)
            continue;
        --color->remaining;
        if ((sint32)color->remaining <= 0)
        {
            if (++color->frame >= color->count)
                color->frame = 0;
            color->color = color->frames[color->frame];
            color->remaining = color->color >> 24;
        }
    }
}

void prepare_sky_bands(void)
{
    uint32 grp, idx;
    sint32 y;
    level_sky.r = level_scene.lighting.sky_r;
    level_sky.g = level_scene.lighting.sky_g;
    level_sky.b = level_scene.lighting.sky_b;
    level_sky.half_r = level_sky.r >> 1;
    level_sky.half_g = level_sky.g >> 1;
    level_sky.half_b = level_sky.b >> 1;
    for (grp = 0; grp < 2; ++grp)
    {
        for (idx = 0, y = 210; idx < 8; ++idx, y -= 30)
        {
            POLY_G4 *poly = &level_sky.bands[grp][idx];
            setPolyG4(poly);
            poly->p[0].xy.x = poly->p[2].xy.x = 0;
            poly->p[1].xy.x = poly->p[3].xy.x = 512;
            poly->p[0].xy.y = poly->p[1].xy.y = (sint16)y;
            poly->p[2].xy.y = poly->p[3].xy.y = (sint16)(y + 30);
        }
    }
}

static uint8 star_color_component(uint32 offset, uint32 split)
{
    static const uint8 pal[24] = {128, 128, 128, 240, 96, 64, 128, 128, 32, 240, 64, 64, 96, 96, 240, 255, 255, 255, 255, 128, 64, 128, 64, 255};
    uint32 color_word;
    if (offset < 24)
        return pal[offset];
    if (offset < 28)
        color_word = level_sky.phase;
    else if (offset < 32)
        color_word = level_sky.gradient_buffer;
    else if (offset < 36)
        color_word = level_sky.star_buffer;
    else if (offset < 40)
        color_word = split ? level_sky.horizon : level_sky.timer | (uint32)level_sky.horizon << 16;
    else
    {
        const SVECTOR *star = &level_sky.stars[(offset - 40) / 8];
        if (offset & 4)
            color_word = (uint16)star->vz;
        else
            color_word = (uint16)star->vx | (uint32)(uint16)star->vy << 16;
    }
    return (uint8)(color_word >> ((offset & 3) * 8));
}

void generate_sky_stars(uint32 split)
{
    uint32 random, color = 0, step, idx, sq, angle, root;
    sint32 y, c, s;
    step = random_next() >> 12 & 7;
    for (idx = 0; idx < 255; ++idx)
    {
        color += step;
        level_sky.colors[idx][0] = star_color_component(color, split);
        level_sky.colors[idx][1] = star_color_component(color + 1, split);
        step = step + 1 & 7;
        level_sky.colors[idx][2] = star_color_component(color + 2, split);
        random = random_next();
        y = (sint16)(0 - (((uint32)level_scene.lighting.star_bias << 8) + ((random * 0x5FFF) >> 15)));
        sq = (0x6FFF - y) * (y + 0x6FFF);
        level_sky.stars[idx].vy = (sint16)y;
        angle = random_next() >> 3 & 0xFFFF;
        root = SquareRoot0WithNegativeTable(sq, negative_root_coefficients);
        c = rcos(angle);
        s = rsin(angle);
        level_sky.stars[idx].vx = (sint16)((sint32)(root * c) >> 12);
        level_sky.stars[idx].vz = (sint16)((sint32)(root * s) >> 12);
    }
}

void prepare_moon_packets(void)
{
    uint32 idx;
    SVECTOR *corners = level_sky.corners;
    sint32 size;
    size = corners[0].vz * 32 / 200;
    for (idx = 0; idx < 2; ++idx)
    {
        POLY_FT4 *poly = &level_sky.moon[idx];
        setPolyFT4(poly);
        poly->p[1].attr = 15;
        poly->p[0].attr = 0x3FBF;
        setUV4(poly, 0xC0, 0x60, 0xDF, 0x60, 0xC0, 0x7F, 0xDF, 0x7F);
        setRGB0(poly, 128, 128, 128);
    }
    corners[1] = corners[0];
    corners[1].vx = (sint16)(corners[0].vx + ((size * 2731) >> 12));
    corners[2] = corners[0];
    corners[2].vy = (sint16)(corners[0].vy + size);
}

uint32 sky_step(uint32 color, uint32 divisor)
{
    switch (divisor)
    {
        case 1u:
            return color;
        case 2u:
            return color >> 1;
        case 3u:
            return (color * 0x555) >> 12;
        case 4u:
            return color >> 2;
        case 5u:
            return (color * 0x333) >> 12;
        case 6u:
            return (color * 0x2AB) >> 12;
        case 7u:
            return (color * 0x249) >> 12;
        case 8u:
            return color >> 3;
        default:
            return 0;
    }
}

void sky_band(POLY_G4 *poly, uint32 r, uint32 g, uint32 b, uint32 dr, uint32 dg, uint32 db)
{
    setRGB2(poly, r, g, b);
    setRGB3(poly, r, g, b);
    setRGB0(poly, (uint8)(r + dr), (uint8)(g + dg), (uint8)(b + db));
    setRGB1(poly, (uint8)(r + dr), (uint8)(g + dg), (uint8)(b + db));
}

void shade_sky_bands(uint32 buffer_idx, sint32 angle)
{
    POLY_G4 *poly;
    uint32 horizon, idx, dr = 0, dg = 0, db = 0, r = 0, g = 0, b = 0, count;
    uint32 full_r, full_g, full_b, half_r, half_g, half_b;
    sint32 band;
    if (buffer_idx >= 2)
        runtime_error("Sky buffer", buffer_idx);
    poly = level_sky.bands[buffer_idx];
    if (angle > 0x7F)
        angle = 0x7F;
    if (angle < -0x7F)
        angle = -0x80;
    band = (angle + 1) >> 5;
    horizon = (band >= 0 ? 4 : 3) - band;
    level_sky.horizon = horizon;
    if (horizon || xport_hd)
    {
        if (horizon == 1 || horizon == 3 || horizon == 7)
        {
            half_r = level_sky.half_r;
            half_b = level_sky.half_b;
            half_g = level_sky.half_g;
        }
        else
        {
            half_r = level_sky.half_r;
            half_g = level_sky.half_g;
            half_b = level_sky.half_b;
        }
        dr = sky_step(half_r, horizon + 1);
        dg = sky_step(half_g, horizon + 1);
        db = sky_step(half_b, horizon + 1);
        idx = 0;
        do
        {
            sky_band(poly, r, g, b, dr, dg, db);
            r += dr;
            g += dg;
            b += db;
            ++idx;
            ++poly;
        } while (idx <= level_sky.horizon);
    }
    horizon = level_sky.horizon;
    if (horizon < 7)
    {
        if (horizon == 0 || horizon == 4 || horizon == 6)
        {
            full_r = level_sky.r;
            half_r = level_sky.half_r;
            full_g = level_sky.g;
            half_g = level_sky.half_g;
            half_b = level_sky.half_b;
            full_b = level_sky.b;
        }
        else if (horizon == 2)
        {
            full_r = level_sky.r;
            half_r = level_sky.half_r;
            half_g = level_sky.half_g;
            full_b = level_sky.b;
            full_g = level_sky.g;
            half_b = level_sky.half_b;
        }
        else
        {
            full_r = level_sky.r;
            half_r = level_sky.half_r;
            half_g = level_sky.half_g;
            full_g = level_sky.g;
            full_b = level_sky.b;
            half_b = level_sky.half_b;
        }
        dr = sky_step(full_r - half_r, 8 - horizon);
        dg = sky_step(full_g - half_g, 8 - horizon);
        db = sky_step(full_b - half_b, 8 - horizon);
    }
    r = level_sky.half_r;
    g = level_sky.half_g;
    b = level_sky.half_b;
    count = 7 - level_sky.horizon;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx)
    {
        sky_band(poly, r, g, b, dr, dg, db);
        r += dr;
        g += dg;
        b += db;
        ++poly;
    }
}

uint32 upload_tim_sequence(const uint8 *tim_stream, uint32 readable_bytes, uint32 *end)
{
    return decode_tim_sequence(tim_stream, readable_bytes, end, NULL);
}

uint32 decode_tim_sequence(const uint8 *tim_stream, uint32 readable_bytes, uint32 *end, uint16 *atlas)
{
    uint32 cursor = 0, available = readable_bytes, count = 0;
    uint32 mode, block_bytes;
    GpuTimImage image;
    if (!tim_stream || ((uintptr)tim_stream & 3u) || readable_bytes < 4)
        abort();
    for (;;)
    {
        /* complete file extent ends the sequence without a synthetic header */
        if (!available)
            break;
        if ((cursor & 3) || available < 4)
            abort();
        uint32 magic;
        memcpy(&magic, tim_stream + cursor, sizeof(magic));
        if (magic != 0x10)
            break;
        if (available < 8 || !gpu_read_tim_body(tim_stream + cursor + 4, available - 4, &image))
            abort();
        tim_upload_payload(tim_stream, readable_bytes, &image.pixels, image.pixel_data, atlas);
        cursor += 8;
        available -= 8;
        mode = image.mode;
        ++count;
        if (mode & 8)
        {
            tim_upload_payload(tim_stream, readable_bytes, &image.clut, image.clut_data, atlas);
            memcpy(&block_bytes, tim_stream + cursor, sizeof(block_bytes));
            if (block_bytes > available)
                abort();
            cursor += block_bytes;
            available -= block_bytes;
        }
        if ((cursor & 3) || available < 4)
            abort();
        memcpy(&block_bytes, tim_stream + cursor, sizeof(block_bytes));
        if (block_bytes > available)
            abort();
        cursor += block_bytes;
        available -= block_bytes;
    }
    if (end)
        *end = cursor;
    return count;
}

static void tim_upload_payload(const uint8 *tim_stream, uint32 readable_bytes, PSX_RECT *rect, const uint8 *pix, uint16 *atlas)
{
    size_t offset = pix - tim_stream;
    if (rect->w < 0 || rect->h < 0)
        abort();
    if (offset > readable_bytes || ((uint32)rect->w * rect->h + 1) / 2 * 4 > readable_bytes - offset)
        abort();
    if (atlas)
    {
        if (rect->x < 0 || rect->y < 0 || rect->x + rect->w > 1024 || rect->y + rect->h > 512)
            abort();
        for (sint32 y = 0; y < rect->h; ++y)
        {
            memcpy(atlas + (rect->y + y) * 1024 + rect->x, pix + y * rect->w * 2, rect->w * 2);
        }
        return;
    }
    /* the SDK borrows the source without modifying it */
    LoadImagePSX(rect, (uint32 *)pix);
}

void game_clear_ordering_table(uint32 *ordering_table, sint32 count)
{
    /* copy two VRAM pixels before the DMA terminator */
    static uint32 copy[5] = {0, 0x80000000, 0, 0, 0x00010002};
    if (!gpu_register_packet_range(copy, sizeof(copy)) || !gpu_register_packet_range((void *)gpu_dma_nop_terminator, sizeof(gpu_dma_nop_terminator)))
        abort();
    ClearOTagR(ordering_table, count);
    copy[0] = 0x04000000 | gpu_packet_link((uintptr)gpu_dma_nop_terminator);
    ordering_table[0] = gpu_packet_link((uintptr)copy);
}

void present_frame(DISPENV *environment)
{
    game_put_disp_env(environment);
}

MODEL_ORDERING *actor_model_ordering(uint32 object)
{
    return &actor_effects[registered_actor_idx(object)].ordering;
}

uint32 *model_ordering_page(MODEL_ORDERING *ordering, uint32 page)
{
    if (!ordering || page >= 2)
        runtime_error("Model ordering page", page);
    return ordering->pages[page];
}

uint32 *model_grp_last(uint32 *slots, uint32 count)
{
    if (!count || count > 512)
        runtime_error("Model ordering group", count);
    return &slots[count - 1];
}

void allocate_level_packets(uint32 size)
{
    if (!size || size > 0x300000 || size & 3)
        runtime_error("BSD packet capacity", size);
    if (!game_heap_allocate(size * 2))
        runtime_error("Packet allocation", size);
    gpu_packet_free(level_packets.data);
    level_packets.data = gpu_packet_alloc(size * 2);
    if (!level_packets.data)
        runtime_error("Packet registration", size);
    memset(level_packets.data, 0, size * 2);
    level_packets.size = size;
}

void *packet_span(uint32 offset, uint32 bytes)
{
    uint32 capacity = level_packets.size * 2;
    if (offset & 3 || offset > capacity || bytes > capacity - offset)
        runtime_error("GPU command outside packet storage", offset);
    return level_packets.data + offset;
}

void loading_bar(uint32 width)
{
    PSX_RECT rect = {142, 207, (sint16)width, 6};
    ClearImage(&rect, loading_colors.to_level[0], loading_colors.to_level[1], loading_colors.to_level[2]);
    DrawSync(0);
}
