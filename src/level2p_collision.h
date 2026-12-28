#ifndef MOH_LEVEL2P_COLLISION_H
#define MOH_LEVEL2P_COLLISION_H

#include "psx.h"

uint32 multiplayer_apply_part_damage(uint32 owner, uint32 idx, uint32 target, uint32 target_idx);
void multiplayer_clear_contact_records(uint32 owner);
uint32 multiplayer_intersect_planes(const SVECTOR *start, const SVECTOR *end, uint32 owner, uint32 *best, SVECTOR *point_output, SVECTOR *n_output, uint32 *flags_output);
uint32 multiplayer_test_convex_contact(uint32 moving, uint32 owner, SVECTOR *n_output, uint32 force);
uint32 multiplayer_query_shape_seg(const uint32 point[3], const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output);
uint32 multiplayer_query_motion_shapes(uint32 owner, const SVECTOR *dir, uint32 sq_len, uint32 target, uint32 *shape_output);
uint32 multiplayer_query_shape_pair(uint32 owner, uint32 *owner_shape_output, uint32 target, uint32 *target_shape_output);
uint32 multiplayer_actor_spheres_overlap(uint32 owner, uint32 target);
uint32 multiplayer_query_sphere_seg(const uint32 point[3], uint32 target, const SVECTOR *dir, uint32 *distance_output);
uint32 multiplayer_query_motion_sphere(uint32 owner, uint32 target, const SVECTOR *dir, uint32 *distance_output);
void multiplayer_set_box_bounds(uint32 owner, const sint16 lower[4], const sint16 upper[4], uint32 padding);
void multiplayer_configure_hit_shapes(uint32 owner, uint32 mask, sint32 kind, sint32 radius, sint32 power);
void multiplayer_rebuild_shape_bounds(uint32 owner);
void multiplayer_refresh_col_bounds(uint32 owner);

#endif
