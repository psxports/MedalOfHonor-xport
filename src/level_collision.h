#ifndef MOH_LEVEL_COLLISION_H
#define MOH_LEVEL_COLLISION_H

#include "psx.h"

void level_set_box_bounds(uint32 owner, const sint16 lower[4], const sint16 upper[4], uint32 padding);
uint32 level_apply_part_damage(uint32 owner, uint32 idx, uint32 target, uint32 target_idx);
uint32 level_query_motion_shapes(uint32 owner, const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output);
uint32 level_query_shape_seg(const uint32 point[3], const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output);
uint32 level_intersect_planes(const SVECTOR *start, const SVECTOR *end, uint32 owner, uint32 *best, SVECTOR *point, SVECTOR *n, uint32 *flags);
void level_refresh_col_bounds(uint32 object);
void level_clear_contact_records(uint32 object);
void level_configure_hit_shapes(uint32 object, uint32 mask, sint32 kind, sint32 radius, sint32 power);
uint32 level_test_convex_contact(uint32 object, uint32 other, SVECTOR *n_out, uint32 mode);
uint32 level_actor_spheres_overlap(uint32 owner, uint32 target);
uint32 level_query_shape_pair(uint32 owner, uint32 *owner_shape_output, uint32 target, uint32 *target_shape_output);
uint32 level_query_motion_sphere(uint32 object, uint32 other, const SVECTOR *dir, uint32 *distance_out);
void level_rebuild_shape_bounds(uint32 object);
uint32 level_query_sphere_seg(const uint32 point[3], uint32 target, const SVECTOR *dir, uint32 *distance_output);

#endif
