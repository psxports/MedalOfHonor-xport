#ifndef MOH_LEVEL2P_VIEW_H
#define MOH_LEVEL2P_VIEW_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"

uint32 multiplayer_begin_death_camera(uint32 owner);
void multiplayer_update_player_aim(uint32 owner);
void multiplayer_track_body_camera(ACTOR_CAMERA *tracking, ACTOR_SLOT *actor);
void multiplayer_track_col_center(uint32 owner);
void multiplayer_apply_camera_pitch(uint32 owner, ACTOR_CAMERA *tracking);
uint32 multiplayer_weapon_aim_mode(uint32 owner);
void multiplayer_create_player_cameras(void);

#endif
