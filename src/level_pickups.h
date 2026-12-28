#ifndef MOH_LEVEL_PICKUPS_H
#define MOH_LEVEL_PICKUPS_H

#include "psx.h"
#include "models.h"

uint32 level_drop_actor_pickup(uint32 object, const uint32 *pos, const uint32 *rot, uint32 model_id, uint32 kind);
uint32 level_drop_destroyed_object_pickup(uint32 object, uint32 argument);
uint32 level_create_desc_pickup(SCENE_DESCRIPTOR *trigger, uint32 pickup_id, uint32 model_id);

#endif
