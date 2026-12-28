#ifndef MOH_LEVEL_SCENE_H
#define MOH_LEVEL_SCENE_H

#include "psx.h"
#include "models.h"
#include "terrain.h"

void level_wait_for_frame(void);
void level_vsync_callback(void);
uint32 level_draw_debug_triangles(uint32 packet, uint32 end, TSP_REGION *region, uint32 *ordering_table, uint32 channel);
void level_fatal_gradient(uint32 category, uint32 code);
void level_before_exit_mode_three(void);
void level_before_exit_mode_four(void);
void level_show_return_scr(uint32 mode);
void level_exit(uint32 mode);
void level_shutdown(void);
uint32 run_single_player(void);
const uint32 *level_read_scene_point(uint32 object, const uint32 *command, uint32 flags);
const uint32 *level_write_scene_point(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *level_apply_scene_point(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *level_anim_find_scene_point(uint32 owner, const uint32 *command, uint32 flags);
void level_deactivate_scene_desc(SCENE_DESCRIPTOR *packet);
void level_reset_spawn_queue(void);
void level_spawn_desc(SCENE_DESCRIPTOR *trigger);
void level_retry_pending_spawns(void);
uint32 level_retry_spawn(void);
void level_place_actor(uint32 object, SCENE_DESCRIPTOR *desc);
void level_activate_scene_desc(SCENE_DESCRIPTOR *desc);
uint32 level_spawn_actor(uint32 type, SCENE_DESCRIPTOR *desc);

#endif
