#include "surfaces.h"

#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "diagnostics.h"
#include "geometry.h"
#include "level2p_terrain.h"
#include "level2p_world.h"
#include "level_terrain.h"
#include "level_world.h"
#include "terrain.h"

const sint16 negative_root_coefficients[192] = {
    -995, 3973, -989, 3975, -983, 3976, -977, 3978, -971, 3979, -965, 3981, -959, 3982, -953, 3984, -946, 3985, -940, 3987, -934, 3988, -928, 3989, -922, 3991, -916, 3992, -910, 3994, -904, 3995, -897, 3996, -891, 3998, -885, 3999, -879, 4001, -873, 4002, -867, 4003, -861, 4005, -854, 4006, -848, 4007, -842, 4008, -836, 4010, -830, 4011, -824, 4012, -818, 4014, -811, 4015, -805, 4016, -799, 4017, -793, 4019, -787, 4020, -781, 4021, -774, 4022, -768, 4023, -762, 4024, -756, 4026, -750, 4027, -744, 4028, -737, 4029, -731, 4030, -725, 4031, -719, 4032, -713, 4034, -706, 4035,
    -700, 4036, -694, 4037, -688, 4038, -682, 4039, -675, 4040, -669, 4041, -663, 4042, -657, 4043, -651, 4044, -644, 4045, -638, 4046, -632, 4047, -626, 4048, -620, 4049, -613, 4050, -607, 4051, -601, 4052, -595, 4053, -589, 4053, -582, 4054, -576, 4055, -570, 4056, -564, 4057, -557, 4058, -551, 4059, -545, 4060, -539, 4060, -533, 4061, -526, 4062, -520, 4063, -514, 4064, -508, 4064, -501, 4065, -495, 4066, -489, 4067, -483, 4067, -476, 4068, -470, 4069, -464, 4070, -458, 4070, -451, 4071, -445, 4072, -439, 4072, -433, 4073, -426, 4074, -420, 4074, -414, 4075, -408, 4076,
};

typedef struct RAY_BRANCH
{
    sint16 node, minimum_x, maximum_x, minimum_z, maximum_z;
    uint32 start_x, end_x, start_z, end_z;
} RAY_BRANCH;

uint16 ray_point_padding;

COLLISION_WORLD col_world;
uint32 ray_triangle_count;

static sint32 ground_face_height(uint32 image, const COLLISION_FACE *face, const sint16 *point)
{
    if (image > 1)
        runtime_error("Unknown native ground image", image);
    return face_height_grp(face, point, col_world.ground.sel);
}

static uint32 ground_face_contains(uint32 image, const sint16 *point, const COLLISION_FACE *face)
{
    if (image > 1)
        runtime_error("Unknown native ground image", image);
    return face_contains_grp(point, face, col_world.ground.sel);
}

sint32 ground_faces(uint32 image, const sint16 *point, const COLLISION_FACE *polygons, const sint16 *indices, sint32 count, uint32 *face_out)
{
    sint32 best = -32767, sel = -1, distance = 32767, idx, height, delta;
    const COLLISION_FACE *polygon;
    int sel_above = 0, sel_within = 0, above, within, replace;
    if (image > 1)
        runtime_error("Unknown native ground image", image);
    count = (sint16)count;
    for (idx = 0; idx < count; ++idx, ++indices)
    {
        polygon = polygons + *indices;
        if (!ground_face_contains(image, point, polygon))
            continue;
        polygon = polygons + *indices;
        height = (sint16)ground_face_height(image, polygon, point);
        delta = height - point[1];
        if (delta < 0)
            delta = -delta;
        above = point[1] < height;
        within = !above && point[1] <= height + 32;
        replace = 0;
        if (above || within)
        {
            if (sel_above)
                replace = above ? height < best : 1;
            else
                replace = sel_within ? delta < distance : 1;
        }
        if (replace)
        {
            sel_above = above;
            sel_within = within;
            distance = delta;
            best = height;
            sel = *indices;
        }
    }
    *face_out = sel;
    return best;
}

sint32 ground_tree_at_point(uint32 image, const sint16 *point, uint32 *leaf_out, uint32 *face_out)
{
    COLLISION_GROUP *grp;
    const COLLISION_NODE *tree, *node;
    const sint16 *indices;
    const COLLISION_FACE *polygons;
    uint32 ox, oz, boundary, surface;
    sint32 x, z;
    if (image > 1)
        runtime_error("Unknown native ground image", image);
    x = point[0];
    grp = col_world.ground.sel;
    z = point[2];
    ox = grp->min_x;
    oz = grp->min_z;
    tree = grp->nodes;
    polygons = grp->faces;
    node = tree;
    for (;;)
    {
        if (node->left < 0)
        {
            surface = node->surface;
            *leaf_out = surface;
            indices = col_world.ground.sel->indices + node->right;
            return ground_faces(image, point, polygons, indices, (sint32)((sint16) ~(uint16)node->left), face_out);
        }
        if (node->right >= 0)
        {
            boundary = ox + node->split;
            if (x < (sint32)boundary)
                node = tree + node->left;
            else
            {
                ox = boundary;
                node = tree + node->right;
            }
        }
        else
        {
            boundary = oz + node->split;
            if (z < (sint32)boundary)
                node = tree + node->left;
            else
            {
                oz = boundary;
                node = tree + ~node->right;
            }
        }
    }
}

sint32 ground_candidate_at_point(uint32 image, const uint32 *pos, uint32 *leaf_out, uint32 *n_out)
{
    sint16 point[3];
    uint32 face_idx;
    sint32 height;

    if (image > 1)
        runtime_error("Unknown native ground image", image);
    point[0] = (sint16)(pos[0] >> 16);
    point[1] = (sint16)(pos[1] >> 16);
    point[2] = (sint16)(pos[2] >> 16);
    height = ground_tree_at_point(image, point, leaf_out, &face_idx);
    if (n_out && height != -32767)
    {
        col_floor_n(col_world.ground.sel, face_idx, n_out);
    }
    return height;
}

sint32 ground_query_at_point(uint32 image, const uint32 *pos, uint32 *idx_out, uint32 *n_out)
{
    COLLISION_GROUP *candidate;
    uint32 idx = 0, leaf, n[2];
    sint32 best = -32767, height, x, z, distance;
    int replace;

    if (image > 1)
        runtime_error("Unknown native ground image", image);
    if (image)
        multiplayer_collect_ground_groups();
    else
        level_collect_ground_groups();
    while ((sint32)idx < (sint32)col_world.ground.count)
    {
        x = (sint16)(pos[0] >> 16);
        z = (sint16)(pos[2] >> 16);
        candidate = image ? multiplayer_ground_grp_at(x, z, idx) : level_ground_grp_at(x, z, idx);
        col_world.ground.sel = candidate;
        if (candidate)
        {
            height = (sint16)ground_candidate_at_point(image, pos, &leaf, n);
            if (height != -32767)
            {
                replace = best == -32767;
                if (!replace)
                {
                    /* original SUBU wraps rather than trapping signed overflow */
                    if ((sint32)pos[1] < height && (sint32)pos[1] < best)
                        replace = height < best;
                    else
                    {
                        distance = (uint32)best - (uint32)(sint32)pos[1];
                        if (distance < 0)
                            distance = 0u - distance;
                        replace = ((sint32)((uint32)height - (uint32)(sint32)pos[1])) < distance;
                    }
                }
                if (replace)
                {
                    if (idx_out)
                        *idx_out = leaf;
                    best = height;
                    if (n_out)
                    {
                        n_out[0] = n[0];
                        n_out[1] = n[1];
                    }
                }
            }
        }
        ++idx;
    }
    return best;
}

sint32 query_actor_ground(uint32 image, uint32 object, uint32 *n_out)
{
    uint32 pos[3], n[2], idx = 0xFFFF;
    sint32 height;

    if (image > 1)
        runtime_error("Unknown native ground image", image);
    pos[0] = registered_actor_slot(object)->motion.pos.wrap.x;
    pos[1] = registered_actor_slot(object)->motion.pos.wrap.y;
    pos[2] = registered_actor_slot(object)->motion.pos.wrap.z;
    height = image ? (sint16)multiplayer_query_ground(pos, &idx, n) : (sint16)level_query_ground(pos, &idx, n);
    if (height != -32767 && n_out)
    {
        n_out[0] = n[0];
        n_out[1] = n[1];
    }
    actor_triggers(object)->current = idx;
    return height;
}

sint32 face_height_grp(const COLLISION_FACE *face, const sint16 *pos, const COLLISION_GROUP *grp)
{
    const SVECTOR *vertex, *vertex_base;
    const SVECTOR *n, *n_base;
    sint32 divisor;
    n_base = grp->normals;
    vertex_base = grp->vertices;
    n = n_base + face->n;
    vertex = vertex_base + face->vertices[0];
    divisor = n->vy;
    if ((divisor < 0 ? -divisor : divisor) <= 256)
        return vertex->vy;
    /* magnitude admission excludes both original division traps */
    return (sint16)(((sint32)(0 - ((uint32)(sint32)n->vx * (uint32)(sint32)pos[0] + (uint32)(sint32)n->vz * (uint32)(sint32)pos[2] + ((uint32)(sint32)face->distance << 15)))) / divisor);
}

uint32 face_contains_grp(const sint16 *pos, const COLLISION_FACE *face, const COLLISION_GROUP *grp)
{
    const SVECTOR *vertices, *vertex_a, *vertex_b, *vertex_c;
    const SVECTOR *n, *normals;
    uint32 point_xy, first_xy, second_xy, third_xy;
    sint32 minimum_z, maximum_z;
    vertices = grp->vertices;
    vertex_a = vertices + face->vertices[0];
    vertex_b = vertices + face->vertices[1];
    vertex_c = vertices + face->vertices[2];
    normals = grp->normals;
    n = normals + face->n;
    if (n->vy > 0 || pos[0] < vertex_a->vx || pos[0] > (vertex_c->vx > vertex_b->vx ? (sint32)vertex_c->vx : (sint32)vertex_b->vx))
        return 0;

    minimum_z = vertex_a->vz < vertex_b->vz ? (sint32)vertex_a->vz : (sint32)vertex_b->vz;
    if (vertex_c->vz < minimum_z)
        minimum_z = vertex_c->vz;
    if (pos[2] < minimum_z)
        return 0;
    maximum_z = vertex_a->vz > vertex_b->vz ? (sint32)vertex_a->vz : (sint32)vertex_b->vz;
    if (vertex_c->vz > maximum_z)
        maximum_z = vertex_c->vz;
    if (pos[2] > maximum_z)
        return 0;

    point_xy = ((uint16)pos[0]) | (uint32)(uint16)pos[2] << 16;
    first_xy = ((uint16)vertex_a->vx) | (uint32)(uint16)vertex_a->vz << 16;
    second_xy = ((uint16)vertex_b->vx) | (uint32)(uint16)vertex_b->vz << 16;
    xport_gte_write_data(12, first_xy);
    xport_gte_write_data(13, second_xy);
    xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);

    third_xy = ((uint16)vertex_c->vx) | (uint32)(uint16)vertex_c->vz << 16;
    if ((sint32)xport_gte_read_data(24) > 0)
        return 0;
    xport_gte_write_data(12, second_xy);
    xport_gte_write_data(13, third_xy);
    xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
        return 0;
    xport_gte_write_data(12, third_xy);
    xport_gte_write_data(13, first_xy);
    xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    return (sint32)xport_gte_read_data(24) <= 0;
}

sint32 surface_faces_height_grp(const sint16 *pos, const COLLISION_FACE *faces, const sint16 *indices, sint16 count, uint32 *idx_output, uint32 flag1, uint32 flag2, const COLLISION_GROUP *grp)
{
    const COLLISION_FACE *face;
    const SVECTOR *normals;
    sint32 i, idx, best = -32767, distance = 32767, sel = -1, candidate, delta;
    for (i = 0; i < count; ++i, ++indices)
    {
        if (flag1)
        {
            idx = *indices;
            face = faces + idx;
            normals = grp->normals;
            if (normals[face->n].vy >= -23168)
                continue;
        }
        idx = *indices;
        face = faces + idx;
        if (!face_contains_grp(pos, face, grp))
            continue;
        idx = *indices;
        face = faces + idx;
        candidate = (sint16)face_height_grp(face, pos, grp);
        delta = candidate + 16 - pos[1];
        if (delta < 0)
            delta = -delta;
        if (delta < distance && (!flag2 || candidate >= pos[1]))
        {
            distance = delta;
            best = candidate;
            sel = *indices;
        }
    }
    *idx_output = sel;
    return best;
}

sint32 surface_tree_height_grp(const sint16 *pos, uint32 *surface, uint32 *idx_output, uint32 flags, const COLLISION_GROUP *grp)
{
    const COLLISION_NODE *nodes, *node;
    const sint16 *list;
    const COLLISION_FACE *faces;
    uint32 split, boundary, ox, oz;
    uint32 flag1 = flags & 1, flag2 = flags & 2;
    sint32 x, z;
    x = pos[0];
    z = pos[2];
    ox = grp->min_x;
    oz = grp->min_z;
    nodes = grp->nodes;
    faces = grp->faces;
    node = nodes;
    for (;;)
    {
        if (node->left < 0)
        {
            split = node->surface;
            *surface = split;
            list = grp->indices + node->right;
            return surface_faces_height_grp(pos, faces, list, ((sint16) ~(uint16)node->left), idx_output, flag1, flag2, grp);
        }
        split = node->split;
        if (node->right >= 0)
        {
            boundary = ox + split;
            if (x < (sint32)boundary)
                node = nodes + node->left;
            else
            {
                ox = boundary;
                node = nodes + node->right;
            }
        }
        else
        {
            boundary = oz + split;
            if (z < (sint32)boundary)
                node = nodes + node->left;
            else
            {
                oz = boundary;
                node = nodes + ~node->right;
            }
        }
    }
}

sint32 surface_height_copy(const sint16 *pos, uint32 *surface, uint32 *idx_output, uint32 flags, const COLLISION_GROUP *grp)
{
    sint16 coords[3];
    memcpy(coords, pos, sizeof(coords));
    return surface_tree_height_grp(coords, surface, idx_output, flags, grp);
}

sint32 surface_n(uint32 image, const sint16 *point, uint32 *surface, uint32 mode, uint32 *info, uint32 flag1, uint32 flag2)
{
    uint32 idx, flags;
    sint32 height;

    if (image > 1)
        abort();
    flags = flag1 != 0;
    if (flag2)
        flags |= 2;
    height = surface_height_copy(point, surface, &idx, flags, col_world.surface.sel);
    if (info && height != -32767)
    {
        col_floor_n(col_world.surface.sel, idx, info);
    }
    return height;
}

sint32 query_surface_floor(uint32 image, const uint32 *pos, uint32 *surface_output, uint32 mode, uint32 *n_output, uint32 flag1, uint32 flag2)
{
    sint32 best = -32767;
    if (image)
        multiplayer_collect_surface_groups();
    else
        level_collect_surface_groups();
    for (uint32 i = 0; (sint32)i < (sint32)col_world.surface.count; ++i)
    {
        sint32 x = (sint32)pos[0] >> 16;
        sint32 z = (sint32)pos[2] >> 16;
        col_world.surface.sel = image ? multiplayer_surface_grp_at(x, z, i) : level_surface_grp_at(x, z, i);
        if (!col_world.surface.sel)
            continue;
        uint32 surface, info[2];
        sint16 candidate = image ? (sint16)multiplayer_surface_n(pos, &surface, mode, info, flag1, flag2) : (sint16)level_surface_n(pos, &surface, mode, info, flag1, flag2);
        if (best < candidate)
        {
            if (surface_output)
                *surface_output = surface;
            best = candidate;
            if (n_output)
            {
                n_output[0] = info[0];
                n_output[1] = info[1];
            }
        }
    }
    return best;
}

void collect_col_groups(COLLISION_LIST *list)
{
    uint32 idx;
    list->count = 0;
    for (idx = 0; (sint32)idx < (sint32)compartments.slot_count; ++idx)
    {
        if (idx != compartments.reading)
        {
            if (idx >= 4)
                runtime_error("Collision group", idx);
            list->grps[list->count++] = &col_world.grps[idx];
        }
    }
}

void read_col_grp(COLLISION_GROUP *grp, const uint8 *col_bytes, uint32 bytes)
{
    uint32 i, vertex_offset;
    if (bytes < 18)
        runtime_error("Truncated collision header", bytes);
    memcpy(&grp->min_x, col_bytes, 2);
    memcpy(&grp->min_z, col_bytes + 2, 2);
    memcpy(&grp->max_x, col_bytes + 4, 2);
    memcpy(&grp->max_z, col_bytes + 6, 2);
    memcpy(&grp->node_count, col_bytes + 8, 2);
    memcpy(&grp->idx_count, col_bytes + 10, 2);
    memcpy(&grp->vertex_count, col_bytes + 12, 2);
    memcpy(&grp->n_count, col_bytes + 14, 2);
    memcpy(&grp->face_count, col_bytes + 16, 2);
    if (grp->node_count <= 0 || grp->node_count > 229 || grp->idx_count <= 0 || grp->idx_count > 3220 || grp->vertex_count <= 0 || grp->vertex_count > 840 || grp->n_count <= 0 || grp->n_count > 1201 || grp->face_count <= 0 || grp->face_count > 1309)
        runtime_error("Invalid collision geometry", bytes);
    vertex_offset = 18 + grp->node_count * 8 + grp->idx_count * 2 + 3 & ~3;
    if (vertex_offset + (grp->vertex_count + grp->n_count) * 8u + grp->face_count * 10u > bytes)
        runtime_error("Truncated collision geometry", bytes);
    const uint8 *vertices = col_bytes + vertex_offset;
    col_bytes += 18;
    for (i = 0; i < (uint32)grp->node_count; ++i, col_bytes += 8)
    {
        COLLISION_NODE *node = &grp->nodes[i];
        memcpy(&node->left, col_bytes, 2);
        memcpy(&node->right, col_bytes + 2, 2);
        memcpy(&node->split, col_bytes + 4, 2);
        memcpy(&node->surface, col_bytes + 6, 2);
        if (node->left < 0)
        {
            if (node->right < 0 || node->right + ~node->left > grp->idx_count)
                runtime_error("Invalid collision leaf", i);
        }
        else
        {
            sint32 right = node->right < 0 ? ~node->right : node->right;
            if (node->left <= (sint32)i || node->left >= grp->node_count || right <= (sint32)i || right >= grp->node_count)
                runtime_error("Invalid collision child", i);
        }
    }
    for (i = 0; i < (uint32)grp->idx_count; ++i, col_bytes += 2)
    {
        memcpy(&grp->indices[i], col_bytes, 2);
        if (grp->indices[i] < 0 || grp->indices[i] >= grp->face_count)
            runtime_error("Invalid collision face index", i);
    }
    col_bytes = vertices;
    for (i = 0; i < (uint32)grp->vertex_count; ++i, col_bytes += 8)
    {
        SVECTOR *vertex = &grp->vertices[i];
        memcpy(&vertex->vx, col_bytes, 2);
        memcpy(&vertex->vy, col_bytes + 2, 2);
        memcpy(&vertex->vz, col_bytes + 4, 2);
        memcpy(&vertex->pad, col_bytes + 6, 2);
    }
    for (i = 0; i < (uint32)grp->n_count; ++i, col_bytes += 8)
    {
        SVECTOR *n = &grp->normals[i];
        memcpy(&n->vx, col_bytes, 2);
        memcpy(&n->vy, col_bytes + 2, 2);
        memcpy(&n->vz, col_bytes + 4, 2);
        memcpy(&n->pad, col_bytes + 6, 2);
    }
    for (i = 0; i < (uint32)grp->face_count; ++i, col_bytes += 10)
    {
        COLLISION_FACE *face = &grp->faces[i];
        uint32 j;
        for (j = 0; j < 3; ++j)
        {
            memcpy(&face->vertices[j], col_bytes + 2 * j, 2);
            if (face->vertices[j] < 0 || face->vertices[j] >= grp->vertex_count)
                runtime_error("Invalid collision vertex", i);
        }
        memcpy(&face->n, col_bytes + 6, 2);
        memcpy(&face->distance, col_bytes + 8, 2);
        if (face->n < 0 || face->n >= grp->n_count)
            runtime_error("Invalid collision normal", i);
    }
}

static sint32 ray_triangle_edge(const RAY_CONTEXT *context, uint32 current, uint32 following)
{
    const SVECTOR *vertex, *next;
    uint32 point[3], origin[3], endpoint[3], cross[3], axis;
    const SVECTOR *n;
    uint32 relative_z, relative_y, n_z_pad;
    sint16 relative[3], edge[3];
    vertex = context->vertices[current];
    if (current == 0)
    {
        origin[0] = (uint16)vertex->vx;
        point[0] = context->point.wrap.x;
        point[1] = context->point.wrap.y;
    }
    else
    {
        point[0] = context->point.wrap.x;
        point[1] = context->point.wrap.y;
        origin[0] = (uint16)vertex->vx;
    }
    point[2] = context->point.wrap.z;
    origin[1] = (uint16)vertex->vy;
    origin[2] = (uint16)vertex->vz;
    relative[0] = (sint16)(point[0] - origin[0]);
    relative[2] = (sint16)(point[2] - origin[2]);
    relative[1] = (sint16)(point[1] - origin[1]);
    vertex = context->vertices[current];
    next = context->vertices[following];
    origin[0] = (uint16)vertex->vx;
    endpoint[0] = (uint16)next->vx;
    endpoint[1] = (uint16)next->vy;
    endpoint[2] = (uint16)next->vz;
    origin[1] = (uint16)vertex->vy;
    origin[2] = (uint16)vertex->vz;
    edge[0] = (sint16)(endpoint[0] - origin[0]);
    edge[2] = (sint16)(endpoint[2] - origin[2]);
    edge[1] = (sint16)(endpoint[1] - origin[1]);
    relative_y = relative[1];
    xport_gte_write_control(0, relative[0]);
    relative_z = relative[2];
    xport_gte_write_control(2, relative_y);
    xport_gte_write_control(4, relative_z);
    endpoint[0] = edge[0];
    endpoint[1] = edge[1];
    endpoint[2] = edge[2];
    for (axis = 0; axis < 3; ++axis)
    {
        xport_gte_write_data(9 + axis, endpoint[axis]);
    }
    xport_gte_execute(0x178000C);
    for (axis = 0; axis < 3; ++axis)
    {
        cross[axis] = xport_gte_read_data(9 + axis);
    }
    n = context->n;
    n_z_pad = (uint16)n->vz | (uint32)(uint16)n->pad << 16;
    xport_gte_write_control(0, (uint16)n->vx | (uint32)(uint16)n->vy << 16);
    xport_gte_write_control(1, n_z_pad);
    cross[0] = (uint16)cross[0];
    cross[1] = (uint16)cross[1];
    cross[2] = (uint16)cross[2];
    for (axis = 0; axis < 3; ++axis)
    {
        xport_gte_write_data(9 + axis, cross[axis]);
    }
    xport_gte_execute(0x41E012);
    return (sint32)xport_gte_read_data(25);
}

uint32 intersect_surface_leaf(RAY_CONTEXT *context, uint32 multiplayer)
{
    const COLLISION_FACE *triangle;
    COLLISION_GROUP *bounds;
    const SVECTOR *vertex;
    const SVECTOR *n;
    uint32 idx = 0, axis, start_dot, offset_z, start_z, end_z, end_dot, fraction, denominator, numerator;
    const sint16 *list;
    uint32 values[3];
    sint32 start_y, end_y, minimum, maximum, swap_y, plane_start, plane_end;
    start_y = (sint16)(uint16)(context->endpoints[0][0] >> 16);
    end_y = (sint16)(uint16)(context->endpoints[1][0] >> 16);
    if (start_y < end_y)
    {
        context->min_y = start_y;
        maximum = end_y;
    }
    else
    {
        maximum = (sint16)(uint16)(context->endpoints[0][0] >> 16);
        context->min_y = end_y;
    }
    context->max_y = maximum;

    values[1] = (uint16)(context->endpoints[1][0] >> 16);
    values[2] = (uint16)context->endpoints[1][1];
    context->dir.wrap.x = (uint16)(((uint16)context->endpoints[1][0]) - ((uint16)context->endpoints[0][0]));

    context->dir.wrap.z = (uint16)(values[2] - ((uint16)context->endpoints[0][1]));
    context->dir.wrap.y = (uint16)(values[1] - ((uint16)(context->endpoints[0][0] >> 16)));
    context->sel = 0xFFFFFFFF;
    context->closest = context->fraction;
    while ((sint32)idx < (sint32)context->count)
    {
        list = context->list;
        triangle = context->triangles + ((uint32)list[idx]);
        bounds = col_world.surface.sel;
        n = bounds->normals + ((uint32)triangle->n);
        context->n = n;
        vertex = bounds->vertices + ((uint32)triangle->vertices[0]);
        context->vertices[0] = vertex;
        vertex = bounds->vertices + ((uint32)triangle->vertices[1]);
        context->vertices[1] = vertex;
        vertex = bounds->vertices + ((uint32)triangle->vertices[2]);
        context->vertices[2] = vertex;
        minimum = context->vertices[0]->vy;
        maximum = context->vertices[1]->vy;
        if (minimum > maximum)
        {
            swap_y = minimum;
            minimum = maximum;
            maximum = swap_y;
        }
        if (vertex->vy < minimum)
            minimum = vertex->vy;
        else if (maximum < vertex->vy)
            maximum = vertex->vy;
        if (maximum < (sint32)context->min_y || (sint32)context->max_y < minimum)
        {
            ++idx;
            continue;
        }
        n = context->n;
        start_z = context->endpoints[0][1];
        xport_gte_write_control(0, context->endpoints[0][0]);
        xport_gte_write_control(1, start_z);
        end_z = context->endpoints[1][1];
        xport_gte_write_control(3, context->endpoints[1][0]);
        xport_gte_write_control(4, end_z);
        values[0] = (uint16)n->vx;
        values[1] = (uint16)n->vy;
        values[2] = (uint16)n->vz;
        for (axis = 0; axis < 3; ++axis)
        {
            xport_gte_write_data(9 + axis, values[axis]);
        }
        xport_gte_execute(0x41E012);
        start_dot = xport_gte_read_data(25);
        end_dot = xport_gte_read_data(27);
        plane_start = (uint32)((sint32)start_dot >> 15) + (uint32)(sint32)triangle->distance;
        plane_end = (uint32)((sint32)end_dot >> 15) + (uint32)(sint32)triangle->distance;
        if (plane_start < 0 || (sint32)((uint32)plane_start ^ (uint32)plane_end) >= 0)
        {
            ++idx;
            continue;
        }
        denominator = plane_start + (plane_end < 0 ? 0u - plane_end : (uint32)plane_end);
        numerator = (uint32)plane_start << 12;
        if (!denominator || denominator == 0xFFFFFFFF && numerator == 0x80000000)
            runtime_error("Ray triangle division trap", multiplayer ? 0x8003DF20 : 0x8003DC10);
        fraction = (sint32)numerator / (sint32)denominator;
        if ((sint32)fraction >= (sint32)context->closest)
        {
            ++idx;
            continue;
        }
        xport_gte_write_data(8, fraction);
        for (axis = 0; axis < 3; ++axis)
        {
            values[axis] = context->dir.bits[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            xport_gte_write_data(9 + axis, values[axis]);
        }
        xport_gte_execute(0x198003D);
        for (axis = 0; axis < 3; ++axis)
        {
            values[axis] = xport_gte_read_data(9 + axis);
        }
        for (axis = 0; axis < 3; ++axis)
        {
            context->point.bits[axis] = (uint16)values[axis];
        }

        values[1] = context->point.wrap.y;
        values[2] = (uint16)(context->endpoints[0][0] >> 16);
        context->point.wrap.x = (uint16)(context->point.wrap.x + ((uint16)context->endpoints[0][0]));
        offset_z = context->point.wrap.z;
        context->point.wrap.y = (uint16)(values[1] + values[2]);
        context->point.wrap.z = (uint16)(offset_z + ((uint16)context->endpoints[0][1]));
        if (ray_triangle_edge(context, 0, 1) < 0 || ray_triangle_edge(context, 1, 2) < 0 || ray_triangle_edge(context, 2, 0) < 0)
        {
            ++idx;
            continue;
        }
        RAY_RESULT *result = context->result;
        context->closest = fraction;
        context->fraction = fraction;
        context->sel = context->list[idx];
        result->impact.point.vx = (sint16)context->point.wrap.x;
        result->impact.point.vy = (sint16)context->point.wrap.y;
        result->impact.point.vz = (sint16)context->point.wrap.z;
        result->impact.point.pad = (sint16)ray_point_padding;
        result->impact.n = *context->n;
        result->n = *context->n;
        result->n.pad = triangle->distance;
        for (axis = 0; axis < 3; ++axis)
        {
            result->impact.vertices[axis] = *context->vertices[axis];
        }
        ++idx;
    }
    return context->sel;
}

static uint32 ray_split_fraction(uint32 multiplayer, uint32 split, uint32 start, uint32 end)
{
    uint32 denominator = end - start, numerator = (split - start) << 16;
    if (!denominator)
        return 0;
    if (denominator == 0xFFFFFFFF && numerator == 0x80000000)
        runtime_error("Ray split division overflow", multiplayer ? 0x8003E700 : 0x8003E3F0);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

uint32 trace_seg(const SVECTOR *start, const SVECTOR *end, RAY_RESULT *hit, uint32 flags, uint32 multiplayer)
{
    RAY_CONTEXT ray;
    RAY_BRANCH branches[8], *branch;
    COLLISION_GROUP *bounds;
    const COLLISION_NODE *root, *node;
    uint32 depth = 0, left_child, sx, ex, sz, ez, split, interpolated;
    uint32 minimum_x, maximum_x, minimum_z, maximum_z, leaf_status, counter, child;
    sint32 leaf;
    memcpy(ray.endpoints[0], start, 8);
    memcpy(ray.endpoints[1], end, 8);
    ex = (uint32)(sint16)ray.endpoints[1][0];
    sx = (uint32)(sint16)ray.endpoints[0][0];
    sz = (uint32)(sint16)ray.endpoints[0][1];
    ez = (uint32)(sint16)ray.endpoints[1][1];
    bounds = col_world.surface.sel;
    ray.result = hit;
    ray.triangles = bounds->faces;
    minimum_x = bounds->min_x;
    maximum_x = bounds->max_x;
    minimum_z = bounds->min_z;
    maximum_z = bounds->max_z;
    root = bounds->nodes;
    node = root;
    ray.fraction = 0x7FFF;
    for (;;)
    {
        leaf = node->left;
        if (leaf < 0)
        {
            counter = ray_triangle_count;
            ray.list = col_world.surface.sel->indices + ((uint32)node->right);
            left_child = node->left;
            ray_triangle_count = counter - 1 - leaf;
            ray.count = ~left_child;
            /* native C ABI omits the original temporary CPU stack switch */
            leaf_status = multiplayer ? multiplayer_intersect_ray_leaf(&ray) : level_intersect_ray_leaf(&ray);
            if ((sint32)leaf_status >= 0 || !depth)
            {
                hit->fraction = ray.fraction;
                return (sint32)leaf_status >= 0 ? leaf_status : 0xFFFFFFFF;
            }
            branch = &branches[--depth];
            minimum_x = branch->minimum_x;
            maximum_x = branch->maximum_x;
            minimum_z = branch->minimum_z;
            maximum_z = branch->maximum_z;
            sx = branch->start_x;
            ex = branch->end_x;
            sz = branch->start_z;
            ez = branch->end_z;
            node = root + branch->node;
            continue;
        }
        if (node->right >= 0)
        {
            split = minimum_x + node->split;
            if ((sint32)sx < (sint32)split)
            {
                if ((sint32)split < (sint32)ex && depth < 8)
                {
                    interpolated = sz + ((sint32)((ez - sz) * ray_split_fraction(multiplayer, split, sx, ex)) >> 16);
                    branch = &branches[depth++];
                    branch->minimum_x = (sint16)split;
                    branch->maximum_x = (sint16)maximum_x;
                    branch->minimum_z = (sint16)minimum_z;
                    branch->maximum_z = (sint16)maximum_z;
                    branch->node = node->right;
                    branch->start_x = split;
                    branch->end_x = ex;
                    branch->start_z = interpolated;
                    branch->end_z = ez;
                    ex = split;
                    ez = interpolated;
                }
                maximum_x = split - 1;
                child = node->left;
            }
            else
            {
                if ((sint32)ex < (sint32)split && depth < 8)
                {
                    interpolated = sz + ((sint32)((ez - sz) * ray_split_fraction(multiplayer, split, sx, ex)) >> 16);
                    branch = &branches[depth++];
                    branch->minimum_x = (sint16)minimum_x;
                    branch->maximum_x = (sint16)(split - 1);
                    branch->minimum_z = (sint16)minimum_z;
                    branch->maximum_z = (sint16)maximum_z;
                    branch->node = node->left;
                    branch->start_x = split;
                    branch->end_x = ex;
                    branch->start_z = interpolated;
                    branch->end_z = ez;
                    ex = split;
                    ez = interpolated;
                }
                minimum_x = split;
                child = node->right;
            }
        }
        else
        {
            split = minimum_z + node->split;
            if ((sint32)sz < (sint32)split)
            {
                if ((sint32)split < (sint32)ez && depth < 8)
                {
                    interpolated = sx + ((sint32)((ex - sx) * ray_split_fraction(multiplayer, split, sz, ez)) >> 16);
                    branch = &branches[depth++];
                    branch->minimum_x = (sint16)minimum_x;
                    branch->maximum_x = (sint16)maximum_x;
                    branch->minimum_z = (sint16)split;
                    branch->maximum_z = (sint16)maximum_z;
                    branch->node = (sint16) ~(uint16)node->right;
                    branch->start_x = interpolated;
                    branch->end_x = ex;
                    branch->start_z = split;
                    branch->end_z = ez;
                    ex = interpolated;
                    ez = split;
                }
                maximum_z = split - 1;
                child = node->left;
            }
            else
            {
                if ((sint32)ez < (sint32)split && depth < 8)
                {
                    interpolated = sx + ((sint32)((ex - sx) * ray_split_fraction(multiplayer, split, sz, ez)) >> 16);
                    branch = &branches[depth++];
                    branch->minimum_x = (sint16)minimum_x;
                    branch->maximum_x = (sint16)maximum_x;
                    branch->minimum_z = (sint16)minimum_z;
                    branch->maximum_z = (sint16)(split - 1);
                    branch->node = node->left;
                    branch->start_x = interpolated;
                    branch->end_x = ex;
                    branch->start_z = split;
                    branch->end_z = ez;
                    ex = interpolated;
                    ez = split;
                }
                minimum_z = split;
                child = ~node->right;
            }
        }
        node = root + child;
    }
}

COLLISION_GROUP *trace_boundary_grp(const uint32 *first_point, const uint32 *second_point, uint32 idx)
{
    COLLISION_GROUP *bounds;
    uint32 dx, dz, right_product, top_right, bottom_right, top_left, bottom_left;
    sint32 x1, x2, z1, z2, right;
    bounds = col_world.surface.grps[idx];
    x1 = (sint32)first_point[0] >> 16;
    x2 = (sint32)second_point[0] >> 16;
    z1 = (sint32)first_point[2] >> 16;
    z2 = (sint32)second_point[2] >> 16;
    dx = x2 - x1;
    top_right = (bounds->max_z - z1) * dx;
    right = bounds->max_x;
    dz = z2 - z1;
    right_product = (right - x1) * dz;
    top_right -= right_product;
    bottom_right = (bounds->min_z - z1) * dx - right_product;
    if ((sint32)(top_right ^ bottom_right) <= 0 && right < x1 && x2 < right)
        return bounds;
    top_left = (bounds->max_z - z1) * dx - (bounds->min_x - x1) * dz;
    if ((sint32)(top_right ^ top_left) <= 0 && bounds->max_z < z1 && z2 < bounds->max_z)
        return bounds;

    bottom_left = (bounds->min_z - z1) * dx - (bounds->min_x - x1) * dz;
    if ((sint32)(bottom_left ^ top_left) <= 0 && bounds->min_x < x1 && x2 < bounds->min_x)
        return bounds;
    if ((sint32)(bottom_left ^ bottom_right) <= 0 && bounds->min_z < z1 && z2 < bounds->min_z)
        return bounds;
    return NULL;
}

uint32 trace_world(const uint32 *end, const uint32 *start, SVECTOR *n, SVECTOR *point, uint32 *distance, ACTOR_IMPACT *impact, uint32 flags, uint32 multiplayer)
{
    RAY_RESULT hit;
    uint32 endpoint[3], sel = 0xFFFFFFFF;
    sint32 nearest = 32767;
    if (multiplayer)
        multiplayer_collect_surface_groups();
    else
        level_collect_surface_groups();
    memcpy(endpoint, end, sizeof(endpoint));
    for (uint32 i = 0; (sint32)i < (sint32)col_world.surface.count; ++i)
    {
        sint32 x = (sint32)endpoint[0] >> 16, z = (sint32)endpoint[2] >> 16;
        COLLISION_GROUP *grp = multiplayer ? multiplayer_surface_grp_at(x, z, i) : level_surface_grp_at(x, z, i);
        col_world.surface.sel = grp;
        if (!grp)
        {
            x = (sint32)start[0] >> 16;
            z = (sint32)start[2] >> 16;
            grp = multiplayer ? multiplayer_surface_grp_at(x, z, i) : level_surface_grp_at(x, z, i);
            col_world.surface.sel = grp;
        }
        if (!grp)
        {
            grp = multiplayer ? multiplayer_ray_boundary_grp(endpoint, start, i) : level_ray_boundary_grp(endpoint, start, i);
            col_world.surface.sel = grp;
        }
        if (!grp)
            continue;
        uint32 candidate = multiplayer ? multiplayer_trace_surface(endpoint, start, &hit, flags) : level_trace_surface(endpoint, start, &hit, flags);
        if ((sint32)hit.fraction < nearest)
        {
            nearest = hit.fraction;
            *n = hit.n;
            *point = hit.impact.point;
            *distance = hit.fraction;
            *impact = hit.impact;
            sel = candidate;
        }
    }
    return sel;
}
