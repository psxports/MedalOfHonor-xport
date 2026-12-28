#ifndef MOH_LEVEL2P_WEAPONS_H
#define MOH_LEVEL2P_WEAPONS_H

#include "psx.h"

sint32 multiplayer_next_weapon_slot(uint32 owner);
void multiplayer_begin_weapon_change(uint32 owner, uint32 state_owner);
uint32 multiplayer_reload_weapon(uint32 owner);
void multiplayer_dispatch_player_fire(uint32 owner);
void multiplayer_equip_weapon(uint32 owner);

#endif
