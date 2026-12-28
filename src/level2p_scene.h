#ifndef MOH_LEVEL2P_SCENE_H
#define MOH_LEVEL2P_SCENE_H

#include "psx.h"
#include "models.h"
#include "terrain.h"

void multiplayer_wait_for_frame(void);
void multiplayer_vsync_callback(void);
uint32 multiplayer_draw_debug_triangles(uint32 cursor, uint32 limit, TSP_REGION *region, uint32 *ordering_table, uint32 idx);
void multiplayer_fatal_gradient(uint32 category, uint32 code);
void multiplayer_show_return_scr(uint32 mode);
void multiplayer_exit(uint32 mode);
void multiplayer_before_exit_mode_three(void);
void multiplayer_before_exit_mode_four(void);
void multiplayer_shutdown(void);
void multiplayer_initialize_services(void);
void multiplayer_run_scene_loop(void);
const uint32 *multiplayer_anim_find_scene_point(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_read_scene_point(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_write_scene_point(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_apply_scene_point(uint32 owner, const uint32 *command, uint32 flags);
uint32 multiplayer_retry_spawn(void);
void multiplayer_retry_pending_spawns(void);
void multiplayer_deactivate_scene_desc(SCENE_DESCRIPTOR *desc);
void multiplayer_activate_scene_desc(SCENE_DESCRIPTOR *desc);
uint32 multiplayer_spawn_actor(uint32 kind, SCENE_DESCRIPTOR *desc);
void multiplayer_reset_spawn_queue(void);
void multiplayer_spawn_desc(SCENE_DESCRIPTOR *desc);
void multiplayer_place_actor(uint32 owner, SCENE_DESCRIPTOR *desc);

#endif
