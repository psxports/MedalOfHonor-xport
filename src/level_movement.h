#ifndef MOH_LEVEL_MOVEMENT_H
#define MOH_LEVEL_MOVEMENT_H

#include "psx.h"

void level_apply_player_controls(uint32 object, uint32 pad_idx);
void level_crouch_player(uint32 object, uint32 pad_idx);
void level_stand_player(uint32 player, sint32 mode);
void level_update_player_hit_recovery(uint32 owner);
uint32 level_player_events(uint32 object, uint32 flags);
void level_update_player(uint32 object);

#endif
