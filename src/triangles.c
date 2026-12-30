#include "triangles.h"

#include "actors.h"
#include "diagnostics.h"
#include "game_types.h"
#include "models.h"
#include "render.h"
#include "surfaces.h"
#include "terrain.h"

static uint32 multiplayer_light_overlaps_leaf(const TSP_NODE *node, const TSP_VIEW *view);
static uint32 multiplayer_classify_tsp_triangle(const TSP_FACE *next_triangle, TSP_REGION *region, TSP_VIEW *view);
static uint32 multiplayer_subdiv_tsp_triangle(const TSP_TRIANGLE *triangle, uint32 packet, uint32 mask, uint32 depth, uint32 near_depth);
static void multiplayer_light_tsp_triangle(TSP_REGION *region, const TSP_VIEW *view, const uint32 ids[3], uint32 colors[3]);
static uint32 level_light_overlaps_leaf(const TSP_NODE *node, const TSP_VIEW *view);
static uint32 level_classify_tsp_triangle(const TSP_FACE *next_triangle, TSP_REGION *region, TSP_VIEW *view);
static void level_light_tsp_triangle(TSP_REGION *region, const TSP_VIEW *view, const uint32 ids[3], uint32 colors[3]);

TERRAIN_RENDER terrain;

uint32 multiplayer_draw_tsp_triangles(uint32 packet, uint32 end, TSP_REGION *region, uint32 *ordering_table)
{
    TSP_VIEW view;
    uint32 light_hits = 0;
    uint32 count, radius, light, idx, remaining;
    const TSP_NODE *leaf;
    const TSP_FACE *triangle, *next_triangle;
    TSP_VERTEX *point[3];
    uint32 ids[3], xy[3], z[3], colors[3], scrs[3], depths[3];
    uint32 classification, fog_depth, fog;
    uint32 factor, command, *tag, header, recursion_depth;
    FUNCTION_MARKER(0x800126A8, "SLUS_009.74");
    count = terrain.count;
    radius = terrain.radius;
    light = actors.light;
    if (light)
    {
        for (idx = 0; idx < 3; ++idx)
        {
            uint32 pos = (sint32)(actors.detached_light ? actors.light_pos.axis[idx] : registered_actor_slot(light)->motion.pos.axis[idx]) >> 16;
            view.center.axis[idx] = (sint16)pos;
            view.minimum.axis[idx] = (sint16)(pos - radius);
            view.maximum.axis[idx] = (sint16)(pos + radius);
        }
    }
    view.near_depth = terrain.near_depth;
    view.width = (uint16)level_disp.clip_width;
    view.height = (uint16)level_disp.clip_height;
    for (;;)
    {
        --count;
        if ((sint32)count < 0 || packet + 640 >= end)
            return packet;
        leaf = terrain.leaves[count];
        if (light)
            light_hits = multiplayer_light_overlaps_leaf(leaf, &view);
        remaining = leaf->face_count;
        if (!remaining)
            continue;
        triangle = leaf->faces;
        ids[0] = triangle->vertex[0];
        ids[1] = triangle->vertex[1];
        ids[2] = triangle->vertex[2];
        for (idx = 0; idx < 3; ++idx)
        {
            point[idx] = tsp_vertex(region, ids[idx]);
        }
        z[0] = point[0]->z_pad;
        xy[0] = point[0]->xy;
        xport_gte_write_data(1, z[0]);
        z[1] = point[1]->z_pad;
        xport_gte_write_data(0, xy[0]);
        xy[1] = point[1]->xy;
        xport_gte_write_data(3, z[1]);
        z[2] = point[2]->z_pad;
        xport_gte_write_data(2, xy[1]);
        xy[2] = point[2]->xy;
        xport_gte_write_data(5, z[2]);
        xport_gte_write_data(4, xy[2]);
        xport_gte_execute(0x280030);
        while (remaining)
        {
            --remaining;
            if (packet + 640 >= end)
                return packet;
            next_triangle = remaining ? triangle + 1 : triangle;
            classification = multiplayer_classify_tsp_triangle(next_triangle, region, &view);
            if (!classification)
            {
                for (idx = 0; idx < 3; ++idx)
                {
                    ids[idx] = view.next_ids[idx];
                }
                xport_gte_execute(0x280030);
                triangle = next_triangle;
                continue;
            }
            colors[0] = tsp_vertex(region, ids[0])->color;
            colors[1] = tsp_vertex(region, ids[1])->color;
            colors[2] = tsp_vertex(region, ids[2])->color;
            if (level_scene.lighting.count)
            {
                for (idx = 0; idx < 3; ++idx)
                {
                    if ((colors[idx] & 0xFF00FF) < 40)
                        colors[idx] = colors[idx] & 0xFF000000 | level_scene.lighting.colors[colors[idx] & 255].color & 0xFFFFFF;
                }
            }
            if (light && (sint32)(light_hits - 1) >= 0)
                multiplayer_light_tsp_triangle(region, &view, ids, colors);
            /* a scorch-only walk updates the shared vertices without emitting packets */
            if (!ordering_table)
            {
                for (idx = 0; idx < 3; ++idx)
                {
                    ids[idx] = view.next_ids[idx];
                }
                xport_gte_execute(0x280030);
                triangle = next_triangle;
                continue;
            }
            for (idx = 0; idx < 3; ++idx)
            {
                scrs[idx] = view.face.scr[idx];
            }
            fog_depth = (uint16)level_scene.lighting.fog_depth;
            POLY_GT3 *poly = packet_span(packet, sizeof(*poly));
            for (idx = 0; idx < 3; ++idx)
            {
                poly->p[idx].xy.xy = scrs[idx];
            }
            fog = classification < 2 && fog_depth < view.avg << 2;
            if (fog)
            {
                for (idx = 0; idx < 3; ++idx)
                {
                    depths[idx] = view.face.depth[idx];
                }
                xport_gte_write_data(6, colors[0]);
                factor = (depths[0] - fog_depth) * 2;
                if ((sint32)factor < 0)
                    factor = 0;
                else if (factor >= 4096)
                    factor = 4096;
                xport_gte_write_data(8, factor);
                xport_gte_execute(0x780010);
                factor = (depths[1] - fog_depth) * 2;
                if ((sint32)factor < 0)
                    factor = 0;
                else if (factor >= 4096)
                    factor = 4096;
                colors[0] = xport_gte_read_data(22);
                xport_gte_write_data(6, colors[1]);
                xport_gte_write_data(8, factor);
                xport_gte_execute(0x780010);
                factor = (depths[2] - fog_depth) * 2;
                if ((sint32)factor < 0)
                    factor = 0;
                else if (factor >= 4096)
                    factor = 4096;
                colors[1] = xport_gte_read_data(22);
                xport_gte_write_data(6, colors[2]);
                xport_gte_write_data(8, factor);
                xport_gte_execute(0x780010);
            }
            poly->p[0].rgbc.rgbc = colors[0];
            poly->p[1].rgbc.rgbc = colors[1];
            poly->p[0].attr = triangle->clut;
            if (fog)
                colors[2] = xport_gte_read_data(22);
            poly->p[2].rgbc.rgbc = colors[2];
            if (classification < 2)
            {
                xport_gte_execute(0x280030);
                tag = ordering_table + (view.avg >> 2);
                header = *tag;
                poly->tag = header | 0x09000000;
                *tag = gpu_packet_link((uintptr)poly);
                poly->p[1].uv.uv = triangle->uv[1];
                for (idx = 0; idx < 3; ++idx)
                {
                    ids[idx] = view.next_ids[idx];
                }
                poly->p[1].attr = (uint16)(triangle->page_flags & 0xFFF);
                poly->p[2].uv.uv = triangle->uv[2];
                poly->p[0].uv.uv = triangle->uv[0];
                poly->p[0].rgbc.code = (uint8)(triangle->page_flags & 0x4000 ? 0x36 : 0x34);
                packet += 40;
            }
            else
            {
                recursion_depth = terrain.subdiv_depth;
                command = triangle->page_flags & 0x4000 ? 0x36 : 0x34;
                for (idx = 0; idx < 3; ++idx)
                {
                    point[idx] = tsp_vertex(region, ids[idx]);
                    xy[idx] = point[idx]->xy;
                    view.face.pos[idx].x = (sint16)xy[idx];
                    view.face.pos[idx].y = (sint16)(xy[idx] >> 16);
                    view.face.pos[idx].z = (sint16)point[idx]->z_pad;
                    view.face.color[idx] = colors[idx];
                }
                ray_point_padding = view.face.pos[0].y;
                view.face.color[0] = colors[0] & 0xFFFFFF | command << 24;
                view.face.uv[0] = triangle->uv[0];
                view.face.clut = triangle->clut;
                view.face.uv[1] = triangle->uv[1];
                view.face.page = triangle->page_flags & 0xFFF;
                view.face.uv[2] = triangle->uv[2];
                packet = multiplayer_subdiv_tsp_triangle(&view.face, packet, classification >> 1, recursion_depth - 1, view.near_depth);
                for (idx = 0; idx < 3; ++idx)
                {
                    ids[idx] = view.next_ids[idx];
                }
                for (idx = 0; idx < 3; ++idx)
                {
                    point[idx] = tsp_vertex(region, ids[idx]);
                    xy[idx] = point[idx]->xy;
                    z[idx] = (uint16)point[idx]->z_pad;
                }
                for (idx = 0; idx < 3; ++idx)
                {
                    xport_gte_write_data(idx * 2, xy[idx]);
                    xport_gte_write_data(idx * 2 + 1, z[idx]);
                }
                xport_gte_execute(0x280030);
            }
            triangle = next_triangle;
        }
    }
}

static uint32 multiplayer_light_overlaps_leaf(const TSP_NODE *node, const TSP_VIEW *view)
{
    sint32 maximum_z, node_minimum_z;
    FUNCTION_MARKER(0x800135F8, "SLUS_009.74");
    if (view->minimum.x >= node->bounds[3] || view->minimum.y >= node->bounds[4] || view->minimum.z >= node->bounds[5])
        return 0;
    maximum_z = view->maximum.z;
    node_minimum_z = node->bounds[2];
    if (node->bounds[0] >= view->maximum.x || node->bounds[1] >= view->maximum.y)
        return 0;
    return node_minimum_z < maximum_z;
}

static uint32 multiplayer_emit_subtriangle(const TSP_TRIANGLE *triangle, uint32 packet, uint32 first_depth, uint32 second_depth, uint32 third_depth)
{
    uint32 high, low, avg, scr[3], uv0, uv1, uv2, colors[3], idx;
    uint32 *tag, header;
    FUNCTION_MARKER(0x800125C4, "SLUS_009.74");
    high = first_depth > second_depth ? first_depth : second_depth;
    low = first_depth > second_depth ? second_depth : first_depth;
    if (third_depth > high)
        high = third_depth;
    if (third_depth < low)
        low = third_depth;
    avg = (sint32)(high * 3 + low) >> 4;
    if ((sint32)avg <= 0 || avg >> 2 >= 512)
        return packet;
    scr[0] = triangle->scr[0];
    scr[1] = triangle->scr[1];
    scr[2] = triangle->scr[2];
    uv0 = triangle->uv[0] | (uint32)triangle->clut << 16;
    uv1 = triangle->uv[1] | (uint32)triangle->page << 16;
    uv2 = triangle->uv[2];
    colors[0] = triangle->color[0];
    colors[1] = triangle->color[1];
    colors[2] = triangle->color[2];
    POLY_GT3 *poly = packet_span(packet, sizeof(*poly));
    for (idx = 0; idx < 3; ++idx)
    {
        poly->p[idx].xy.xy = scr[idx];
    }
    poly->p[0].uv_attr = uv0;
    poly->p[1].uv_attr = uv1;
    poly->p[2].uv_attr = uv2;
    for (idx = 0; idx < 3; ++idx)
    {
        poly->p[idx].rgbc.rgbc = colors[idx];
    }
    tag = level_disp.ordering + (avg >> 2);
    header = *tag;
    poly->tag = header | 0x09000000;
    *tag = gpu_packet_link((uintptr)poly);
    return packet + 40;
}

static uint32 multiplayer_classify_tsp_triangle(const TSP_FACE *next_triangle, TSP_REGION *region, TSP_VIEW *view)
{
    TSP_VERTEX *points[3];
    uint32 ids[3], depths[3], scrs[3], vertex_xy, vertex_z[3], flags;
    uint32 minimum, maximum, near, avg, split, width, height, idx, clipping[3];
    sint32 area, x, y;
    FUNCTION_MARKER(0x80012D5C, "SLUS_009.74");
    ids[0] = next_triangle->vertex[0];
    view->next_ids[0] = ids[0];
    ids[1] = next_triangle->vertex[1];
    points[0] = tsp_vertex(region, ids[0]);
    view->next_ids[1] = ids[1];
    ids[2] = next_triangle->vertex[2];
    points[1] = tsp_vertex(region, ids[1]);
    flags = xport_gte_read_data(31);
    view->next_ids[2] = ids[2];
    xport_gte_execute(0x1400006);
    points[2] = tsp_vertex(region, ids[2]);
    vertex_z[0] = points[0]->z_pad;
    vertex_xy = points[0]->xy;
    area = xport_gte_read_data(24);
    xport_gte_write_data(0, vertex_xy);
    xport_gte_write_data(1, vertex_z[0]);
    vertex_z[1] = points[1]->z_pad;
    depths[0] = xport_gte_read_data(17);
    scrs[0] = xport_gte_read_data(12);
    view->face.depth[0] = depths[0];
    view->face.scr[0] = scrs[0];
    vertex_xy = points[1]->xy;
    vertex_z[2] = points[2]->z_pad;
    xport_gte_write_data(2, vertex_xy);
    xport_gte_write_data(3, vertex_z[1]);
    depths[1] = xport_gte_read_data(18);
    scrs[1] = xport_gte_read_data(13);
    vertex_xy = points[2]->xy;
    view->face.depth[1] = depths[1];
    view->face.scr[1] = scrs[1];
    xport_gte_write_data(4, vertex_xy);
    xport_gte_write_data(5, vertex_z[2]);
    if (flags & 0x80000000 && flags & 0x7FF98000)
        return 0;
    depths[2] = xport_gte_read_data(19);
    if (area <= 0)
        return 0;
    scrs[2] = xport_gte_read_data(14);
    minimum = depths[0] < depths[1] ? depths[0] : depths[1];
    maximum = depths[0] < depths[1] ? depths[1] : depths[0];
    if (minimum >= depths[2])
        minimum = depths[2];
    near = view->near_depth;
    if (maximum < depths[2])
        maximum = depths[2];
    avg = (maximum * 3 + minimum) >> 4;
    view->face.depth[2] = depths[2];
    view->face.scr[2] = scrs[2];
    view->avg = avg;
    split = 0;
    if (near)
    {
        near <<= 2;
        for (idx = 0; idx < 3; ++idx)
        {
            if (depths[idx] < near)
                split |= 1 << idx;
        }
    }
    if (maximum < 10 && avg < 16)
        return 0;
    width = view->width;
    if (avg >> 2 >= 512)
        return 0;
    height = view->height;
    for (idx = 0; idx < 3; ++idx)
    {
        x = (sint16)scrs[idx];
        y = (sint16)(scrs[idx] >> 16);
        clipping[idx] = (x < 0 ? 1 : (uint32)x >= width ? 2 : 0) | (y < 0 ? 4 : (uint32)y >= height ? 8 : 0);
    }
    if (clipping[0] & clipping[1] & clipping[2])
        return 0;
    return split ? split << 1 : 1;
}

static uint32 project_subdiv_avg(uint32 left, uint32 right, uint32 channels)
{
    uint32 idx, avg = 0;
    for (idx = 0; idx < channels; ++idx)
    {
        avg |= (((left >> (idx * 8) & 255) + (right >> (idx * 8) & 255)) >> 1) << (idx * 8);
    }
    return avg;
}

static uint32 multiplayer_subdiv_tsp_triangle(const TSP_TRIANGLE *triangle, uint32 packet, uint32 mask, uint32 depth, uint32 near_depth)
{
    struct
    {
        AXIS_VECTOR pos;
        sint32 depth;
    } vertices[3];

    AXIS_VECTOR ab, ac, bc;
    static const uint8 order[8] = {0, 0x24, 0x09, 0x12, 0x12, 0x09, 0x24, 0x64};
    static const uint8 children[8] = {0, 3, 3, 4, 3, 4, 4, 4};
    TSP_TRIANGLE recs[4], *child;
    uint32 permutation, count, near, point, idx, axis;
    uint32 ab_flags, ac_flags, bc_flags, ab_scr, ac_scr, bc_scr;
    uint32 ab_depth, ac_depth, bc_depth, uv[3], color[3], scr[3];
    uint32 clut, page, code, uv_ab, uv_ac, color_ab, color_ac, uv_bc, color_bc, generated, child_mask, depth_a, depth_b, depth_c;
    uint32 recurse, next_depth = depth - 1;
    FUNCTION_MARKER(0x80011B48, "SLUS_009.74");
    permutation = order[mask & 7];
    count = children[mask & 7];
    if (!count)
        runtime_error("Unknown subdivision target", 0);
    near = near_depth << 2;
    for (idx = 0; idx < 3; ++idx)
    {
        point = permutation >> (idx * 2) & 3;
        for (axis = 0; axis < 3; ++axis)
        {
            vertices[idx].pos.signed_axis[axis] = triangle->pos[point].axis[axis];
        }
        vertices[idx].depth = (sint16)triangle->depth[point];
    }
    recs[0].pos[0].x = (sint16)vertices[0].pos.x;
    recs[0].pos[0].y = (sint16)vertices[0].pos.y;
    recs[0].pos[0].z = (sint16)vertices[0].pos.z;
    if (count == 3)
    {
        recs[2].pos[1].x = (sint16)vertices[2].pos.x;
        recs[2].pos[1].y = (sint16)vertices[2].pos.y;
        recs[2].pos[1].z = (sint16)vertices[2].pos.z;
        for (axis = 0; axis < 3; ++axis)
        {
            ab.signed_axis[axis] = (vertices[0].pos.signed_axis[axis] + vertices[1].pos.signed_axis[axis]) >> 1;
            ac.signed_axis[axis] = (vertices[2].pos.signed_axis[axis] + vertices[0].pos.signed_axis[axis]) >> 1;
        }
        xport_gte_write_data(0, (uint32)ab.y << 16 | ab.x & 0xFFFF);
        xport_gte_write_data(1, ab.z);
        recs[0].pos[1].x = (sint16)ab.x;
        recs[0].pos[1].y = (sint16)ab.y;
        recs[0].pos[1].z = (sint16)ab.z;
        xport_gte_execute(0x180001);
        recs[1].pos[0].x = (sint16)ab.x;
        recs[1].pos[0].y = (sint16)ab.y;
        recs[1].pos[0].z = (sint16)ab.z;
        recs[1].pos[1].x = (sint16)vertices[1].pos.x;
        recs[1].pos[1].y = (sint16)vertices[1].pos.y;
        recs[1].pos[1].z = (sint16)vertices[1].pos.z;
        recs[2].pos[0].x = (sint16)vertices[1].pos.x;
        recs[2].pos[0].y = (sint16)vertices[1].pos.y;
        recs[2].pos[0].z = (sint16)vertices[1].pos.z;
        recs[0].pos[2].x = (sint16)ac.x;
        recs[0].pos[2].y = (sint16)ac.y;
        recs[0].pos[2].z = (sint16)ac.z;
        recs[1].pos[2].x = (sint16)ac.x;
        recs[1].pos[2].y = (sint16)ac.y;
        recs[1].pos[2].z = (sint16)ac.z;
        ab_flags = xport_gte_read_control(31);
        ab_scr = xport_gte_read_data(14);
        ab_depth = xport_gte_read_data(19);
        xport_gte_write_data(0, (uint32)ac.y << 16 | ac.x & 0xFFFF);
        xport_gte_write_data(1, ac.z);
        recs[2].pos[2].x = (sint16)ac.x;
        recs[2].pos[2].y = (sint16)ac.y;
        recs[2].pos[2].z = (sint16)ac.z;
        xport_gte_execute(0x180001);
        recs[0].depth[1] = (uint16)ab_depth;
        recs[1].depth[0] = (uint16)ab_depth;
        recs[0].scr[1] = ab_scr;
        recs[1].scr[0] = ab_scr;
        point = permutation & 3;
        uv[0] = triangle->uv[point];
        scr[0] = triangle->scr[point];
        color[0] = triangle->color[point];
        point = (permutation & 0xC) >> 2;
        uv[1] = triangle->uv[point];
        scr[1] = triangle->scr[point];
        color[1] = triangle->color[point];
        point = (permutation & 0x30) >> 4;
        uv[2] = triangle->uv[point];
        color[2] = triangle->color[point];
        scr[2] = triangle->scr[point];
        recs[0].scr[0] = scr[0];
        recs[1].scr[1] = scr[1];
        recs[2].scr[0] = scr[1];
        recs[2].scr[1] = scr[2];
        recs[0].depth[0] = (uint16)vertices[0].depth;
        ac_flags = xport_gte_read_control(31);
        ac_scr = xport_gte_read_data(14);
        ac_depth = xport_gte_read_data(19);
        recs[1].depth[1] = (uint16)vertices[1].depth;
        recs[2].depth[0] = (uint16)vertices[1].depth;
        recs[2].depth[1] = (uint16)vertices[2].depth;
        recs[0].depth[2] = (uint16)ac_depth;
        recs[1].depth[2] = (uint16)ac_depth;
        recs[2].depth[2] = (uint16)ac_depth;
        recs[0].scr[2] = ac_scr;
        recs[1].scr[2] = ac_scr;
        recs[2].scr[2] = ac_scr;
        clut = triangle->clut;
        page = triangle->page;
        recs[0].uv[0] = (uint16)uv[0];
        recs[2].uv[0] = (uint16)uv[1];
        recs[0].clut = (uint16)clut;
        recs[1].clut = (uint16)clut;
        recs[2].clut = (uint16)clut;
        recs[1].uv[1] = (uint16)uv[1];
        recs[2].uv[1] = (uint16)uv[2];
        recs[0].page = (uint16)page;
        recs[1].page = (uint16)page;
        recs[2].page = (uint16)page;
        uv_ab = project_subdiv_avg(uv[0], uv[1], 2);
        recs[0].uv[1] = (uint16)uv_ab;
        recs[1].uv[0] = (uint16)uv_ab;
        code = triangle->color[0] >> 24;
        uv_ac = project_subdiv_avg(uv[0], uv[2], 2);
        recs[0].uv[2] = (uint16)uv_ac;
        recs[2].uv[2] = (uint16)uv_ac;
        recs[1].uv[2] = (uint16)uv_ac;
        recs[0].color[0] = color[0];
        recs[1].color[1] = color[1];
        recs[2].color[0] = color[1];
        color_ab = project_subdiv_avg(color[0], color[1], 3);
        recs[0].color[1] = color_ab;
        recs[1].color[0] = color_ab;
        recs[2].color[1] = color[2];
        color_ac = project_subdiv_avg(color[0], color[2], 3);
        recs[0].color[2] = color_ac;
        recs[2].color[2] = color_ac;
        recs[1].color[2] = color_ac;
        recs[0].color[0] = recs[0].color[0] & 0xFFFFFF | code << 24;
        recs[2].color[0] = recs[2].color[0] & 0xFFFFFF | code << 24;
        recs[1].color[0] = recs[1].color[0] & 0xFFFFFF | code << 24;
        generated = ((sint32)ab_flags < 0 ? 16 : 0) | (ab_depth < near ? 2 : 0) | ((sint32)ac_flags < 0 ? 32 : 0) | (ac_depth < near ? 4 : 0);
        child_mask = generated | mask & 9;
        if (child_mask & 6 && depth)
            packet = multiplayer_subdiv_tsp_triangle(recs, packet, child_mask, next_depth, near_depth);
        else
        {
            packet = multiplayer_emit_subtriangle(recs, packet, ab_depth, ac_depth, recs[0].depth[2]);
        }
        child = &recs[1];
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = (generated & 0x12) >> 1 | generated & 0x24;
        if (child_mask & 5 && depth)
            packet = multiplayer_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        else
        {
            packet = multiplayer_emit_subtriangle(child, packet, depth_a, depth_b, child->depth[2]);
        }
        ++child;
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = generated & 0x24;
        if (child_mask & 4 && depth)
            packet = multiplayer_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        else
        {
            packet = multiplayer_emit_subtriangle(child, packet, depth_a, depth_b, child->depth[2]);
        }
    }
    else
    {
        for (axis = 0; axis < 3; ++axis)
        {
            ac.signed_axis[axis] = (vertices[0].pos.signed_axis[axis] + vertices[2].pos.signed_axis[axis]) >> 1;
        }
        recs[2].pos[2].x = (sint16)vertices[2].pos.x;
        recs[2].pos[2].y = (sint16)vertices[2].pos.y;
        recs[2].pos[2].z = (sint16)vertices[2].pos.z;
        for (axis = 0; axis < 3; ++axis)
        {
            bc.signed_axis[axis] = (vertices[1].pos.signed_axis[axis] + vertices[2].pos.signed_axis[axis]) >> 1;
        }
        xport_gte_write_data(0, (uint32)ac.y << 16 | ac.x & 0xFFFF);
        xport_gte_write_data(1, ac.z);
        recs[2].pos[0].x = (sint16)ac.x;
        recs[2].pos[0].y = (sint16)ac.y;
        recs[2].pos[0].z = (sint16)ac.z;
        xport_gte_execute(0x180001);
        recs[0].pos[2].x = (sint16)ac.x;
        recs[0].pos[2].y = (sint16)ac.y;
        recs[0].pos[2].z = (sint16)ac.z;
        recs[3].pos[0].x = (sint16)ac.x;
        recs[3].pos[0].y = (sint16)ac.y;
        recs[3].pos[0].z = (sint16)ac.z;
        for (axis = 0; axis < 3; ++axis)
        {
            ab.signed_axis[axis] = (vertices[0].pos.signed_axis[axis] + vertices[1].pos.signed_axis[axis]) >> 1;
        }
        recs[1].pos[1].x = (sint16)vertices[1].pos.x;
        recs[1].pos[1].y = (sint16)vertices[1].pos.y;
        recs[1].pos[1].z = (sint16)vertices[1].pos.z;
        ac_flags = xport_gte_read_control(31);
        ac_scr = xport_gte_read_data(14);
        ac_depth = xport_gte_read_data(19);
        recs[1].pos[2].x = (sint16)bc.x;
        recs[1].pos[2].y = (sint16)bc.y;
        recs[1].pos[2].z = (sint16)bc.z;
        xport_gte_write_data(0, (uint32)bc.y << 16 | bc.x & 0xFFFF);
        xport_gte_write_data(1, bc.z);
        recs[2].pos[1].x = (sint16)bc.x;
        recs[2].pos[1].y = (sint16)bc.y;
        recs[2].pos[1].z = (sint16)bc.z;
        xport_gte_execute(0x180001);
        recs[1].pos[0].x = (sint16)ab.x;
        recs[1].pos[0].y = (sint16)ab.y;
        recs[1].pos[0].z = (sint16)ab.z;
        recs[0].pos[1].x = (sint16)ab.x;
        recs[0].pos[1].y = (sint16)ab.y;
        recs[0].pos[1].z = (sint16)ab.z;
        recs[3].pos[1].x = (sint16)ab.x;
        recs[3].pos[1].y = (sint16)ab.y;
        recs[3].pos[1].z = (sint16)ab.z;
        recs[3].pos[2].x = (sint16)bc.x;
        recs[3].pos[2].y = (sint16)bc.y;
        recs[3].pos[2].z = (sint16)bc.z;
        recs[0].depth[0] = (uint16)vertices[0].depth;
        recs[1].depth[1] = (uint16)vertices[1].depth;
        recs[2].depth[2] = (uint16)vertices[2].depth;
        bc_flags = xport_gte_read_control(31);
        bc_scr = xport_gte_read_data(14);
        bc_depth = xport_gte_read_data(19);
        xport_gte_write_data(0, (uint32)ab.y << 16 | ab.x & 0xFFFF);
        xport_gte_write_data(1, ab.z);
        recs[0].depth[2] = (uint16)ac_depth;
        recs[2].depth[0] = (uint16)ac_depth;
        recs[3].depth[0] = (uint16)ac_depth;
        xport_gte_execute(0x180001);
        recs[0].scr[2] = ac_scr;
        recs[2].scr[0] = ac_scr;
        recs[3].scr[0] = ac_scr;
        point = permutation & 3;
        uv[0] = triangle->uv[point];
        color[0] = triangle->color[point];
        scr[0] = triangle->scr[point];
        point = (permutation & 0xC) >> 2;
        uv[1] = triangle->uv[point];
        color[1] = triangle->color[point];
        scr[1] = triangle->scr[point];
        point = (permutation & 0x30) >> 4;
        uv[2] = triangle->uv[point];
        color[2] = triangle->color[point];
        scr[2] = triangle->scr[point];
        recs[0].scr[0] = scr[0];
        recs[1].scr[1] = scr[1];
        recs[2].scr[2] = scr[2];
        ab_flags = xport_gte_read_control(31);
        ab_scr = xport_gte_read_data(14);
        ab_depth = xport_gte_read_data(19);
        recs[1].depth[2] = (uint16)bc_depth;
        recs[2].depth[1] = (uint16)bc_depth;
        recs[3].depth[2] = (uint16)bc_depth;
        recs[1].scr[2] = bc_scr;
        recs[2].scr[1] = bc_scr;
        recs[3].scr[2] = bc_scr;
        recs[0].depth[1] = (uint16)ab_depth;
        recs[1].depth[0] = (uint16)ab_depth;
        recs[3].depth[1] = (uint16)ab_depth;
        recs[0].scr[1] = ab_scr;
        recs[1].scr[0] = ab_scr;
        recs[3].scr[1] = ab_scr;
        clut = triangle->clut;
        page = triangle->page;
        recs[0].clut = (uint16)clut;
        recs[1].clut = (uint16)clut;
        recs[2].clut = (uint16)clut;
        recs[3].clut = (uint16)clut;
        recs[0].page = (uint16)page;
        recs[1].page = (uint16)page;
        recs[2].page = (uint16)page;
        recs[3].page = (uint16)page;
        recs[0].uv[0] = (uint16)uv[0];
        recs[1].uv[1] = (uint16)uv[1];
        recs[2].uv[2] = (uint16)uv[2];
        uv_ac = project_subdiv_avg(uv[0], uv[2], 2);
        recs[2].uv[0] = (uint16)uv_ac;
        recs[3].uv[0] = (uint16)uv_ac;
        recs[0].uv[2] = (uint16)uv_ac;
        uv_bc = project_subdiv_avg(uv[1], uv[2], 2);
        recs[1].uv[2] = (uint16)uv_bc;
        recs[2].uv[1] = (uint16)uv_bc;
        recs[3].uv[2] = (uint16)uv_bc;
        code = triangle->color[0] >> 24;
        uv_ab = project_subdiv_avg(uv[0], uv[1], 2);
        recs[0].uv[1] = (uint16)uv_ab;
        recs[3].uv[1] = (uint16)uv_ab;
        recs[1].uv[0] = (uint16)uv_ab;
        recs[0].color[0] = color[0];
        recs[1].color[1] = color[1];
        recs[2].color[2] = color[2];
        color_ac = project_subdiv_avg(color[0], color[2], 3);
        recs[0].color[2] = color_ac;
        recs[2].color[0] = color_ac;
        recs[3].color[0] = color_ac;
        color_bc = project_subdiv_avg(color[1], color[2], 3);
        recs[1].color[2] = color_bc;
        recs[2].color[1] = color_bc;
        recs[3].color[2] = color_bc;
        color_ab = project_subdiv_avg(color[0], color[1], 3);
        recs[0].color[1] = color_ab;
        recs[3].color[1] = color_ab;
        recs[1].color[0] = color_ab;
        recs[0].color[0] = recs[0].color[0] & 0xFFFFFF | code << 24;
        recs[1].color[0] = recs[1].color[0] & 0xFFFFFF | code << 24;
        recs[2].color[0] = recs[2].color[0] & 0xFFFFFF | code << 24;
        recs[3].color[0] = recs[3].color[0] & 0xFFFFFF | code << 24;
        generated = ((sint32)ab_flags < 0 ? 16 : 0) | (ab_depth < near ? 2 : 0) | ((sint32)ac_flags < 0 ? 8 : 0) | (ac_depth < near ? 1 : 0) | ((sint32)bc_flags < 0 ? 32 : 0) | (bc_depth < near ? 4 : 0);
        if (generated & 7 && (sint32)next_depth >= 0)
            packet = multiplayer_subdiv_tsp_triangle(&recs[3], packet, generated, next_depth, near_depth);
        else
            packet = multiplayer_emit_subtriangle(&recs[3], packet, ac_depth, bc_depth, ab_depth);
        child = recs;
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = generated & 0x12 | (generated & 9) << 2;
        if (child_mask & 6 && depth)
        {
            child_mask |= mask & 9 << (permutation & 3);
            packet = multiplayer_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        }
        else
        {
            packet = multiplayer_emit_subtriangle(child, packet, depth_a, depth_b, child->depth[2]);
        }
        ++child;
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = (generated & 0x12) >> 1 | generated & 0x24 | mask & 9 << ((permutation & 0xC) >> 2);
        recurse = child_mask & 5 && (sint32)next_depth >= 0;
        if (recurse)
            packet = multiplayer_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        depth_c = child->depth[2];
        if (!recurse)
            packet = multiplayer_emit_subtriangle(child, packet, depth_a, depth_b, depth_c);
        ++child;
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = generated & 9 | (generated & 0x24) >> 1 | mask & 9 << ((permutation & 0x30) >> 4);
        recurse = child_mask & 3 && (sint32)next_depth >= 0;
        if (recurse)
            packet = multiplayer_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        depth_c = child->depth[2];
        if (!recurse)
            packet = multiplayer_emit_subtriangle(child, packet, depth_a, depth_b, depth_c);
    }
    return packet;
}

static sint32 project_light_quotient(uint32 distance, uint32 divisor)
{
    sint32 numerator = distance << 8, denominator = divisor;
    /* retain the defined MIPS quotient for zero and overflow */
    if (!denominator)
        return numerator < 0 ? 1 : -1;
    if (numerator == (sint32)0x80000000 && denominator == -1)
        return numerator;
    return numerator / denominator;
}

static void multiplayer_light_tsp_triangle(TSP_REGION *region, const TSP_VIEW *view, const uint32 ids[3], uint32 colors[3])
{
    uint32 idx_a, idx_b, idx_c, xy0, xy1, xy2, distances[3], enabled;
    uint32 mac1, mac2, mac3, radius, idx, axis;
    uint32 color, channel, factor, output;
    sint32 z0, z1, z2, center_x, center_y, center_z, scale, lit_channel;
    FUNCTION_MARKER(0x80012FF8, "SLUS_009.74");
    idx_a = ids[0];
    idx_b = ids[1];
    xy0 = tsp_vertex(region, idx_a)->xy;
    z0 = (sint16)tsp_vertex(region, idx_a)->z_pad;
    center_y = view->center.y;
    center_x = view->center.x;
    center_z = view->center.z;
    xport_gte_write_data(9, (sint16)xy0 - center_x);
    xport_gte_write_data(10, ((sint32)xy0 >> 16) - center_y);
    xport_gte_write_data(11, z0 - center_z);
    xy1 = tsp_vertex(region, idx_b)->xy;
    idx_c = ids[2];
    xport_gte_execute(0xA00428);
    z1 = (sint16)tsp_vertex(region, idx_b)->z_pad;
    mac1 = xport_gte_read_data(25);
    mac2 = xport_gte_read_data(26);
    mac3 = xport_gte_read_data(27);
    xport_gte_write_data(9, (sint16)xy1 - center_x);
    xy2 = tsp_vertex(region, idx_c)->xy;
    xport_gte_write_data(10, ((sint32)xy1 >> 16) - center_y);
    xport_gte_write_data(11, z1 - center_z);
    distances[0] = mac1 + mac2 + mac3;
    z2 = (sint16)tsp_vertex(region, idx_c)->z_pad;
    xport_gte_execute(0xA00428);
    mac1 = xport_gte_read_data(25);
    mac2 = xport_gte_read_data(26);
    mac3 = xport_gte_read_data(27);
    xport_gte_write_data(9, (sint16)xy2 - center_x);
    xport_gte_write_data(10, ((sint32)xy2 >> 16) - center_y);
    xport_gte_write_data(11, z2 - center_z);
    distances[1] = mac1 + mac2 + mac3;
    xport_gte_execute(0xA00428);
    enabled = terrain.light_enabled;
    mac1 = xport_gte_read_data(25);
    mac2 = xport_gte_read_data(26);
    mac3 = xport_gte_read_data(27);
    distances[2] = mac1 + mac2 + mac3;
    if (enabled)
    {
        radius = terrain.radius_sq;
        for (idx = 0; idx < 3; ++idx)
        {
            if (distances[idx] > radius)
                continue;
            TSP_VERTEX *vertex = tsp_vertex(region, ids[idx]);
            terrain.colors_changed = 1;
            color = vertex->color;
            scale = (sint32)(0x10000 - (uint32)project_light_quotient(distances[idx], (idx == 0 ? (sint32)radius >> 8 : radius >> 8))) >> 3;
            for (axis = 0; axis < 3; ++axis)
            {
                channel = color >> (axis * 8) & 255;
                lit_channel = channel - ((sint32)(channel * scale) >> 16);
                if (lit_channel < 1)
                    lit_channel = 1;
                vertex->color = vertex->color & ~(255u << (axis * 8)) | (uint32)(uint8)lit_channel << (axis * 8);
            }
            distances[idx] = (distances[idx] << 8) >> 8;
        }
    }
    radius = terrain.radius_sq;
    for (idx = 0; idx < 3; ++idx)
    {
        if (distances[idx] > radius)
            continue;
        factor = 0x10000 - (uint32)project_light_quotient(distances[idx], radius >> 8);
        color = colors[idx];
        output = 0;
        for (axis = 0; axis < 3; ++axis)
        {
            channel = (color >> (axis * 8) & 255) + ((factor * (uint32)terrain.light_rgb[axis]) >> 16);
            if (channel >= 256)
                channel = 255;
            output |= channel << (axis * 8);
        }
        colors[idx] = output;
    }
}

static uint32 subdiv_avg(uint32 left, uint32 right, uint32 channels)
{
    uint32 idx, avg = 0;
    for (idx = 0; idx < channels; ++idx)
    {
        avg |= (((left >> (idx * 8) & 255) + (right >> (idx * 8) & 255)) >> 1) << (idx * 8);
    }
    return avg;
}

static uint32 level_emit_subtriangle(const TSP_TRIANGLE *triangle, uint32 packet, uint32 first_depth, uint32 second_depth, uint32 third_depth)
{
    uint32 high, low, avg, scr[3], uv0, uv1, uv2, colors[3], idx;
    uint32 *tag, header;
    FUNCTION_MARKER(0x80010A7C, "SLUS_009.74");
    high = first_depth > second_depth ? first_depth : second_depth;
    low = first_depth > second_depth ? second_depth : first_depth;
    if (third_depth > high)
        high = third_depth;
    if (third_depth < low)
        low = third_depth;
    avg = (sint32)(high * 3 + low) >> 4;
    if ((sint32)avg <= 0 || avg >> 2 >= 512)
        return packet;
    scr[0] = triangle->scr[0];
    scr[1] = triangle->scr[1];
    scr[2] = triangle->scr[2];
    uv0 = triangle->uv[0] | (uint32)triangle->clut << 16;
    uv1 = triangle->uv[1] | (uint32)triangle->page << 16;
    uv2 = triangle->uv[2];
    colors[0] = triangle->color[0];
    colors[1] = triangle->color[1];
    colors[2] = triangle->color[2];
    POLY_GT3 *poly = packet_span(packet, sizeof(*poly));
    for (idx = 0; idx < 3; ++idx)
    {
        poly->p[idx].xy.xy = scr[idx];
    }
    poly->p[0].uv_attr = uv0;
    poly->p[1].uv_attr = uv1;
    poly->p[2].uv_attr = uv2;
    for (idx = 0; idx < 3; ++idx)
    {
        poly->p[idx].rgbc.rgbc = colors[idx];
    }
    tag = level_disp.ordering + (avg >> 2);
    header = *tag;
    poly->tag = header | 0x09000000;
    *tag = gpu_packet_link((uintptr)poly);
    return packet + 40;
}

static uint32 level_subdiv_tsp_triangle(const TSP_TRIANGLE *triangle, uint32 packet, uint32 mask, uint32 depth, uint32 near_depth)
{
    struct
    {
        AXIS_VECTOR pos;
        sint32 depth;
    } vertices[3];

    AXIS_VECTOR ab, ac, bc;
    static const uint8 order[8] = {0, 0x24, 0x09, 0x12, 0x12, 0x09, 0x24, 0x64};
    static const uint8 children[8] = {0, 3, 3, 4, 3, 4, 4, 4};
    TSP_TRIANGLE recs[4], *child;
    uint32 permutation, count, near, point, idx, axis;
    uint32 ab_flags, ac_flags, bc_flags, ab_scr, ac_scr, bc_scr;
    uint32 ab_depth, ac_depth, bc_depth, uv[3], color[3], scr[3];
    uint32 clut, page, code, uv_ab, uv_ac, color_ab, color_ac, uv_bc, color_bc, generated, child_mask, depth_a, depth_b, depth_c;
    uint32 recurse, next_depth = depth - 1;
    FUNCTION_MARKER(0x80010000, "SLUS_009.74");
    permutation = order[mask & 7];
    count = children[mask & 7];
    if (!count)
        runtime_error("Unknown subdivision target", 0);
    near = near_depth << 2;
    for (idx = 0; idx < 3; ++idx)
    {
        point = permutation >> (idx * 2) & 3;
        for (axis = 0; axis < 3; ++axis)
        {
            vertices[idx].pos.signed_axis[axis] = triangle->pos[point].axis[axis];
        }
        vertices[idx].depth = (sint16)triangle->depth[point];
    }
    recs[0].pos[0].x = (sint16)vertices[0].pos.x;
    recs[0].pos[0].y = (sint16)vertices[0].pos.y;
    recs[0].pos[0].z = (sint16)vertices[0].pos.z;
    if (count == 3)
    {
        recs[2].pos[1].x = (sint16)vertices[2].pos.x;
        recs[2].pos[1].y = (sint16)vertices[2].pos.y;
        recs[2].pos[1].z = (sint16)vertices[2].pos.z;
        for (axis = 0; axis < 3; ++axis)
        {
            ab.signed_axis[axis] = (vertices[0].pos.signed_axis[axis] + vertices[1].pos.signed_axis[axis]) >> 1;
            ac.signed_axis[axis] = (vertices[2].pos.signed_axis[axis] + vertices[0].pos.signed_axis[axis]) >> 1;
        }
        xport_gte_write_data(0, (uint32)ab.y << 16 | ab.x & 0xFFFF);
        xport_gte_write_data(1, ab.z);
        recs[0].pos[1].x = (sint16)ab.x;
        recs[0].pos[1].y = (sint16)ab.y;
        recs[0].pos[1].z = (sint16)ab.z;
        xport_gte_execute(0x180001);
        recs[1].pos[0].x = (sint16)ab.x;
        recs[1].pos[0].y = (sint16)ab.y;
        recs[1].pos[0].z = (sint16)ab.z;
        recs[1].pos[1].x = (sint16)vertices[1].pos.x;
        recs[1].pos[1].y = (sint16)vertices[1].pos.y;
        recs[1].pos[1].z = (sint16)vertices[1].pos.z;
        recs[2].pos[0].x = (sint16)vertices[1].pos.x;
        recs[2].pos[0].y = (sint16)vertices[1].pos.y;
        recs[2].pos[0].z = (sint16)vertices[1].pos.z;
        recs[0].pos[2].x = (sint16)ac.x;
        recs[0].pos[2].y = (sint16)ac.y;
        recs[0].pos[2].z = (sint16)ac.z;
        recs[1].pos[2].x = (sint16)ac.x;
        recs[1].pos[2].y = (sint16)ac.y;
        recs[1].pos[2].z = (sint16)ac.z;
        ab_flags = xport_gte_read_control(31);
        ab_scr = xport_gte_read_data(14);
        ab_depth = xport_gte_read_data(19);
        xport_gte_write_data(0, (uint32)ac.y << 16 | ac.x & 0xFFFF);
        xport_gte_write_data(1, ac.z);
        recs[2].pos[2].x = (sint16)ac.x;
        recs[2].pos[2].y = (sint16)ac.y;
        recs[2].pos[2].z = (sint16)ac.z;
        xport_gte_execute(0x180001);
        recs[0].depth[1] = (uint16)ab_depth;
        recs[1].depth[0] = (uint16)ab_depth;
        recs[0].scr[1] = ab_scr;
        recs[1].scr[0] = ab_scr;
        point = permutation & 3;
        uv[0] = triangle->uv[point];
        scr[0] = triangle->scr[point];
        color[0] = triangle->color[point];
        point = (permutation & 0xC) >> 2;
        uv[1] = triangle->uv[point];
        scr[1] = triangle->scr[point];
        color[1] = triangle->color[point];
        point = (permutation & 0x30) >> 4;
        uv[2] = triangle->uv[point];
        color[2] = triangle->color[point];
        scr[2] = triangle->scr[point];
        recs[0].scr[0] = scr[0];
        recs[1].scr[1] = scr[1];
        recs[2].scr[0] = scr[1];
        recs[2].scr[1] = scr[2];
        recs[0].depth[0] = (uint16)vertices[0].depth;
        ac_flags = xport_gte_read_control(31);
        ac_scr = xport_gte_read_data(14);
        ac_depth = xport_gte_read_data(19);
        recs[1].depth[1] = (uint16)vertices[1].depth;
        recs[2].depth[0] = (uint16)vertices[1].depth;
        recs[2].depth[1] = (uint16)vertices[2].depth;
        recs[0].depth[2] = (uint16)ac_depth;
        recs[1].depth[2] = (uint16)ac_depth;
        recs[2].depth[2] = (uint16)ac_depth;
        recs[0].scr[2] = ac_scr;
        recs[1].scr[2] = ac_scr;
        recs[2].scr[2] = ac_scr;
        clut = triangle->clut;
        page = triangle->page;
        recs[0].uv[0] = (uint16)uv[0];
        recs[2].uv[0] = (uint16)uv[1];
        recs[0].clut = (uint16)clut;
        recs[1].clut = (uint16)clut;
        recs[2].clut = (uint16)clut;
        recs[1].uv[1] = (uint16)uv[1];
        recs[2].uv[1] = (uint16)uv[2];
        recs[0].page = (uint16)page;
        recs[1].page = (uint16)page;
        recs[2].page = (uint16)page;
        uv_ab = subdiv_avg(uv[0], uv[1], 2);
        recs[0].uv[1] = (uint16)uv_ab;
        recs[1].uv[0] = (uint16)uv_ab;
        code = triangle->color[0] >> 24;
        uv_ac = subdiv_avg(uv[0], uv[2], 2);
        recs[0].uv[2] = (uint16)uv_ac;
        recs[2].uv[2] = (uint16)uv_ac;
        recs[1].uv[2] = (uint16)uv_ac;
        recs[0].color[0] = color[0];
        recs[1].color[1] = color[1];
        recs[2].color[0] = color[1];
        color_ab = subdiv_avg(color[0], color[1], 3);
        recs[0].color[1] = color_ab;
        recs[1].color[0] = color_ab;
        recs[2].color[1] = color[2];
        color_ac = subdiv_avg(color[0], color[2], 3);
        recs[0].color[2] = color_ac;
        recs[2].color[2] = color_ac;
        recs[1].color[2] = color_ac;
        recs[0].color[0] = recs[0].color[0] & 0xFFFFFF | code << 24;
        recs[2].color[0] = recs[2].color[0] & 0xFFFFFF | code << 24;
        recs[1].color[0] = recs[1].color[0] & 0xFFFFFF | code << 24;
        generated = ((sint32)ab_flags < 0 ? 16 : 0) | (ab_depth < near ? 2 : 0) | ((sint32)ac_flags < 0 ? 32 : 0) | (ac_depth < near ? 4 : 0);
        child_mask = generated | mask & 9;
        if (child_mask & 6 && depth)
            packet = level_subdiv_tsp_triangle(recs, packet, child_mask, next_depth, near_depth);
        else
        {
            packet = level_emit_subtriangle(recs, packet, ab_depth, ac_depth, recs[0].depth[2]);
        }
        child = &recs[1];
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = (generated & 0x12) >> 1 | generated & 0x24;
        if (child_mask & 5 && depth)
            packet = level_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        else
        {
            packet = level_emit_subtriangle(child, packet, depth_a, depth_b, child->depth[2]);
        }
        ++child;
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = generated & 0x24;
        if (child_mask & 4 && depth)
            packet = level_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        else
        {
            packet = level_emit_subtriangle(child, packet, depth_a, depth_b, child->depth[2]);
        }
    }
    else
    {
        for (axis = 0; axis < 3; ++axis)
        {
            ac.signed_axis[axis] = (vertices[0].pos.signed_axis[axis] + vertices[2].pos.signed_axis[axis]) >> 1;
        }
        recs[2].pos[2].x = (sint16)vertices[2].pos.x;
        recs[2].pos[2].y = (sint16)vertices[2].pos.y;
        recs[2].pos[2].z = (sint16)vertices[2].pos.z;
        for (axis = 0; axis < 3; ++axis)
        {
            bc.signed_axis[axis] = (vertices[1].pos.signed_axis[axis] + vertices[2].pos.signed_axis[axis]) >> 1;
        }
        xport_gte_write_data(0, (uint32)ac.y << 16 | ac.x & 0xFFFF);
        xport_gte_write_data(1, ac.z);
        recs[2].pos[0].x = (sint16)ac.x;
        recs[2].pos[0].y = (sint16)ac.y;
        recs[2].pos[0].z = (sint16)ac.z;
        xport_gte_execute(0x180001);
        recs[0].pos[2].x = (sint16)ac.x;
        recs[0].pos[2].y = (sint16)ac.y;
        recs[0].pos[2].z = (sint16)ac.z;
        recs[3].pos[0].x = (sint16)ac.x;
        recs[3].pos[0].y = (sint16)ac.y;
        recs[3].pos[0].z = (sint16)ac.z;
        for (axis = 0; axis < 3; ++axis)
        {
            ab.signed_axis[axis] = (vertices[0].pos.signed_axis[axis] + vertices[1].pos.signed_axis[axis]) >> 1;
        }
        recs[1].pos[1].x = (sint16)vertices[1].pos.x;
        recs[1].pos[1].y = (sint16)vertices[1].pos.y;
        recs[1].pos[1].z = (sint16)vertices[1].pos.z;
        ac_flags = xport_gte_read_control(31);
        ac_scr = xport_gte_read_data(14);
        ac_depth = xport_gte_read_data(19);
        recs[1].pos[2].x = (sint16)bc.x;
        recs[1].pos[2].y = (sint16)bc.y;
        recs[1].pos[2].z = (sint16)bc.z;
        xport_gte_write_data(0, (uint32)bc.y << 16 | bc.x & 0xFFFF);
        xport_gte_write_data(1, bc.z);
        recs[2].pos[1].x = (sint16)bc.x;
        recs[2].pos[1].y = (sint16)bc.y;
        recs[2].pos[1].z = (sint16)bc.z;
        xport_gte_execute(0x180001);
        recs[1].pos[0].x = (sint16)ab.x;
        recs[1].pos[0].y = (sint16)ab.y;
        recs[1].pos[0].z = (sint16)ab.z;
        recs[0].pos[1].x = (sint16)ab.x;
        recs[0].pos[1].y = (sint16)ab.y;
        recs[0].pos[1].z = (sint16)ab.z;
        recs[3].pos[1].x = (sint16)ab.x;
        recs[3].pos[1].y = (sint16)ab.y;
        recs[3].pos[1].z = (sint16)ab.z;
        recs[3].pos[2].x = (sint16)bc.x;
        recs[3].pos[2].y = (sint16)bc.y;
        recs[3].pos[2].z = (sint16)bc.z;
        recs[0].depth[0] = (uint16)vertices[0].depth;
        recs[1].depth[1] = (uint16)vertices[1].depth;
        recs[2].depth[2] = (uint16)vertices[2].depth;
        bc_flags = xport_gte_read_control(31);
        bc_scr = xport_gte_read_data(14);
        bc_depth = xport_gte_read_data(19);
        xport_gte_write_data(0, (uint32)ab.y << 16 | ab.x & 0xFFFF);
        xport_gte_write_data(1, ab.z);
        recs[0].depth[2] = (uint16)ac_depth;
        recs[2].depth[0] = (uint16)ac_depth;
        recs[3].depth[0] = (uint16)ac_depth;
        xport_gte_execute(0x180001);
        recs[0].scr[2] = ac_scr;
        recs[2].scr[0] = ac_scr;
        recs[3].scr[0] = ac_scr;
        point = permutation & 3;
        uv[0] = triangle->uv[point];
        color[0] = triangle->color[point];
        scr[0] = triangle->scr[point];
        point = (permutation & 0xC) >> 2;
        uv[1] = triangle->uv[point];
        color[1] = triangle->color[point];
        scr[1] = triangle->scr[point];
        point = (permutation & 0x30) >> 4;
        uv[2] = triangle->uv[point];
        color[2] = triangle->color[point];
        scr[2] = triangle->scr[point];
        recs[0].scr[0] = scr[0];
        recs[1].scr[1] = scr[1];
        recs[2].scr[2] = scr[2];
        ab_flags = xport_gte_read_control(31);
        ab_scr = xport_gte_read_data(14);
        ab_depth = xport_gte_read_data(19);
        recs[1].depth[2] = (uint16)bc_depth;
        recs[2].depth[1] = (uint16)bc_depth;
        recs[3].depth[2] = (uint16)bc_depth;
        recs[1].scr[2] = bc_scr;
        recs[2].scr[1] = bc_scr;
        recs[3].scr[2] = bc_scr;
        recs[0].depth[1] = (uint16)ab_depth;
        recs[1].depth[0] = (uint16)ab_depth;
        recs[3].depth[1] = (uint16)ab_depth;
        recs[0].scr[1] = ab_scr;
        recs[1].scr[0] = ab_scr;
        recs[3].scr[1] = ab_scr;
        clut = triangle->clut;
        page = triangle->page;
        recs[0].clut = (uint16)clut;
        recs[1].clut = (uint16)clut;
        recs[2].clut = (uint16)clut;
        recs[3].clut = (uint16)clut;
        recs[0].page = (uint16)page;
        recs[1].page = (uint16)page;
        recs[2].page = (uint16)page;
        recs[3].page = (uint16)page;
        recs[0].uv[0] = (uint16)uv[0];
        recs[1].uv[1] = (uint16)uv[1];
        recs[2].uv[2] = (uint16)uv[2];
        uv_ac = subdiv_avg(uv[0], uv[2], 2);
        recs[2].uv[0] = (uint16)uv_ac;
        recs[3].uv[0] = (uint16)uv_ac;
        recs[0].uv[2] = (uint16)uv_ac;
        uv_bc = subdiv_avg(uv[1], uv[2], 2);
        recs[1].uv[2] = (uint16)uv_bc;
        recs[2].uv[1] = (uint16)uv_bc;
        recs[3].uv[2] = (uint16)uv_bc;
        code = triangle->color[0] >> 24;
        uv_ab = subdiv_avg(uv[0], uv[1], 2);
        recs[0].uv[1] = (uint16)uv_ab;
        recs[3].uv[1] = (uint16)uv_ab;
        recs[1].uv[0] = (uint16)uv_ab;
        recs[0].color[0] = color[0];
        recs[1].color[1] = color[1];
        recs[2].color[2] = color[2];
        color_ac = subdiv_avg(color[0], color[2], 3);
        recs[0].color[2] = color_ac;
        recs[2].color[0] = color_ac;
        recs[3].color[0] = color_ac;
        color_bc = subdiv_avg(color[1], color[2], 3);
        recs[1].color[2] = color_bc;
        recs[2].color[1] = color_bc;
        recs[3].color[2] = color_bc;
        color_ab = subdiv_avg(color[0], color[1], 3);
        recs[0].color[1] = color_ab;
        recs[3].color[1] = color_ab;
        recs[1].color[0] = color_ab;
        recs[0].color[0] = recs[0].color[0] & 0xFFFFFF | code << 24;
        recs[1].color[0] = recs[1].color[0] & 0xFFFFFF | code << 24;
        recs[2].color[0] = recs[2].color[0] & 0xFFFFFF | code << 24;
        recs[3].color[0] = recs[3].color[0] & 0xFFFFFF | code << 24;
        generated = ((sint32)ab_flags < 0 ? 16 : 0) | (ab_depth < near ? 2 : 0) | ((sint32)ac_flags < 0 ? 8 : 0) | (ac_depth < near ? 1 : 0) | ((sint32)bc_flags < 0 ? 32 : 0) | (bc_depth < near ? 4 : 0);
        if (generated & 7 && (sint32)next_depth >= 0)
            packet = level_subdiv_tsp_triangle(&recs[3], packet, generated, next_depth, near_depth);
        else
            packet = level_emit_subtriangle(&recs[3], packet, ac_depth, bc_depth, ab_depth);
        child = recs;
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = generated & 0x12 | (generated & 9) << 2;
        if (child_mask & 6 && depth)
        {
            child_mask |= mask & 9 << (permutation & 3);
            packet = level_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        }
        else
        {
            packet = level_emit_subtriangle(child, packet, depth_a, depth_b, child->depth[2]);
        }
        ++child;
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = (generated & 0x12) >> 1 | generated & 0x24 | mask & 9 << ((permutation & 0xC) >> 2);
        recurse = child_mask & 5 && (sint32)next_depth >= 0;
        if (recurse)
            packet = level_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        depth_c = child->depth[2];
        if (!recurse)
            packet = level_emit_subtriangle(child, packet, depth_a, depth_b, depth_c);
        ++child;
        depth_a = child->depth[0];
        depth_b = child->depth[1];
        child_mask = generated & 9 | (generated & 0x24) >> 1 | mask & 9 << ((permutation & 0x30) >> 4);
        recurse = child_mask & 3 && (sint32)next_depth >= 0;
        if (recurse)
            packet = level_subdiv_tsp_triangle(child, packet, child_mask, next_depth, near_depth);
        depth_c = child->depth[2];
        if (!recurse)
            packet = level_emit_subtriangle(child, packet, depth_a, depth_b, depth_c);
    }
    return packet;
}

uint32 level_draw_tsp_triangles(uint32 packet, uint32 end, TSP_REGION *region, uint32 *ordering_table)
{
    TSP_VIEW view;
    uint32 light_hits = 0;
    uint32 count, radius, light, idx, remaining;
    const TSP_NODE *leaf;
    const TSP_FACE *triangle, *next_triangle;
    TSP_VERTEX *point[3];
    uint32 ids[3], xy[3], z[3], colors[3], scrs[3], depths[3];
    uint32 classification, fog_depth, fog;
    uint32 factor, command, *tag, header, recursion_depth;
    FUNCTION_MARKER(0x80010B60, "SLUS_009.74");
    count = terrain.count;
    radius = terrain.radius;
    light = actors.light;
    if (light)
    {
        for (idx = 0; idx < 3; ++idx)
        {
            uint32 pos = (sint32)(actors.detached_light ? actors.light_pos.axis[idx] : registered_actor_slot(light)->motion.pos.axis[idx]) >> 16;
            view.center.axis[idx] = (sint16)pos;
            view.minimum.axis[idx] = (sint16)(pos - radius);
            view.maximum.axis[idx] = (sint16)(pos + radius);
        }
    }
    view.near_depth = terrain.near_depth;
    view.width = (uint16)level_disp.clip_width;
    view.height = (uint16)level_disp.clip_height;
    for (;;)
    {
        --count;
        if ((sint32)count < 0 || packet + 640 >= end)
            return packet;
        leaf = terrain.leaves[count];
        if (light)
            light_hits = level_light_overlaps_leaf(leaf, &view);
        remaining = leaf->face_count;
        if (!remaining)
            continue;
        triangle = leaf->faces;
        ids[0] = triangle->vertex[0];
        ids[1] = triangle->vertex[1];
        ids[2] = triangle->vertex[2];
        for (idx = 0; idx < 3; ++idx)
        {
            point[idx] = tsp_vertex(region, ids[idx]);
        }
        z[0] = point[0]->z_pad;
        xy[0] = point[0]->xy;
        xport_gte_write_data(1, z[0]);
        z[1] = point[1]->z_pad;
        xport_gte_write_data(0, xy[0]);
        xy[1] = point[1]->xy;
        xport_gte_write_data(3, z[1]);
        z[2] = point[2]->z_pad;
        xport_gte_write_data(2, xy[1]);
        xy[2] = point[2]->xy;
        xport_gte_write_data(5, z[2]);
        xport_gte_write_data(4, xy[2]);
        xport_gte_execute(0x280030);
        while (remaining)
        {
            --remaining;
            if (packet + 640 >= end)
                return packet;
            next_triangle = remaining ? triangle + 1 : triangle;
            classification = level_classify_tsp_triangle(next_triangle, region, &view);
            if (!classification)
            {
                for (idx = 0; idx < 3; ++idx)
                {
                    ids[idx] = view.next_ids[idx];
                }
                xport_gte_execute(0x280030);
                triangle = next_triangle;
                continue;
            }
            colors[0] = tsp_vertex(region, ids[0])->color;
            colors[1] = tsp_vertex(region, ids[1])->color;
            colors[2] = tsp_vertex(region, ids[2])->color;
            if (level_scene.lighting.count)
            {
                for (idx = 0; idx < 3; ++idx)
                {
                    if ((colors[idx] & 0xFF00FF) < 40)
                        colors[idx] = colors[idx] & 0xFF000000 | level_scene.lighting.colors[colors[idx] & 255].color & 0xFFFFFF;
                }
            }
            if (light && (sint32)(light_hits - 1) >= 0)
                level_light_tsp_triangle(region, &view, ids, colors);
            /* a scorch-only walk updates the shared vertices without emitting packets */
            if (!ordering_table)
            {
                for (idx = 0; idx < 3; ++idx)
                {
                    ids[idx] = view.next_ids[idx];
                }
                xport_gte_execute(0x280030);
                triangle = next_triangle;
                continue;
            }
            for (idx = 0; idx < 3; ++idx)
            {
                scrs[idx] = view.face.scr[idx];
            }
            fog_depth = (uint16)level_scene.lighting.fog_depth;
            POLY_GT3 *poly = packet_span(packet, sizeof(*poly));
            for (idx = 0; idx < 3; ++idx)
            {
                poly->p[idx].xy.xy = scrs[idx];
            }
            fog = classification < 2 && fog_depth < view.avg << 2;
            if (fog)
            {
                for (idx = 0; idx < 3; ++idx)
                {
                    depths[idx] = view.face.depth[idx];
                }
                xport_gte_write_data(6, colors[0]);
                factor = (depths[0] - fog_depth) * 2;
                if ((sint32)factor < 0)
                    factor = 0;
                else if (factor >= 4096)
                    factor = 4096;
                xport_gte_write_data(8, factor);
                xport_gte_execute(0x780010);
                factor = (depths[1] - fog_depth) * 2;
                if ((sint32)factor < 0)
                    factor = 0;
                else if (factor >= 4096)
                    factor = 4096;
                colors[0] = xport_gte_read_data(22);
                xport_gte_write_data(6, colors[1]);
                xport_gte_write_data(8, factor);
                xport_gte_execute(0x780010);
                factor = (depths[2] - fog_depth) * 2;
                if ((sint32)factor < 0)
                    factor = 0;
                else if (factor >= 4096)
                    factor = 4096;
                colors[1] = xport_gte_read_data(22);
                xport_gte_write_data(6, colors[2]);
                xport_gte_write_data(8, factor);
                xport_gte_execute(0x780010);
            }
            poly->p[0].rgbc.rgbc = colors[0];
            poly->p[1].rgbc.rgbc = colors[1];
            poly->p[0].attr = triangle->clut;
            if (fog)
                colors[2] = xport_gte_read_data(22);
            poly->p[2].rgbc.rgbc = colors[2];
            if (classification < 2)
            {
                xport_gte_execute(0x280030);
                tag = ordering_table + (view.avg >> 2);
                header = *tag;
                poly->tag = header | 0x09000000;
                *tag = gpu_packet_link((uintptr)poly);
                poly->p[1].uv.uv = triangle->uv[1];
                for (idx = 0; idx < 3; ++idx)
                {
                    ids[idx] = view.next_ids[idx];
                }
                poly->p[1].attr = (uint16)(triangle->page_flags & 0xFFF);
                poly->p[2].uv.uv = triangle->uv[2];
                poly->p[0].uv.uv = triangle->uv[0];
                poly->p[0].rgbc.code = (uint8)(triangle->page_flags & 0x4000 ? 0x36 : 0x34);
                packet += 40;
            }
            else
            {
                recursion_depth = terrain.subdiv_depth;
                command = triangle->page_flags & 0x4000 ? 0x36 : 0x34;
                for (idx = 0; idx < 3; ++idx)
                {
                    point[idx] = tsp_vertex(region, ids[idx]);
                    xy[idx] = point[idx]->xy;
                    view.face.pos[idx].x = (sint16)xy[idx];
                    view.face.pos[idx].y = (sint16)(xy[idx] >> 16);
                    view.face.pos[idx].z = (sint16)point[idx]->z_pad;
                    view.face.color[idx] = colors[idx];
                }
                ray_point_padding = view.face.pos[0].y;
                view.face.color[0] = colors[0] & 0xFFFFFF | command << 24;
                view.face.uv[0] = triangle->uv[0];
                view.face.clut = triangle->clut;
                view.face.uv[1] = triangle->uv[1];
                view.face.page = triangle->page_flags & 0xFFF;
                view.face.uv[2] = triangle->uv[2];
                packet = level_subdiv_tsp_triangle(&view.face, packet, classification >> 1, recursion_depth - 1, view.near_depth);
                for (idx = 0; idx < 3; ++idx)
                {
                    ids[idx] = view.next_ids[idx];
                }
                for (idx = 0; idx < 3; ++idx)
                {
                    point[idx] = tsp_vertex(region, ids[idx]);
                    xy[idx] = point[idx]->xy;
                    z[idx] = (uint16)point[idx]->z_pad;
                }
                for (idx = 0; idx < 3; ++idx)
                {
                    xport_gte_write_data(idx * 2, xy[idx]);
                    xport_gte_write_data(idx * 2 + 1, z[idx]);
                }
                xport_gte_execute(0x280030);
            }
            triangle = next_triangle;
        }
    }
}

static uint32 level_light_overlaps_leaf(const TSP_NODE *node, const TSP_VIEW *view)
{
    sint32 maximum_z, node_minimum_z;
    FUNCTION_MARKER(0x80011AB0, "SLUS_009.74");
    if (view->minimum.x >= node->bounds[3] || view->minimum.y >= node->bounds[4] || view->minimum.z >= node->bounds[5])
        return 0;
    maximum_z = view->maximum.z;
    node_minimum_z = node->bounds[2];
    if (node->bounds[0] >= view->maximum.x || node->bounds[1] >= view->maximum.y)
        return 0;
    return node_minimum_z < maximum_z;
}

static uint32 triangle_clip(uint32 scr, uint32 width, uint32 height)
{
    sint32 x = (sint16)scr, y = (sint16)(scr >> 16);
    return (x < 0 ? 1 : (uint32)x >= width ? 2 : 0) | (y < 0 ? 4 : (uint32)y >= height ? 8 : 0);
}

static uint32 level_classify_tsp_triangle(const TSP_FACE *next_triangle, TSP_REGION *region, TSP_VIEW *view)
{
    TSP_VERTEX *vertex_a, *vertex_b, *vertex_c;
    uint32 first_z, second_z, third_z, first_xy, third_xy;
    uint32 first_depth, second_depth, third_depth, scr0, scr1, scr2, flags;
    uint32 high, low, avg, split = 0, near, width, height, first_clip, second_clip;
    sint32 area;
    FUNCTION_MARKER(0x80011214, "SLUS_009.74");
    view->next_ids[0] = next_triangle->vertex[0];
    vertex_a = tsp_vertex(region, next_triangle->vertex[0]);
    view->next_ids[1] = next_triangle->vertex[1];
    view->next_ids[2] = next_triangle->vertex[2];
    vertex_b = tsp_vertex(region, next_triangle->vertex[1]);
    /* the original uses MFC2 data register31, not the FLAG control register */
    flags = xport_gte_read_data(31);
    vertex_c = tsp_vertex(region, view->next_ids[2]);
    xport_gte_execute(0x1400006);
    first_z = vertex_a->z_pad;
    first_xy = vertex_a->xy;
    area = xport_gte_read_data(24);
    xport_gte_write_data(0, first_xy);
    xport_gte_write_data(1, first_z);
    second_z = vertex_b->z_pad;
    first_depth = xport_gte_read_data(17);
    scr0 = xport_gte_read_data(12);
    view->face.depth[0] = (uint16)first_depth;
    view->face.scr[0] = scr0;
    third_z = vertex_c->z_pad;
    xport_gte_write_data(2, vertex_b->xy);
    xport_gte_write_data(3, second_z);
    second_depth = xport_gte_read_data(18);
    scr1 = xport_gte_read_data(13);
    third_xy = vertex_c->xy;
    view->face.depth[1] = (uint16)second_depth;
    view->face.scr[1] = scr1;
    xport_gte_write_data(4, third_xy);
    xport_gte_write_data(5, third_z);
    if (flags & 0x80000000 && flags & 0x7FF98000)
        return 0;
    third_depth = xport_gte_read_data(19);
    if (area <= 0)
        return 0;
    scr2 = xport_gte_read_data(14);
    low = first_depth < second_depth ? first_depth : second_depth;
    high = first_depth < second_depth ? second_depth : first_depth;
    if (third_depth <= low)
        low = third_depth;
    if (high < third_depth)
        high = third_depth;
    near = view->near_depth;
    avg = (high * 3 + low) >> 4;
    view->face.depth[2] = (uint16)third_depth;
    view->face.scr[2] = scr2;
    view->avg = avg;
    if (near)
    {
        near <<= 2;
        if (first_depth < near)
            split |= 1;
        if (second_depth < near)
            split |= 2;
        if (third_depth < near)
            split |= 4;
    }
    if (high < 10 && avg < 16)
        return 0;
    width = view->width;
    if (avg >> 2 >= 512)
        return 0;
    height = view->height;
    first_clip = triangle_clip(scr0, width, height);
    second_clip = triangle_clip(scr1, width, height);
    if (first_clip & second_clip & triangle_clip(scr2, width, height))
        return 0;
    return split ? split << 1 : 1;
}

static sint32 light_quotient(uint32 distance, uint32 divisor)
{
    sint32 numerator = distance << 8, denominator = divisor;
    /* retain the defined MIPS quotient for zero and overflow */
    if (!denominator)
        return numerator < 0 ? 1 : -1;
    if (numerator == (sint32)0x80000000 && denominator == -1)
        return numerator;
    return numerator / denominator;
}

static void level_light_tsp_triangle(TSP_REGION *region, const TSP_VIEW *view, const uint32 ids[3], uint32 colors[3])
{
    uint32 idx_a, idx_b, idx_c, xy0, xy1, xy2, distances[3], enabled;
    uint32 mac1, mac2, mac3, radius, idx, axis;
    uint32 color, channel, factor, output;
    sint32 z0, z1, z2, center_x, center_y, center_z, scale, lit_channel;
    FUNCTION_MARKER(0x800114B0, "SLUS_009.74");
    idx_a = ids[0];
    idx_b = ids[1];
    xy0 = tsp_vertex(region, idx_a)->xy;
    z0 = (sint16)tsp_vertex(region, idx_a)->z_pad;
    center_y = view->center.y;
    center_x = view->center.x;
    center_z = view->center.z;
    xport_gte_write_data(9, (sint16)xy0 - center_x);
    xport_gte_write_data(10, ((sint32)xy0 >> 16) - center_y);
    xport_gte_write_data(11, z0 - center_z);
    xy1 = tsp_vertex(region, idx_b)->xy;
    idx_c = ids[2];
    xport_gte_execute(0xA00428);
    z1 = (sint16)tsp_vertex(region, idx_b)->z_pad;
    mac1 = xport_gte_read_data(25);
    mac2 = xport_gte_read_data(26);
    mac3 = xport_gte_read_data(27);
    xport_gte_write_data(9, (sint16)xy1 - center_x);
    xy2 = tsp_vertex(region, idx_c)->xy;
    xport_gte_write_data(10, ((sint32)xy1 >> 16) - center_y);
    xport_gte_write_data(11, z1 - center_z);
    distances[0] = mac1 + mac2 + mac3;
    z2 = (sint16)tsp_vertex(region, idx_c)->z_pad;
    xport_gte_execute(0xA00428);
    mac1 = xport_gte_read_data(25);
    mac2 = xport_gte_read_data(26);
    mac3 = xport_gte_read_data(27);
    xport_gte_write_data(9, (sint16)xy2 - center_x);
    xport_gte_write_data(10, ((sint32)xy2 >> 16) - center_y);
    xport_gte_write_data(11, z2 - center_z);
    distances[1] = mac1 + mac2 + mac3;
    xport_gte_execute(0xA00428);
    enabled = terrain.light_enabled;
    mac1 = xport_gte_read_data(25);
    mac2 = xport_gte_read_data(26);
    mac3 = xport_gte_read_data(27);
    distances[2] = mac1 + mac2 + mac3;
    if (enabled)
    {
        radius = terrain.radius_sq;
        for (idx = 0; idx < 3; ++idx)
        {
            if (distances[idx] > radius)
                continue;
            TSP_VERTEX *vertex = tsp_vertex(region, ids[idx]);
            terrain.colors_changed = 1;
            color = vertex->color;
            scale = (sint32)(0x10000 - (uint32)light_quotient(distances[idx], (idx == 0 ? (sint32)radius >> 8 : radius >> 8))) >> 3;
            for (axis = 0; axis < 3; ++axis)
            {
                channel = color >> (axis * 8) & 255;
                lit_channel = channel - ((sint32)(channel * scale) >> 16);
                if (lit_channel < 1)
                    lit_channel = 1;
                vertex->color = vertex->color & ~(255u << (axis * 8)) | (uint32)(uint8)lit_channel << (axis * 8);
            }
            distances[idx] = (distances[idx] << 8) >> 8;
        }
    }
    radius = terrain.radius_sq;
    for (idx = 0; idx < 3; ++idx)
    {
        if (distances[idx] > radius)
            continue;
        factor = 0x10000 - (uint32)light_quotient(distances[idx], radius >> 8);
        color = colors[idx];
        output = 0;
        for (axis = 0; axis < 3; ++axis)
        {
            channel = (color >> (axis * 8) & 255) + ((factor * (uint32)terrain.light_rgb[axis]) >> 16);
            if (channel >= 256)
                channel = 255;
            output |= channel << (axis * 8);
        }
        colors[idx] = output;
    }
}
