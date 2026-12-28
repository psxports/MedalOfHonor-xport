#ifndef MOH_LEVEL_WEAPONS_H
#define MOH_LEVEL_WEAPONS_H

#include "psx.h"

sint32 level_next_weapon_slot(uint32 owner);
void level_begin_weapon_change(uint32 owner);
void level_equip_weapon(uint32 player);
uint32 level_reload_weapon(uint32 object);
void level_dispatch_player_fire(uint32 object);

#endif
