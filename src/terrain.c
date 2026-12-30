#include "terrain.h"
#include "hd.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "assets.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "game_main.h"
#include "heap.h"
#include "level2p_world.h"
#include "level_world.h"
#include "models.h"
#include "regions.h"
#include "render.h"
#include "triangles.h"

static sint32 tsp_region_is_live(const TSP_REGION *region);

LEVEL_COMPARTMENTS compartments;

void stream_compartment_file(uint32 peer_overlay, const char *filename, uint32 filename_bytes, uint32 idx)
{
    TSP_REGION *region = tsp_region(idx);
    sint32 frame;
    region->bytes = 0;
    region->allocation = 0;
    region->streaming = 1;
    if (begin_asset_stream(peer_overlay, filename, filename_bytes, 0, 10000, NULL, region))
        region->bytes = level_files.streams[0].size;
    frame = level_timing.frames;
    compartments.reading = idx;
    printf("Starting Compartment stream %s at frame %d\n", filename, frame);
}

char *compartment_filename(sint32 number)
{
    const char *prefix = compartments.prefix;
    size_t len = strlen(prefix), capacity = len + 16;
    char *filename;
    if (capacity < len)
    {
        runtime_error("TSP filename size overflow", (uint32)number);
        return NULL;
    }
    filename = malloc(capacity);
    if (!filename)
    {
        runtime_error("TSP filename allocation failed", (uint32)number);
        return NULL;
    }
    if (snprintf(filename, capacity, "%s%d.tsp", prefix, number) < 0)
    {
        free(filename);
        runtime_error("TSP filename formatting failed", (uint32)number);
        return NULL;
    }
    return filename;
}

void load_compartment_file(uint32 peer_overlay, const char *filename, uint32 filename_bytes, uint32 idx)
{
    read_tsp_file(peer_overlay, filename, filename_bytes, tsp_region(idx));
    if (peer_overlay)
    {
        if (!multiplayer_decode_compartment(idx))
            fputs("TSP DATA is bogus\n", stdout);
    }
    else
    {
        if (!level_decode_compartment(idx))
            fputs("TSP DATA is bogus\n", stdout);
    }
}

uint32 bsp_require_live_res(const TSP_REGION *region, uint32 pending_capacity)
{
    if (!tsp_region_is_live(region))
        runtime_error("Missing live TSP region", pending_capacity);
    if (!(active_module == 1 && pending_capacity == 32) && !(active_module == 2 && (pending_capacity == 32 || pending_capacity == 49)))
    {
        runtime_error("Invalid BSP traversal profile", pending_capacity);
    }
    return VISIBLE_LEAF_LIMIT;
}

void tsp_res_forget(uint32 allocation)
{
    uint32 slot;
    for (slot = 0; slot < 4; ++slot)
    {
        TSP_REGION *region = &compartments.regions[slot];
        if (!allocation || region->reservation == allocation)
            region->reservation = 0;
        if (!allocation || region->allocation == allocation)
        {
            region->allocation = 0;
            region->bytes = 0;
            region->root = NULL;
        }
    }
}

TSP_REGION *tsp_region(uint32 idx)
{
    if (idx >= 4)
        runtime_error("TSP region index", idx);
    return &compartments.regions[idx];
}

static const TSP_FACE *tsp_leaf_faces(const TSP_REGION *region, uint32 offset, uint32 count)
{
    uint32 start = offset / 16;
    if (offset & 15 || !count || start >= region->face_count || count > region->face_count - start)
    {
        runtime_error("TSP leaf face range", offset);
    }
    return &region->faces[start];
}

TSP_VERTEX *tsp_vertex(TSP_REGION *region, uint32 idx)
{
    if (idx >= region->vertex_count)
        runtime_error("TSP vertex index", idx);
    return &region->vertices[idx];
}

static void decode_visibility_tree(TSP_REGION *region, uint32 end)
{
    uint32 offsets[453], i, axis;
    const uint8 *tsp_bytes = region->file;
    uint32 start, count, cursor;
    memcpy(&start, tsp_bytes + 8, 4);
    memcpy(&count, tsp_bytes + 4, 4);
    cursor = start;
    if (start < 64 || start & 3 || start >= end || !count || count > 453)
    {
        runtime_error("Invalid TSP visibility tree", start);
    }
    for (i = 0; i < count; ++i)
    {
        TSP_NODE *node = &region->nodes[i];
        if (end - cursor < 28)
            runtime_error("Truncated TSP node", cursor);
        const uint8 *src = tsp_bytes + cursor;
        offsets[i] = cursor - start;
        *node = (TSP_NODE){0};
        for (axis = 0; axis < 6; ++axis)
        {
            memcpy(&node->bounds[axis], src + axis * 2, 2);
        }
        memcpy(&node->face_count, src + 12, 4);
        memcpy(&node->visibility, src + 16, 4);
        memcpy(&node->regions, src + 20, 4);
        if (node->face_count)
        {
            uint32 face_offset;
            memcpy(&face_offset, src + 24, 4);
            node->faces = tsp_leaf_faces(region, face_offset, node->face_count);
            cursor += 28;
        }
        else
        {
            if (end - cursor < 36)
                runtime_error("Truncated TSP branch", cursor);
            cursor += 36;
        }
    }
    if (cursor != end)
        runtime_error("Invalid TSP node extent", cursor);
    for (i = 0; i < count; ++i)
    {
        TSP_NODE *node = &region->nodes[i];
        if (node->face_count)
            continue;
        for (axis = 0; axis < 3; ++axis)
        {
            sint32 link;
            memcpy(&link, tsp_bytes + start + offsets[i] + 24 + axis * 4, 4);
            if (link < 0)
                continue;
            /* every child follows its parent in the shipped trees */
            uint32 low = i + 1, high = count;
            while (low < high)
            {
                uint32 mid = low + (high - low) / 2;
                if (offsets[mid] < (uint32)link)
                    low = mid + 1;
                else
                    high = mid;
            }
            if (low >= count || offsets[low] != (uint32)link)
            {
                runtime_error("Invalid TSP child link", (uint32)link);
            }
            node->children[axis] = &region->nodes[low];
        }
    }
    region->root = region->nodes;
}

void tsp_apply_face_frame(uint32 slot, const TSP_ANIMATION *anim)
{
    TSP_REGION *region = tsp_region(slot);
    uint64 offset = anim->frames_offset + (uint64)anim->frame * anim->face_count * 10;
    if (offset + 10u * anim->face_count > region->bytes || (uint64)anim->indices_offset + 2u * anim->face_count > region->bytes)
        runtime_error("Animated TSP frame", anim->frame);
    for (uint32 i = 0; i < anim->face_count; ++i)
    {
        uint16 index;
        memcpy(&index, region->file + anim->indices_offset + 2 * i, 2);
        if (index >= region->face_count)
            runtime_error("Animated TSP face", index);
        TSP_FACE *face = &region->faces[index];
        uint16 data[5];
        memcpy(data, region->file + offset + 10 * i, sizeof(data));
        if (face->uv[0] == data[0] && face->clut == data[1] && face->uv[1] == data[2] && face->page_flags == data[3] && face->uv[2] == data[4])
            continue;
        hd_face_changed(slot, index, face->page_flags ^ data[3]);
        face->uv[0] = data[0];
        face->clut = data[1];
        face->uv[1] = data[2];
        face->page_flags = data[3];
        face->uv[2] = data[4];
    }
}

void decode_tsp_geometry(TSP_REGION *region, uint32 idx)
{
    const uint8 *tsp_bytes = region->file;
    uint32 positions, colors, count = 0, color_count, i, faces;
    region->root = NULL;
    region->face_count = 0;
    region->vertex_count = 0;
    if (!region->bytes)
        return;
    if (active_module != 1 && active_module != 2)
        runtime_error("TSP overlay", idx);
    if (region != tsp_region(idx) || region->bytes < 64)
        runtime_error("TSP header", idx);
    memcpy(&color_count, tsp_bytes + 36, 4);
    memcpy(&count, tsp_bytes + 20, 2);
    memcpy(&positions, tsp_bytes + 24, 4);
    memcpy(&colors, tsp_bytes + 40, 4);
    if (count > 2344 || count != color_count || positions > region->bytes || count > (region->bytes - positions) / 8 || colors > region->bytes || count > (region->bytes - colors) / 4)
    {
        runtime_error("TSP vertex tables", idx);
    }
    for (i = 0; i < count; ++i)
    {
        TSP_VERTEX *vertex = &region->vertices[i];
        memcpy(&vertex->xy, tsp_bytes + positions + i * 8, 4);
        memcpy(&vertex->z_pad, tsp_bytes + positions + i * 8 + 4, 4);
        memcpy(&vertex->color, tsp_bytes + colors + i * 4, 4);
    }
    region->vertex_count = count;
    memcpy(&faces, tsp_bytes + 16, 4);
    if (faces > positions || positions - faces & 15 || (positions - faces) / 16 > 2372)
    {
        runtime_error("TSP face table", idx);
    }
    region->face_count = (positions - faces) / 16;
    for (i = 0; i < region->face_count; ++i)
    {
        TSP_FACE *face = &region->faces[i];
        const uint8 *src = tsp_bytes + faces + i * 16;
        memcpy(&face->vertex[0], src, 2);
        memcpy(&face->vertex[1], src + 2, 2);
        memcpy(&face->vertex[2], src + 4, 2);
        memcpy(&face->uv[0], src + 6, 2);
        memcpy(&face->clut, src + 8, 2);
        memcpy(&face->uv[1], src + 10, 2);
        memcpy(&face->page_flags, src + 12, 2);
        memcpy(&face->uv[2], src + 14, 2);
    }
    decode_visibility_tree(region, faces);
    hd_forget_region(idx);
}

void read_tsp_file(uint32 image, const char *filename, uint32 filename_bytes, TSP_REGION *region)
{
    char path[128], cached_name[128];
    uint32 path_bytes, bytes, logical_size;
    FILE_ENTRY *cached;
    uint8 *tsp_bytes;
    if (image > 1 || active_module != image + 1)
        runtime_error("TSP file belongs to a different overlay", image);
    region->bytes = 0;
    region->allocation = 0;
    region->streaming = 0;
    path_bytes = asset_cache_path(path, sizeof(path), filename, filename_bytes);
    cached = file_cache_lookup(path, path_bytes);
    if (cached)
    {
        if (!asset_copy_path(cached->id, cached_name, sizeof(cached_name), &logical_size) || cached->size > logical_size)
        {
            return;
        }
    }
    tsp_bytes = read_asset_bytes(cached ? cached_name : path, &bytes);
    if (!tsp_bytes)
        return;
    if (cached && bytes != logical_size)
    {
        free(tsp_bytes);
        return;
    }
    if (cached)
        bytes = cached->size;
    if (!bytes || bytes >= sizeof(region->file) || region->reservation && bytes > compartments.largest_file)
        runtime_error("Invalid TSP file size", bytes);
    region->allocation = region->reservation ? region->reservation : game_heap_allocate(bytes + 1);
    if (region->allocation)
    {
        memcpy(region->file, tsp_bytes, bytes);
        region->file[bytes] = 0;
        region->bytes = bytes;
    }
    free(tsp_bytes);
}

static sint32 tsp_region_is_live(const TSP_REGION *region)
{
    uint32 slot;
    if (!region || !region->root || !region->bytes || !region->allocation || active_module != 1 && active_module != 2)
        return 0;
    for (slot = 0; slot < 4; ++slot)
    {
        if (&compartments.regions[slot] == region)
            return !region->streaming || compartments.reading != slot;
    }
    return 0;
}

void load_triangle_vertices(const SCENE_MATERIAL *material, uint32 packed)
{
    for (uint32 i = 0; i < 3; ++i)
    {
        const sint16 *point = model_point(material, packed >> (10 * i) & 1023);
        xport_gte_write_data(i * 2, (uint16)point[0] | (uint32)(uint16)point[1] << 16);
        xport_gte_write_data(i * 2 + 1, (uint16)point[2] | (uint32)(uint16)point[3] << 16);
    }
}

void visibility_project(const uint32 point[2])
{
    xport_gte_write_data(0, point[0]);
    xport_gte_write_data(1, point[1]);
    xport_gte_execute(0x180001);
}

static void visibility_corner_halves(const VIEW_FRUSTUM *camera, uint32 plane, const uint16 *minimum, const uint16 *maximum, uint32 point[2])
{
    uint32 signs[3], x, y, z;
    if (plane == 0)
    {
        signs[1] = camera->planes[plane].n.wrap.y;
        signs[0] = camera->planes[plane].n.wrap.x;
    }
    else
    {
        signs[0] = camera->planes[plane].n.wrap.x;
        signs[1] = camera->planes[plane].n.wrap.y;
    }
    signs[2] = camera->planes[plane].n.wrap.z;
    x = ((sint32)signs[0] < 0 ? minimum : maximum)[0];
    y = ((sint32)signs[1] < 0 ? minimum : maximum)[1];
    z = ((sint32)signs[2] < 0 ? minimum : maximum)[2];
    point[0] = x | y << 16;
    point[1] = z;
}

uint32 model_visibility_bounds(uint32 peer_overlay, const uint16 *minimum, const uint16 *maximum)
{
    const VIEW_FRUSTUM *camera;
    uint32 point[2], depth;
    sint32 coord;
    camera = peer_overlay ? registered_actor_slot(actors.active_camera)->frustum : registered_actor_slot(actors.cameras[0])->frustum;
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    visibility_corner_halves(camera, 0, minimum, maximum, point);
    visibility_project(point);
    visibility_corner_halves(camera, 1, minimum, maximum, point);
    if (xport_gte_read_control(31) & 0x40000)
        return 0;
    visibility_project(point);
    visibility_corner_halves(camera, 2, minimum, maximum, point);
    if ((sint32)((sint16)xport_gte_read_data(14)) < 0)
        return 0;
    visibility_project(point);
    visibility_corner_halves(camera, 3, minimum, maximum, point);
    coord = (sint16)xport_gte_read_data(14);
    if (coord > ((sint32)level_disp.clip_width))
        return 0;
    visibility_project(point);
    visibility_corner_halves(camera, 4, minimum, maximum, point);
    coord = (sint16)(xport_gte_read_data(14) >> 16);
    if (coord < 0)
        return 0;
    visibility_project(point);
    visibility_corner_halves(camera, 5, minimum, maximum, point);
    coord = (sint16)(xport_gte_read_data(14) >> 16);
    if (coord > ((sint32)level_disp.clip_height))
        return 0;
    visibility_project(point);
    depth = xport_gte_read_data(19);
    return (sint32)(depth << 16) <= (sint32)camera->far_depth;
}
