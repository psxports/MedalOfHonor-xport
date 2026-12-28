#ifndef MOH_LEVEL_STEERING_H
#define MOH_LEVEL_STEERING_H

#include "psx.h"

uint32 level_update_contact_flags(uint32 owner, uint32 target);
uint32 level_nearest_scene_point(uint32 object, uint32 radius, uint32 excluded, uint32 mask);
const uint32 *level_command_steering(uint32 owner, const uint32 *command, uint32 flags);
uint32 level_allocate_steering_state(void);
void level_update_steering(uint32 object);

#endif
