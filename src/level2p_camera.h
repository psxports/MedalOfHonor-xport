#ifndef MOH_LEVEL2P_CAMERA_H
#define MOH_LEVEL2P_CAMERA_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"
#include "regions.h"

void multiplayer_shake_camera(uint32 owner, uint32 amplitude, uint32 duration);
void multiplayer_reset_camera_offsets(ACTOR_CAMERA *tracking);
void multiplayer_reset_camera(uint32 owner);
uint32 multiplayer_create_camera(VIEW_FRUSTUM *frustum);
void multiplayer_bind_camera_target(uint32 owner, uint32 target, const uint32 focus_offset[3]);
void multiplayer_update_view_matrix(uint32 object);

#endif
