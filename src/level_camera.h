#ifndef MOH_LEVEL_CAMERA_H
#define MOH_LEVEL_CAMERA_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"
#include "regions.h"

void level_shake_camera(uint32 camera, uint32 amplitude, uint32 duration);
uint32 level_camera_touch(uint32 object, uint32 other);
uint32 level_camera_events(uint32 object, uint32 flags);
uint32 level_create_camera(VIEW_FRUSTUM *frustum);
void level_update_view_matrix(uint32 object);
void level_reset_camera_offsets(ACTOR_CAMERA *tracking);
void level_reset_camera(uint32 camera);
void level_bind_camera_target(uint32 camera, uint32 player, const uint32 focus_offset[3]);

#endif
