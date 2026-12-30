#include "hd.h"
#include "lan.h"
#include "level_terrain.h"

#include <stdio.h>
#include <stdlib.h>

#include "actors.h"
#include "diagnostics.h"
#include "geometry.h"
#include "heap.h"
#include "level_actors.h"
#include "level_body.h"
#include "level_contacts.h"
#include "level_display.h"
#include "level_scene.h"
#include "level_world.h"
#include "models.h"
#include "regions.h"
#include "render.h"
#include "surfaces.h"
#include "terrain.h"
#include "triangles.h"

static uint32 level_test_ground_polygon(const SVECTOR *point, const COLLISION_FACE *polygon, const SVECTOR *vertices, const COLLISION_GROUP *grp, uint32 vertex_b_idx, sint32 x, const SVECTOR *vertex_a)
{
    const SVECTOR *vertex_b, *vertex_c;
    const SVECTOR *n;
    uint32 point_xz, vertex_a_xz, vertex_b_xz, vertex_c_xz;
    sint32 minimum_z, maximum_z;
    FUNCTION_MARKER(0x8005FC28, "LEVEL.BIN");
    vertex_b = vertices + vertex_b_idx;
    vertex_c = vertices + polygon->vertices[2];
    n = grp->normals + polygon->n;
    if (n->vy > 0 || x < vertex_a->vx || (vertex_b->vx < vertex_c->vx ? (sint32)vertex_c->vx : (sint32)vertex_b->vx) < x)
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
    point_xz = (uint16)x | (uint32)(uint16)point->vz << 16;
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

void level_collect_ground_groups(void)
{
    FUNCTION_MARKER(0x8005FB20, "LEVEL.BIN");
    collect_col_groups(&col_world.ground);
}

COLLISION_GROUP *level_ground_grp_at(sint32 x, sint32 z, uint32 idx)
{
    COLLISION_GROUP *grp = col_world.ground.grps[idx];
    sint32 minimum, maximum;
    FUNCTION_MARKER(0x8005FB94, "LEVEL.BIN");

    if (x < grp->min_x || grp->max_x < x)
        return NULL;
    minimum = grp->min_z;
    maximum = grp->max_z;
    return z < minimum || maximum < z ? NULL : grp;
}

static uint32 level_ground_polygon_contains(const SVECTOR *point, const COLLISION_FACE *polygon)
{
    COLLISION_GROUP *grp;
    const SVECTOR *vertices, *vertex_a;
    FUNCTION_MARKER(0x8005FC00, "LEVEL.BIN");
    grp = col_world.ground.sel;
    vertices = grp->vertices;
    vertex_a = vertices + polygon->vertices[0];
    return level_test_ground_polygon(point, polygon, vertices, grp, polygon->vertices[1], point->vx, vertex_a);
}

static sint32 level_ground_polygon_height(const COLLISION_FACE *polygon, const SVECTOR *point)
{
    COLLISION_GROUP *grp;
    const SVECTOR *vertex, *vertex_base;
    const SVECTOR *n, *n_base;
    sint32 divisor;
    FUNCTION_MARKER(0x8005FDCC, "LEVEL.BIN");
    grp = col_world.ground.sel;
    n_base = grp->normals;
    vertex_base = grp->vertices;
    n = n_base + polygon->n;
    vertex = vertex_base + polygon->vertices[0];
    divisor = n->vy;
    if ((divisor < 0 ? -divisor : divisor) <= 256)
        return vertex->vy;

    /* magnitude admission excludes both original division traps */
    return (sint16)(((sint32)(0 - ((uint32)(sint32)n->vx * (uint32)(sint32)point->vx + (uint32)(sint32)n->vz * (uint32)(sint32)point->vz + ((uint32)(sint32)polygon->distance << 15)))) / divisor);
}

static sint32 level_ground_leaf_height(const sint16 *point, const COLLISION_FACE *polygons, const sint16 *indices, sint32 count, uint32 *face_out)
{
    FUNCTION_MARKER(0x8005FEA0, "LEVEL.BIN");
    return ground_faces(0, point, polygons, indices, count, face_out);
}

static sint32 level_ground_tree_height(const sint16 *point, uint32 *leaf_out, uint32 *face_out)
{
    FUNCTION_MARKER(0x80060034, "LEVEL.BIN");
    return ground_tree_at_point(0, point, leaf_out, face_out);
}

static sint32 level_ground_candidate(const uint32 *pos, uint32 *leaf_out, uint32 *n_out)
{
    FUNCTION_MARKER(0x80060138, "LEVEL.BIN");
    return ground_candidate_at_point(0, pos, leaf_out, n_out);
}

sint32 level_query_ground(const uint32 *pos, uint32 *idx_out, uint32 *n_out)
{
    FUNCTION_MARKER(0x8006028C, "LEVEL.BIN");
    return ground_query_at_point(0, pos, idx_out, n_out);
}

static sint32 level_sample_actor_ground(uint32 object, uint32 *n_out)
{
    FUNCTION_MARKER(0x800603DC, "LEVEL.BIN");
    return query_actor_ground(0, object, n_out);
}

sint32 level_actor_ground_height(uint32 object, uint32 *n_out)
{
    FUNCTION_MARKER(0x80060474, "LEVEL.BIN");
    /* native calls omit the original CPU scratchpad stack switch */
    return (sint16)level_sample_actor_ground(object, n_out);
}

static void level_remove_pending_height_limit(void)
{
    SCENE_DESCRIPTOR *pending_desc, *actor_desc;
    uint32 flags, candidate;
    FUNCTION_MARKER(0x8006149C, "LEVEL.BIN");
    pending_desc = level_scene.pending_height_limit;
    if (!pending_desc)
        return;
    flags = pending_desc->flags;
    level_scene.pending_height_limit = 0;
    if (!(flags & 1))
        return;
    candidate = actor_id(actors.head);
    /* the original object list assumes no cycles */
    while (candidate)
    {
        actor_desc = registered_actor_slot(candidate)->desc;
        if (actor_desc == pending_desc)
        {
            level_remove_actor(candidate);
            return;
        }
        candidate = actor_id(registered_actor_slot(candidate)->next);
    }
}

void level_defer_height_limit_removal(SCENE_DESCRIPTOR *desc)
{
    SCENE_DESCRIPTOR *pending_desc;
    FUNCTION_MARKER(0x80061518, "LEVEL.BIN");
    pending_desc = level_scene.pending_height_limit;
    if (pending_desc == desc)
        return;
    if (pending_desc)
    {
        level_remove_pending_height_limit();
        level_scene.pending_height_limit = 0;
    }
    level_scene.pending_height_limit = desc;
}

static void level_apply_player_height_limit(uint32 owner)
{
    uint32 player, distance, limit, height;
    ACTOR_SLOT *limit_actor;
    FUNCTION_MARKER(0x800611D0, "LEVEL.BIN");
    for (uint32 i = 0; i < (lan_coop() ? online_capacity() : 1u); i++)
    {
        player = actors.players[i];
        if (!player)
            continue;
        limit_actor = registered_actor_slot(owner);
        distance = level_approximate_distance_xz(owner, player);
        if ((sint32)(uint32)limit_actor->height_limit.radius < (sint32)distance)
            continue;
        height = registered_actor_slot(player)->motion.pos.wrap.y;
        limit = limit_actor->height_limit.height;
        if ((sint32)height < (sint32)limit)
            continue;
        registered_actor_slot(player)->player.height_limit = limit;
    }
}

static uint32 level_create_height_limit(SCENE_DESCRIPTOR *desc)
{
    uint32 owner, flags, extent_y, height;
    ACTOR_SLOT *limit_actor;
    FUNCTION_MARKER(0x80061244, "LEVEL.BIN");
    if (level_scene.pending_height_limit == desc)
        level_scene.pending_height_limit = 0;
    else
        level_remove_pending_height_limit();
    owner = level_allocate_actor(0, 8, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
    {
        if (desc)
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
    registered_actor_slot(owner)->update = level_apply_player_height_limit;
    registered_actor_slot(owner)->destroy = level_release_actor;
    flags = registered_actor_slot(owner)->flags;
    limit_actor = registered_actor_slot(owner);
    registered_actor_slot(owner)->col_mask = 0;
    registered_actor_slot(owner)->draw = NULL;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->flags = flags | 0x20000;
    level_place_actor(owner, desc);
    limit_actor->height_limit.radius = (uint32)desc->placement.extents.x;
    extent_y = desc->placement.extents.y;
    height = registered_actor_slot(owner)->motion.pos.wrap.y;
    limit_actor->height_limit.height = height - (extent_y << 16);
    return owner;
}

uint32 level_create_player_or_height_limit(uint32 actor_type, SCENE_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x80061168, "LEVEL.BIN");
    if (actor_type == 1)
        return level_create_player();
    if (actor_type == 0x4C)
        return level_create_height_limit(desc);
    return 0;
}

static sint32 surface_face_height(const COLLISION_FACE *face, const sint16 *pos)
{
    return face_height_grp(face, pos, col_world.surface.sel);
}

static sint32 level_surface_plane_height(const COLLISION_FACE *face, const sint16 *pos)
{
    FUNCTION_MARKER(0x8003D864, "LEVEL.BIN");
    return surface_face_height(face, pos);
}

static uint32 surface_face_contains(const sint16 *pos, const COLLISION_FACE *face)
{
    return face_contains_grp(pos, face, col_world.surface.sel);
}

static uint32 level_surface_contains_point(const sint16 *pos, const COLLISION_FACE *face)
{
    FUNCTION_MARKER(0x8003D698, "LEVEL.BIN");
    return surface_face_contains(pos, face);
}

static sint32 surface_faces_height(const sint16 *pos, const COLLISION_FACE *faces, const sint16 *indices, sint16 count, uint32 *idx_output, uint32 flag1, uint32 flag2)
{
    return surface_faces_height_grp(pos, faces, indices, count, idx_output, flag1, flag2, col_world.surface.sel);
}

static sint32 level_surface_leaf_height(const sint16 *pos, const COLLISION_FACE *faces, const sint16 *indices, sint16 count, uint32 *idx_output, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003D938, "LEVEL.BIN");
    return surface_faces_height(pos, faces, indices, count, idx_output, flag1, flag2);
}

static sint32 surface_tree_height(const sint16 *pos, uint32 *surface, uint32 *idx_output, uint32 flags)
{
    return surface_tree_height_grp(pos, surface, idx_output, flags, col_world.surface.sel);
}

static sint32 level_surface_tree_height(const sint16 *pos, uint32 *surface, uint32 *idx_output, uint32 flags)
{
    FUNCTION_MARKER(0x8003DABC, "LEVEL.BIN");
    return surface_tree_height(pos, surface, idx_output, flags);
}

static sint32 level_surface_point_height(const sint16 *pos, uint32 *surface, uint32 *idx_output, uint32 flags)
{
    FUNCTION_MARKER(0x8003DBD0, "LEVEL.BIN");
    return surface_height_copy(pos, surface, idx_output, flags, col_world.surface.sel);
}

sint32 level_surface_n(const uint32 *pos, uint32 *surface, uint32 mode, uint32 *info, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003E908, "LEVEL.BIN");
    sint16 point[3];
    point[0] = (sint16)(pos[0] >> 16);
    point[1] = (sint16)(pos[1] >> 16);
    point[2] = (sint16)(pos[2] >> 16);
    return surface_n(0, point, surface, mode, info, flag1, flag2);
}

sint32 level_query_floor(const uint32 *pos, uint32 *surface_output, uint32 mode, uint32 *n_output, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003EE30, "LEVEL.BIN");
    return query_surface_floor(0, pos, surface_output, mode, n_output, flag1, flag2);
}

void level_collect_surface_groups(void)
{
    FUNCTION_MARKER(0x8003EC04, "LEVEL.BIN");
    collect_col_groups(&col_world.surface);
}

COLLISION_GROUP *level_surface_grp_at(sint32 x, sint32 z, uint32 idx)
{
    COLLISION_GROUP *bounds;
    FUNCTION_MARKER(0x8003EC78, "LEVEL.BIN");
    bounds = col_world.surface.grps[idx];

    if (x < bounds->min_x || bounds->max_x < x)
        return NULL;

    if (z < bounds->min_z || bounds->max_z < z)
        return NULL;
    return bounds;
}

uint32 level_trace_surface(const uint32 *end, const uint32 *start, RAY_RESULT *hit, uint32 flags)
{
    FUNCTION_MARKER(0x8003EACC, "LEVEL.BIN");
    SVECTOR from, to;
    from.vx = (sint16)(start[0] >> 16);
    from.vy = (sint16)(start[1] >> 16);
    from.vz = (sint16)(start[2] >> 16);
    from.pad = 0;
    to.vx = (sint16)(end[0] >> 16);
    to.vy = (sint16)(end[1] >> 16);
    to.vz = (sint16)(end[2] >> 16);
    to.pad = 0;
    return level_trace_seg(&from, &to, hit, flags);
}

static uint32 level_read_col_grp(const uint8 *col_bytes, uint32 bytes)
{
    FUNCTION_MARKER(0x8003EB44, "LEVEL.BIN");
    read_col_grp(col_world.surface.sel, col_bytes, bytes);
    return 1;
}

uint32 level_load_col_grp(const uint8 *col_bytes, uint32 bytes, uint32 idx)
{
    FUNCTION_MARKER(0x8003F1B8, "LEVEL.BIN");
    if (idx >= 4)
        runtime_error("Collision group", idx);
    col_world.surface.sel = &col_world.grps[idx];
    return level_read_col_grp(col_bytes, bytes);
}

static void scene_corner(const uint16 bounds[6], const sint32 n[3])
{
    uint32 x = bounds[n[0] < 0 ? 0 : 3];
    uint32 y = bounds[n[1] < 0 ? 1 : 4];
    uint32 z = bounds[n[2] < 0 ? 2 : 5];
    /* the unused high half of the original Z padding is omitted */
    xport_gte_write_data(0, x | y << 16);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
}

static void level_collect_visible_nodes(const TSP_REGION *region)
{
    const VIEW_FRUSTUM *view;
    uint32 width, height, far_limit, mode, mask = 0, visible = 0, count = 0;
    const TSP_NODE *nodes[32], *node, *child;
    uint32 idx, component, flags;
    sint32 normals[6][3], top = 0;
    uint16 bounds[6];
    uint32 output_remaining;
    static const uint32 child_order[3] = {0, 2, 1};
    FUNCTION_MARKER(0x8008B3E8, "LEVEL.BIN");
    output_remaining = bsp_require_live_res(region, 32);
    view = registered_actor_slot(actors.cameras[0])->frustum;
    height = level_disp.clip_height;
    width = level_disp.clip_width;
    for (idx = 0; idx < 6; ++idx)
    {
        for (component = 0; component < 3; ++component)
        {
            normals[idx][component] = view->planes[idx].n.axis[component];
        }
    }
    far_limit = view->far_depth;
    mode = terrain.ignore_regions;
    nodes[0] = region->root;
    if (!mode)
    {
        visible = terrain.region_bits;
        mask = terrain.region_mask;
    }
    xport_gte_write_control(26, 400);
    while (top >= 0)
    {
        node = nodes[top--];
        if (!mode && (!(node->visibility & visible) || !(node->regions & mask)))
            continue;
        for (component = 0; component < 6; ++component)
        {
            bounds[component] = node->bounds[component];
        }
        scene_corner(bounds, normals[0]);
        if (xport_gte_read_control(31) & 0x40000)
            continue;
        scene_corner(bounds, normals[5]);
        flags = xport_gte_read_control(31);
        if ((sint32)(xport_gte_read_data(27) << 16) > (sint32)far_limit || flags & 0x400000)
            continue;
        scene_corner(bounds, normals[2]);
        if ((sint16)xport_gte_read_data(14) > (sint32)width)
            continue;
        scene_corner(bounds, normals[1]);
        if ((sint16)xport_gte_read_data(14) < 0)
            continue;
        scene_corner(bounds, normals[4]);
        if ((sint16)(xport_gte_read_data(14) >> 16) > (sint32)height)
            continue;
        scene_corner(bounds, normals[3]);
        if ((sint16)(xport_gte_read_data(14) >> 16) < 0)
            continue;
        if (node->face_count)
        {
            if (!output_remaining)
                XPORT_TODO;
            terrain.leaves[count] = node;
            ++count;
            --output_remaining;
        }
        else
        {
            for (idx = 0; idx < 3; ++idx)
            {
                child = node->children[child_order[idx]];
                if (!child)
                    continue;
                /* resource admission keeps the bounded graph stable through the walk */
                if (top >= 31)
                    runtime_error("Scene traversal overflow", 0x8008B3E8);
                nodes[++top] = child;
            }
        }
    }
    xport_gte_write_control(26, level_disp.proj);
    terrain.count = count;
}

uint32 level_draw_compartment(TSP_REGION *region, uint32 *ordering_table, uint32 buffer_idx, uint32 region_idx)
{
    uint32 packet, end;
    FUNCTION_MARKER(0x8008BF00, "LEVEL.BIN");
    packet = level_packet_cursor(buffer_idx, &end);
    uint32 scorch = hd_scorch();
    if (!scorch && hd_terrain(region, region_idx))
        return level_packets.cursor;
    terrain.count = 0;
    end -= 40;
    level_collect_visible_nodes(region);
    if (scorch)
    {
        terrain.colors_changed = 0;
        level_draw_tsp_triangles(packet, end, region, NULL);
        if (terrain.colors_changed)
            hd_forget_region(region_idx);
        hd_terrain(region, region_idx);
        return level_packets.cursor;
    }
    if (terrain.debug_mode)
        packet = level_draw_debug_triangles(packet, end, region, ordering_table, region_idx);
    else
        packet = level_draw_tsp_triangles(packet, end, region, ordering_table);
    level_commit_packets(packet);
    return level_packets.cursor;
}

static void level_destroy_embedded_plane(void)
{
    FUNCTION_MARKER(0x8008CE00, "LEVEL.BIN");
    /* embedded planes have no separate allocation */
}

void level_destroy_frustum(VIEW_FRUSTUM *view, uint32 mode)
{
    FUNCTION_MARKER(0x8008D050, "LEVEL.BIN");
    for (uint32 i = 6; i; --i)
    {
        level_destroy_embedded_plane();
    }
    if (mode & 1)
        game_free_if_allocated(view->heap_reservation);
}

static void level_update_plane_distance(VIEW_PLANE *plane)
{
    uint32 axis, sum = 0;
    FUNCTION_MARKER(0x8008D604, "LEVEL.BIN");
    for (axis = 0; axis < 3; ++axis)
    {
        sum += (uint32)((sint32)plane->n.axis[axis] >> 8) * (uint32)((sint32)plane->point.axis[axis] >> 8);
    }
    plane->distance = 0 - sum;
}

static void level_plane_from_points(VIEW_PLANE *plane, const uint32 *first_point, const uint32 *origin, const uint32 *second_point)
{
    uint32 axis, left, right, pos[3], delta[3], first_normal[3], second_normal[3];
    uint32 ax, ay, az, bx, by, bz, sum = 0;
    FUNCTION_MARKER(0x8008CE28, "LEVEL.BIN");
    for (axis = 0; axis < 3; ++axis)
    {
        pos[axis] = origin[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        plane->point.axis[axis] = pos[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        left = origin[axis];
        right = first_point[axis];
        delta[axis] = left - right;
    }
    camera_normalize(delta, first_normal);
    for (axis = 0; axis < 3; ++axis)
    {
        left = second_point[axis];
        right = origin[axis];
        delta[axis] = left - right;
    }
    camera_normalize(delta, second_normal);
    ax = (sint32)first_normal[0] >> 8;
    ay = (sint32)first_normal[1] >> 8;
    az = (sint32)first_normal[2] >> 8;
    bx = (sint32)second_normal[0] >> 8;
    by = (sint32)second_normal[1] >> 8;
    bz = (sint32)second_normal[2] >> 8;
    delta[0] = ay * bz - az * by;
    delta[1] = az * bx - ax * bz;
    delta[2] = ax * by - ay * bx;
    camera_normalize(delta, first_normal);
    for (axis = 0; axis < 3; ++axis)
    {
        plane->n.axis[axis] = first_normal[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        sum += (uint32)((sint32)plane->n.axis[axis] >> 8) * (uint32)((sint32)plane->point.axis[axis] >> 8);
    }
    plane->distance = 0 - sum;
}

void level_update_frustum(VIEW_FRUSTUM *view)
{
    uint32 delta[3], dir[3], side[3], up[3], center[3], corner[4][3];
    uint32 axis, next, last, left, right, scale, count;
    sint32 far;
    FUNCTION_MARKER(0x8008D0CC, "LEVEL.BIN");
    for (axis = 0; axis < 3; ++axis)
    {
        left = view->focus.axis[axis];
        right = view->pos.axis[axis];
        delta[axis] = left - right;
    }
    camera_normalize(delta, dir);
    for (axis = 0; axis < 3; ++axis)
    {
        left = view->ahead.axis[axis];
        right = view->pos.axis[axis];
        delta[axis] = left - right;
    }
    camera_normalize(delta, side);
    for (axis = 0; axis < 3; ++axis)
    {
        next = (axis + 1) % 3;
        last = (axis + 2) % 3;
        delta[axis] = (uint32)((sint32)dir[next] >> 8) * (uint32)((sint32)side[last] >> 8) - (uint32)((sint32)dir[last] >> 8) * (uint32)((sint32)side[next] >> 8);
    }
    camera_normalize(delta, up);
    for (axis = 0; axis < 3; ++axis)
    {
        next = (axis + 1) % 3;
        last = (axis + 2) % 3;
        delta[axis] = (uint32)((sint32)up[next] >> 8) * (uint32)((sint32)dir[last] >> 8) - (uint32)((sint32)up[last] >> 8) * (uint32)((sint32)dir[next] >> 8);
    }
    camera_normalize(delta, side);
    up[0] = 0 - up[0];
    up[1] = 0 - up[1];
    up[2] = 0 - up[2];
    scale = view->extent.x >> 9;
    side[0] = ((sint32)side[0] >> 8) * scale;
    side[1] = ((sint32)side[1] >> 8) * scale;
    side[2] = ((sint32)side[2] >> 8) * scale;
    scale = view->extent.y >> 9;
    up[0] = ((sint32)up[0] >> 8) * scale;
    up[1] = ((sint32)up[1] >> 8) * scale;
    up[2] = ((sint32)up[2] >> 8) * scale;
    for (axis = 0; axis < 3; ++axis)
    {
        scale = (sint32)view->proj >> 8;
        right = view->pos.axis[axis];
        center[axis] = right + scale * ((sint32)dir[axis] >> 8);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        corner[0][axis] = center[axis] + up[axis] - side[axis];
        corner[1][axis] = center[axis] + up[axis] + side[axis];
        corner[2][axis] = center[axis] - up[axis] - side[axis];
        corner[3][axis] = center[axis] - up[axis] + side[axis];
    }
    camera_plane_corners(&view->planes[1], corner[0], view->pos.axis, corner[2]);
    camera_plane_corners(&view->planes[2], corner[3], view->pos.axis, corner[1]);
    camera_plane_corners(&view->planes[3], corner[1], view->pos.axis, corner[0]);
    camera_plane_corners(&view->planes[4], corner[2], view->pos.axis, corner[3]);
    for (axis = 0; axis < 3; ++axis)
    {
        center[axis] = view->pos.axis[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        view->planes[0].point.axis[axis] = center[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        view->planes[0].n.axis[axis] = dir[axis];
    }
    level_update_plane_distance(&view->planes[0]);
    far = view->far_depth;
    if (far > 0)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            if (axis)
                far = view->far_depth;
            scale = far >> 8;
            right = view->pos.axis[axis];
            center[axis] = right + scale * ((sint32)dir[axis] >> 8);
        }
        delta[0] = 0 - dir[0];
        delta[1] = 0 - dir[1];
        delta[2] = 0 - dir[2];
        for (axis = 0; axis < 3; ++axis)
        {
            view->planes[5].point.axis[axis] = center[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            view->planes[5].n.axis[axis] = delta[axis];
        }
        level_update_plane_distance(&view->planes[5]);
        count = 6;
    }
    else
        count = 5;
    view->count = count;
}

static void visibility_corner(const VIEW_FRUSTUM *camera, uint32 plane, const SVECTOR *minimum, const SVECTOR *maximum, uint32 point[2])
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
    x = (uint16)((sint32)signs[0] < 0 ? minimum : maximum)->vx;
    y = (uint16)((sint32)signs[1] < 0 ? minimum : maximum)->vy;
    z = (uint16)((sint32)signs[2] < 0 ? minimum : maximum)->vz;
    point[0] = x | y << 16;
    point[1] = z;
}

static uint32 level_bounds_visible(const SVECTOR *minimum, const SVECTOR *maximum)
{
    const VIEW_FRUSTUM *camera;
    uint32 point[2], depth;
    sint32 coord;
    FUNCTION_MARKER(0x8008E5B0, "LEVEL.BIN");
    camera = registered_actor_slot(actors.cameras[0])->frustum;
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    visibility_corner(camera, 0, minimum, maximum, point);
    visibility_project(point);
    visibility_corner(camera, 1, minimum, maximum, point);
    if (xport_gte_read_control(31) & 0x40000)
        return 0;
    visibility_project(point);
    visibility_corner(camera, 2, minimum, maximum, point);
    if ((sint32)((sint16)xport_gte_read_data(14)) < 0)
        return 0;
    visibility_project(point);
    visibility_corner(camera, 3, minimum, maximum, point);
    coord = (sint16)xport_gte_read_data(14);
    if (coord > ((sint32)level_disp.clip_width))
        return 0;
    visibility_project(point);
    visibility_corner(camera, 4, minimum, maximum, point);
    coord = (sint16)(xport_gte_read_data(14) >> 16);
    if (coord < 0)
        return 0;
    visibility_project(point);
    visibility_corner(camera, 5, minimum, maximum, point);
    coord = (sint16)(xport_gte_read_data(14) >> 16);
    if (coord > ((sint32)level_disp.clip_height))
        return 0;
    visibility_project(point);
    depth = xport_gte_read_data(19);
    return (sint32)(depth << 16) <= (sint32)camera->far_depth;
}

uint32 level_actor_bounds_visible(uint32 object)
{
    uint16 minimum[3], maximum[3];
    uint32 axis, coord, radius;
    FUNCTION_MARKER(0x8008E9DC, "LEVEL.BIN");
    for (axis = 0; axis < 3; ++axis)
    {
        coord = (uint16)registered_actor_slot(object)->centers.world.axis[axis];
        radius = registered_actor_slot(object)->bounds_radius;
        minimum[axis] = (uint16)(coord - radius);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        coord = (uint16)registered_actor_slot(object)->centers.world.axis[axis];
        radius = registered_actor_slot(object)->bounds_radius;
        maximum[axis] = (uint16)(coord + radius);
    }
    return model_visibility_bounds(0, minimum, maximum) != 0;
}

static VIEW_PLANE *level_initialize_plane(VIEW_PLANE *plane)
{
    FUNCTION_MARKER(0x8008CDF4, "LEVEL.BIN");
    plane->distance = 0;
    return plane;
}

VIEW_FRUSTUM *level_initialize_frustum(VIEW_FRUSTUM *view)
{
    FUNCTION_MARKER(0x8008CFE8, "LEVEL.BIN");
    view->proj = 0;
    view->far_depth = 0;
    for (uint32 i = 0; i < 6; ++i)
    {
        level_initialize_plane(&view->planes[i]);
    }
    view->count = 0;
    return view;
}

static uint32 visibility_contains_point(const TSP_NODE *node, sint32 x, sint32 y, sint32 z, sint32 *bound_out)
{
    sint32 minimum, bound;
    if (!node || node->bounds[4] < y || x < node->bounds[0] || node->bounds[3] < x || z < node->bounds[2] || node->bounds[5] < z)
        return 0;
    minimum = node->bounds[1];
    bound = *bound_out;
    return minimum <= bound;
}

static uint32 level_region_contains_point(const TSP_NODE *node, sint32 x, sint32 y, sint32 z, sint32 *bound_out)
{
    FUNCTION_MARKER(0x8008C964, "LEVEL.BIN");
    return visibility_contains_point(node, x, y, z, bound_out);
}

static uint32 visibility_walk_regions(const TSP_NODE *node, sint32 x, sint32 y, sint32 z, sint32 *bound_out, uint32 region_mask, uint32 *visible_out)
{
    sint32 bound, current;
    uint32 bits, flags;
    if (!visibility_contains_point(node, x, y, z, bound_out))
        return region_mask;
    if (node->face_count)
    {
        bound = node->bounds[4];
        current = *bound_out;
        if (bound < current)
        {
            *bound_out = bound;
            bits = *visible_out;
            flags = node->visibility;
            region_mask = node->regions;
            *visible_out = bits | flags;
        }
    }
    else
    {
        region_mask = visibility_walk_regions(node->children[1], x, y, z, bound_out, region_mask, visible_out);
        region_mask = visibility_walk_regions(node->children[0], x, y, z, bound_out, region_mask, visible_out);
        region_mask = visibility_walk_regions(node->children[2], x, y, z, bound_out, region_mask, visible_out);
    }
    return region_mask;
}

static uint32 level_find_visible_regions(const TSP_NODE *node, sint32 x, sint32 y, sint32 z, sint32 *bound_out, uint32 region_mask, uint32 *visible_out)
{
    FUNCTION_MARKER(0x8008C9F0, "LEVEL.BIN");
    return visibility_walk_regions(node, x, y, z, bound_out, region_mask, visible_out);
}

static uint32 visibility_point(const TSP_NODE *node, sint32 x, sint32 y, sint32 z, uint32 *visible_out)
{
    sint32 bound = 0x8001;
    return visibility_walk_regions(node, x, y, z, &bound, 0, visible_out);
}

static uint32 level_regions_at_pos(const TSP_NODE *node, const SVECTOR *pos, uint32 *visible_out)
{
    FUNCTION_MARKER(0x8008CB10, "LEVEL.BIN");
    return visibility_point(node, pos->vx, pos->vy, pos->vz, visible_out);
}

static uint32 level_locate_camera_region(TSP_REGION *region, uint32 *visible_out)
{
    const VIEW_FRUSTUM *view;
    FUNCTION_MARKER(0x8008CB58, "LEVEL.BIN");
    view = registered_actor_slot(actors.cameras[0])->frustum;
    return visibility_point(region->root, (sint32)((sint16)(view->pos.wrap.x >> 16)), (sint32)((sint16)(view->pos.wrap.y >> 16)), (sint32)((sint16)(view->pos.wrap.z >> 16)), visible_out);
}

uint32 level_camera_region_mask(uint32 *visible_out)
{
    uint32 region_mask = 0, idx = 0, count;
    FUNCTION_MARKER(0x8008CBE4, "LEVEL.BIN");
    count = compartments.slot_count;
    if (!count)
        return 0;
    if ((sint32)(count - 1) > 0)
    {
        do
        {
            if (idx != compartments.reading)
                region_mask |= level_locate_camera_region(tsp_region(idx), visible_out);
            count = compartments.slot_count;
            ++idx;
        } while ((sint32)idx < (sint32)(count - 1));
    }
    if (idx != compartments.reading)
        region_mask |= level_locate_camera_region(tsp_region(idx), visible_out);
    return region_mask;
}
