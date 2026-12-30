#include "hd.h"
#include "level2p_terrain.h"

#include <stdio.h>
#include <stdlib.h>

#include "actors.h"
#include "diagnostics.h"
#include "geometry.h"
#include "heap.h"
#include "level2p_actors.h"
#include "level2p_body.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_display.h"
#include "level2p_scene.h"
#include "level2p_world.h"
#include "models.h"
#include "regions.h"
#include "render.h"
#include "surfaces.h"
#include "terrain.h"
#include "triangles.h"

static sint32 multiplayer_sample_actor_ground(uint32 owner, uint32 *n_out);
static uint32 multiplayer_create_height_limit(SCENE_DESCRIPTOR *instance);
static void multiplayer_remove_pending_height_limit(void);
static void multiplayer_collect_visible_nodes(const TSP_REGION *region);
static VIEW_PLANE *multiplayer_initialize_plane(VIEW_PLANE *plane);

uint32 multiplayer_actor_ground_height(uint32 owner, uint32 *n_out)
{
    FUNCTION_MARKER(0x8005BDE4, "LEVEL2P.BIN");
    /* native calls omit the original CPU scratchpad stack switch */
    return (sint16)multiplayer_sample_actor_ground(owner, n_out);
}

static sint32 multiplayer_sample_actor_ground(uint32 owner, uint32 *n_out)
{
    FUNCTION_MARKER(0x8005BD4C, "LEVEL2P.BIN");
    return query_actor_ground(1, owner, n_out);
}

sint32 multiplayer_query_ground(const uint32 *pos, uint32 *surface_out, uint32 *n_out)
{
    FUNCTION_MARKER(0x8005BBFC, "LEVEL2P.BIN");
    return ground_query_at_point(1, pos, surface_out, n_out);
}

void multiplayer_collect_ground_groups(void)
{
    FUNCTION_MARKER(0x8005B490, "LEVEL2P.BIN");
    collect_col_groups(&col_world.ground);
}

COLLISION_GROUP *multiplayer_ground_grp_at(uint32 x, uint32 z, uint32 grp_idx)
{
    COLLISION_GROUP *ground_grp;
    FUNCTION_MARKER(0x8005B504, "LEVEL2P.BIN");
    ground_grp = col_world.ground.grps[grp_idx];
    if ((sint32)x < ground_grp->min_x || ground_grp->max_x < (sint32)x)
        return NULL;
    if ((sint32)z < ground_grp->min_z || ground_grp->max_z < (sint32)z)
        return NULL;
    return ground_grp;
}

static uint32 multiplayer_ground_candidate(const uint32 *pos, uint32 *leaf_out, uint32 *n_out)
{
    FUNCTION_MARKER(0x8005BAA8, "LEVEL2P.BIN");
    return ground_candidate_at_point(1, pos, leaf_out, n_out);
}

static uint32 multiplayer_ground_tree_height(const sint16 *point, uint32 *leaf_out, uint32 *face_out)
{
    FUNCTION_MARKER(0x8005B9A4, "LEVEL2P.BIN");
    return ground_tree_at_point(1, point, leaf_out, face_out);
}

static uint32 multiplayer_ground_leaf_height(const sint16 *pos, const COLLISION_FACE *faces, const sint16 *indices, uint32 count, uint32 *idx_out)
{
    FUNCTION_MARKER(0x8005B810, "LEVEL2P.BIN");
    return ground_faces(1, pos, faces, indices, (sint32)count, idx_out);
}

static uint32 multiplayer_ground_polygon_contains(const SVECTOR *point, const COLLISION_FACE *polygon)
{
    COLLISION_GROUP *grp;
    const SVECTOR *vertices, *vertex_a, *vertex_b, *vertex_c;
    const SVECTOR *n;
    uint32 point_xz, vertex_a_xz, vertex_b_xz, vertex_c_xz;
    sint32 minimum_z, maximum_z;
    FUNCTION_MARKER(0x8005B570, "LEVEL2P.BIN");
    grp = col_world.ground.sel;
    vertices = grp->vertices;
    vertex_a = vertices + polygon->vertices[0];
    vertex_b = vertices + polygon->vertices[1];
    vertex_c = vertices + polygon->vertices[2];
    n = grp->normals + polygon->n;
    if (n->vy > 0 || point->vx < vertex_a->vx || (vertex_b->vx < vertex_c->vx ? (sint32)vertex_c->vx : (sint32)vertex_b->vx) < point->vx)
        return 0;
    minimum_z = vertex_a->vz < vertex_b->vz ? (sint32)vertex_a->vz : (sint32)vertex_b->vz;
    if (vertex_c->vz < minimum_z)
        minimum_z = vertex_c->vz;
    if (point->vz < minimum_z)
        return 0;
    maximum_z = vertex_a->vz < vertex_b->vz ? (sint32)vertex_b->vz : (sint32)vertex_a->vz;
    if (maximum_z < vertex_c->vz)
        maximum_z = vertex_c->vz;
    if (maximum_z < point->vz)
        return 0;
    point_xz = (uint16)point->vx | (uint32)(uint16)point->vz << 16;
    vertex_a_xz = ((uint16)vertex_a->vx) | (uint32)((uint16)vertex_a->vz) << 16;
    vertex_b_xz = ((uint16)vertex_b->vx) | (uint32)((uint16)vertex_b->vz) << 16;
    xport_gte_write_data(12, vertex_a_xz);
    xport_gte_write_data(13, vertex_b_xz);
    xport_gte_write_data(14, point_xz);
    xport_gte_execute(0x1400006);
    vertex_c_xz = ((uint16)vertex_c->vx) | (uint32)((uint16)vertex_c->vz) << 16;
    if ((sint32)xport_gte_read_data(24) > 0)
        return 0;
    xport_gte_write_data(12, vertex_b_xz);
    xport_gte_write_data(13, vertex_c_xz);
    xport_gte_write_data(14, point_xz);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
        return 0;
    xport_gte_write_data(12, vertex_c_xz);
    xport_gte_write_data(13, vertex_a_xz);
    xport_gte_write_data(14, point_xz);
    xport_gte_execute(0x1400006);
    return (sint32)xport_gte_read_data(24) <= 0;
}

static sint32 multiplayer_ground_polygon_height(const COLLISION_FACE *face, const SVECTOR *pos)
{
    COLLISION_GROUP *grp;
    const SVECTOR *vertex, *vertex_base;
    const SVECTOR *n, *n_base;
    sint32 divisor;
    FUNCTION_MARKER(0x8005B73C, "LEVEL2P.BIN");
    grp = col_world.ground.sel;
    n_base = grp->normals;
    vertex_base = grp->vertices;
    n = n_base + face->n;
    vertex = vertex_base + face->vertices[0];
    divisor = n->vy;
    if ((divisor < 0 ? -divisor : divisor) <= 256)
        return vertex->vy;

    /* magnitude admission excludes both original division traps */
    return (sint16)(((sint32)(0 - ((uint32)(sint32)n->vx * (uint32)(sint32)pos->vx + (uint32)(sint32)n->vz * (uint32)(sint32)pos->vz + ((uint32)(sint32)face->distance << 15)))) / divisor);
}

uint32 multiplayer_create_player_or_height_limit(uint32 kind, SCENE_DESCRIPTOR *parameter)
{
    FUNCTION_MARKER(0x8005C838, "LEVEL2P.BIN");
    if (kind == 1)
        return multiplayer_create_player();
    if (kind == 0x4C)
        return multiplayer_create_height_limit(parameter);
    return 0;
}

static void multiplayer_apply_player_height_limit(uint32 owner)
{
    uint32 player, distance, limit, height, idx;
    ACTOR_SLOT *limit_actor;
    FUNCTION_MARKER(0x8005C8A0, "LEVEL2P.BIN");
    for (idx = 0; idx < 2; ++idx)
    {
        player = actors.players[idx];
        limit_actor = registered_actor_slot(owner);
        distance = multiplayer_approximate_distance_xz(owner, player);
        limit = limit_actor->height_limit.radius;
        if ((sint32)distance <= (sint32)limit)
        {
            height = registered_actor_slot(player)->motion.pos.wrap.y;
            limit = limit_actor->height_limit.height;
            if ((sint32)limit <= (sint32)height)
                registered_actor_slot(player)->player.height_limit = limit;
        }
    }
}

static uint32 multiplayer_create_height_limit(SCENE_DESCRIPTOR *instance)
{
    uint32 owner, flags, value, height;
    ACTOR_SLOT *limit_actor;
    FUNCTION_MARKER(0x8005C968, "LEVEL2P.BIN");
    if (level_scene.pending_height_limit == instance)
        level_scene.pending_height_limit = 0;
    else
        multiplayer_remove_pending_height_limit();
    owner = multiplayer_allocate_actor(0, 8, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
    {
        if (instance)
        {
            /* the interior scene record always fails the heap checksum */
            if (xport_bios_enter_critical())
                xport_bios_exit_critical();
#ifdef _DEBUG
            fputs("WARNING - Attempt to free an invalid or corrupt memory block !\n", stdout);
            fflush(stdout);
#endif
        }
        return 0;
    }
    registered_actor_slot(owner)->kind = 0x4C;
    registered_actor_slot(owner)->roles = 0x203;
    registered_actor_slot(owner)->update = multiplayer_apply_player_height_limit;
    registered_actor_slot(owner)->destroy = multiplayer_release_actor;
    flags = registered_actor_slot(owner)->flags;
    limit_actor = registered_actor_slot(owner);
    registered_actor_slot(owner)->col_mask = 0;
    registered_actor_slot(owner)->draw = NULL;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->flags = flags | 0x20000;
    multiplayer_place_actor(owner, instance);
    /* original successful path dereferences parameter without a guard */
    limit_actor->height_limit.radius = ((uint32)(sint32)instance->placement.extents.x);
    value = instance->placement.extents.y;
    height = registered_actor_slot(owner)->motion.pos.wrap.y;
    limit_actor->height_limit.height = height - (value << 16);
    multiplayer_build_actor_matrix(owner);
    multiplayer_refresh_col_bounds(owner);
    return owner;
}

static void multiplayer_remove_pending_height_limit(void)
{
    SCENE_DESCRIPTOR *instance, *value;
    uint32 flags, current;
    FUNCTION_MARKER(0x8005CAB8, "LEVEL2P.BIN");
    instance = level_scene.pending_height_limit;
    if (!instance)
        return;
    flags = instance->flags;
    level_scene.pending_height_limit = 0;
    if (!(flags & 1))
        return;
    current = actor_id(actors.head);
    /* the original object list assumes no cycles */
    while (current)
    {
        value = registered_actor_slot(current)->desc;
        if (value == instance)
        {
            multiplayer_remove_actor(current);
            return;
        }
        current = actor_id(registered_actor_slot(current)->next);
    }
}

void multiplayer_defer_height_limit_removal(SCENE_DESCRIPTOR *instance)
{
    SCENE_DESCRIPTOR *prev;
    FUNCTION_MARKER(0x8005CB34, "LEVEL2P.BIN");
    prev = level_scene.pending_height_limit;
    if (prev == instance)
        return;
    if (prev)
    {
        multiplayer_remove_pending_height_limit();
        level_scene.pending_height_limit = 0;
    }
    level_scene.pending_height_limit = instance;
}

sint32 multiplayer_query_floor(const uint32 *pos, uint32 *surface_output, uint32 mode, uint32 *n_output, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003F140, "LEVEL2P.BIN");
    return query_surface_floor(1, pos, surface_output, mode, n_output, flag1, flag2);
}

void multiplayer_collect_surface_groups(void)
{
    FUNCTION_MARKER(0x8003EF14, "LEVEL2P.BIN");
    collect_col_groups(&col_world.surface);
}

COLLISION_GROUP *multiplayer_surface_grp_at(sint32 x, sint32 z, uint32 idx)
{
    COLLISION_GROUP *bounds;
    FUNCTION_MARKER(0x8003EF88, "LEVEL2P.BIN");
    bounds = col_world.surface.grps[idx];

    if (x < bounds->min_x || bounds->max_x < x)
        return NULL;

    if (z < bounds->min_z || bounds->max_z < z)
        return NULL;
    return bounds;
}

sint32 multiplayer_surface_n(const uint32 *pos, uint32 *surface, uint32 mode, uint32 *info, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003EC18, "LEVEL2P.BIN");
    sint16 point[3];
    point[0] = (sint16)(pos[0] >> 16);
    point[1] = (sint16)(pos[1] >> 16);
    point[2] = (sint16)(pos[2] >> 16);
    return surface_n(1, point, surface, mode, info, flag1, flag2);
}

static sint32 multiplayer_surface_point_height(const sint16 *pos, uint32 *surface, uint32 *idx_output, uint32 flags)
{
    FUNCTION_MARKER(0x8003DEE0, "LEVEL2P.BIN");
    return surface_height_copy(pos, surface, idx_output, flags, col_world.surface.sel);
}

static sint32 multiplayer_surface_tree_height(const sint16 *pos, uint32 *surface, uint32 *idx_output, uint32 flags)
{
    FUNCTION_MARKER(0x8003DDCC, "LEVEL2P.BIN");
    return surface_tree_height_grp(pos, surface, idx_output, flags, col_world.surface.sel);
}

static sint32 multiplayer_surface_leaf_height(const sint16 *pos, const COLLISION_FACE *faces, const sint16 *indices, sint16 count, uint32 *idx_output, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003DC48, "LEVEL2P.BIN");
    return surface_faces_height_grp(pos, faces, indices, count, idx_output, flag1, flag2, col_world.surface.sel);
}

static uint32 multiplayer_surface_contains_point(const sint16 *pos, const COLLISION_FACE *face)
{
    FUNCTION_MARKER(0x8003D9A8, "LEVEL2P.BIN");
    return face_contains_grp(pos, face, col_world.surface.sel);
}

static sint32 multiplayer_surface_plane_height(const COLLISION_FACE *face, const sint16 *pos)
{
    FUNCTION_MARKER(0x8003DB74, "LEVEL2P.BIN");
    return face_height_grp(face, pos, col_world.surface.sel);
}

uint32 multiplayer_trace_surface(const uint32 *end, const uint32 *start, RAY_RESULT *hit, uint32 flags)
{
    FUNCTION_MARKER(0x8003EDDC, "LEVEL2P.BIN");
    SVECTOR from, to;
    from.vx = (sint16)(start[0] >> 16);
    from.vy = (sint16)(start[1] >> 16);
    from.vz = (sint16)(start[2] >> 16);
    from.pad = 0;
    to.vx = (sint16)(end[0] >> 16);
    to.vy = (sint16)(end[1] >> 16);
    to.vz = (sint16)(end[2] >> 16);
    to.pad = 0;
    return multiplayer_trace_seg(&from, &to, hit, flags);
}

static uint32 multiplayer_read_col_grp(const uint8 *col_bytes, uint32 bytes)
{
    FUNCTION_MARKER(0x8003EE54, "LEVEL2P.BIN");
    read_col_grp(col_world.surface.sel, col_bytes, bytes);
    return 1;
}

uint32 multiplayer_load_col_grp(const uint8 *col_bytes, uint32 bytes, uint32 idx)
{
    FUNCTION_MARKER(0x8003F4C8, "LEVEL2P.BIN");
    if (idx >= 4)
        runtime_error("Collision group", idx);
    col_world.surface.sel = &col_world.grps[idx];
    return multiplayer_read_col_grp(col_bytes, bytes);
}

uint32 multiplayer_draw_compartment(TSP_REGION *region, uint32 *ordering_table, uint32 buffer, uint32 idx)
{
    uint32 cursor, limit;
    FUNCTION_MARKER(0x8008A440, "LEVEL2P.BIN");
    cursor = multiplayer_packet_cursor(buffer, &limit);
    uint32 scorch = hd_scorch();
    if (!scorch && hd_terrain(region, idx))
        return level_packets.cursor;
    terrain.count = 0;
    limit -= 40;
    /* the original stack swap is private to native callees */
    if (terrain.alternate_walk)
        multiplayer_walk_visible_tree(region);
    else
        multiplayer_collect_visible_nodes(region);
    if (scorch)
    {
        terrain.colors_changed = 0;
        multiplayer_draw_tsp_triangles(cursor, limit, region, NULL);
        if (terrain.colors_changed)
            hd_forget_region(idx);
        hd_terrain(region, idx);
        return level_packets.cursor;
    }
    if (terrain.debug_mode)
        cursor = multiplayer_draw_debug_triangles(cursor, limit, region, ordering_table, idx);
    else
        cursor = multiplayer_draw_tsp_triangles(cursor, limit, region, ordering_table);
    multiplayer_commit_packets(cursor);
    return level_packets.cursor;
}

static void bounds_prepare(uint16 point[3], const uint32 *plane, const uint32 *minimum, const uint32 *maximum)
{
    uint32 axis;
    for (axis = 0; axis < 3; ++axis)
    {
        point[axis] = (uint16)((sint32)plane[axis] < 0 ? minimum[axis] : maximum[axis]);
    }
}

static void bounds_project(const uint16 point[3])
{
    xport_gte_write_data(0, point[0] | (uint32)point[1] << 16);
    xport_gte_write_data(1, point[2]);
    xport_gte_execute(0x180001);
}

static void multiplayer_collect_visible_nodes(const TSP_REGION *region)
{
    const TSP_NODE *pending[32], *node, *child;
    uint32 planes[6][3], minimum[3], maximum[3];
    uint16 point[3];
    uint32 output_remaining;
    const VIEW_FRUSTUM *view;
    uint32 height, width, depth_limit, top = 0, count = 0, proj_z, axis, plane, flags, accepted;
    FUNCTION_MARKER(0x80089E98, "LEVEL2P.BIN");
    output_remaining = bsp_require_live_res(region, 32);
    view = registered_actor_slot(actors.active_camera)->frustum;
    height = level_disp.clip_height;
    width = level_disp.clip_width;
    for (plane = 0; plane < 6; ++plane)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            planes[plane][axis] = view->planes[plane].n.axis[axis];
        }
    }
    depth_limit = view->far_depth;
    pending[0] = region->root;
    /* resource admission keeps the bounded graph stable through the walk */
    while ((sint32)top >= 0)
    {
        node = pending[top];
        --top;
        minimum[0] = (uint16)node->bounds[0];
        minimum[1] = (uint16)node->bounds[1];
        minimum[2] = node->bounds[2];
        maximum[0] = (uint16)node->bounds[3];
        maximum[1] = (uint16)node->bounds[4];
        maximum[2] = node->bounds[5];
        accepted = 0;
        bounds_prepare(point, planes[3], minimum, maximum);
        bounds_project(point);
        bounds_prepare(point, planes[2], minimum, maximum);
        if ((sint16)(xport_gte_read_data(14) >> 16) < 0)
            goto classify;
        bounds_project(point);
        bounds_prepare(point, planes[1], minimum, maximum);
        if ((sint32)width < (sint16)xport_gte_read_data(14))
            goto classify;
        bounds_project(point);
        bounds_prepare(point, planes[5], minimum, maximum);
        if ((sint16)xport_gte_read_data(14) < 0)
            goto classify;
        bounds_project(point);
        bounds_prepare(point, planes[4], minimum, maximum);
        flags = xport_gte_read_control(31);
        proj_z = xport_gte_read_data(27);
        if ((sint32)depth_limit < (sint32)(proj_z << 16) || flags & 0x400000)
            goto classify;
        bounds_project(point);
        bounds_prepare(point, planes[0], minimum, maximum);
        if ((sint32)height < (sint16)(xport_gte_read_data(14) >> 16))
            goto classify;
        bounds_project(point);
        accepted = (xport_gte_read_control(31) & 0x40000) == 0;
    classify:
        if (!accepted)
            continue;
        if (node->face_count)
        {
            if (!output_remaining)
                XPORT_TODO;
            terrain.leaves[count] = node;
            ++count;
            --output_remaining;
            continue;
        }
        child = node->children[0];
        if (child)
        {
            ++top;
            if (top >= 32)
                XPORT_TODO;
            pending[top] = child;
        }
        child = node->children[2];
        if (child)
        {
            ++top;
            if (top >= 32)
                XPORT_TODO;
            pending[top] = child;
        }
        child = node->children[1];
        if (child)
        {
            ++top;
            if (top >= 32)
                XPORT_TODO;
            pending[top] = child;
        }
    }
    terrain.count = count;
}

static void multiplayer_destroy_embedded_plane(void)
{
    FUNCTION_MARKER(0x8008B000, "LEVEL2P.BIN");
    /* embedded planes have no separate allocation */
}

void multiplayer_destroy_frustum(VIEW_FRUSTUM *view, uint32 mode)
{
    FUNCTION_MARKER(0x8008B250, "LEVEL2P.BIN");
    for (uint32 i = 6; i; --i)
    {
        multiplayer_destroy_embedded_plane();
    }
    if (mode & 1)
        game_free_if_allocated(view->heap_reservation);
}

VIEW_FRUSTUM *multiplayer_initialize_frustum(VIEW_FRUSTUM *view)
{
    FUNCTION_MARKER(0x8008B1E8, "LEVEL2P.BIN");
    view->proj = 0;
    view->far_depth = 0;
    for (uint32 i = 0; i < 6; ++i)
    {
        multiplayer_initialize_plane(&view->planes[i]);
    }
    view->count = 0;
    return view;
}

static void camera_plane_distance(VIEW_PLANE *plane)
{
    uint32 idx, sum = 0;
    for (idx = 0; idx < 3; ++idx)
    {
        sum += (uint32)((sint32)plane->n.axis[idx] >> 8) * (uint32)((sint32)plane->point.axis[idx] >> 8);
    }
    plane->distance = 0 - sum;
}

static void camera_cross_local(const uint32 *left, const uint32 *right, uint32 *output)
{
    uint32 ax, ay, az, bx, by, bz;
    ax = (sint32)left[0] >> 8;
    ay = (sint32)left[1] >> 8;
    az = (sint32)left[2] >> 8;
    bx = (sint32)right[0] >> 8;
    by = (sint32)right[1] >> 8;
    bz = (sint32)right[2] >> 8;
    output[0] = ay * bz - az * by;
    output[1] = az * bx - ax * bz;
    output[2] = ax * by - ay * bx;
}

static void multiplayer_update_plane_distance(VIEW_PLANE *plane)
{
    FUNCTION_MARKER(0x8008B804, "LEVEL2P.BIN");
    camera_plane_distance(plane);
}

static void multiplayer_plane_from_points(VIEW_PLANE *output, const uint32 *first_point, const uint32 *origin, const uint32 *second_point)
{
    uint32 y, z, idx, origin_coord, second_coord, first_coord, base_coord, delta[3], first_normal[3], second_normal[3];
    FUNCTION_MARKER(0x8008B028, "LEVEL2P.BIN");
    y = origin[1];
    z = origin[2];
    output->point.wrap.x = origin[0];
    output->point.wrap.y = y;
    output->point.wrap.z = z;
    for (idx = 0; idx < 3; ++idx)
    {
        origin_coord = origin[idx];
        first_coord = first_point[idx];
        delta[idx] = origin_coord - first_coord;
    }
    camera_normalize(delta, first_normal);
    for (idx = 0; idx < 3; ++idx)
    {
        second_coord = second_point[idx];
        base_coord = origin[idx];
        delta[idx] = second_coord - base_coord;
    }
    camera_normalize(delta, second_normal);
    camera_cross_local(first_normal, second_normal, delta);
    camera_normalize(delta, first_normal);
    for (idx = 0; idx < 3; ++idx)
    {
        output->n.axis[idx] = first_normal[idx];
    }
    camera_plane_distance(output);
}

void multiplayer_update_frustum(VIEW_FRUSTUM *view)
{
    uint32 delta[3], forward[3], up[3], right[3], scaled_up[3], scaled_right[3], center[3], corners[4][3], far_point[3];
    uint32 idx, focus_coord, ahead_coord, pos_coord, camera_coord, scale, neg_right[3], count, x, y, z;
    FUNCTION_MARKER(0x8008B2CC, "LEVEL2P.BIN");
    for (idx = 0; idx < 3; ++idx)
    {
        focus_coord = view->focus.axis[idx];
        camera_coord = view->pos.axis[idx];
        delta[idx] = focus_coord - camera_coord;
    }
    camera_normalize(delta, forward);
    for (idx = 0; idx < 3; ++idx)
    {
        ahead_coord = view->ahead.axis[idx];
        camera_coord = view->pos.axis[idx];
        delta[idx] = ahead_coord - camera_coord;
    }
    camera_normalize(delta, up);
    camera_cross_local(forward, up, delta);
    camera_normalize(delta, right);
    camera_cross_local(right, forward, delta);
    camera_normalize(delta, up);
    neg_right[0] = 0 - right[0];
    neg_right[1] = 0 - right[1];
    neg_right[2] = 0 - right[2];
    scale = view->extent.x >> 9;
    scaled_up[0] = ((sint32)up[0] >> 8) * scale;
    scaled_up[1] = ((sint32)up[1] >> 8) * scale;
    scaled_up[2] = ((sint32)up[2] >> 8) * scale;
    scale = view->extent.y >> 9;
    scaled_right[0] = ((sint32)neg_right[0] >> 8) * scale;
    scaled_right[1] = ((sint32)neg_right[1] >> 8) * scale;
    scaled_right[2] = ((sint32)neg_right[2] >> 8) * scale;
    for (idx = 0; idx < 3; ++idx)
    {
        scale = (sint32)view->proj >> 8;
        pos_coord = view->pos.axis[idx];
        center[idx] = pos_coord + scale * ((sint32)forward[idx] >> 8);
        corners[0][idx] = center[idx] + scaled_right[idx] - scaled_up[idx];
        corners[1][idx] = center[idx] + scaled_right[idx] + scaled_up[idx];
        corners[2][idx] = center[idx] - scaled_right[idx] - scaled_up[idx];
        corners[3][idx] = center[idx] - scaled_right[idx] + scaled_up[idx];
    }
    camera_plane_corners(&view->planes[1], corners[0], view->pos.axis, corners[2]);
    camera_plane_corners(&view->planes[2], corners[3], view->pos.axis, corners[1]);
    camera_plane_corners(&view->planes[3], corners[1], view->pos.axis, corners[0]);
    camera_plane_corners(&view->planes[4], corners[2], view->pos.axis, corners[3]);
    x = view->pos.wrap.x;
    y = view->pos.wrap.y;
    z = view->pos.wrap.z;
    view->planes[0].point.wrap.x = x;
    view->planes[0].point.wrap.y = y;
    view->planes[0].point.wrap.z = z;
    view->planes[0].n.wrap.x = forward[0];
    view->planes[0].n.wrap.y = forward[1];
    view->planes[0].n.wrap.z = forward[2];
    multiplayer_update_plane_distance(&view->planes[0]);
    scale = (sint32)view->far_depth >> 8;
    if ((sint32)view->far_depth > 0)
    {
        far_point[0] = view->pos.wrap.x + scale * ((sint32)forward[0] >> 8);
        far_point[1] = view->pos.wrap.y + ((uint32)((sint32)view->far_depth >> 8)) * (uint32)((sint32)forward[1] >> 8);
        far_point[2] = view->pos.wrap.z + ((uint32)((sint32)view->far_depth >> 8)) * (uint32)((sint32)forward[2] >> 8);
        view->planes[5].point.wrap.x = far_point[0];
        view->planes[5].point.wrap.y = far_point[1];
        view->planes[5].point.wrap.z = far_point[2];
        view->planes[5].n.wrap.x = 0 - forward[0];
        view->planes[5].n.wrap.y = 0 - forward[1];
        view->planes[5].n.wrap.z = 0 - forward[2];
        multiplayer_update_plane_distance(&view->planes[5]);
        count = 6;
    }
    else
        count = 5;
    view->count = count;
}

static VIEW_PLANE *multiplayer_initialize_plane(VIEW_PLANE *plane)
{
    FUNCTION_MARKER(0x8008AFF4, "LEVEL2P.BIN");
    plane->distance = 0;
    return plane;
}

uint32 multiplayer_actor_bounds_visible(uint32 owner)
{
    uint16 minimum[3], maximum[3];
    uint32 coord, radius;
    FUNCTION_MARKER(0x8008CC6C, "LEVEL2P.BIN");
    coord = (uint16)registered_actor_slot(owner)->centers.world.x;
    radius = registered_actor_slot(owner)->bounds_radius;
    minimum[0] = (uint16)(coord - radius);
    coord = (uint16)registered_actor_slot(owner)->centers.world.y;
    radius = registered_actor_slot(owner)->bounds_radius;
    minimum[1] = (uint16)(coord - radius);
    coord = (uint16)registered_actor_slot(owner)->centers.world.z;
    radius = registered_actor_slot(owner)->bounds_radius;
    minimum[2] = (uint16)(coord - radius);
    coord = (uint16)registered_actor_slot(owner)->centers.world.x;
    radius = registered_actor_slot(owner)->bounds_radius;
    maximum[0] = (uint16)(coord + radius);
    coord = (uint16)registered_actor_slot(owner)->centers.world.y;
    radius = registered_actor_slot(owner)->bounds_radius;
    maximum[1] = (uint16)(coord + radius);
    coord = (uint16)registered_actor_slot(owner)->centers.world.z;
    radius = registered_actor_slot(owner)->bounds_radius;
    maximum[2] = (uint16)(coord + radius);
    return model_visibility_bounds(1, minimum, maximum) != 0;
}

static void scr_corner(const SVECTOR *minimum, const SVECTOR *maximum, const VIEW_PLANE *plane, uint32 *xy, uint32 *z, uint32 first_plane)
{
    uint32 x_sign, y_sign, z_sign, x, y;
    if (first_plane)
    {
        y_sign = plane->n.wrap.y;
        x_sign = plane->n.wrap.x;
    }
    else
    {
        x_sign = plane->n.wrap.x;
        y_sign = plane->n.wrap.y;
    }
    z_sign = plane->n.wrap.z;
    x = (uint16)((sint32)x_sign < 0 ? minimum : maximum)->vx;
    y = (uint16)((sint32)y_sign < 0 ? minimum : maximum)->vy;
    *xy = x | y << 16;
    *z = (uint16)((sint32)z_sign < 0 ? minimum : maximum)->vz;
}

static uint32 multiplayer_bounds_visible(const SVECTOR *minimum, const SVECTOR *maximum)
{
    const VIEW_FRUSTUM *view;
    uint32 xy, z, proj;
    FUNCTION_MARKER(0x8008C840, "LEVEL2P.BIN");
    view = registered_actor_slot(actors.active_camera)->frustum;
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    scr_corner(minimum, maximum, &view->planes[0], &xy, &z, 1);
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    scr_corner(minimum, maximum, &view->planes[1], &xy, &z, 0);
    if (xport_gte_read_flag() & 0x40000)
        return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    scr_corner(minimum, maximum, &view->planes[2], &xy, &z, 0);
    if ((sint16)xport_gte_read_data(14) < 0)
        return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    scr_corner(minimum, maximum, &view->planes[3], &xy, &z, 0);
    proj = xport_gte_read_data(14);
    if ((sint16)proj > (sint32)level_disp.clip_width)
        return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    scr_corner(minimum, maximum, &view->planes[4], &xy, &z, 0);
    if ((sint16)(xport_gte_read_data(14) >> 16) < 0)
        return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    scr_corner(minimum, maximum, &view->planes[5], &xy, &z, 0);
    proj = xport_gte_read_data(14);
    if ((sint16)(proj >> 16) > (sint32)level_disp.clip_height)
        return 0;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    z = xport_gte_read_data(19);
    return (sint32)(z << 16) <= (sint32)view->far_depth;
}
