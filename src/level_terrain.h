#ifndef MOH_LEVEL_TERRAIN_H
#define MOH_LEVEL_TERRAIN_H

#include "psx.h"
#include "models.h"
#include "regions.h"
#include "surfaces.h"
#include "terrain.h"

void level_collect_ground_groups(void);
COLLISION_GROUP *level_ground_grp_at(sint32 x, sint32 z, uint32 idx);
sint32 level_query_ground(const uint32 *pos, uint32 *idx_out, uint32 *n_out);
sint32 level_actor_ground_height(uint32 object, uint32 *n_out);
void level_defer_height_limit_removal(SCENE_DESCRIPTOR *desc);
uint32 level_create_player_or_height_limit(uint32 actor_type, SCENE_DESCRIPTOR *desc);
sint32 level_surface_n(const uint32 *pos, uint32 *surface, uint32 mode, uint32 *info, uint32 flag1, uint32 flag2);
sint32 level_query_floor(const uint32 *pos, uint32 *surface_output, uint32 mode, uint32 *n_output, uint32 flag1, uint32 flag2);
void level_collect_surface_groups(void);
COLLISION_GROUP *level_surface_grp_at(sint32 x, sint32 z, uint32 idx);
uint32 level_trace_surface(const uint32 *end, const uint32 *start, RAY_RESULT *hit, uint32 flags);
uint32 level_load_col_grp(const uint8 *col_bytes, uint32 bytes, uint32 idx);
uint32 level_draw_compartment(TSP_REGION *region, uint32 *ordering_table, uint32 buffer_idx, uint32 region_idx);
void level_destroy_frustum(VIEW_FRUSTUM *view, uint32 mode);
void level_update_frustum(VIEW_FRUSTUM *view);
uint32 level_actor_bounds_visible(uint32 object);
VIEW_FRUSTUM *level_initialize_frustum(VIEW_FRUSTUM *view);
uint32 level_camera_region_mask(uint32 *visible_out);

#endif
