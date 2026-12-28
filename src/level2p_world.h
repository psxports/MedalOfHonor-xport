#ifndef MOH_LEVEL2P_WORLD_H
#define MOH_LEVEL2P_WORLD_H

#include "psx.h"
#include "assets.h"
#include "models.h"
#include "surfaces.h"

void multiplayer_update_compartments(void);
uint32 multiplayer_create_compartments(void);
void multiplayer_reset_compartment_request(void);
void multiplayer_request_compartments(const SCENE_DESCRIPTOR *desc);
uint32 multiplayer_decode_compartment(uint32 idx);
void multiplayer_load_initial_compartments(void);
void multiplayer_finish_compartment_read(uint32 idx);
void multiplayer_reset_deferred_releases(void);
void multiplayer_tick_deferred_releases(void);
void multiplayer_flush_deferred_releases(void);
void multiplayer_release_after_delay(uint32 allocation, uint32 deferred);
void multiplayer_read_stream(uint32 offset, uint32 bytes, uint32 slot);
void multiplayer_continue_stream(void);
void multiplayer_initialize_files(void);
void multiplayer_refill_music(uint32 slot, uint32 bytes);
FILE_ENTRY *multiplayer_cache_file(const char *filename, uint32 filename_bytes);
uint8 *multiplayer_begin_stream(const char *filename, uint32 filename_bytes, uint32 slot, uint32 count, uint8 *buffer);
void multiplayer_wait_for_read(void);
uint32 multiplayer_choose_bsd_variant(const uint32 header[512], uint32 *sel);
uint32 multiplayer_load_bsd(const char *path, uint32 path_bytes, uint32 *sel);
void multiplayer_read_parameters(void);
void multiplayer_clear_file_cache(void);
uint32 multiplayer_after_services(void);
const char *multiplayer_player_name(uint32 idx);
uint32 multiplayer_load_scene(uint32 mission, uint32 level);
void multiplayer_unload_scene(uint32 mode);
uint32 multiplayer_intersect_ray_leaf(RAY_CONTEXT *context);
uint32 multiplayer_trace_seg(const SVECTOR *start, const SVECTOR *end, RAY_RESULT *hit, uint32 flags);
COLLISION_GROUP *multiplayer_ray_boundary_grp(const uint32 *start, const uint32 *end, uint32 idx);
uint32 multiplayer_trace_world(const uint32 *end, const uint32 *start, SVECTOR *n, SVECTOR *point, uint32 *distance, ACTOR_IMPACT *impact, uint32 flags);

#endif
