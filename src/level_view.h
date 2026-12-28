#ifndef MOH_LEVEL_VIEW_H
#define MOH_LEVEL_VIEW_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"

uint32 level_begin_death_camera(uint32 owner, uint32 unused, uint32 reason);
void level_apply_camera_pitch(uint32 player, ACTOR_CAMERA *tracking);
uint32 level_weapon_aim_mode(uint32 player);
void level_create_player_cameras(void);
void level_update_player_aim(uint32 object);

#endif
