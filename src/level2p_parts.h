#ifndef MOH_LEVEL2P_PARTS_H
#define MOH_LEVEL2P_PARTS_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"
#include "models.h"

void multiplayer_offset_tracer(uint32 owner, uint32 other);
void multiplayer_pose_slot(uint32 owner, const MODEL_INSTANCE *playback, ACTOR_PART *part, uint32 bone);
void multiplayer_draw_actor_list(uint32 object);
void multiplayer_draw_model_part(ACTOR_PART *part);
void multiplayer_draw_model_actor(uint32 owner);
uint32 multiplayer_construct_model_actor(SCENE_DESCRIPTOR *desc, SCENE_MATERIAL *material);

#endif
