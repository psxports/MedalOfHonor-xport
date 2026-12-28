#ifndef MOH_LEVEL2P_STEERING_H
#define MOH_LEVEL2P_STEERING_H

#include "psx.h"

const uint32 *multiplayer_command_steering(uint32 owner, const uint32 *command, uint32 flags);
uint32 multiplayer_nearest_scene_point(uint32 owner, uint32 range, uint32 excluded_idx, uint32 mask);
void multiplayer_update_steering(uint32 owner);

#endif
