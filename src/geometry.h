#ifndef MOH_GEOMETRY_H
#define MOH_GEOMETRY_H

#include "psx.h"
#include "game_types.h"
#include "models.h"
#include "regions.h"
#include "surfaces.h"

typedef struct
{
    uint32 flags;
    SHORT_AXES n;
    sint16 distance;
    uint32 inside_mask, inside_value, near_mask, near_value;
} ACTOR_PLANE;

void track_joint_camera(ACTOR_CAMERA *tracking, const MODEL_INSTANCE *playback, uint32 bone, const SVECTOR offsets[2]);
void camera_normalize(const uint32 *input, uint32 *output);
void camera_plane_corners(VIEW_PLANE *plane, const uint32 *right_corner, const uint32 *origin, const uint32 *left_corner);
void set_actor_box_bounds(uint32 owner, const sint16 lower[4], const sint16 upper[4], uint32 padding);
uint32 intersect_shape_seg(const uint32 point[3], const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output, uint32 player_body);
uint32 test_motion_planes(uint32 moving, uint32 owner, uint32 *best, SVECTOR *point, SVECTOR *n, uint32 *flags, uint32 query_address);
uint32 intersect_actor_planes(const SVECTOR *start, const SVECTOR *end, uint32 owner, uint32 *best, SVECTOR *point, SVECTOR *n, uint32 *flags, uint32 query_address);
uint32 intersect_actor_shapes(uint32 owner, uint32 *owner_shape_output, uint32 target, uint32 *target_shape_output);
uint32 intersect_actor_sphere(const uint32 point[3], uint32 target, const SVECTOR *dir, uint32 *distance_output);
uint32 test_convex_contact(uint32 object, uint32 other, SVECTOR *n_out, uint32 mode, uint32 peer_overlay);
void col_floor_n(const COLLISION_GROUP *grp, uint32 idx, uint32 *n_out);
uint32 contact_response(uint32 moving, uint32 other, uint32 peer_overlay);
uint32 test_vertical_contact(const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *vertex_a, const SVECTOR *vertex_b, const SVECTOR *vertex_c, const SVECTOR *plane);
uint32 intersect_cylinder_triangle(const SVECTOR *point, uint32 radius, uint32 height, uint32 mode, const SVECTOR *vertex_a, const SVECTOR *vertex_b, const SVECTOR *vertex_c, const SVECTOR *plane);
sint32 col_select_contact(uint32 peer_overlay, uint32 start_idx, uint32 count, const uint32 prev[3], const uint32 pos[3], uint32 radius, uint32 lower_height, SVECTOR **planes, uint16 *distances);
uint32 collect_region_contacts(uint32 peer_overlay, const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *n, uint16 *auxiliary, SVECTOR **planes, uint16 *distances, uint32 capacity, uint32 filter, uint32 mode, uint32 output_base);
uint32 collect_contact_candidates(uint32 peer_overlay, const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *n, uint16 *auxiliary, SVECTOR **planes, uint16 *distances, uint32 capacity, uint32 filter, uint32 mode);
uint32 cylinder_crosses_plane(uint32 peer_overlay, const SVECTOR *point, uint32 radius, uint32 height, const SVECTOR *plane);
uint32 collect_leaf_contacts(uint32 peer_overlay, const SVECTOR *point, uint32 radius, uint32 height, const COLLISION_FACE *triangles, const sint16 *indices, uint32 idx_count, const SVECTOR *n, uint32 mode, uint16 *auxiliary, SVECTOR **planes, uint16 *distances, uint32 capacity, uint32 prev_count, uint32 filter, uint32 output_base);
uint32 check_actor_movement(uint32 peer_overlay, uint32 owner, const SVECTOR *n, const uint32 prev_pos[3], uint32 *contact_output);

#endif
