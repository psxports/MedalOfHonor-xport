#ifndef MOH_LEVEL2P_TERRAIN_H
#define MOH_LEVEL2P_TERRAIN_H

#include "psx.h"
#include "models.h"
#include "regions.h"
#include "surfaces.h"
#include "terrain.h"

uint32 multiplayer_actor_ground_height(uint32 owner, uint32 *n_out);
sint32 multiplayer_query_ground(const uint32 *pos, uint32 *surface_out, uint32 *n_out);
void multiplayer_collect_ground_groups(void);
COLLISION_GROUP *multiplayer_ground_grp_at(uint32 x, uint32 z, uint32 grp_idx);
uint32 multiplayer_create_player_or_height_limit(uint32 kind, SCENE_DESCRIPTOR *parameter);
void multiplayer_defer_height_limit_removal(SCENE_DESCRIPTOR *instance);
sint32 multiplayer_query_floor(const uint32 *pos, uint32 *surface_output, uint32 mode, uint32 *n_output, uint32 flag1, uint32 flag2);
void multiplayer_collect_surface_groups(void);
COLLISION_GROUP *multiplayer_surface_grp_at(sint32 x, sint32 z, uint32 idx);
sint32 multiplayer_surface_n(const uint32 *pos, uint32 *surface, uint32 mode, uint32 *info, uint32 flag1, uint32 flag2);
uint32 multiplayer_trace_surface(const uint32 *end, const uint32 *start, RAY_RESULT *hit, uint32 flags);
uint32 multiplayer_load_col_grp(const uint8 *col_bytes, uint32 bytes, uint32 idx);
uint32 multiplayer_draw_compartment(TSP_REGION *region, uint32 *ordering_table, uint32 buffer, uint32 idx);
void multiplayer_destroy_frustum(VIEW_FRUSTUM *view, uint32 mode);
VIEW_FRUSTUM *multiplayer_initialize_frustum(VIEW_FRUSTUM *view);
void multiplayer_update_frustum(VIEW_FRUSTUM *view);
uint32 multiplayer_actor_bounds_visible(uint32 owner);

#endif
