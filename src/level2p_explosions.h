#ifndef MOH_LEVEL2P_EXPLOSIONS_H
#define MOH_LEVEL2P_EXPLOSIONS_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"
#include "models.h"

uint32 multiplayer_create_explosion(uint32 parent, sint32 fire_count, sint32 smoke_count, uint32 radius, uint32 scale, uint32 property, uint32 intensity, uint32 col_scale, const SCENE_PLACEMENT *placement);
uint32 multiplayer_create_grenade(uint32 owner, uint32 model, uint32 first_bone, uint32 second_bone, uint32 timer, uint32 speed, const SVECTOR *explicit_point, const SVECTOR *first_anchor, const SVECTOR *second_anchor);
uint32 multiplayer_create_bullet(uint32 owner, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 damage, uint32 spread, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 col_mask);
uint32 multiplayer_create_rocket(uint32 owner, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 col_mask);
uint32 multiplayer_create_spread_bullet(uint32 owner, uint32 first_bone, uint32 second_bone, const SVECTOR *explicit_point, struct ACTOR_PART *slot, const SVECTOR *first_offset, const SVECTOR *second_offset, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 col_mask);

#endif
