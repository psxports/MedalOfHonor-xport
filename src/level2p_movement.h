#ifndef MOH_LEVEL2P_MOVEMENT_H
#define MOH_LEVEL2P_MOVEMENT_H

#include "psx.h"

void multiplayer_apply_player_controls(uint32 owner, uint32 pad_idx);
void multiplayer_stand_player(uint32 owner, uint32 player);
void multiplayer_crouch_player(uint32 owner, uint32 port);
uint32 multiplayer_player_events(uint32 owner, uint32 flags);
void multiplayer_update_player_hit_recovery(uint32 owner);
void multiplayer_update_player(uint32 owner);

#endif
