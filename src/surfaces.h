#ifndef MOH_SURFACES_H
#define MOH_SURFACES_H

#include "psx.h"
#include "game_types.h"

typedef struct ACTOR_IMPACT
{
    SVECTOR point, n, vertices[3];
} ACTOR_IMPACT;

typedef struct RAY_RESULT
{
    ACTOR_IMPACT impact;
    SVECTOR n;
    uint32 fraction;
} RAY_RESULT;

_Static_assert(sizeof(ACTOR_IMPACT) == 40, "ray material output size");

typedef struct COLLISION_NODE
{
    sint16 left, right;
    uint16 split, surface;
} COLLISION_NODE;

typedef struct COLLISION_FACE
{
    sint16 vertices[3];
    sint16 n, distance;
} COLLISION_FACE;

typedef struct COLLISION_GROUP
{
    sint16 min_x, min_z, max_x, max_z;
    sint16 node_count, idx_count, vertex_count, n_count, face_count;
    COLLISION_NODE nodes[229];
    sint16 indices[3220];
    SVECTOR vertices[840];
    SVECTOR normals[1201];
    COLLISION_FACE faces[1309];
} COLLISION_GROUP;

typedef struct
{
    COLLISION_GROUP *sel;
    COLLISION_GROUP *grps[4];
    uint32 count;
} COLLISION_LIST;

typedef struct
{
    SVECTOR vertices[3], plane;
} CONTACT_GEOMETRY;

typedef struct
{
    CONTACT_GEOMETRY contacts[32];
    COLLISION_GROUP grps[4];
    COLLISION_LIST surface, ground, contact;
} COLLISION_WORLD;

typedef struct RAY_CONTEXT
{
    uint32 endpoints[2][2];
    SHORT_AXES point, dir;
    const sint16 *list;
    const COLLISION_FACE *triangles;
    const SVECTOR *vertices[3];
    const SVECTOR *n;
    uint32 count;
    struct RAY_RESULT *result;
    uint32 fraction, closest, sel, min_y, max_y;
} RAY_CONTEXT;

extern COLLISION_WORLD col_world;
extern const sint16 negative_root_coefficients[192];
extern uint16 ray_point_padding;
extern uint32 ray_triangle_count;

sint32 ground_faces(uint32 image, const sint16 *point, const COLLISION_FACE *polygons, const sint16 *indices, sint32 count, uint32 *face_out);
sint32 ground_tree_at_point(uint32 image, const sint16 *point, uint32 *leaf_out, uint32 *face_out);
sint32 ground_candidate_at_point(uint32 image, const uint32 *pos, uint32 *leaf_out, uint32 *n_out);
sint32 ground_query_at_point(uint32 image, const uint32 *pos, uint32 *idx_out, uint32 *n_out);
sint32 query_actor_ground(uint32 image, uint32 object, uint32 *n_out);
sint32 face_height_grp(const COLLISION_FACE *face, const sint16 *pos, const COLLISION_GROUP *grp);
uint32 face_contains_grp(const sint16 *pos, const COLLISION_FACE *face, const COLLISION_GROUP *grp);
sint32 surface_faces_height_grp(const sint16 *pos, const COLLISION_FACE *faces, const sint16 *indices, sint16 count, uint32 *idx_output, uint32 flag1, uint32 flag2, const COLLISION_GROUP *grp);
sint32 surface_tree_height_grp(const sint16 *pos, uint32 *surface, uint32 *idx_output, uint32 flags, const COLLISION_GROUP *grp);
sint32 surface_height_copy(const sint16 *pos, uint32 *surface, uint32 *idx_output, uint32 flags, const COLLISION_GROUP *grp);
sint32 surface_n(uint32 image, const sint16 *point, uint32 *surface, uint32 mode, uint32 *info, uint32 flag1, uint32 flag2);
sint32 query_surface_floor(uint32 image, const uint32 *pos, uint32 *surface_output, uint32 mode, uint32 *n_output, uint32 flag1, uint32 flag2);
void collect_col_groups(COLLISION_LIST *list);
void read_col_grp(COLLISION_GROUP *grp, const uint8 *col_bytes, uint32 bytes);
uint32 intersect_surface_leaf(RAY_CONTEXT *context, uint32 multiplayer);
uint32 trace_seg(const SVECTOR *start, const SVECTOR *end, RAY_RESULT *hit, uint32 flags, uint32 multiplayer);
COLLISION_GROUP *trace_boundary_grp(const uint32 *first_point, const uint32 *second_point, uint32 idx);
uint32 trace_world(const uint32 *end, const uint32 *start, SVECTOR *n, SVECTOR *point, uint32 *distance, ACTOR_IMPACT *impact, uint32 flags, uint32 multiplayer);

#endif
