#ifndef MOH_LEVEL_PART_HITS_H
#define MOH_LEVEL_PART_HITS_H

#include "psx.h"
#include "game_types.h"
#include "models.h"

uint32 level_create_part_hit_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *material);
uint32 level_create_scaled_hit_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *definition);

#endif
