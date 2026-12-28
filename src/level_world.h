#ifndef MOH_LEVEL_WORLD_H
#define MOH_LEVEL_WORLD_H

#include "psx.h"
#include "assets.h"
#include "models.h"
#include "surfaces.h"

void level_finish_compartment_read(uint32 idx);
void level_request_compartments(const SCENE_DESCRIPTOR *desc);
void level_reset_compartment_request(void);
void level_load_initial_compartments(void);
uint32 level_decode_compartment(uint32 idx);
void level_update_compartments(void);
uint32 level_create_compartments(void);
void level_reset_deferred_releases(void);
void level_flush_deferred_releases(void);
void level_release_after_delay(uint32 allocation, uint32 deferred);
void level_tick_deferred_releases(void);
void level_clear_file_cache(void);
void level_continue_stream(void);
void level_read_stream(uint32 offset, uint32 bytes, uint32 slot);
void level_refill_music(uint32 slot, uint32 bytes);
uint8 *level_begin_stream(const char *filename, uint32 filename_bytes, uint32 slot, uint32 count, uint8 *buffer);
uint32 level_choose_bsd_variant(const uint32 header[512], uint32 *sel);
void level_read_parameters(void);
void level_initialize_files(void);
void level_wait_for_read(void);
uint32 level_after_services(void);
FILE_ENTRY *level_cache_file(const char *filename, uint32 filename_bytes);
uint32 level_load_bsd(const char *path, uint32 path_bytes, uint32 *sel);
uint32 level_load_scene(uint32 mission, uint32 level);
void level_unload_scene(uint32 mode);
uint32 level_intersect_ray_leaf(RAY_CONTEXT *context);
uint32 level_trace_seg(const SVECTOR *start, const SVECTOR *end, RAY_RESULT *hit, uint32 flags);
COLLISION_GROUP *level_ray_boundary_grp(const uint32 *start, const uint32 *end, uint32 idx);
uint32 level_trace_world(const uint32 *end, const uint32 *start, SVECTOR *n, SVECTOR *point, uint32 *distance, ACTOR_IMPACT *impact, uint32 flags);

#endif
