#ifndef MOH_LEVEL_COMBAT_H
#define MOH_LEVEL_COMBAT_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"
#include "models.h"

uint32 level_create_aim_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material);
void level_fire_actor_weapon(uint32 owner, uint32 target, uint32 kind, struct ACTOR_PART *weapon_part);
void level_aim_from_mirrored_pos(uint32 owner);
void level_weapon_anchor(uint32 object, uint32 *anchor, uint32 first_bone, uint32 second_bone, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, SVECTOR *first_out, SVECTOR *second_out);
void level_aim_projectile(uint32 owner, uint32 object, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 timed);
uint32 level_test_player_radius(uint32 owner);
uint32 level_test_visibility(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result);

#endif
