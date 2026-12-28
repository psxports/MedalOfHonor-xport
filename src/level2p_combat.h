#ifndef MOH_LEVEL2P_COMBAT_H
#define MOH_LEVEL2P_COMBAT_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"

void multiplayer_weapon_anchor(uint32 owner, uint32 *anchor, uint32 first_bone, uint32 second_bone, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, SVECTOR *first_output, SVECTOR *second_output);
void multiplayer_aim_projectile(uint32 owner, uint32 moving, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 timed);
uint32 multiplayer_test_nearest_player_radius(uint32 owner);
uint32 multiplayer_test_visibility(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result);

#endif
